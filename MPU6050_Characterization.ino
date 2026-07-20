/*
 * MPU6050_Characterization.ino
 *
 * Platform Karakterisasi Sensor - Master Unit
 * Board       : ESP8266 NodeMCU
 * Sensor Uji  : MPU6050 (Accelerometer + Gyroscope + Temperature)
 * Peripheral  : OLED SSD1306 0.96" (I2C 0x3C), Micro SD Card Module (SPI)
 *
 * Fungsi:
 * - Membaca AccX, AccY, AccZ, GyroX, GyroY, GyroZ, Temp setiap 1000 ms
 * - Menampilkan data pada OLED dan Serial Monitor
 * - Menyimpan data ke SD Card dalam format CSV (MPU6050.csv)
 * - Program tetap berjalan walaupun SD Card tidak terdeteksi
 *
 * Library yang dibutuhkan (Arduino Library Manager):
 * - Adafruit GFX Library
 * - Adafruit SSD1306
 * - Adafruit MPU6050
 * - Adafruit Unified Sensor
 * - SD (bawaan ESP8266 core)
 */

// ===================== Library =====================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include <SPI.h>
#include <SD.h>

// ===================== Konfigurasi Pin =====================
#define I2C_SDA_PIN   D2
#define I2C_SCL_PIN   D1
#define SD_CS_PIN     D8

// ===================== Konfigurasi OLED =====================
#define OLED_WIDTH    128
#define OLED_HEIGHT   64
#define OLED_ADDRESS  0x3C
#define OLED_RESET    -1

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

// ===================== Konfigurasi SD Card =====================
const char* CSV_FILENAME = "/MPU6050.csv";
const char* CSV_HEADER   = "No,Time(ms),AccX,AccY,AccZ,GyroX,GyroY,GyroZ,Temp";

// ===================== Deklarasi Variabel Global =====================
Adafruit_MPU6050 mpu;

const unsigned long SAMPLING_INTERVAL_MS = 1000UL;
unsigned long lastSampleTime = 0;
unsigned long sampleCount   = 0;
bool sdReady = false;

float accX, accY, accZ;
float gyroX, gyroY, gyroZ;
float temperature;

// ===================== Fungsi initOLED() =====================
void initOLED() {
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println(F("[ERROR] OLED tidak terdeteksi"));
    while (true) { delay(1000); } // OLED wajib ada untuk platform ini
  }
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(F("Initializing..."));
  display.display();
}

// ===================== Fungsi initSDCard() =====================
void initSDCard() {
  if (!SD.begin(SD_CS_PIN)) {
    Serial.println(F("[WARNING] SD Card tidak terdeteksi, logging dinonaktifkan"));
    sdReady = false;
    return;
  }

  if (!SD.exists(CSV_FILENAME)) {
    File file = SD.open(CSV_FILENAME, "w");
    if (file) {
      file.println(CSV_HEADER);
      file.close();
    } else {
      Serial.println(F("[ERROR] Gagal membuat file CSV"));
      sdReady = false;
      return;
    }
  }
  sdReady = true;
  Serial.println(F("[INFO] SD Card siap"));
}

// ===================== Fungsi initSensor() =====================
void initSensor() {
  if (!mpu.begin()) {
    Serial.println(F("[ERROR] MPU6050 tidak terdeteksi"));
    while (true) { delay(1000); } // Sensor uji wajib ada
  }

  // Rentang default, sesuaikan dengan kebutuhan karakterisasi
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);
  mpu.setGyroRange(MPU6050_RANGE_500_DEG);
  mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);

  Serial.println(F("[INFO] MPU6050 siap"));
}

// ===================== Fungsi displayOLED() =====================
void displayOLED() {
  display.clearDisplay();

  display.setCursor(0, 0);
  display.println(F("MPU6050"));

  display.setCursor(0, 12);
  display.print(F("AX : ")); display.println(accX, 2);

  display.setCursor(0, 22);
  display.print(F("AY : ")); display.println(accY, 2);

  display.setCursor(0, 32);
  display.print(F("AZ : ")); display.println(accZ, 2);

  display.setCursor(0, 44);
  display.print(F("SD : ")); display.println(sdReady ? F("READY") : F("NOT FOUND"));

  display.setCursor(0, 54);
  display.print(F("Sample : ")); display.println(sampleCount);

  display.display();
}

// ===================== Fungsi saveCSV() =====================
void saveCSV(unsigned long timestamp) {
  if (!sdReady) return;

  File file = SD.open(CSV_FILENAME, "a");
  if (!file) {
    Serial.println(F("[ERROR] Gagal membuka file CSV untuk penulisan"));
    sdReady = false;
    return;
  }

  file.print(sampleCount);   file.print(",");
  file.print(timestamp);     file.print(",");
  file.print(accX, 4);       file.print(",");
  file.print(accY, 4);       file.print(",");
  file.print(accZ, 4);       file.print(",");
  file.print(gyroX, 4);      file.print(",");
  file.print(gyroY, 4);      file.print(",");
  file.print(gyroZ, 4);      file.print(",");
  file.println(temperature, 2);

  file.close();
}

// ===================== setup() =====================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\n===== MPU6050 Characterization Platform ====="));

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);

  initOLED();
  initSensor();
  initSDCard();

  Serial.print(F("SD Card Status : "));
  Serial.println(sdReady ? F("READY") : F("NOT FOUND (logging disabled)"));
}

// ===================== loop() =====================
void loop() {
  unsigned long currentTime = millis();

  // Sampling dilakukan setiap 1000 ms
  if (currentTime - lastSampleTime >= SAMPLING_INTERVAL_MS) {
    lastSampleTime = currentTime;
    sampleCount++;

    // Membaca data sensor
    sensors_event_t accEvent, gyroEvent, tempEvent;
    mpu.getEvent(&accEvent, &gyroEvent, &tempEvent);

    accX = accEvent.acceleration.x;
    accY = accEvent.acceleration.y;
    accZ = accEvent.acceleration.z;
    gyroX = gyroEvent.gyro.x;
    gyroY = gyroEvent.gyro.y;
    gyroZ = gyroEvent.gyro.z;
    temperature = tempEvent.temperature;

    Serial.print(F("========== SAMPLE "));
    Serial.print(sampleCount);
    Serial.println(F(" =========="));
    Serial.print(F("Time  : ")); Serial.print(currentTime); Serial.println(F(" ms"));
    Serial.print(F("AccX  : ")); Serial.println(accX, 4);
    Serial.print(F("AccY  : ")); Serial.println(accY, 4);
    Serial.print(F("AccZ  : ")); Serial.println(accZ, 4);
    Serial.print(F("GyroX : ")); Serial.println(gyroX, 4);
    Serial.print(F("GyroY : ")); Serial.println(gyroY, 4);
    Serial.print(F("GyroZ : ")); Serial.println(gyroZ, 4);
    Serial.print(F("Temp  : ")); Serial.println(temperature, 2);
    Serial.print(F("SD Card : ")); Serial.println(sdReady ? F("READY") : F("NOT FOUND"));
    Serial.println(F("================================"));

    // Menampilkan data pada OLED
    displayOLED();

    // Menyimpan data ke SD Card
    saveCSV(currentTime);
  }
}
