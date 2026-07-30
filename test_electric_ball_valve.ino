// ============================================================
// Test Electric Ball Valve (DC 2-wire, reverse-polarity type)
// ESP32 + Motor Driver (L298N / DRV8871 / BTS7960 style)
// ============================================================
//
// WIRING:
//   Valve merah  -> Driver OUT1
//   Valve hitam  -> Driver OUT2
//   Driver IN1   -> ESP32 GPIO 25
//   Driver IN2   -> ESP32 GPIO 26
//   Driver VCC (motor supply) -> sesuai rating valve (biasanya DC 3-6V, cek label)
//   Driver GND   -> GND ESP32 (harus common ground)
//
// Kalau valve gak gerak, coba tukar kabel merah-hitam (polaritas kebalik).
// Sebelum nyalain listrik, cek dulu pakai multimeter mode resistansi
// di 2 kabel itu buat mastiin motor internalnya gak putus (short/open).
//
// Logika: kasih tegangan satu arah -> motor jalan buka valve sampai
// mentok limit switch internal -> berhenti sendiri (self-locking).
// Balik polaritas -> valve nutup. Kita kasih delay RUN_TIME yang
// lebih lama dari waktu tempuh normal biar yakin sampai mentok,
// abis itu driver dimatiin (IN1=IN2=LOW) biar gak nahan arus terus.

#define IN1 25
#define IN2 26

// Durasi actuator jalan (ms). Ball valve kecil (1/2"-3/4") biasanya
// butuh 5-8 detik full stroke. Sesuaikan kalau ternyata lebih lama/cepat.
const unsigned long RUN_TIME = 8000;

void openValve() {
  Serial.println("[VALVE] Membuka...");
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  delay(RUN_TIME);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  Serial.println("[VALVE] Harusnya sudah OPEN, cek fisik yaa");
}

void closeValve() {
  Serial.println("[VALVE] Menutup...");
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  delay(RUN_TIME);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  Serial.println("[VALVE] Harusnya sudah CLOSE, cek fisik yaa");
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  delay(1000);
  Serial.println("=== Test Electric Ball Valve DC 2-wire ===");
  Serial.println("Kalau valve diam aja padahal driver nyala, coba tukar polaritas kabel merah-hitam.");
}

void loop() {
  openValve();
  delay(3000);   // jeda biar keliatan posisi bola valve
  closeValve();
  delay(3000);
}
