#!/usr/bin/env python3
from flask import Flask, jsonify, send_from_directory
from pathlib import Path
from datetime import datetime, timedelta
import random

app = Flask(__name__, static_folder="../web", static_url_path="")

# Generar datos sintéticos COMPLETOS
def generar_datos(cantidad=100):
    nivel = 15.0
    bomba = False
    fuga = False
    sonido = False
    temp = 22.0
    alarma = False
    perilla = 70
    contador_sin_sonido = 0
    datos = []

    for i in range(cantidad):
        # EVENTOS ALEATORIOS
        if random.random() < 0.01:  # 1% fuga
            fuga = not fuga
        if random.random() < 0.005:  # 0.5% cambio de perilla
            perilla = random.choice([50, 60, 70, 80, 90])

        # LOGICA: Nivel sube/baja
        if not fuga and not bomba and nivel < 20:
            bomba = True
        if bomba and nivel >= perilla:
            bomba = False
        if fuga:
            bomba = False

        # NIVEL
        if bomba:
            nivel += random.uniform(0.2, 0.5)
        else:
            nivel -= random.uniform(0.05, 0.15)
        nivel = max(0, min(100, nivel))

        # SONIDO (cuando bomba ON)
        if bomba:
            sonido = random.random() < 0.85  # 85% de probabilidad
            if sonido:
                contador_sin_sonido = 0
            else:
                contador_sin_sonido += 1
        else:
            sonido = False
            contador_sin_sonido = 0

        # TEMPERATURA (varía lentamente)
        temp = max(15, min(35, temp + random.uniform(-0.5, 0.5)))

        # ALARMA (fuga, falla, o temp alta)
        falla_suministro = bomba and contador_sin_sonido > 5
        alarma = int(fuga or falla_suministro or temp > 30)

        # DATOS CRUDOS
        distancia = round(15 - (nivel / 100 * 10), 1)
        agua_crudo = random.randint(1000, 3500) if fuga else random.randint(150, 400)
        sonido_crudo = int(sonido)
        nivel_maximo = perilla
        valvula = int(fuga or not bomba)

        fecha = (datetime.now() - timedelta(seconds=20*(cantidad-i))).strftime("%Y-%m-%d %H:%M:%S")

        datos.append({
            "created_at": fecha,
            "entry_id": i + 1,
            "field1": f"{nivel:.1f}",           # Nivel %
            "field2": int(bomba),                # Bomba
            "field3": int(fuga),                 # Fuga
            "field4": int(sonido),               # Sonido
            "field5": f"{temp:.1f}",             # Temperatura
            "field6": alarma,                    # Alarma
            "distancia": distancia,
            "agua_crudo": agua_crudo,
            "sonido_crudo": sonido_crudo,
            "perilla": perilla,
            "nivel_maximo": nivel_maximo,
            "valvula": valvula,
            "origen": "simulador",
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
