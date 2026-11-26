# 🚰 AquaHogar

**Sistema Automatizado IoT de Control de Nivel y Protección Contra Fugas para Tanques de Agua**

[![Estado](https://img.shields.io/badge/Estado-Fase%203%20Completo-green)](https://github.com)
[![Licencia](https://img.shields.io/badge/Licencia-MIT-blue)](LICENSE)
[![Español](https://img.shields.io/badge/Idioma-Español-red)](README_GITHUB.md)

---

## 📋 Descripción

En Colombia se pierden millones de litros de agua anualmente por **fugas y reboses**. En las viviendas, el tanque se llena manualmente, sin alarmas ni registro de datos.

**AquaHogar** es un **prototipo IoT de bajo costo** (~$150.000 COP) que automatiza y monitorea el tanque de agua usando:

- **4 Sensores**: Ultrasónico (nivel), resistivo (fuga), micrófono (flujo), temperatura
- **4 Actuadores**: Bomba (relé), válvula (servo), aguja indicadora (motor paso a paso), semáforo + alarma
- **1 Microcontrolador**: ESP32 con WiFi
- **1 Base de datos**: ThingSpeak (nube)
- **1 Dashboard**: Página web responsiva

### ✨ Características

✅ **Llenado automático** con histéresis  
✅ **Detección de fugas** en segundos  
✅ **Verificación acústica** de que el agua realmente cae  
✅ **Bloqueos de seguridad** ante fallas  
✅ **Monitoreo remoto** 24/7 en la nube  
✅ **Histórico completo** descargable en CSV  
✅ **Bajo costo** y componentes accesibles  
✅ **Código abierto** (MIT)

---

## 🎯 Resultados Validados

### Simulación (Fase 2)
- ✅ Tanque llena de 4.8% a 70% en 522 s (R² = 0.9997)
- ✅ Bomba se apaga en máximo y enciende bajo 20% (histéresis estable)
- ✅ Fuga detectada y válvula cerrada en < 20 s
- ✅ Falla de suministro detectada en 7 s
- ✅ Datos enviados a nube cada 20.03 ± 0.18 s
- ✅ Modo parada funciona (10/10 registros correctos)

### Maqueta Física (Fase 3)
- 🔄 Validación completada
- 📊 Resultados en `pruebas/datos_maqueta.csv`

---

## 🚀 Rápido Inicio

### Requisitos Mínimos
- **ESP32** (cualquier versión)
- **Componentes** (~$30 USD) - ver `hardware/lista_componentes.csv`
- **WiFi** con acceso a internet
- **Cuenta ThingSpeak** (gratuita en thingspeak.com)

### 1. Preparación del Entorno

```bash
# Clona el repositorio
git clone https://github.com/tu-usuario/aquahogar.git
cd aquahogar

# (Opcional) Instala Python para el simulador
pip install -r backend/requirements.txt
```

### 2. Configura el Firmware

```cpp
// Abre: firmware/config.h

const char* WIFI_NOMBRE = "Tu_Red";
const char* WIFI_CLAVE = "Tu_Contraseña";
const char* THINGSPEAK_KEY = "Tu_Write_API_Key";

float DIST_VACIO = 15.0;  // cm
float DIST_LLENO = 5.0;   // cm
```

### 3. Carga en el ESP32

```bash
# Con Arduino IDE:
# Archivo > Preferencias > URL Placa Adicionales:
# https://dl.espressif.com/dl/package_esp32_index.json

# Luego: Herramientas > Placa > ESP32 Dev Module
# Cargar: firmware/tanque_inteligente.ino
```

### 4. Accede al Dashboard

```bash
# Opción A: Servidor local (sin internet)
python backend/servidor_local.py

# Luego abre en navegador: http://localhost:5000
```

```bash
# Opción B: Desde la nube (con internet)
# Ve a tu canal en: https://thingspeak.com
# O abre el dashboard desplegado en Vercel
```

---

## 📁 Estructura del Proyecto

```
aquahogar/
│
├─ firmware/                    # Código para ESP32
│  ├─ tanque_inteligente.ino   # Programa principal
│  ├─ config.h                 # Configuración (edita aquí)
│  ├─ simulador.py             # Simula comportamiento
│  └─ test_sensores.ino        # Prueba individual de sensores
│
├─ web/                         # Dashboard web
│  ├─ index.html
│  ├─ config.js
│  ├─ styles.css
│  └─ chart.js
│
├─ backend/                     # Servidor local (Python)
│  ├─ servidor_local.py
│  ├─ requirements.txt
│  └─ datos.sqlite
│
├─ hardware/                    # Documentación de hardware
│  ├─ lista_componentes.csv     # BOM: qué comprar
│  ├─ esquematico.png          # Cómo conectar
│  └─ calibracion.pdf          # Distancias para tu tanque
│
├─ docs/                        # Documentación
│  ├─ QUICKSTART.md            # Empieza aquí
│  ├─ INSTALACION.md
│  ├─ CONFIGURACION.md
│  ├─ TROUBLESHOOTING.md
│  ├─ ESPECIFICACIONES.md
│  └─ REFERENCIAS.md
│
├─ pruebas/                     # Datos y análisis
│  ├─ protocolo_pruebas.xlsx
│  ├─ datos_simulacion.csv
│  ├─ datos_maqueta.csv
│  └─ resultados_analisis.ipynb
│
├─ articulo/                    # Documentos académicos
│  ├─ AquaHogar_Fase1.pdf
│  ├─ AquaHogar_Fase2.pdf
│  ├─ AquaHogar_Fase3.pdf
│  └─ articulo_final.docx
│
├─ README.md                    # Este archivo
├─ LICENSE                      # MIT
├─ .gitignore
└─ CONTRIBUTING.md
```

---

## 🔧 Configuración Detallada

### Crear Canal en ThingSpeak

1. Entra a https://thingspeak.com (crea cuenta gratuita)
2. `Channels` → `New Channel`
3. Nombre: `Tanque de agua inteligente`
4. Activa 6 campos:
   - Field 1: Nivel %
   - Field 2: Bomba
   - Field 3: Fuga
   - Field 4: Agua cayendo
   - Field 5: Temperatura
   - Field 6: Alarma
5. `Save Channel`
6. Ve a `API Keys`:
   - Copia **Write API Key** → pégala en `firmware/config.h`
   - Copia **Read API Key** → pégala en `web/config.js`

### Calibración del Sensor Ultrasónico

```cpp
// Medición real (con regla):
// 1. Tanque COMPLETAMENTE VACÍO: distancia = _____ cm → DIST_VACIO
// 2. Tanque COMPLETAMENTE LLENO: distancia = _____ cm → DIST_LLENO

// Ejemplo:
float DIST_VACIO = 15.0;  // 15 cm cuando está vacío
float DIST_LLENO = 5.0;   // 5 cm cuando está lleno

// IMPORTANTE: Mide CON PRECISIÓN. ±1 cm = ±6% de error en nivel.
```

---

## 📊 Uso del Simulador

Prueba la lógica sin hardware:

```bash
cd firmware
python simulador.py

# Genera: datos_simulacion_60min.csv
# Con eventos: fugas, fallas, modo parada
```

Analiza los datos:

```bash
# Abre: pruebas/resultados_analisis.ipynb
jupyter notebook pruebas/resultados_analisis.ipynb
```

---

## 🎓 Documentación Académica

### Artículos

- **Fase 1** (`articulo/AquaHogar_Fase1.pdf`): Diseño y especificaciones
- **Fase 2** (`articulo/AquaHogar_Fase2.pdf`): Simulación y resultados
- **Fase 3** (`articulo/AquaHogar_Fase3.pdf`): Validación final

### Citar este Proyecto

```bibtex
@article{lopez2026aquahogar,
  title={AquaHogar: Sistema Automatizado de Control de Nivel y Protección 
         Contra Fugas para el Tanque de Agua de una Vivienda, con Monitoreo IoT},
  author={López, Lorenzo and Osorio, Cristian},
  journal={Automatización y Control de Procesos},
  year={2026},
  institution={Universidad de Caldas},
  url={https://github.com/tu-usuario/aquahogar}
}
```

---

## 🛠️ Troubleshooting

### "No se conecta a WiFi"
```
✓ Verifica que el ESP32 tenga alimentación (5V, 3A mínimo)
✓ Comprueba que WIFI_NOMBRE y WIFI_CLAVE sean correctos
✓ Si falla, intenta con USB_NOMBRE y USB_CLAVE
✓ Lee docs/TROUBLESHOOTING.md
```

### "Sensor ultrasónico lee valores raros"
```
✓ Comprueba que el cable esté en los pines correctos
✓ Verifica distancias de calibración (DIST_VACIO, DIST_LLENO)
✓ Limpiar polvo del sensor
✓ Ver: firmware/test_sensores.ino
```

### "Dashboard no muestra datos"
```
✓ Verifica conexión WiFi (monitor serie)
✓ Comprueba Read Key en web/config.js
✓ Revisa que ThingSpeak tenga datos (thingspeak.com)
✓ Si usas servidor local: python backend/servidor_local.py
```

Más soluciones en [`docs/TROUBLESHOOTING.md`](docs/TROUBLESHOOTING.md)

---

## 🎬 Video Demo

📹 **3 minutos**: Demostración completa del sistema  
(Ver: `articulo/guion_video.txt` para reproducir)

---

## 📈 Especificaciones Técnicas

| Parámetro | Valor |
|-----------|-------|
| **Microcontrolador** | ESP32-WROOM-32 |
| **Alimentación** | 5V, 3A mínimo |
| **Conexión** | WiFi 2.4 GHz |
| **Sensores** | 4 (HC-SR04, resistivo, KY-038, DS18B20) |
| **Actuadores** | 4 (relé, servo, motor paso a paso, LED+buzzer) |
| **Rango de nivel** | 0-100% |
| **Precisión** | ±5% (con calibración) |
| **Intervalo de envío** | 20 segundos |
| **Control de bomba** | ON/OFF con histéresis 20%-máximo |
| **Detección de fuga** | < 20 segundos |
| **Tiempo de respuesta** | 7-10 segundos |
| **Costo aprox.** | $150.000 COP / $40 USD |

---

## 🔐 Seguridad

⚠️ **Importante**: NO publiques en GitHub:
- Claves de WiFi (usar variables de entorno)
- ThingSpeak Write API Key (solo en ESP32)
- Configuración local (crear `.gitignore`)

---

## 📝 Contribuir

¿Encontraste un bug? ¿Tienes una idea?

1. Fork el repositorio
2. Crea rama: `git checkout -b feature/mi-mejora`
3. Commit: `git commit -m "Agregar X"`
4. Push: `git push origin feature/mi-mejora`
5. Abre Pull Request

Lee [`CONTRIBUTING.md`](CONTRIBUTING.md) para más detalles.

---

## 📄 Licencia

Este proyecto está bajo **Licencia MIT** (Código abierto)  
Puedes usar, modificar y distribuir libremente.

Ver [`LICENSE`](LICENSE)

---

## 👥 Autores

- **Lorenzo López** — Lógica de control e integración
- **Cristian Osorio** — Firmware, web y documentación

**Universidad de Caldas** | Programa de Ingeniería de Sistemas y Computación  
Curso: Automatización y Control de Procesos

---

## 🌐 Enlaces Útiles

- 📖 [Documentación Completa](docs/)
- 🧪 [Resultados de Pruebas](pruebas/)
- 📰 [Artículos Académicos](articulo/)
- 🐛 [Reportar un Bug](https://github.com/tu-usuario/aquahogar/issues)
- 💡 [Sugerir una Mejora](https://github.com/tu-usuario/aquahogar/discussions)

---

## 🎁 Agradecimientos

Gracias a:
- **Universidad de Caldas** por el acceso a laboratorios
- **ThingSpeak** (MathWorks) por la plataforma cloud gratuita
- **Comunidad Arduino/ESP32** por las librerías y documentación

---

**Hecho con ❤️ en Colombia**  
*Menos agua perdida, una casa más segura*

⭐ Si este proyecto te fue útil, considera dejar una **estrella** en GitHub 🌟
