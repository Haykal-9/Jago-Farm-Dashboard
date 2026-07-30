# Perancangan Sistem IoT Monitoring Hidroponik

Dokumen ini mendeskripsikan rancangan sistem monitoring hidroponik berbasis IoT
tahap awal, dengan fokus pemantauan pH dan TDS (nutrisi) larutan secara realtime.
Kontrol otomatis (dosing) belum termasuk di scope ini, tapi arsitektur sudah
disiapkan supaya gampang di-upgrade nanti.

Status scope: **Monitoring only**
Firmware: **Arduino C++ (.ino)**
Backend + dashboard: **FastAPI + web custom**

---

## 1. Gambaran Umum Sistem

Alur data dari sensor sampai ke layar:

```
  [ Sensor pH ]---\
                   >--- [ ESP32 Sensor Node ] --WiFi/MQTT--> [ Mosquitto Broker ]
  [ Sensor TDS ]--/            |                                      |
  [ DS18B20    ]--/       baca tiap N detik                          |
   (suhu air)             kirim JSON                                  v
                                                        [ FastAPI Service ]
                                                          - MQTT subscriber
                                                          - simpan ke DB (SQLite)
                                                          - REST API /api/readings
                                                          - serve halaman dashboard
                                                                     |
                                                                     v
                                                        [ Browser Dashboard ]
                                                          grafik realtime (Chart.js)
```

Kenapa pakai MQTT dan bukan HTTP langsung dari ESP32 ke FastAPI: MQTT ringan,
hemat daya, dan gampang kalau nanti nambah node kedua atau aktuator. ESP32 tinggal
publish ke topic, siapa pun yang butuh tinggal subscribe. Ini juga yang bikin
upgrade ke auto-control nanti gampang, controller node tinggal subscribe topic
yang sama.

---

## 2. Peran Dua ESP32

Untuk tahap monitoring cukup satu ESP32 aktif. Rencana pemanfaatan dua unit:

| Unit | Peran tahap ini | Peran nanti (auto control) |
|------|-----------------|----------------------------|
| ESP32 #1 | Sensor node (pH, TDS, suhu air) | Tetap sensor node |
| ESP32 #2 | Cadangan / development board | Actuator node (relay + dosing pump) |

Saran: pakai ESP32 #2 sebagai board development supaya #1 yang udah terpasang di
reservoir gak perlu dibongkar tiap mau eksperimen kode.

---

## 3. Daftar Komponen

### Yang sudah ada
- Sensor pH (modul analog, contoh PH-4502C)
- Sensor TDS (contoh Gravity Analog TDS Meter)
- 2x ESP32 DevKit
- Circuit board

### Yang perlu ditambah
| Komponen | Fungsi | Catatan |
|----------|--------|---------|
| DS18B20 waterproof | Sensor suhu air | **Penting**. Bacaan TDS dan pH dipengaruhi suhu. Tanpa kompensasi suhu, angka TDS bisa meleset belasan persen |
| Resistor (voltage divider) | Turunin tegangan output sensor ke <=3.3V | Wajib kalau output sensor >3.3V (lihat Bagian 5) |
| Resistor 4.7kΩ | Pull-up buat DS18B20 | Antara data dan VCC |
| Breadboard + jumper | Prototyping | |
| Power supply 5V | Suplai daya stabil | USB adapter berkualitas juga oke |
| Larutan kalibrasi pH (buffer 4.0, 7.0, 10.0) | Kalibrasi pH | |
| Larutan kalibrasi TDS (contoh 342 atau 1413 ppm) | Kalibrasi TDS | |
| Waterproof enclosure (opsional) | Lindungi elektronik dari lembab | Reservoir itu lingkungan basah |

---

## 4. Pin Mapping ESP32

Aturan penting: **pakai pin ADC1 (GPIO32-GPIO39) untuk sensor analog.** Pin ADC2
konflik sama WiFi di ESP32, jadi kalau sensor analog dicolok ke ADC2 bacaannya
kacau begitu WiFi nyala.

| Sensor | Tipe | Pin ESP32 | Keterangan |
|--------|------|-----------|------------|
| pH (output Po) | Analog | GPIO34 | ADC1, input only |
| TDS (output A) | Analog | GPIO35 | ADC1, input only |
| DS18B20 (data) | Digital 1-wire | GPIO4 | Butuh pull-up 4.7kΩ ke 3.3V |

GPIO34-39 itu input-only dan gak punya pull-up internal, cocok buat analog.
Power sensor: cek datasheet masing-masing. Modul pH biasanya minta 5V, TDS bisa
3.3-5V. **Tapi output sinyalnya yang masuk ke ADC harus maksimal 3.3V.**

---

## 5. Peringatan Tegangan ADC (jangan diskip)

ADC ESP32 cuma tahan input **maksimal 3.3V**. Kalau dikasih lebih, pin bisa rusak.

