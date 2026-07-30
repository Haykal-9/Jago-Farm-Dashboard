/*
 * All Sensors Test - ESP32 (pH + TDS + Suhu Air/DS18B20)
 * Sketch buat TES GABUNGAN 3 sensor sekaligus. Tanpa WiFi, tanpa MQTT.
 * Tujuannya: pastiin ketiga sensor kebaca bareng dan kompensasi suhu buat
 * TDS jalan pakai suhu air ASLI dari DS18B20 (bukan asumsi 25C kayak
 * di tds_test.ino).
 *
 * Ini langkah lanjutan setelah masing-masing sensor lolos tes sendiri-sendiri
 * (ph_test.ino, tds_test.ino, ds18b20_test.ino). Kalau salah satu sensor di
 * sini kebaca aneh, balik cek pakai sketch individunya dulu.
 *
 * Wiring:
 *   pH  +  (VCC)  -> ESP32 5V / VIN   (pH butuh 5V, bukan 3V3)
 *   pH  -  (GND)  -> ESP32 GND
 *   pH  A  (out)  -> ESP32 GPIO34     (ADC1)
 *
 *   TDS +  (VCC)  -> ESP32 3V3
 *   TDS -  (GND)  -> ESP32 GND
 *   TDS A  (out)  -> ESP32 GPIO35     (ADC1)
 *
 *   DS18B20 VCC (merah)        -> ESP32 3V3
 *   DS18B20 DATA (kuning/putih)-> ESP32 GPIO4
 *   DS18B20 GND (hitam)        -> ESP32 GND
 *   Resistor 4.7k (atau 10k)   -> antara DATA dan VCC (pull-up, wajib)
 *
 * Library yang perlu diinstall (Library Manager Arduino IDE):
 *   - OneWire (Paul Stoffregen)
 *   - DallasTemperature (Miles Burton)
 *
 * Buka Serial Monitor, set baud 115200.
 *
 * CATATAN KALIBRASI:
 *   - pH: slope & offset di bawah hasil kalibrasi 2 titik (pH 6.86 -> 1.70V,
 *     pH 4.00 -> 1.40V), sama kayak di ph_test.ino. Kalau probe/kondisi
 *     berubah, kalibrasi ulang pakai ph_test.ino lalu update angkanya di sini.
 *   - TDS: TDS_FACTOR masih placeholder (belum dikalibrasi pakai larutan
 *     known ppm). Bacaan TDS di sini baru estimasi kasar tapi SUDAH pakai
 *     kompensasi suhu real dari DS18B20.
 */

#include <OneWire.h>
#include <DallasTemperature.h>

// ================== Pin ==================
const int PIN_PH   = 34;   // ADC1, output analog pH
const int PIN_TDS  = 35;   // ADC1, output analog TDS
const int PIN_TEMP = 4;    // digital 1-wire, DS18B20

// ================== ADC ==================
const float ADC_VREF = 3.3;    // tegangan referensi ADC ESP32
const int   ADC_RES  = 4095;   // ADC 12-bit

// ================== Kalibrasi pH (2 titik) ==================
// Hasil ukur: pH 6.86 -> 1.70V, pH 4.00 -> 1.40V (lihat ph_test.ino)
const float PH_SLOPE  = 9.53;
const float PH_OFFSET = -9.35;

// ================== Kalibrasi TDS ==================
// Faktor konversi masih placeholder. Kalibrasi pakai larutan known ppm
// (misal 342 ppm) lalu sesuaikan nilai ini sampai bacaan match.
const float TDS_FACTOR = 0.5;

// ================== Interval baca (ms) ==================
const unsigned long READ_INTERVAL = 1000;
unsigned long lastRead = 0;

OneWire oneWire(PIN_TEMP);
DallasTemperature tempSensor(&oneWire);

// Rata-rata beberapa sample biar noise ADC berkurang
float readAdcAveraged(int pin, int samples = 30) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return (float)sum / samples;
}

float readPh() {
  float adc = readAdcAveraged(PIN_PH);
  float voltage = adc * ADC_VREF / ADC_RES;
  return PH_SLOPE * voltage + PH_OFFSET;
}

float readTds(float waterTemp) {
  float adc = readAdcAveraged(PIN_TDS);
  float voltage = adc * ADC_VREF / ADC_RES;

  // kompensasi suhu pakai suhu air ASLI (bukan asumsi 25C)
  float compensationCoefficient = 1.0 + 0.02 * (waterTemp - 25.0);
  float compVoltage = voltage / compensationCoefficient;

  // rumus TDS Gravity/DFRobot (pendekatan)
  float tds = (133.42 * compVoltage * compVoltage * compVoltage
               - 255.86 * compVoltage * compVoltage
               + 857.39 * compVoltage) * TDS_FACTOR;
  return tds;
}

float readWaterTemp() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) {
    Serial.println("  !! DS18B20 tidak terdeteksi, pakai fallback 25.0 C");
    return 25.0;
  }
  return t;
}

void setup() {
  Serial.begin(115200);
  delay(500);
  analogReadResolution(12);
  tempSensor.begin();
  Serial.println("=== All Sensors Test start (pH + TDS + Suhu Air) ===");
  Serial.println("Tanpa WiFi/MQTT. Cuma cetak ke Serial Monitor.");
}

void loop() {
  unsigned long now = millis();
  if (now - lastRead < READ_INTERVAL) return;
  lastRead = now;

  float waterTemp = readWaterTemp();
  float ph        = readPh();
  float tds       = readTds(waterTemp);

  Serial.print("pH: ");
  Serial.print(ph, 2);
  Serial.print("  |  TDS: ");
  Serial.print(tds, 1);
  Serial.print(" ppm  |  Suhu air: ");
  Serial.print(waterTemp, 2);
  Serial.println(" C");
}
