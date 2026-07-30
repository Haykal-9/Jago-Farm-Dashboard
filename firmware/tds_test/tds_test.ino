/*
 * TDS Test - ESP32 + TDS Meter V1.0 (DFRobot)
 * Sketch minimal buat TES sensor TDS aja. Tanpa WiFi, tanpa MQTT.
 * Tujuannya mastiin sensor kebaca dan angkanya masuk akal sebelum
 * lanjut ke firmware lengkap.
 *
 * Wiring:
 *   TDS +  (VCC) -> ESP32 3V3
 *   TDS -  (GND) -> ESP32 GND
 *   TDS A  (out) -> ESP32 GPIO35
 *
 * Buka Serial Monitor, set baud 115200.
 */

const int   PIN_TDS   = 35;      // ADC1, sinyal analog TDS
const float ADC_VREF  = 3.3;     // tegangan referensi ADC ESP32
const int   ADC_RES   = 4095;    // ADC 12-bit
const float TEMP_C    = 25.0;    // asumsi suhu air 25C (belum ada sensor suhu)

// Rata-rata beberapa sample biar noise ADC berkurang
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
  Serial.println("=== TDS Test start ===");
}

void loop() {
  float adc = readAdcAveraged(PIN_TDS);
  float voltage = adc * ADC_VREF / ADC_RES;

  // kompensasi suhu (pakai asumsi 25C dulu, jadi coefficient = 1)
  float compensationCoefficient = 1.0 + 0.02 * (TEMP_C - 25.0);
  float compVoltage = voltage / compensationCoefficient;

  // rumus TDS DFRobot
  float tds = (133.42 * compVoltage * compVoltage * compVoltage
               - 255.86 * compVoltage * compVoltage
               + 857.39 * compVoltage) * 0.5;

  Serial.print("ADC: ");
  Serial.print(adc, 0);
  Serial.print("  |  Voltage: ");
  Serial.print(voltage, 3);
  Serial.print(" V  |  TDS: ");
  Serial.print(tds, 1);
  Serial.println(" ppm");

  delay(1000);
}
