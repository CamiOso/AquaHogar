#!/usr/bin/env python3
"""
Servidor local del Tanque de agua inteligente.

- El ESP32 envia:  GET /datos?nivel=..&bomba=..&fuga=..&sonido=..&temp=..&alarma=..
- Guarda todo en datos.sqlite (base de datos local)
- Sirve la pagina en http://IP_DEL_PC:5000/
- Datos para las graficas: GET /datos.json
- Descargar CSV: GET /datos.csv

Modos:
  python3 servidor_local.py            -> espera los datos del ESP32
  python3 servidor_local.py --simular  -> genera datos cada 20 s (sin ESP32)
  python3 servidor_local.py --simular --cada 5

Uso normal:  python3 servidor_local.py
"""

import argparse
import json
import random
import sqlite3
import threading
import time
from datetime import datetime, timedelta
from pathlib import Path

from flask import Flask, Response, jsonify, request, send_from_directory

BASE = Path(__file__).resolve().parent.parent  # Sube un nivel en Vercel
WEB = BASE / "web"
DB = BASE / "datos.sqlite"
CONFIG_LOCAL = Path("/tmp/tanque_config_local.js")

app = Flask(__name__)

# ---------------- SIMULADOR (imita lo que hace el ESP32) ----------------
SIMULANDO = False
ULTIMO_DATO_REAL = time.time()
SIMULADOR_AUTOMATICO = None
TIMEOUT_SIMULADOR = 60  # segundos sin datos antes de activar simulador


class Simulador:
    """Misma logica del .ino: bomba ON/OFF con histeresis, fugas, fallas y perilla."""

    def __init__(self, nivel=18.0):
        self.nivel = nivel
        self.bomba = False
        self.maximo = 70
        self.evento = None          # "fuga", "falla", "parada" o None
        self.evento_restante = 0

    def nuevo_evento(self):
        if self.evento:
            self.evento_restante -= 1
            if self.evento_restante <= 0:
                self.evento = None
            else:
                return
        if random.random() < 0.035:
            self.evento = random.choice(["fuga", "falla", "parada"])
            self.evento_restante = random.randint(4, 12)

    def paso(self):
        self.nuevo_evento()
        fuga = falla = parada = 0
        sonido = 0

        if self.evento == "fuga":
            fuga = 1
            self.bomba = False
            self.nivel = max(0.0, self.nivel - random.uniform(1.0, 2.0))
        elif self.evento == "falla":
            falla = 1
            self.bomba = True
            sonido = 0            # bomba prendida pero sin agua cayendo
        elif self.evento == "parada":
            parada = 1
            self.bomba = False
        else:
            if random.random() < 0.06:          # consumo del vaso
                self.nivel = max(2.0, self.nivel - random.uniform(18, 28))
            if random.random() < 0.01:          # se mueve la perilla
                self.maximo = random.choice([55, 65, 70, 80, 90])
            if not self.bomba and self.nivel < 20:
                self.bomba = True
            elif self.bomba and self.nivel >= self.maximo:
                self.bomba = False
            if self.bomba:
                self.nivel = min(100.0, self.nivel + random.uniform(2.0, 3.2))
                sonido = 1 if random.random() < 0.94 else 0

        self.nivel = max(0.0, min(100.0, self.nivel + random.uniform(-0.4, 0.4)))
        alarma = 1 if (fuga or falla or self.nivel <= 0.5) else 0
        temp = round(21.5 + random.uniform(-0.3, 0.9), 1)

        # Variables crudas coherentes con los sensores reales
        distancia = round(15.0 - (self.nivel / 100.0) * (15.0 - 5.0), 1)
        agua_crudo = random.randint(150, 400) if not fuga else random.randint(900, 2400)
        perilla = 0 if parada else self.maximo
        valvula = 1 if (fuga or parada) else 0
        sonido_crudo = 1 if sonido else 0

        return {
            "fecha": ahora(), "nivel": round(self.nivel, 1),
            "bomba": int(self.bomba), "fuga": fuga, "sonido": sonido,
            "temp": temp, "alarma": alarma,
            "distancia": distancia, "agua_crudo": agua_crudo,
            "sonido_crudo": sonido_crudo, "perilla": perilla,
            "nivel_maximo": self.maximo, "valvula": valvula,
            "origen": "simulador",
        }


CAMPOS = ["fecha", "nivel", "bomba", "fuga", "sonido", "temp", "alarma",
          "distancia", "agua_crudo", "sonido_crudo", "perilla",
          "nivel_maximo", "valvula", "origen"]


