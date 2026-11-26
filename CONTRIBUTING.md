# 🤝 Contribuir a AquaHogar

¡Gracias por tu interés en mejorar AquaHogar! Aquí te explicamos cómo contribuir.

## Cómo Contribuir

### 1. Reportar Bugs 🐛

¿Encontraste un problema?

1. Ve a [Issues](https://github.com/tu-usuario/aquahogar/issues)
2. Haz clic en **New Issue**
3. Usa el template "Bug Report"
4. Describe:
   - Qué esperabas que pasara
   - Qué pasó realmente
   - Pasos para reproducir
   - Tu configuración (ESP32, versión Arduino, WiFi, etc.)

**Ejemplo:**
```
Título: El sensor ultrasónico lee valores inconsistentes

Descripción:
- Esperaba: nivel entre 68-70%
- Obtuve: 68%, 45%, 69%, 50%, 71% (muy variable)
- Pasos:
  1. Cargo el firmware
  2. Espero 1 minuto
  3. El nivel salta constantemente
- Hardware: ESP32-WROOM-32, HC-SR04, cable de 1m
```

### 2. Sugerir Mejoras 💡

¿Tienes una idea?

1. Ve a [Discussions](https://github.com/tu-usuario/aquahogar/discussions)
2. Categoría: **Ideas**
3. Describe tu propuesta con contexto

**Ejemplos buenos:**
- "Agregar sensor de pH para monitorar calidad del agua"
- "Integrar MQTT para usar con Home Assistant"
- "Traducción al inglés de la documentación"

### 3. Enviar Código (Pull Request) 🔧

#### Requisitos Previos

```bash
# Fork el repositorio (botón "Fork" en GitHub)
# Clona tu fork
git clone https://github.com/TU_USUARIO/aquahogar.git
cd aquahogar

# Crea una rama para tu cambio
git checkout -b feature/descripcion-del-cambio

# Ejemplo:
git checkout -b feature/mejorar-calibracion-sensores
git checkout -b bugfix/fija-reconexion-wifi
git checkout -b docs/traduce-al-ingles
```

#### Hacer Cambios

**En Código:**
- Sigue el estilo existente (indentación, nombres de variables)
- Comenta cambios complejos
- No hagas refactoring sin motivo (mantén alcance limitado)
- Prueba cambios localmente antes de enviar

**En Documentación:**
- Usa Markdown limpio
- Mantén líneas < 80 caracteres
- Enlaces relativos (no URLs completas)

**En Firmware:**
```cpp
// ✅ BIEN: Código limpio, comentarios claros
bool detectarFuga() {
  int lectura = analogRead(PIN_AGUA);
  return lectura > UMBRAL_FUGA;  // Umbral calibrado
}

// ❌ MAL: Código confuso, sin comentarios
bool detectarFuga() {
  int x = analogRead(PIN_AGUA);
  return x > 500;  // Qué significa 500?
}
```

**En Web:**
```javascript
// ✅ BIEN: Funciones pequeñas, nombres descriptivos
function actualizarDashboard(datos) {
  mostrarNivel(datos.nivel);
  mostrarTemperatura(datos.temp);
  actualizarGrafica(datos);
}

// ❌ MAL: Todo en una función
function actualizar(d) {
  document.getElementById("nivel").innerHTML = d.n;
  // ... 100 líneas más sin separación
}
```

#### Commits

```bash
# Commits pequeños, con mensajes claros
git add archivo_modificado.ino
git commit -m "Mejorar precisión del sensor ultrasónico"

# BUENAS prácticas
git commit -m "Agregar calibración automática de distancias"
git commit -m "Corregir reconexión WiFi exponencial"
git commit -m "Documentar protocolo de pruebas"

# MALAS prácticas
git commit -m "cambios varios"
git commit -m "TODO"
git commit -m "asdfgh"
```

#### Enviar Pull Request

```bash
# Sube tu rama
git push origin feature/descripcion-del-cambio

# Ve a GitHub, haz clic en "Compare & Pull Request"
# Rellena el template con:
```

**Template de PR:**

```markdown
## Descripción
Breve resumen de qué cambios hiciste y por qué.

## Tipo de Cambio
- [ ] Bug fix (soluciona un problema)
- [ ] Feature (nueva funcionalidad)
- [ ] Documentation (mejora de docs)
- [ ] Refactor (mejora sin cambiar funcionalidad)

## ¿Cómo testeaste esto?
Describe tus pruebas:
- Qué configuración usaste
- Qué resultados obtuviste
- Pasos para reproducir

## Checklist
- [ ] Mi código sigue el estilo del proyecto
- [ ] He comentado código complejo
- [ ] He actualizado la documentación
- [ ] No introduzco breaking changes
- [ ] He testeado en hardware real (si aplica)

## Capturas (si es visual)
[Imagen antes] → [Imagen después]
```

---

## 📋 Estándares de Código

### Arduino / C++

```cpp
// Nombrado en snake_case para variables
int nivel_minimo = 20;
bool bomba_activa = false;

// Nombrado en PascalCase para clases/funciones
void MedirNivel() { }
class SensorUltrasonico { }

// Constantes en MAYUSCULAS
const int PIN_TRIG = 5;
const int UMBRAL_FUGA = 500;

// Comentarios para lógica compleja
// Calcula el nivel basado en dos distancias de calibración
float calcularNivel(float distancia) {
  return (DIST_VACIO - distancia) / (DIST_VACIO - DIST_LLENO) * 100.0;
}
```

### Python

```python
# PEP 8: 4 espacios de indentación
def detectar_fuga(lectura_sensor):
    """Detecta si hay fuga comparando con umbral."""
    return lectura_sensor > UMBRAL_FUGA

# Nombres descriptivos
datos_simulacion = []
velocidad_llenado = 0.125  # %/s
```

### JavaScript

```javascript
// camelCase para variables y funciones
const nivelMaximo = 70;
function mostrarDatos() { }

// Comentarios útiles
// Actualiza el gráfico cada 20 segundos
setInterval(actualizarGrafica, 20000);
```

---

## 🧪 Testing

Antes de enviar un PR:

**Para cambios en Firmware:**
```bash
# Compila localmente (Arduino IDE)
# Carga en ESP32 real
# Prueba con el simulador: python firmware/simulador.py
# Verifica que los datos lleguen a ThingSpeak
```

**Para cambios en Backend:**
```bash
# Instala dependencias
pip install -r backend/requirements.txt

# Corre pruebas
python -m pytest backend/

# O manualmente:
python backend/servidor_local.py --simular
# Verifica que http://localhost:5000 funcione
```

**Para cambios en Documentación:**
```bash
# Verifica que los links funcionen
# Comprueba que el Markdown renderiza bien
# Lee el documento completo buscando errores tipográficos
```

---

## 📚 Estructura de Ramas

```
main (rama principal - estable)
├── feature/X (tu mejora)
├── feature/Y
├── bugfix/Z (corrección)
└── docs/W (documentación)
```

## 🚀 Proceso de Revisión

1. **Submites tu PR**
2. **GitHub Actions verifica** que el código compile
3. **Mantenedores revisan** (pueden pedir cambios)
4. **Haces cambios si es necesario** (commits adicionales)
5. **Se aprueba y fusiona** (merge) a main

---

## 💬 Preguntas y Ayuda

¿Tienes dudas?

- 📖 Lee primero [`docs/`](docs/)
- 💬 Abre una [Discussion](https://github.com/tu-usuario/aquahogar/discussions)
- 📧 Contáctanos: cristian.1701421857@ucaldas.edu.co

---

## 🎁 Áreas donde Puedes Contribuir

### Fácil (sin cambios de hardware)
- [ ] Traducir documentación al inglés
- [ ] Corregir errores tipográficos
- [ ] Mejorar comentarios del código
- [ ] Crear ejemplos de uso
- [ ] Reportar bugs

### Intermedio
- [ ] Agregar pruebas automatizadas
- [ ] Mejorar dashboard web
- [ ] Optimizar firmware
- [ ] Escribir nuevos sensores

### Avanzado
- [ ] Integración con Home Assistant
- [ ] Protocolo MQTT
- [ ] Machine Learning para predicción de fugas
- [ ] App móvil nativa

---

## ✨ Crédito

¡Tu contribución será reconocida en:
- El archivo [`CONTRIBUTORS.md`](CONTRIBUTORS.md)
- Menciones en releases
- Nuestro repositorio del proyecto

---

## 📝 Código de Conducta

Sé respetuoso, inclusivo y constructivo. Rechazamos:
- Acoso o discriminación
- Lenguaje ofensivo
- Spam o self-promotion

---

**¡Gracias por ayudarnos a mejorar AquaHogar! 🙏**
