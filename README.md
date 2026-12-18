# Wearable Safety System

*[Türkçe](README.tr.md)*

A wearable that watches for falls, inactivity and abnormal heart rate, and sends live data to a phone over Bluetooth Low Energy. The firmware runs on an ESP32-based Deneyap board; the phone app is written in Flutter.

I designed and built the whole project for the CDTP course, where it was registered as Group 100. This repository was previously named `cdtp_gr100`.

> This is a student prototype, not a medical or certified safety device.

## How it works

The device checks its sensors continuously and sends one status line per second:

```
OK,75,1.02
```

The fields are status, heart rate (BPM) and acceleration (g). The app shows all three and turns red on an alarm.

| Status | Trigger |
|---|---|
| `ALARM:BUTON` | The button is held down |
| `ALARM:DUSME` | Acceleration above 2.5 g, treated as a fall |
| `ALARM:NABIZ_KRITIK` | Heart rate below 40 or above 120 BPM |
| `UYARI:HAREKETSIZLIK` | No movement for 10 seconds |
| `HATA:SENSOR_YOK` | The heart rate sensor is disconnected |

The heart rate sensor can be unplugged and reconnected while the device runs. The firmware checks for it every two seconds and starts it again.

## Hardware

| Part | Connection |
|---|---|
| MAX3010x heart rate sensor | I2C, address `0x57` |
| IMU (accelerometer) | I2C, address `0x6A` |
| Button | GPIO 0 |

I2C uses GPIO 4 (SDA) and GPIO 15 (SCL).

## Folders

| Path | Contents |
|---|---|
| [`sketch_dec28a.ino`](sketch_dec28a.ino) | Arduino firmware |
| [`deneyap_guvenlik/`](deneyap_guvenlik) | Flutter app (interface in Turkish) |

## Getting started

**Firmware:** open the sketch in the Arduino IDE with ESP32 board support, install the *SparkFun MAX3010x* library, then select your board and upload.

**App:** with Flutter installed and a phone connected:

```sh
cd deneyap_guvenlik
flutter pub get
flutter run
```

Allow the Bluetooth and location permissions, then tap the connect button. The app looks for a device named `Deneyap_Guvenlik`.

## License

[MIT](LICENSE)