def guardar(dato):
    """dato: diccionario con los campos de CAMPOS (los que falten quedan NULL)."""
    valores = [dato.get(c) for c in CAMPOS]
    con = base_de_datos()
    con.execute(
        "INSERT INTO lecturas (" + ", ".join(CAMPOS) + ") VALUES (" +
        ", ".join("?" * len(CAMPOS)) + ")", valores)
    con.commit()
    con.close()


def bucle_simulador(cada):
    sim = Simulador()
    print(f"Simulador activo: un dato cada {cada} s")
    while True:
        time.sleep(cada)
        fila = sim.paso()
        guardar(fila)
        print("📊 Dato simulado (auto):", fila)


def bucle_monitoreo():
    """Verifica si faltan datos del ESP32 y activa simulador automático."""
    global ULTIMO_DATO_REAL, SIMULADOR_AUTOMATICO
    sim = None
    while True:
        time.sleep(5)  # Chequea cada 5 segundos
        ahora_tiempo = time.time()
        tiempo_sin_datos = ahora_tiempo - ULTIMO_DATO_REAL

        if tiempo_sin_datos > TIMEOUT_SIMULADOR and sim is None:
            print(f"\n⚠️  No hay datos del ESP32 hace {int(tiempo_sin_datos)}s. Iniciando simulación automática...")
            sim = Simulador()

        if sim is not None:
            if tiempo_sin_datos < TIMEOUT_SIMULADOR:
                print(f"\n✓ Volvió el ESP32. Deteniendo simulación automática.")
                sim = None
            else:
                # Generar un dato simulado
                fila = sim.paso()
                guardar(fila)
                print(f"📊 Auto-sim ({int(tiempo_sin_datos)}s): Nivel {fila['nivel']:.0f}% | Bomba {'ON' if fila['bomba'] else 'OFF'}")


COLUMNAS_EXTRA = [
    ("distancia", "REAL"),     # cm medidos por el ultrasonico
    ("agua_crudo", "INTEGER"), # ADC del sensor de agua (0-4095)
    ("sonido_crudo", "INTEGER"),
    ("perilla", "INTEGER"),    # 0-100 %
    ("nivel_maximo", "INTEGER"),
    ("valvula", "INTEGER"),    # 1 = cerrada
    ("origen", "TEXT"),        # "esp32" o "simulador"
]


def base_de_datos():
    con = sqlite3.connect(DB)
    con.execute(
        """CREATE TABLE IF NOT EXISTS lecturas (
               id INTEGER PRIMARY KEY AUTOINCREMENT,
               fecha TEXT NOT NULL,
               nivel REAL, bomba INTEGER, fuga INTEGER,
               sonido INTEGER, temp REAL, alarma INTEGER)"""
    )
    existentes = {f[1] for f in con.execute("PRAGMA table_info(lecturas)")}
    for nombre, tipo in COLUMNAS_EXTRA:
        if nombre not in existentes:
            con.execute(f"ALTER TABLE lecturas ADD COLUMN {nombre} {tipo}")
    con.commit()
    return con


def ahora():
    return datetime.now().strftime("%Y-%m-%d %H:%M:%S")


@app.route("/datos")
def recibir():
    global ULTIMO_DATO_REAL, SIMULADOR_AUTOMATICO

    def flotante(nombre, defecto=-1.0):
        try:
            return float(request.args.get(nombre, defecto))
        except (TypeError, ValueError):
            return defecto

    def entero(nombre):
        return 1 if flotante(nombre, 0) == 1 else 0

    def opcional(nombre, tipo=float):
        if nombre not in request.args:
            return None
        try:
            return tipo(float(request.args.get(nombre)))
        except (TypeError, ValueError):
            return None

    dato = {
        "fecha": ahora(),
        "nivel": flotante("nivel"),
        "bomba": entero("bomba"),
        "fuga": entero("fuga"),
        "sonido": entero("sonido"),
        "temp": flotante("temp", 0.0),
        "alarma": entero("alarma"),
        "distancia": opcional("distancia"),
        "agua_crudo": opcional("agua", int),
        "sonido_crudo": opcional("sonido_crudo", int),
        "perilla": opcional("perilla", int),
        "nivel_maximo": opcional("maximo", int),
        "valvula": opcional("valvula", int),
        "origen": request.args.get("origen", "esp32"),
    }
    guardar(dato)
    print("✓ Dato real del ESP32 guardado:", dato)

    # Registro que recibimos datos reales
    ULTIMO_DATO_REAL = time.time()

    return "OK", 200


