/*
 * pH Test - ESP32 + Analog pH Meter Kit V1.1
 * Sketch minimal buat TES sensor pH aja. Tanpa WiFi, tanpa MQTT.
 *
 * Wiring:
 *   pH +  (VCC) -> ESP32 5V / VIN   (INGET: pH butuh 5V, bukan 3V3)
 *   pH -  (GND) -> ESP32 GND
 *   pH A  (out) -> ESP32 GPIO34
 *
 * Buka Serial Monitor, set baud 115200.
 *
 * CATATAN: nilai pH di sini masih ESTIMASI kasar (belum dikalibrasi).
 * Yang penting sekarang liat VOLTAGE-nya gerak pas kondisi air diubah.
 * Kalibrasi 2 titik (buffer 4.0 & 7.0) dilakuin setelah ini.
 */

const int   PIN_PH    = 34;      // ADC1, output analog pH
const float ADC_VREF  = 3.3;     // tegangan referensi ADC ESP32
const int   ADC_RES   = 4095;    // ADC 12-bit

// ================== KALIBRASI 2 TITIK ==================
// Cara pakai:
//   1. Celup probe ke buffer 1, tunggu voltage stabil, catat voltase-nya
//   2. Bilas probe, celup ke buffer 2, catat voltase-nya
//   3. Isi 4 angka di bawah, upload ulang
// Pakai 2 titik yang ngapit rentang hidroponik (5.5-6.5) biar paling akurat.
// Hasil ukur: pH 6.86 -> 1.70V, pH 4.00 -> 1.40V.
// (Titik cek ketiga: pH 9.18 -> 1.90V)
const float CAL_V1  = 1.70;   // voltase terukur di buffer pH 6.86
const float CAL_PH1 = 6.86;   // pH buffer 1
const float CAL_V2  = 1.40;   // voltase terukur di buffer pH 4.00
const float CAL_PH2 = 4.00;   // pH buffer 2
// ======================================================

float readAdcAveraged(int pin, int samples = 30) {
  long sum = 0;
  for (int i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delay(5);
  }
  return (float)sum / samples;
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  Serial.println("=== pH Test start ===");
}

void loop() {
  float adc = readAdcAveraged(PIN_PH);
  float voltage = adc * ADC_VREF / ADC_RES;

  // hitung slope & offset dari 2 titik kalibrasi
  float slope  = (CAL_PH2 - CAL_PH1) / (CAL_V2 - CAL_V1);
  float offset = CAL_PH1 - slope * CAL_V1;
  float ph = slope * voltage + offset;

  Serial.print("ADC: ");
  Serial.print(adc, 0);
  Serial.print("  |  Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V  |  pH: ");
  Serial.println(ph, 2);

  delay(1000);
}
