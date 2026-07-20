/*
 * RainSensor_Characterization.ino
 *
 * Platform Karakterisasi Sensor - Master Unit
 * Board       : ESP8266 NodeMCU
 * Sensor Uji  : Rain Sensor (Analog)
 * Peripheral  : OLED SSD1306 0.96" (I2C 0x3C), Micro SD Card Module (SPI)
 *
 * Fungsi:
 * - Membaca ADC dan menghitung Rain(%) setiap 1000 ms
 * - Menampilkan data pada OLED dan Serial Monitor
 * - Menyimpan data ke SD Card dalam format CSV (RainSensor.csv)
 * - Program tetap berjalan walaupun SD Card tidak terdeteksi
 *
 * Library yang dibutuhkan (Arduino Library Manager):
 * - Adafruit GFX Library
 * - Adafruit SSD1306
 * - SD (bawaan ESP8266 core)
 *
 * CATATAN KALIBRASI:
 * Modul rain sensor analog pada umumnya menghasilkan ADC tinggi saat kering
 * dan ADC turun seiring bertambahnya air pada permukaan sensor. Konstanta
 * RAIN_ADC_DRY dan RAIN_ADC_WET di bawah ini adalah nilai awal yang harus
 * dikalibrasi ulang terhadap modul rain sensor aktual sebelum pengambilan
 * data penelitian (metode referensi gravimetrik/Mariotte bottle sesuai
 * metodologi skripsi tetap menjadi acuan validasi terpisah).
 */

// ===================== Library =====================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SPI.h>
#include <SD.h>

// ===================== Konfigurasi Pin =====================
#define I2C_SDA_PIN   D2
#define I2C_SCL_PIN   D1
#define SD_CS_PIN     D8
#define RAIN_AO_PIN   A0

// ===================== Konfigurasi OLED =====================
#define OLED_WIDTH    128
#define OLED_HEIGHT   64
#define OLED_ADDRESS  0x3C
#define OLED_RESET    -1

Adafruit_SSD1306 display(OLED_WIDTH, OLED_HEIGHT, &Wire, OLED_RESET);

// ===================== Konfigurasi SD Card =====================
const char* CSV_FILENAME = "/RainSensor.csv";
const char* CSV_HEADER   = "No,Time(ms),ADC,Rain(%)";

// Kalibrasi ADC (WAJIB disesuaikan dengan hasil pengujian aktual)
const int RAIN_ADC_DRY = 1023; // Nilai ADC saat permukaan sensor kering
const int RAIN_ADC_WET = 200;  // Nilai ADC saat permukaan sensor tergenang penuh

// ===================== Deklarasi Variabel Global =====================
const unsigned long SAMPLING_INTERVAL_MS = 1000UL;
unsigned long lastSampleTime = 0;
unsigned long sampleCount   = 0;
bool sdReady = false;

int adcValue = 0;
float rainPercent = 0.0;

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
  pinMode(RAIN_AO_PIN, INPUT);
  Serial.println(F("[INFO] Rain Sensor siap"));
}

// ===================== Fungsi displayOLED() =====================
void displayOLED() {
  display.clearDisplay();

  display.setCursor(0, 0);
  display.println(F("Rain Sensor"));

  display.setCursor(0, 16);
  display.print(F("ADC : ")); display.println(adcValue);

  display.setCursor(0, 28);
  display.print(F("Rain : ")); display.print(rainPercent, 1); display.println(F(" %"));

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
  file.print(adcValue);      file.print(",");
  file.println(rainPercent, 2);

  file.close();
}

// ===================== setup() =====================
void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println(F("\n===== Rain Sensor Characterization Platform ====="));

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
    adcValue = analogRead(RAIN_AO_PIN);
    rainPercent = (float)(RAIN_ADC_DRY - adcValue) / (float)(RAIN_ADC_DRY - RAIN_ADC_WET) * 100.0;
    rainPercent = constrain(rainPercent, 0.0, 100.0);

    Serial.print(F("========== SAMPLE "));
    Serial.print(sampleCount);
    Serial.println(F(" =========="));
    Serial.print(F("Time    : ")); Serial.print(currentTime); Serial.println(F(" ms"));
    Serial.print(F("ADC     : ")); Serial.println(adcValue);
    Serial.print(F("Rain    : ")); Serial.print(rainPercent, 1); Serial.println(F(" %"));
    Serial.print(F("SD Card : ")); Serial.println(sdReady ? F("READY") : F("NOT FOUND"));
    Serial.println(F("================================"));

    // Menampilkan data pada OLED
    displayOLED();

    // Menyimpan data ke SD Card
    saveCSV(currentTime);
  }
}
