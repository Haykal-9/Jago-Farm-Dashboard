/*
 * DS18B20 Test / Diagnostic - ESP32
 * Sketch buat ngecek DS18B20 kedeteksi apa nggak.
 *
 * Wiring:
 *   VCC (merah)  -> 3V3
 *   DATA (kuning/putih) -> GPIO4
 *   GND (hitam)  -> GND
 *   Resistor 10k antara DATA dan VCC (pull-up)
 *
 * Baca hasilnya:
 *   "Devices found: 0"  -> masalah WIRING/pull-up (sensor ga kebaca sama sekali)
 *   "Devices found: 1"  -> sensor OK, wiring bener
 */

#include <OneWire.h>
#include <DallasTemperature.h>

#define PIN_TEMP 4

OneWire oneWire(PIN_TEMP);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);
  delay(500);
  sensors.begin();
  Serial.println("=== DS18B20 Diagnostic ===");
}

void loop() {
  int count = sensors.getDeviceCount();
  Serial.print("Devices found: ");
  Serial.println(count);

  if (count > 0) {
    sensors.requestTemperatures();
    float t = sensors.getTempCByIndex(0);
    Serial.print("Temperature: ");
    Serial.print(t);
    Serial.println(" C");
  } else {
    Serial.println("  -> Sensor TIDAK terdeteksi. Cek wiring & pull-up.");
  }

  Serial.println("---");
  delay(1500);
}
