# Giyilebilir Güvenlik Sistemi

*[English](README.md)*

Düşmeyi, hareketsizliği ve anormal nabzı izleyen, verileri Bluetooth Low Energy ile telefona canlı gönderen bir giyilebilir cihaz. Cihaz yazılımı ESP32 tabanlı bir Deneyap kartında çalışır, telefon uygulaması Flutter ile yazıldı.

Projenin tamamını CDTP dersi için tek başıma tasarlayıp yaptım; derste Grup 100 olarak kayıtlıydı. Bu reponun eski adı `cdtp_gr100`.

> Bu bir öğrenci prototipidir; tıbbi cihaz veya sertifikalı güvenlik ekipmanı değildir.

## Nasıl çalışıyor

Cihaz sensörlerini sürekli okur ve saniyede bir durum satırı gönderir:

```
OK,75,1.02
```

Alanlar sırasıyla durum, nabız (BPM) ve ivmedir (g). Uygulama üçünü de gösterir, alarm gelince ekran kırmızıya döner.

| Durum | Koşul |
|---|---|
| `ALARM:BUTON` | Butona basılı tutuluyor |
| `ALARM:DUSME` | İvme 2,5 g'nin üzerinde, düşme sayılır |
| `ALARM:NABIZ_KRITIK` | Nabız 40'ın altında veya 120'nin üzerinde |
| `UYARI:HAREKETSIZLIK` | 10 saniye boyunca hareket yok |
| `HATA:SENSOR_YOK` | Nabız sensörü bağlı değil |

Nabız sensörü cihaz çalışırken çıkarılıp takılabilir. Yazılım iki saniyede bir kontrol eder ve sensörü yeniden başlatır.

## Donanım

| Parça | Bağlantı |
|---|---|
| MAX3010x nabız sensörü | I2C, adres `0x57` |
| IMU (ivmeölçer) | I2C, adres `0x6A` |
| Buton | GPIO 0 |

I2C için GPIO 4 (SDA) ve GPIO 15 (SCL) kullanılır.

## Kurulum

**Cihaz yazılımı:** [`sketch_dec28a.ino`](sketch_dec28a.ino) dosyasını ESP32 desteği kurulu Arduino IDE'de aç, *SparkFun MAX3010x* kütüphanesini kur, kartını seçip yükle.

**Uygulama:** Flutter kuruluyken ve telefon bağlıyken:

```sh
cd deneyap_guvenlik
flutter pub get
flutter run
```

Bluetooth ve konum izinlerini ver, sonra bağlanma düğmesine dokun. Uygulama `Deneyap_Guvenlik` adlı cihazı arar.

## Lisans

[MIT](LICENSE)