- Modul pH (PH-4502C): pin Po bisa keluar sampai ~4-5V tergantung tuning. **Wajib
  voltage divider** untuk turunin ke rentang aman, atau clamp pakai dioda/zener.
  Contoh divider sederhana: dua resistor sama nilai (misal 10kΩ + 10kΩ) buat bagi
  tegangan setengah, lalu di firmware dikali 2 lagi.
- Modul TDS Gravity: output maksimal ~2.3V, aman langsung ke ADC tanpa divider.

Ukur dulu output sensor pakai multimeter di kondisi ekstrem (pH rendah/tinggi)
sebelum colok ke ESP32. Lebih aman kehilangan 10 menit ngukur daripada ganti board.

Karakteristik ADC ESP32 juga non-linear di ujung rentang. Bacaan paling akurat di
sekitar 0.1V-2.5V. Ini salah satu alasan kalibrasi (Bagian 7) itu wajib.

---

## 6. Format Data (JSON payload)

ESP32 publish ke MQTT topic `hidroponik/reservoir1/sensor` dengan payload:

```json
{
  "device_id": "esp32-node-1",
  "timestamp": 1721460000,
  "ph": 6.42,
  "tds": 840.5,
  "water_temp": 24.8
}
```

Field:
- `device_id` string, identitas node (buat nanti kalau multi-node)
- `timestamp` unix epoch detik (opsional, server juga bisa stempel waktu sendiri)
- `ph` float, hasil sudah dikalibrasi
- `tds` float, satuan ppm, sudah dikompensasi suhu
- `water_temp` float, satuan Celsius

Format ini dipakai konsisten di firmware dan backend. Kalau nambah sensor (misal
suhu udara, level air), tinggal tambah field baru.

---

## 7. Kalibrasi Sensor

Ini step yang paling sering diabaikan dan paling sering bikin bacaan ngaco.

### pH
1. Siapkan buffer 4.0, 7.0, dan 10.0
2. Celup probe ke buffer 7.0, catat nilai ADC/tegangan yang kebaca
3. Celup ke buffer 4.0, catat lagi
4. Hitung slope dan offset dari dua titik itu, masukin ke firmware sebagai konstanta
5. Verifikasi pakai buffer 10.0
6. Bilas probe pakai air suling tiap pindah larutan

pH probe juga perlu rekalibrasi berkala (tiap beberapa minggu) karena karakteristiknya bergeser seiring waktu.

### TDS
1. Siapkan larutan kalibrasi ppm known (misal 342 ppm atau 1413 μS/cm)
2. Baca nilai di suhu ruang, catat
3. Sesuaikan faktor konversi di firmware sampai bacaan match
4. Pastikan kompensasi suhu aktif (pakai data DS18B20)

Rumus kompensasi suhu TDS yang umum dipakai:
```
tds_compensated = tds_raw / (1.0 + 0.02 * (water_temp - 25.0))
```

---

## 8. Struktur Folder Proyek

```
D:\Hidroponik\
  PERANCANGAN_IOT_HIDROPONIK.md   <- dokumen ini
  firmware\
    sensor_node\
      sensor_node.ino             <- firmware ESP32
  backend\
    main.py                       <- FastAPI service
    requirements.txt
    static\
      index.html                  <- halaman dashboard
```

---

## 9. Roadmap Pengerjaan

Urutan yang disaranin, tiap langkah bisa dites sebelum lanjut:

1. **Baca sensor mentah.** Colok satu sensor ke ESP32, tampilin nilai ADC di
   Serial Monitor. Pastiin angkanya berubah pas kondisi larutan diubah.
2. **Kalibrasi.** Terapkan Bagian 7, verifikasi bacaan pH dan TDS masuk akal.
3. **Tambah DS18B20** dan aktifkan kompensasi suhu TDS.
4. **Setup MQTT broker** (Mosquitto) di komputer/server lokal.
5. **ESP32 publish ke MQTT.** Cek payload masuk pakai `mosquitto_sub` atau MQTT Explorer.
6. **Jalankan FastAPI service.** Subscribe MQTT, simpan ke SQLite, cek data masuk DB.
7. **Buka dashboard** di browser, pastikan grafik update realtime.
8. (Nanti) Tambah threshold alert dan actuator node buat auto-dosing.

---

## 10. Catatan Upgrade ke Auto-Control

Karena udah pakai MQTT, upgrade nanti gak perlu ngerombak arsitektur:
- ESP32 #2 jadi actuator node, subscribe `hidroponik/reservoir1/sensor`
- Logika kontrol bisa ditaruh di ESP32 (edge) atau di FastAPI (server kirim
  perintah ke topic `hidroponik/reservoir1/command`)
- Tambah relay module + dosing pump (pH up/down, nutrisi A/B)
- Selalu kasih batas aman (rate limit dosing, cek ulang setelah dosing) biar gak overdosis
