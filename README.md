# Sensor Characterization Platform — ESP8266 Master Unit

Platform firmware untuk karakterisasi performa sensor (akurasi, presisi, repeatability) yang digunakan dalam penelitian instrumentasi berbasis mikrokontroler. Satu **Master Unit** dipakai bergantian untuk menguji tiga sensor berbeda, dengan struktur program yang identik di seluruh firmware agar hasil karakterisasi dapat dibandingkan secara konsisten.

## Daftar Isi

- [Arsitektur](#arsitektur)
- [Komponen Perangkat Keras](#komponen-perangkat-keras)
- [Wiring / Pinout](#wiring--pinout)
- [Struktur Repository](#struktur-repository)
- [Fitur Firmware](#fitur-firmware)
- [Dependensi Library](#dependensi-library)
- [Instalasi & Penggunaan](#instalasi--penggunaan)
- [Format Output CSV](#format-output-csv)
- [Kalibrasi](#kalibrasi)
- [Catatan Pengembangan](#catatan-pengembangan)

## Arsitektur

Master Unit terdiri dari komponen tetap (ESP8266, OLED, SD Card Module) dan satu **Universal Sensor Connector** yang dihubungkan bergantian ke salah satu dari tiga sensor uji. Setiap sesi karakterisasi menggunakan satu sensor dan satu firmware yang sesuai — firmware tidak digabung menjadi satu program agar setiap pengujian tetap terisolasi dan bebas dari konflik resource (khususnya pin analog A0 yang dipakai bergantian).

```
Master Unit (tetap)
├── ESP8266 NodeMCU
├── OLED SSD1306 0.96" (I2C, 0x3C)
├── Micro SD Card Module (SPI)
└── Universal Sensor Connector
        │
        ├── MPU6050              → MPU6050_Characterization.ino
        ├── Soil Moisture Sensor → SoilMoisture_Characterization.ino
        └── Rain Sensor          → RainSensor_Characterization.ino
```

## Komponen Perangkat Keras

| Komponen              | Spesifikasi                     |
|------------------------|----------------------------------|
| Mikrokontroler          | ESP8266 NodeMCU                 |
| Display                 | OLED SSD1306 0.96" I2C (0x3C)   |
| Penyimpanan data        | Micro SD Card Module (SPI)      |
| Sensor uji 1             | MPU6050 (accelerometer + gyroscope) |
| Sensor uji 2             | Soil Moisture Sensor (analog)   |
| Sensor uji 3             | Rain Sensor (analog)            |

## Wiring / Pinout

**OLED & MPU6050 (I2C)**

| Sinyal | Pin ESP8266 |
|--------|-------------|
| SDA    | D2 (GPIO4)  |
| SCL    | D1 (GPIO5)  |

**SD Card Module (SPI)**

| Sinyal | Pin ESP8266 |
|--------|-------------|
| CS     | D8          |
| MOSI   | D7          |
| MISO   | D6          |
| SCK    | D5          |

**Soil Moisture / Rain Sensor (Analog)**

| Sinyal | Pin ESP8266 |
|--------|-------------|
| AO     | A0          |

> Soil Moisture Sensor dan Rain Sensor menggunakan pin analog yang sama (A0) karena karakterisasi dilakukan satu sensor per sesi pengujian — bukan secara simultan.

## Struktur Repository

```
.
├── MPU6050_Characterization.ino
├── SoilMoisture_Characterization.ino
├── RainSensor_Characterization.ino
└── README.md
```

Setiap file `.ino` bersifat mandiri dan lengkap (siap kompilasi), dengan struktur kode yang identik:

1. Library
2. Konfigurasi Pin
3. Konfigurasi OLED
4. Konfigurasi SD Card
5. Deklarasi Variabel Global
6. `initOLED()`
7. `initSDCard()`
8. `initSensor()`
9. `displayOLED()`
10. `saveCSV()`
11. `setup()`
12. `loop()`

## Fitur Firmware

- Inisialisasi Serial Monitor, OLED, SD Card, dan sensor pada startup
- Pembacaan sensor periodik setiap 1000 ms
- Tampilan data real-time pada OLED (nama sensor, nilai utama, status SD, nomor sampel)
- Log data lengkap ke Serial Monitor per sampel
- Logging otomatis ke SD Card dalam format CSV, dengan header dibuat otomatis jika file belum ada
- **Graceful degradation** — program tetap berjalan (pembacaan sensor & tampilan OLED tetap aktif) meskipun SD Card tidak terdeteksi; hanya proses logging yang dinonaktifkan

## Dependensi Library

Install melalui Arduino IDE → Library Manager:

| Library                  | Digunakan pada             |
|---------------------------|------------------------------|
| Adafruit GFX Library       | Semua firmware               |
| Adafruit SSD1306           | Semua firmware               |
| Adafruit MPU6050           | `MPU6050_Characterization.ino` |
| Adafruit Unified Sensor    | `MPU6050_Characterization.ino` |
| SD                          | Semua firmware (bawaan ESP8266 core) |

**Board package:** ESP8266 Board Package (via Boards Manager, arahkan ke `https://arduino.esp8266.com/stable/package_esp8266com_index.json`).

## Instalasi & Penggunaan

1. Clone repository ini.
2. Buka file `.ino` sesuai sensor yang akan diuji di Arduino IDE.
3. Pastikan board dipilih sebagai **NodeMCU 1.0 (ESP-12E Module)**.
4. Install seluruh library pada tabel [Dependensi Library](#dependensi-library).
5. Hubungkan sensor uji ke Universal Sensor Connector sesuai [Wiring](#wiring--pinout).
6. Upload firmware ke board.
7. Buka Serial Monitor (baud rate `115200`) untuk memantau proses inisialisasi dan pembacaan data.
8. Data otomatis tersimpan ke SD Card dalam file CSV sesuai nama sensor yang diuji.

## Format Output CSV

| Sensor         | File               | Kolom                                                   |
|----------------|---------------------|----------------------------------------------------------|
| MPU6050        | `MPU6050.csv`       | `No,Time(ms),AccX,AccY,AccZ,GyroX,GyroY,GyroZ,Temp`      |
| Soil Moisture  | `SoilMoisture.csv`  | `No,Time(ms),ADC,Moisture(%)`                            |
| Rain Sensor    | `RainSensor.csv`    | `No,Time(ms),ADC,Rain(%)`                                |

## Kalibrasi

Firmware `SoilMoisture_Characterization.ino` dan `RainSensor_Characterization.ino` menggunakan konstanta konversi ADC → persentase (`*_ADC_DRY`, `*_ADC_WET`) yang **wajib dikalibrasi ulang** terhadap unit sensor fisik sebelum pengambilan data penelitian. Nilai bawaan pada kode hanya estimasi awal, bukan hasil kalibrasi aktual.

## Catatan Pengembangan

- Nama file CSV mengikuti konvensi 8.3 pada `MPU6050.csv`, tetapi `SoilMoisture.csv` dan `RainSensor.csv` melebihi batas tersebut — bergantung pada versi ESP8266 core dan library SD yang digunakan, ini berpotensi gagal pada module SD tertentu. Jika terjadi kegagalan pembuatan file, gunakan nama pendek alternatif (mis. `MOISTURE.CSV`, `RAINSENS.CSV`).
- Rentang accelerometer/gyroscope pada `MPU6050_Characterization.ino` (±8G, ±500°/s) adalah nilai default yang dapat disesuaikan dengan rentang kerja aktual pada objek uji.

## Lisensi

Belum ditentukan — tambahkan file `LICENSE` sesuai kebutuhan (mis. MIT) sebelum repository dipublikasikan.
