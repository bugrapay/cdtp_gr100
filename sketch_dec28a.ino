/*
  PROJE: Giyilebilir Akıllı Güvenlik Sistemi (SELF-HEALING / HOT-PLUG VERSİYON)
  ÖZELLİK: Kablo çıksa bile kod donmaz, takılınca otomatik düzelir.
*/

#include <Wire.h>
#include "MAX30105.h"
#include "heartRate.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

// --- PINLER ---
#define PIN_SDA 4
#define PIN_SCL 15
#define PIN_BUTON 0

// --- ADRESLER ---
#define IMU_ADDR 0x6A
#define MAX_ADDR 0x57  // Nabız sensörü I2C adresi

// --- IMU REGISTER ---
#define CTRL1_XL 0x10
#define OUTX_L_XL 0x28

// --- BLE ---
#define SERVICE_UUID           "6E400001-B5A3-F393-E0A9-E50E24DCCA9E" 
#define CHARACTERISTIC_UUID_TX "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLEServer* pServer = NULL;
BLECharacteristic* pTxCharacteristic = NULL;
bool deviceConnected = false;
bool oldDeviceConnected = false;

// --- NESNELER ---
MAX30105 particleSensor;

// --- DEĞİŞKENLER ---
// Düşme & Hareketsizlik
float accelThreshold = 2.5; 
unsigned long lastFallTime = 0;
bool fallDetected = false;
unsigned long lastMoveTime = 0;
const unsigned long INACTIVITY_LIMIT = 10000;
bool inactivityDetected = false;
float magnitude = 1.0;

// Nabız
const byte RATE_SIZE = 4; 
byte rates[RATE_SIZE]; 
byte rateSpot = 0;
long lastBeat = 0; 
int beatAvg = 0;
bool abnormalHeartRate = false;

// Bağlantı Kontrolü (YENİ KISIM)
bool sensorBagli = false;
unsigned long lastSensorCheck = 0;

// Manuel Alarm
bool manualAlarm = false;
unsigned long lastTelemetriZamani = 0;

// --- BLE CALLBACK ---
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) { deviceConnected = true; };
    void onDisconnect(BLEServer* pServer) { deviceConnected = false; }
};

// I2C Yardımcı Fonksiyon
void writeRegister(uint8_t address, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(address);
  Wire.write(reg);
  Wire.write(value);
  Wire.endTransmission();
}

