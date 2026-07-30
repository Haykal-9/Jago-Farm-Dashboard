/*
 * Sensor Node Hidroponik - ESP32
 * Baca pH, TDS, dan suhu air, publish ke MQTT dalam format JSON.
 *
 * Library yang perlu diinstall lewat Library Manager Arduino IDE:
 *   - PubSubClient (MQTT)
 *   - ArduinoJson
 *   - OneWire
 *   - DallasTemperature
 *
 * CATATAN PENTING:
 *   - Nilai kalibrasi di bawah masih placeholder. WAJIB diganti hasil kalibrasi
 *     asli (lihat Bagian 7 dokumen perancangan).
 *   - Pastikan output sensor pH sudah diturunkan ke <=3.3V sebelum masuk ADC.
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// ====== Konfigurasi WiFi ======
const char* WIFI_SSID     = "blink";
const char* WIFI_PASSWORD = "blinkcom";

// ====== Konfigurasi MQTT ======
const char* MQTT_BROKER   = "10.199.115.13";   // IP komputer/server yang jalanin Mosquitto
const int   MQTT_PORT     = 1883;
const char* MQTT_TOPIC    = "hidroponik/reservoir1/sensor";
const char* DEVICE_ID     = "esp32-node-1";

// ====== Pin ======
const int PIN_PH   = 34;   // ADC1
const int PIN_TDS  = 35;   // ADC1
const int PIN_TEMP = 4;    // 1-wire DS18B20

// ====== Interval baca (ms) ======
const unsigned long READ_INTERVAL = 5000;
unsigned long lastRead = 0;

// ====== Konstanta kalibrasi (GANTI hasil kalibrasi asli) ======
const float ADC_VREF     = 3.3;      // tegangan referensi ADC
const int   ADC_RES      = 4095;     // resolusi ADC 12-bit
const float PH_SLOPE     = 9.53;     // hasil kalibrasi 2 titik (pH6.86->1.70V, pH4.00->1.40V)
const float PH_OFFSET    = -9.35;    // hasil kalibrasi 2 titik
const float TDS_FACTOR   = 0.5;      // faktor konversi TDS (belum dikalibrasi)

WiFiClient espClient;
PubSubClient mqtt(espClient);
OneWire oneWire(PIN_TEMP);
DallasTemperature tempSensor(&oneWire);

// -------------------------------------------------------------------
void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nWiFi connected, IP: ");
  Serial.println(WiFi.localIP());
}

void reconnectMqtt() {
  while (!mqtt.connected()) {
    Serial.print("Connecting MQTT...");
    String clientId = String(DEVICE_ID) + "-" + String(random(0xffff), HEX);
    if (mqtt.connect(clientId.c_str())) {
      Serial.println("connected");
    } else {
      Serial.print("failed rc=");
      Serial.print(mqtt.state());
      Serial.println(" retry in 3s");
      delay(3000);
    }
  }
}

// Rata-rata beberapa sample buat kurangi noise ADC
float readAdcAveraged(int pin, int samples = 20) {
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
  // konversi linear tegangan -> pH pakai slope & offset hasil kalibrasi
  return PH_SLOPE * voltage + PH_OFFSET;
}

float readTds(float waterTemp) {
  float adc = readAdcAveraged(PIN_TDS);
  float voltage = adc * ADC_VREF / ADC_RES;
  // rumus TDS Gravity (pendekatan), lalu kompensasi suhu
  float tdsRaw = (133.42 * voltage * voltage * voltage
                  - 255.86 * voltage * voltage
                  + 857.39 * voltage) * TDS_FACTOR;
  float compensated = tdsRaw / (1.0 + 0.02 * (waterTemp - 25.0));
  return compensated;
}

float readWaterTemp() {
  tempSensor.requestTemperatures();
  float t = tempSensor.getTempCByIndex(0);
  if (t == DEVICE_DISCONNECTED_C) return 25.0;  // fallback kalau sensor lepas
  return t;
}

void publishReading(float ph, float tds, float temp) {
  StaticJsonDocument<200> doc;
  doc["device_id"]  = DEVICE_ID;
  doc["timestamp"]  = (unsigned long)(millis() / 1000);
  doc["ph"]         = round(ph * 100) / 100.0;
  doc["tds"]        = round(tds * 10) / 10.0;
  doc["water_temp"] = round(temp * 10) / 10.0;

  char buffer[200];
  serializeJson(doc, buffer);
  mqtt.publish(MQTT_TOPIC, buffer);
  Serial.print("Published: ");
  Serial.println(buffer);
}

// -------------------------------------------------------------------
void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  tempSensor.begin();
  setupWifi();
  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
}

void loop() {
  if (!mqtt.connected()) reconnectMqtt();
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    float temp = readWaterTemp();
    float ph   = readPh();
    float tds  = readTds(temp);
    publishReading(ph, tds, temp);
  }
}
