# Panduan Setup Dashboard Monitoring

Panduan buat nyambungin ESP32 (pH + TDS) ke dashboard web. Alurnya:

```
ESP32 --WiFi--> Mosquitto (broker MQTT) --> FastAPI (simpan + API) --> Dashboard browser
```

Semua komponen (Mosquitto + FastAPI) jalan di komputer/laptop kamu yang sama.
Ikutin urut dari atas.

---

## Bagian A: Install & Jalankan Mosquitto (Broker MQTT)

Broker ini yang nampung data dari ESP32.

### 1. Install Mosquitto

1. Download dari https://mosquitto.org/download/ (pilih installer Windows 64-bit)
2. Install, next sampai selesai. Defaultnya keinstall di
   `C:\Program Files\mosquitto`
3. Waktu install, Mosquitto kadang otomatis jalan sebagai Windows Service.
   Kita mau jalanin manual pakai config sendiri, jadi matiin dulu service-nya:
   buka **Services** (ketik `services.msc` di Start), cari **Mosquitto Broker**,
   klik kanan > **Stop**, dan set Startup type ke **Manual**.

### 2. Jalankan Mosquitto pakai config kita

Config `mosquitto.conf` udah aku siapin di folder `backend`. Config ini bikin
broker nerima koneksi dari ESP32 (bukan cuma localhost) dan izinin koneksi tanpa
password buat jaringan lokal.

Buka **Command Prompt** (bukan PowerShell biar simpel), lalu:

```cmd
cd /d D:\Hidroponik\backend
"C:\Program Files\mosquitto\mosquitto.exe" -c mosquitto.conf -v
```

Kalau muncul log kayak `Opening ipv4 listen socket on port 1883` dan berhenti
di situ (nunggu), berarti broker **jalan**. Biarin jendela ini kebuka.

### 3. Buka firewall buat port 1883 (penting)

Biar ESP32 dari WiFi bisa nembus ke broker, port 1883 harus dibuka di Windows
Firewall. Buka **Command Prompt as Administrator**, jalankan:

```cmd
netsh advfirewall firewall add rule name="Mosquitto 1883" dir=in action=allow protocol=TCP localport=1883
```

---

## Bagian B: Jalankan Backend FastAPI

Backend ini subscribe ke Mosquitto, simpan data ke SQLite, dan serve dashboard.

### 1. Pastikan Python keinstall

Cek di Command Prompt:
```cmd
python --version
```
Kalau belum ada, install dari https://www.python.org/downloads/ (centang
**Add Python to PATH** waktu install).

### 2. Install dependency

Buka Command Prompt **baru** (biar jendela Mosquitto tetep jalan):
```cmd
cd /d D:\Hidroponik\backend
pip install -r requirements.txt
```

### 3. Jalankan server

```cmd
uvicorn main:app --host 0.0.0.0 --port 8000
```

Kalau muncul `Uvicorn running on http://0.0.0.0:8000` dan
`MQTT connected rc=0, subscribing hidroponik/reservoir1/sensor`, berarti backend
udah nyambung ke broker dan siap. Biarin jendela ini kebuka juga.

---

## Bagian C: Upload Firmware Lengkap ke ESP32

Sekarang ganti dari sketch tes ke firmware asli yang publish ke MQTT.

### 1. Buka firmware

Buka `firmware/sensor_node/sensor_node.ino` di Arduino IDE. Kalibrasi pH udah aku
masukin (slope 9.53, offset -9.35). Cek lagi bagian konfigurasi di atas:

- `WIFI_SSID` dan `WIFI_PASSWORD` sesuai WiFi kamu
- `MQTT_BROKER` isi IP komputer yang jalanin Mosquitto

Buat tau IP komputer kamu, di Command Prompt ketik `ipconfig`, ambil angka
**IPv4 Address** dari adapter WiFi yang aktif (misal `192.168.1.10`).

PENTING: ESP32 dan komputer harus di **WiFi 2.4GHz yang sama**.

### 2. Upload

Board **DOIT ESP32 DEVKIT V1**, port yang benar, klik **Upload**. Kalau ada
error verifikasi MD5 lagi, pakai trik yang kemarin (Erase Flash + Flash Freq
40MHz + tahan tombol BOOT).

### 3. Cek Serial Monitor (baud 115200)

Kamu bakal liat:
```
WiFi connected, IP: 192.168.x.x
Connecting MQTT...connected
Published: {"device_id":"esp32-node-1","timestamp":...,"ph":6.85,"tds":...,"water_temp":25.0}
```

Kalau nyangkut di `Connecting WiFi....` terus, berarti SSID/password salah atau
bukan 2.4GHz. Kalau `Connecting MQTT...failed`, berarti `MQTT_BROKER` (IP) salah
atau firewall belum kebuka.

Catatan: `water_temp` bakal selalu 25.0 karena sensor suhu DS18B20 belum
kepasang. Itu normal, TDS pakai asumsi 25C dulu.

---

## Bagian D: Buka Dashboard

Di browser komputer kamu, buka:

```
http://localhost:8000
```

Kamu bakal liat kartu pH, TDS, dan suhu air, plus grafik realtime yang update
tiap 5 detik. Kalau mau buka dari HP yang satu WiFi, ganti `localhost` ke IP
komputer kamu (misal `http://192.168.1.10:8000`).

---

## Ringkasan: Urutan Nyalain Tiap Kali Mau Monitoring

1. Jalanin Mosquitto (Bagian A langkah 2)
2. Jalanin backend uvicorn (Bagian B langkah 3)
3. Colok/nyalain ESP32 (firmware jalan otomatis)
4. Buka `http://localhost:8000`

---

## Troubleshooting

| Masalah | Penyebab | Solusi |
|---------|----------|--------|
| ESP32 stuck `Connecting WiFi...` | SSID/password salah / WiFi 5GHz | Cek kredensial, pastikan 2.4GHz |
| ESP32 `Connecting MQTT...failed` | IP broker salah / firewall nutup | Cek `MQTT_BROKER`, buka port 1883 |
| Backend gak nerima data | Broker beda mesin / topic beda | Pastikan broker jalan, topic sama |
| Dashboard kosong terus | Belum ada data masuk DB | Cek Serial ESP32 udah `Published`, cek log backend `Saved` |
| `uvicorn: command not found` | Python/pip PATH belum kena | Install ulang Python centang Add to PATH |
| Data masuk tapi grafik gak update | Browser cache | Refresh browser (Ctrl+F5) |
