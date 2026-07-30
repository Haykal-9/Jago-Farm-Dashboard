# Panduan Setup Arduino IDE untuk ESP32 (dari Awal)

Panduan ini buat nyiapin Arduino IDE dari nol sampai siap upload firmware
`sensor_node.ino` ke ESP32. Ikutin urut dari atas.

---

## 1. Download dan Install Arduino IDE

1. Buka https://www.arduino.cc/en/software
2. Download **Arduino IDE 2.x** (versi terbaru) untuk Windows. Pilih installer
   `.exe` (bukan yang ZIP/portable kecuali kamu paham).
3. Jalankan installer, next sampai selesai. Kalau muncul prompt install driver
   (Adafruit/Arduino USB), izinkan semua.
4. Buka Arduino IDE. Pertama kali dibuka agak lama karena inisialisasi index.

---

## 2. Tambah Dukungan Board ESP32

Arduino IDE default cuma kenal board Arduino. ESP32 harus ditambah manual.

1. Buka menu **File > Preferences** (Windows: `Ctrl + ,`)
2. Cari kolom **Additional boards manager URLs**
3. Tempel URL ini:
   ```
   https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
   ```
   Kalau kolomnya udah ada isi lain, klik ikon di sebelah kanan buat buka editor
   multi-baris, taruh URL ini di baris baru.
4. Klik **OK**
5. Buka **Tools > Board > Boards Manager** (atau ikon board di sidebar kiri)
6. Ketik `esp32` di kotak pencarian
7. Install **"esp32 by Espressif Systems"**. Ukurannya lumayan besar
   (ratusan MB toolchain), jadi butuh koneksi stabil dan sabar.

Setelah selesai, di **Tools > Board** bakal muncul submenu **ESP32 Arduino**
dengan banyak varian board.

---

## 3. Install Driver USB (penting, sering kelewat)

ESP32 DevKit butuh driver USB-to-serial biar kedeteksi sebagai COM port di
Windows. Ada dua chip yang umum, tergantung board kamu:

- **CP2102** (Silicon Labs) - paling umum di DevKit v1
- **CH340** (WCH) - di board yang lebih murah

Cara tau chip mana: lihat IC kecil deket port USB di board, atau colok dulu ke
PC dan cek **Device Manager > Ports (COM & LPT)**.

- Kalau muncul `Silicon Labs CP210x` = butuh driver CP2102
- Kalau muncul `USB-SERIAL CH340` = butuh driver CH340
- Kalau muncul tanda seru kuning atau device unknown = driver belum ada

Download driver:
- CP2102: cari "CP210x USB to UART Bridge VCP Drivers" di situs Silicon Labs
- CH340: cari "CH340 driver" dari WCH

Install drivernya, cabut-colok ESP32, cek lagi Device Manager. Harus muncul
`COMx` (misal COM3) tanpa tanda seru.

---

## 4. Install Library yang Dibutuhkan

Firmware butuh 4 library. Buka **Tools > Manage Libraries** (atau ikon buku di
sidebar), cari dan install satu per satu:

| Library | Cari | Pilih dari |
|---------|------|------------|
| PubSubClient | `PubSubClient` | Nick O'Leary |
| ArduinoJson | `ArduinoJson` | Benoit Blanchon (pastikan versi 6 ke atas) |
| OneWire | `OneWire` | Paul Stoffregen |
| DallasTemperature | `DallasTemperature` | Miles Burton |

Kalau muncul prompt "install dependencies", pilih **Install All**.

---

## 5. Colok ESP32 dan Pilih Board + Port

1. Colok ESP32 ke PC pakai kabel USB. **Pastikan kabelnya kabel data**, bukan
   kabel charge-only. Ini jebakan klasik, kabel charge doang gak akan konek.
2. Pilih board: **Tools > Board > ESP32 Arduino**, lalu pilih:
   - **DOIT ESP32 DEVKIT V1** (paling umum), atau
   - **ESP32 Dev Module** (pilihan generik yang hampir selalu jalan)
