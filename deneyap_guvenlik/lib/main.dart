import 'dart:async';
import 'package:flutter/material.dart';
import 'package:flutter_blue_plus/flutter_blue_plus.dart';
import 'package:permission_handler/permission_handler.dart';

void main() {
  runApp(const MyApp());
}

class MyApp extends StatelessWidget {
  const MyApp({super.key});

  @override
  Widget build(BuildContext context) {
    return MaterialApp(
      debugShowCheckedModeBanner: false,
      title: 'Deneyap Güvenlik',
      theme: ThemeData(primarySwatch: Colors.blue, useMaterial3: true),
      home: const BluetoothScreen(),
    );
  }
}

class BluetoothScreen extends StatefulWidget {
  const BluetoothScreen({super.key});

  @override
  State<BluetoothScreen> createState() => _BluetoothScreenState();
}

class _BluetoothScreenState extends State<BluetoothScreen> {
  // --- Değişkenler ---
  BluetoothDevice? connectedDevice;
  StreamSubscription? scanSubscription;
  StreamSubscription? valueSubscription;

  // Veriler
  String durum = "BEKLENİYOR...";
  String nabiz = "--";
  String ivme = "--";
  bool isAlarm = false;
  bool isScanning = false;
  bool isConnected = false;
  String logMsg = ""; // Hata ayıklama için ekrana basacağız

  @override
  void initState() {
    super.initState();
    requestPermissions(); // Başlarken izinleri iste
  }

  // 1. İzinleri İste
  Future<void> requestPermissions() async {
    await [
      Permission.bluetoothScan,
      Permission.bluetoothConnect,
      Permission.location,
    ].request();
  }

  // 2. Taramayı Başlat
  void startScan() async {
    setState(() { isScanning = true; logMsg = "Aranıyor..."; });
    
    // İsmi "Deneyap" ile başlayan veya içinde geçen cihazları ara
    // Eğer bulamazsa, withNames kısmını silip tüm cihazları taratabilirsin.
    await FlutterBluePlus.startScan(
      timeout: const Duration(seconds: 10),
      // withNames: ["Deneyap_Guvenlik"], // İsim tam tutmazsa bulmaz, o yüzden kapattım.
    );

    scanSubscription = FlutterBluePlus.onScanResults.listen((results) {
      for (ScanResult r in results) {
        // Cihaz adında "Deneyap" veya "Guvenlik" geçiyorsa yakala
        if (r.device.platformName.contains("Deneyap") || 
            r.device.platformName.contains("Guvenlik")) {
          
          logMsg = "Bulundu: ${r.device.platformName}";
          connectToDevice(r.device);
          break; // İlk bulduğuna bağlan
        }
      }
    });

    await Future.delayed(const Duration(seconds: 10));
    if (!isConnected) stopScan();
  }

  void stopScan() {
    FlutterBluePlus.stopScan();
    setState(() { isScanning = false; if(!isConnected) logMsg = "Tarama bitti, bulunamadı."; });
  }

  // 3. Cihaza Bağlan
  void connectToDevice(BluetoothDevice device) async {
    FlutterBluePlus.stopScan(); // Taramayı durdur
    try {
      await device.connect();
      setState(() { connectedDevice = device; isConnected = true; logMsg = "Bağlandı, servis aranıyor..."; });

      // Servisleri Keşfet
      List<BluetoothService> services = await device.discoverServices();
      
      // Notify (Bildirim) özelliği olan ilk karakteristiği bul
      for (var service in services) {
        for (var characteristic in service.characteristics) {
          if (characteristic.properties.notify) {
            startListening(characteristic);
            return; // Bulduk ve bağlandık, döngüden çık
          }
        }
      }
    } catch (e) {
      setState(() { logMsg = "Hata: $e"; });
    }
  }