// --- YENİ FONKSİYON: SENSÖRÜ KONTROL ET VE BAŞLAT ---
void sensoruKontrolEt() {
  Wire.beginTransmission(MAX_ADDR);
  byte error = Wire.endTransmission();

  if (error == 0) {
    // Sensör hatta cevap veriyor!
    if (!sensorBagli) {
      // Daha önce bağlı değilmiş, yeni gelmiş. BAŞLATALIM.
      Serial.println(">> Sensör baglantisi tespit edildi! Baslatiliyor...");
      
      if (particleSensor.begin(Wire, I2C_SPEED_FAST)) {
        particleSensor.setup(); 
        particleSensor.setPulseAmplitudeRed(0x1F); // Gücü artırdık (Daha iyi okuma için)
        particleSensor.setPulseAmplitudeGreen(0);
        sensorBagli = true;
        Serial.println(">> Sensör basariyla devreye alindi.");
      }
    }
  } else {
    // Sensör cevap vermiyor (Kablo çıktı veya temassızlık var)
    if (sensorBagli) {
      Serial.println("!! Sensör baglantisi KOPTU !!");
      sensorBagli = false;
      beatAvg = 0; // Nabzı sıfırla
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BUTON, INPUT_PULLUP);

  Wire.begin(PIN_SDA, PIN_SCL);
  
  // IMU Başlat
  writeRegister(IMU_ADDR, CTRL1_XL, 0x60);
  delay(10);

  // Başlangıçta bir kere kontrol et
  sensoruKontrolEt();

  // BLE Başlat
  BLEDevice::init("Deneyap_Guvenlik");
  pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  BLEService *pService = pServer->createService(SERVICE_UUID);
  pTxCharacteristic = pService->createCharacteristic(CHARACTERISTIC_UUID_TX, BLECharacteristic::PROPERTY_NOTIFY);
  pTxCharacteristic->addDescriptor(new BLE2902());
  pService->start();
  pServer->getAdvertising()->start();
  
  Serial.println("Sistem Baslatildi (Hot-Plug Destekli)...");
  lastMoveTime = millis();
}

void loop() {
  // --- 1. SENSÖR BAĞLANTI KONTROLÜ (Her 2 saniyede bir) ---
  if (millis() - lastSensorCheck > 2000) {
    sensoruKontrolEt();
    lastSensorCheck = millis();
  }

  // --- 2. IMU VERİSİ OKUMA ---
  Wire.beginTransmission(IMU_ADDR);
  Wire.write(OUTX_L_XL);
  Wire.endTransmission(false);
  Wire.requestFrom(IMU_ADDR, 6);

  if (Wire.available() == 6) {
    int16_t rawX = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawY = (int16_t)(Wire.read() | (Wire.read() << 8));
    int16_t rawZ = (int16_t)(Wire.read() | (Wire.read() << 8));
    
    float ax = rawX / 16384.0;
    float ay = rawY / 16384.0;
    float az = rawZ / 16384.0;
    magnitude = sqrt(pow(ax, 2) + pow(ay, 2) + pow(az, 2));

    if (magnitude > accelThreshold) {
      if ((millis() - lastFallTime) > 2000) { 
        fallDetected = true;
        lastFallTime = millis();
        lastMoveTime = millis(); 
      }
    }
    if (magnitude > 1.2 || magnitude < 0.8) { 
      lastMoveTime = millis();
      inactivityDetected = false;
    } 
  }
  
  if (millis() - lastMoveTime > INACTIVITY_LIMIT) inactivityDetected = true;

  // --- 3. MANUEL ALARM ---
  if (digitalRead(PIN_BUTON) == 0) manualAlarm = true;
  else manualAlarm = false;

  // --- 4. NABIZ OKUMA (Sadece sensör bağlıysa çalışır) ---
  if (sensorBagli) {
    long irValue = particleSensor.getIR();
    if (checkForBeat(irValue) == true) {
      long delta = millis() - lastBeat;
      lastBeat = millis();
      float bpm = 60 / (delta / 1000.0);
      if (bpm < 255 && bpm > 20) {
        rates[rateSpot++] = (byte)bpm; 
        rateSpot %= RATE_SIZE;
        beatAvg = 0;
        for (byte x = 0 ; x < RATE_SIZE ; x++) beatAvg += rates[x];
        beatAvg /= RATE_SIZE;
      }
    }
    if (irValue < 50000) beatAvg = 0;
  } else {
    // Sensör yoksa nabzı 0 göster
    beatAvg = 0;
  }

  // Anormal Nabız Kontrolü
  if (beatAvg > 0 && (beatAvg < 40 || beatAvg > 120)) abnormalHeartRate = true;
  else abnormalHeartRate = false;

  // --- 5. TELEMETRİ ---
  if (millis() - lastTelemetriZamani > 1000) {
    String status = "OK";
    if (manualAlarm) status = "ALARM:BUTON";
    else if (fallDetected) status = "ALARM:DUSME";
    else if (abnormalHeartRate) status = "ALARM:NABIZ_KRITIK";
    else if (inactivityDetected) status = "UYARI:HAREKETSIZLIK";
    else if (!sensorBagli) status = "HATA:SENSOR_YOK"; // Yeni durum

    Serial.print("Durum: "); Serial.print(status);
    Serial.print(" | BPM: "); Serial.print(beatAvg);
    Serial.print(" | G: "); Serial.println(magnitude);

    if (deviceConnected) {
      String packet = status + "," + String(beatAvg) + "," + String(magnitude, 2);
      pTxCharacteristic->setValue(packet.c_str());
      pTxCharacteristic->notify();
    }
    
    if (millis() - lastFallTime > 5000) fallDetected = false;
    lastTelemetriZamani = millis();
  }

  // BLE Reconnect
  if (!deviceConnected && oldDeviceConnected) {
      delay(500); 
      pServer->startAdvertising(); 
      oldDeviceConnected = deviceConnected;
  }
  if (deviceConnected && !oldDeviceConnected) oldDeviceConnected = deviceConnected;
}