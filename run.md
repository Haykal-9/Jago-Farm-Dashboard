# Cara Menjalankan Proyek Hidroponik

## Prasyarat

- **Python 3.10+** sudah terinstall
- **Mosquitto** sudah terinstall di `C:\Program Files\mosquitto\`
- Buka **2 terminal** (PowerShell) secara bersamaan

---

## Terminal 1 — Jalankan Mosquitto Broker

```powershell
cd d:\Hidroponik\backend
& "C:\Program Files\mosquitto\mosquitto.exe" -c mosquitto.conf -v
```

> Biarkan terminal ini tetap terbuka. Mosquitto akan terus berjalan sebagai MQTT broker.

---

## Terminal 2 — Jalankan Backend (FastAPI)

```powershell
cd d:\Hidroponik\backend

# Aktifkan virtual environment
.\venv\Scripts\Activate.ps1

# Install dependencies (cukup sekali saja)
pip install -r requirements.txt

# Jalankan server
uvicorn main:app --host 0.0.0.0 --port 8000
```

---

## Akses Dashboard

Buka browser dan kunjungi:

```
http://localhost:8000
```

---

## Catatan

- Mosquitto **harus jalan duluan** sebelum backend, karena backend akan connect ke MQTT broker saat startup.
- Kalau `pip install` sudah pernah dijalankan dan tidak ada perubahan di `requirements.txt`, langkah itu bisa di-skip.
- Untuk menghentikan service, tekan `Ctrl+C` di masing-masing terminal.