@app.route("/datos.json")
def datos_json():
    # Generar datos sintéticos si no hay suficientes
    con = base_de_datos()
    count = con.execute("SELECT COUNT(*) FROM lecturas").fetchone()[0]

    if count < 50:  # Si hay menos de 50 registros, generar más
        sim = Simulador()
        for _ in range(50):
            fila = sim.paso()
            guardar(fila)

    con.close()

    horas = request.args.get("horas", type=float, default=3)
    desde = (datetime.now() - timedelta(hours=horas)).strftime("%Y-%m-%d %H:%M:%S")
    con = base_de_datos()
    con.row_factory = sqlite3.Row
    filas = con.execute(
        "SELECT * FROM lecturas WHERE fecha >= ? ORDER BY id", (desde,)).fetchall()
    con.close()

    # Mantiene el formato de ThingSpeak (la pagina lo entiende) y agrega los crudos
    feeds = []
    for i, f in enumerate(filas):
        feeds.append({
            "created_at": f["fecha"],
            "entry_id": i + 1,
            "field1": "" if f["nivel"] is None else f"{f['nivel']:.1f}",
            "field2": f["bomba"], "field3": f["fuga"], "field4": f["sonido"],
            "field5": "" if f["temp"] is None else f"{f['temp']:.1f}",
            "field6": f["alarma"],
            "distancia": None if f["distancia"] is None else round(f["distancia"], 1),
            "agua_crudo": f["agua_crudo"],
            "sonido_crudo": f["sonido_crudo"],
            "perilla": f["perilla"],
            "nivel_maximo": f["nivel_maximo"],
            "valvula": f["valvula"],
            "origen": f["origen"],
        })

    return jsonify({
        "channel": {"id": "local", "name": "Tanque de agua inteligente",
                    "updated_at": ahora()},
        "feeds": feeds,
    })


@app.route("/datos.csv")
def datos_csv():
    con = base_de_datos()
    con.row_factory = sqlite3.Row
    filas = con.execute("SELECT * FROM lecturas ORDER BY id").fetchall()
    con.close()

    lineas = ["Fecha,Nivel %,Bomba,Fuga,Agua cayendo,Temperatura,Alarma,"
              "Distancia cm,Sensor agua (0-4095),Sonido crudo,Perilla %,"
              "Nivel maximo %,Valvula cerrada,Origen"]
    for f in filas:
        linea = [f["fecha"], f["nivel"], f["bomba"], f["fuga"], f["sonido"],
                 f["temp"], f["alarma"], f["distancia"], f["agua_crudo"],
                 f["sonido_crudo"], f["perilla"], f["nivel_maximo"],
                 f["valvula"], f["origen"]]
        lineas.append(",".join("" if v is None else str(v) for v in linea))

    return Response("\n".join(lineas), mimetype="text/csv",
                    headers={"Content-Disposition": "attachment; filename=tanque.csv"})


@app.route("/")
def inicio():
    return send_from_directory(WEB, "index.html")


@app.route("/config.js")
def config_local():
    # Se escribe en /tmp para que quede mas arriba en la ruta que el config.js de la carpeta web
    CONFIG_LOCAL.write_text("window.CONFIG = " + json.dumps(
        {"channelId": "local", "readKey": ""}) + ";", encoding="utf-8")
    return Response(CONFIG_LOCAL.read_text(encoding="utf-8"),
                    mimetype="application/javascript")


@app.route("/<path:archivo>")
def estaticos(archivo):
    return send_from_directory(WEB, archivo)


if __name__ == "__main__":
    base_de_datos().close()
    CONFIG_LOCAL.write_text("window.CONFIG = " + json.dumps(
        {"channelId": "local", "readKey": ""}) + ";", encoding="utf-8")
    parser = argparse.ArgumentParser(description="Servidor local del tanque")
    parser.add_argument("--simular", action="store_true",
                        help="genera datos cada 20 s sin el ESP32")
    parser.add_argument("--cada", type=float, default=20,
                        help="segundos entre datos simulados (por defecto 20)")
    parser.add_argument("--limpiar", action="store_true",
                        help="borra el historial antes de arrancar")
    args = parser.parse_args()

    if args.limpiar:
        con = base_de_datos()
        con.execute("DELETE FROM lecturas")
        con.commit()
        con.close()
        print("Historial borrado.")

    print("Abre la pagina en:  http://localhost:5000")
    print("El ESP32 envia a:  http://IP_DEL_PC:5000/datos")

    if args.simular:
        threading.Thread(target=bucle_simulador, args=(args.cada,), daemon=True).start()
        print(f"Modo simulación activado (un dato cada {args.cada}s)")
    else:
        print("Esperando datos del ESP32...")
        print(f"(si no hay datos en {TIMEOUT_SIMULADOR}s, activaré simulación automática)")
        # Inicia el monitoreo automático
        threading.Thread(target=bucle_monitoreo, daemon=True).start()

    app.run(host="0.0.0.0", port=5000, debug=False, use_reloader=False)
