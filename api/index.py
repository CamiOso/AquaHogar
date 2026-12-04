#!/usr/bin/env python3
from flask import Flask, jsonify, send_from_directory
from pathlib import Path
from datetime import datetime, timedelta
import random

app = Flask(__name__, static_folder="../web", static_url_path="")

# Generar datos sintéticos
def generar_datos(cantidad=50):
    nivel = 15.0
    bomba = False
    datos = []

    for i in range(cantidad):
        if nivel < 70:
            bomba = True
            nivel += random.uniform(0.2, 0.5)
        else:
            bomba = False

        if not bomba and nivel > 20:
            nivel -= random.uniform(0.05, 0.1)

        nivel = max(0, min(100, nivel))

        fecha = (datetime.now() - timedelta(seconds=20*(cantidad-i))).strftime("%Y-%m-%d %H:%M:%S")

        datos.append({
            "created_at": fecha,
            "entry_id": i + 1,
            "field1": f"{nivel:.1f}",
            "field2": int(bomba),
            "field3": 1 if random.random() < 0.02 else 0,
            "field4": int(bomba and random.random() < 0.8),
            "field5": f"{21 + random.uniform(-1, 2):.1f}",
            "field6": 0,
        })

    return datos

@app.route("/")
def index():
    return send_from_directory(app.static_folder, "index.html")

@app.route("/datos.json")
def datos_json():
    feeds = generar_datos(50)
    return jsonify({
        "channel": {"id": "local", "name": "Tanque de agua inteligente",
                    "updated_at": datetime.now().strftime("%Y-%m-%d %H:%M:%S")},
        "feeds": feeds,
    })

@app.route("/datos.csv")
def datos_csv():
    return "Nivel,Bomba,Fuga,Sonido,Temp\n" + "\n".join(
        [f"{d['field1']},{d['field2']},{d['field3']},{d['field4']},{d['field5']}"
         for d in generar_datos(50)]
    )

@app.route("/<path:filename>")
def static_files(filename):
    return send_from_directory(app.static_folder, filename)

if __name__ == "__main__":
    app.run(debug=False)