  // 4. Veriyi Dinle ve Parçala
  void startListening(BluetoothCharacteristic c) async {
    await c.setNotifyValue(true);
    valueSubscription = c.onValueReceived.listen((value) {
      String data = String.fromCharCodes(value); // Gelen veri
      
      // Veri Formatı Örneği: "OK,75,1.02" 
      List<String> parts = data.split(',');
      if (parts.length >= 3) {
        setState(() {
          durum = parts[0];
          nabiz = parts[1];
          ivme = parts[2];
          isAlarm = durum.contains("ALARM");
          logMsg = "Veri akıyor...";
        });
      }
    });
  }

  // 5. Bağlantıyı Kes
  void disconnect() {
    connectedDevice?.disconnect();
    valueSubscription?.cancel();
    setState(() { 
      isConnected = false; 
      connectedDevice = null; 
      durum = "Bağlantı Kesildi";
      nabiz = "--"; ivme = "--";
    });
  }

  @override
  Widget build(BuildContext context) {
    return Scaffold(
      backgroundColor: isAlarm ? Colors.red.shade900 : Colors.white,
      appBar: AppBar(
        title: const Text("CDTP Grup 100"),
        backgroundColor: isAlarm ? Colors.red : Colors.blueAccent,
        foregroundColor: Colors.white,
      ),
      body: Center(
        child: Column(
          mainAxisAlignment: MainAxisAlignment.center,
          children: [
            // Bilgi Mesajı (Log)
            Text(logMsg, style: TextStyle(color: isAlarm ? Colors.white70 : Colors.grey)),
            const SizedBox(height: 10),

            // Durum Kartı
            _buildCard("DURUM", durum, isAlarm ? Icons.warning : Icons.check_circle, 
              isAlarm ? Colors.red : Colors.green),
            
            const SizedBox(height: 20),
            
            // Nabız ve İvme
            Row(
              mainAxisAlignment: MainAxisAlignment.center,
              children: [
                _buildInfoBox("NABIZ", "$nabiz BPM", Icons.favorite, Colors.pink),
                const SizedBox(width: 20),
                _buildInfoBox("G-FORCE", "${ivme}g", Icons.speed, Colors.orange),
              ],
            ),

            const SizedBox(height: 40),

            // Buton
            ElevatedButton.icon(
              onPressed: isConnected ? disconnect : (isScanning ? null : startScan),
              icon: Icon(isConnected ? Icons.bluetooth_disabled : Icons.bluetooth_searching),
              label: Text(isConnected 
                  ? "BAĞLANTIYI KES" 
                  : (isScanning ? "ARANIYOR..." : "CİHAZI BUL VE BAĞLAN")),
              style: ElevatedButton.styleFrom(
                padding: const EdgeInsets.symmetric(horizontal: 30, vertical: 15),
              ),
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildCard(String title, String value, IconData icon, Color color) {
    return Container(
      padding: const EdgeInsets.all(20),
      margin: const EdgeInsets.symmetric(horizontal: 20),
      decoration: BoxDecoration(
        color: Colors.white,
        borderRadius: BorderRadius.circular(15),
        boxShadow: [const BoxShadow(blurRadius: 10, color: Colors.black12)],
        border: Border.all(color: color, width: 3)
      ),
      child: Column(
        children: [
          Icon(icon, size: 50, color: color),
          const SizedBox(height: 10),
          Text(title, style: const TextStyle(fontSize: 16, color: Colors.grey)),
          Text(value, style: TextStyle(fontSize: 24, fontWeight: FontWeight.bold, color: color), textAlign: TextAlign.center),
        ],
      ),
    );
  }

  Widget _buildInfoBox(String title, String value, IconData icon, Color color) {
    return Container(
      width: 140,
      padding: const EdgeInsets.all(15),
      decoration: BoxDecoration(
        color: Colors.white,
        borderRadius: BorderRadius.circular(15),
        boxShadow: [const BoxShadow(blurRadius: 5, color: Colors.black12)],
      ),
      child: Column(
        children: [
          Icon(icon, color: color, size: 30),
          const SizedBox(height: 5),
          Text(title, style: const TextStyle(fontSize: 14, color: Colors.grey)),
          Text(value, style: const TextStyle(fontSize: 20, fontWeight: FontWeight.bold)),
        ],
      ),
    );
  }
}