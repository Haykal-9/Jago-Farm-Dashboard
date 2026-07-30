"""
Backend monitoring hidroponik - FastAPI.

Tugasnya:
  - Subscribe MQTT topic sensor, simpan tiap reading ke SQLite
  - Expose REST API buat ambil data (dashboard polling ke sini)
  - Serve halaman dashboard static

Jalankan:
  pip install -r requirements.txt
  uvicorn main:app --host 0.0.0.0 --port 8000

Pastikan Mosquitto broker sudah jalan dan MQTT_BROKER di bawah benar.
"""

import json
import sqlite3
import threading
from contextlib import contextmanager
from pathlib import Path

import paho.mqtt.client as mqtt
from fastapi import FastAPI
from fastapi.responses import FileResponse
from fastapi.staticfiles import StaticFiles

# ====== Konfigurasi ======
MQTT_BROKER = "localhost"
MQTT_PORT = 1883
MQTT_TOPIC = "hidroponik/reservoir1/sensor"
DB_PATH = Path(__file__).parent / "hidroponik.db"
STATIC_DIR = Path(__file__).parent / "static"

app = FastAPI(title="Hidroponik Monitoring")


# ====== Database ======
@contextmanager
def get_db():
    conn = sqlite3.connect(DB_PATH)
    conn.row_factory = sqlite3.Row
    try:
        yield conn
        conn.commit()
    finally:
        conn.close()


def init_db():
    with get_db() as conn:
        conn.execute(
            """
            CREATE TABLE IF NOT EXISTS readings (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                device_id TEXT NOT NULL,
                ph REAL,
                tds REAL,
                water_temp REAL,
                received_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP
            )
            """
        )


def save_reading(data: dict):
    with get_db() as conn:
        conn.execute(
            "INSERT INTO readings (device_id, ph, tds, water_temp) VALUES (?, ?, ?, ?)",
            (
                data.get("device_id", "unknown"),
                data.get("ph"),
                data.get("tds"),
                data.get("water_temp"),
            ),
        )


# ====== MQTT subscriber (jalan di thread terpisah) ======
def on_connect(client, userdata, flags, rc):
    print(f"MQTT connected rc={rc}, subscribing {MQTT_TOPIC}")
    client.subscribe(MQTT_TOPIC)


def on_message(client, userdata, msg):
    try:
        data = json.loads(msg.payload.decode())
        save_reading(data)
        print(f"Saved: {data}")
    except (json.JSONDecodeError, sqlite3.Error) as e:
        print(f"Error handling message: {e}")


def start_mqtt():
    client = mqtt.Client()
    client.on_connect = on_connect
    client.on_message = on_message
    client.connect(MQTT_BROKER, MQTT_PORT, keepalive=60)
    client.loop_forever()


# ====== REST API ======
@app.get("/api/readings")
def get_readings(limit: int = 100):
    """Ambil N reading terakhir, urut dari yang terbaru."""
    with get_db() as conn:
        rows = conn.execute(
            "SELECT * FROM readings ORDER BY id DESC LIMIT ?", (limit,)
        ).fetchall()
    return [dict(r) for r in rows]


@app.get("/api/latest")
def get_latest():
    """Ambil satu reading paling baru."""
    with get_db() as conn:
        row = conn.execute(
            "SELECT * FROM readings ORDER BY id DESC LIMIT 1"
        ).fetchone()
    return dict(row) if row else {}


@app.get("/")
def dashboard():
    return FileResponse(STATIC_DIR / "index.html")


# ====== Startup ======
@app.on_event("startup")
def startup():
    init_db()
    threading.Thread(target=start_mqtt, daemon=True).start()


# serve file static lain kalau ada (css, js)
if STATIC_DIR.exists():
    app.mount("/static", StaticFiles(directory=STATIC_DIR), name="static")