3. Pilih port: **Tools > Port > COMx** (yang muncul tadi di Device Manager)

---

## 6. Cek Setting Upload (biasanya default udah oke)

Di menu **Tools**, pastikan kira-kira begini (default umumnya sudah benar):

- Upload Speed: `921600` (kalau upload sering gagal, turunin ke `115200`)
- Flash Frequency: `80 MHz`
- Partition Scheme: `Default`

Gak perlu diutak-atik kalau belum ada masalah.

---

## 7. Tes Dulu Pakai Blink (verifikasi toolchain)

Sebelum upload firmware asli, tes dulu biar tau IDE dan board udah beres.

1. Buka **File > Examples > 01.Basics > Blink**
2. Klik tombol **Upload** (ikon panah kanan di pojok kiri atas)
3. Tunggu proses compile lalu upload

**Kalau proses berhenti di tulisan `Connecting.......___....`:**
Ini normal di banyak ESP32. Pas titik-titik mulai muncul, **tekan dan tahan
tombol `BOOT`** di board sampai upload mulai jalan, terus lepas. Beberapa board
butuh ini tiap kali upload.

Kalau berhasil, biasanya LED biru di board kedip-kedip (kalau boardnya punya LED
onboard). Toolchain kamu udah siap.

---

## 8. Upload Firmware Hidroponik

1. Buka file `firmware/sensor_node/sensor_node.ino` lewat **File > Open**
2. Edit bagian konfigurasi di atas file:
   - `WIFI_SSID` dan `WIFI_PASSWORD` sesuai WiFi kamu
   - `MQTT_BROKER` isi IP komputer yang jalanin Mosquitto (cek pakai `ipconfig`
     di CMD, ambil IPv4 Address, misal `192.168.1.10`)
3. Klik **Verify** (ikon centang) buat compile dulu, pastikan gak ada error
4. Klik **Upload**

---

## 9. Buka Serial Monitor buat Lihat Output

1. Buka **Tools > Serial Monitor** (atau ikon kaca pembesar pojok kanan atas)
2. Set baud rate di pojok kanan bawah ke **115200** (harus sama dengan
   `Serial.begin(115200)` di kode)
3. Kamu bakal lihat log: koneksi WiFi, koneksi MQTT, dan tiap 5 detik muncul
   `Published: {...}` berisi bacaan sensor

Kalau angka pH/TDS keluar tapi masih ngaco, itu wajar sebelum kalibrasi. Fokus
dulu pastikan datanya ngalir, kalibrasi belakangan.

---

## Troubleshooting Cepat

| Masalah | Kemungkinan penyebab | Solusi |
|---------|----------------------|--------|
| Port COM gak muncul | Driver belum ada / kabel charge-only | Install driver CP2102/CH340, ganti kabel data |
| Upload stuck di `Connecting...` | Board gak masuk mode flash | Tahan tombol BOOT pas titik-titik muncul |
| Upload gagal terus | Upload speed terlalu tinggi | Turunin Upload Speed ke 115200 |
| `A fatal error occurred: Failed to connect` | Port salah / board sibuk | Cek port benar, cabut-colok, tutup Serial Monitor yang mungkin masih buka |
| Serial Monitor cuma tampil karakter aneh | Baud rate salah | Set ke 115200 |
| Library not found pas compile | Library belum diinstall | Ulangi Bagian 4 |
| WiFi gak konek | SSID/password salah, atau pakai WiFi 5GHz | ESP32 cuma dukung 2.4GHz, pastikan konek ke band 2.4GHz |

Catatan terakhir soal WiFi: ESP32 klasik **cuma bisa 2.4GHz**, gak bisa 5GHz.
Kalau router kamu dual-band dan pakai satu nama SSID buat dua band, kadang perlu
dipisah atau dipaksa ke band 2.4GHz.
