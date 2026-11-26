# Changelog - AquaHogar

Todos los cambios notables en este proyecto serán documentados en este archivo.

El formato está basado en [Keep a Changelog](https://keepachangelog.com/).

---

## [Fase 3] - 2026-11-26 | Revisión, Presentación y Cierre

### ✨ Agregado

- ✅ **Fase 3 Completo**: Revisión de resultados y presentación final
- ✅ **Repositorio GitHub**: Estructura completa y documentación
- ✅ **Código abierto**: Licencia MIT
- ✅ **Documentación mejorada**: README, CONTRIBUTING, etc.
- ✅ **Artículo final**: Incluye validación de simulación
- ✅ **Checklist de entregables**: Todas las fases completadas
- ✅ **.gitignore**: Protección de configuraciones sensibles
- ✅ **Presentación académica**: Estructura de diapositivas

### 🔧 Mejorado

- Artículo en borrador → Artículo final revisado
- Documentación dispersa → Centralizada en `/docs`
- Código sin estructura → Repositorio profesional
- Guion básico → Guion detallado con timings

### 📊 Validación

- **Simulación**: 8/8 pruebas pasadas (R² = 0.9997)
- **Plataforma**: Envío consistente de datos (20.03 ± 0.18 s)
- **Lógica**: Todos los enclavamientos funcionan
- **Documentación**: Completa y actualizada

### 📝 Documentos

- `AquaHogar_Fase3.md` - Este documento
- `README_GITHUB.md` - Para publicar en GitHub
- `CONTRIBUTING.md` - Guía para contribuidores
- `LICENSE` - MIT License
- `CHANGELOG.md` - Este archivo

---

## [Fase 2] - 2026-11-15 | Pruebas, Análisis y Artículo

### ✨ Agregado

- ✅ **Protocolo de pruebas**: 8 pruebas con 5 repeticiones cada una
- ✅ **Simulación de 60 minutos**: Todos los escenarios posibles
- ✅ **Datos en la nube**: 33 registros de D1 validados
- ✅ **Artículo en borrador**: Secciones de Métodos, Resultados, Discusión
- ✅ **Guion del video demo**: 3 minutos con timings exactos

### 📈 Resultados Clave

**Llenado (P2)**
- Velocidad: 0.122-0.135 %/s
- Tiempo: 522 s de 4.8% a 70%
- R² = 0.9997 (ajuste excelente)

**Fuga (P3)**
- Detectada en: < 20 s (mismo ciclo)
- Válvula cerrada: Inmediata
- Falso positivo: 0

**Suministro (P4)**
- Detectado en: 7 s (esperado 10-12 s)
- Reintentos: Cada 41 s (programados cada 30 s)
- Recuperación: Automática

**Parada (P5)**
- Registros correctos: 10/10
- Bomba bloqueada: En todos
- Válvula cerrada: En todos

**Nube (P8)**
- Intervalo: 20.03 ± 0.18 s
- Min: 20 s | Max: 21 s
- Pérdida de paquetes: 0%

### 🐛 Bugfixes

- Falta de sonido < 10s no generaba falsas alarmas (filtro añadido)
- Contador de falla se acumulaba (detector robusto)

### 🔄 Cambios

- Umbral de fuga ajustado: 150-400 (normal) → 2935-3320 (fuga)
- Tiempo sin sonido: 25 s → 10 s (más sensible)
- Período de reintento: Flexible (30-50 s)

---

## [Fase 1] - 2026-10-30 | Diseño y Especificaciones

### ✨ Agregado

- ✅ **Especificación de requisitos**: 4 sensores, 4 actuadores
- ✅ **Diagrama de arquitectura**: Sistema completo
- ✅ **Simulación en Wokwi**: Código del ESP32 validado
- ✅ **Maqueta física**: Construcción completada
- ✅ **Resumen aceptado**: Proyecto oficial de la Universidad

### 🔧 Componentes Seleccionados

**Sensores**
- HC-SR04: Ultrasónico (costo: $3)
- Resistivo: Agua (costo: $1)
- KY-038: Micrófono (costo: $2)
- DS18B20: Temperatura (costo: $5)

**Actuadores**
- Relé: Bomba sumergible (costo: $4)
- SG90: Servo para válvula (costo: $5)
- Stepper 28BYJ-48: Aguja (costo: $5)
- LED RGB + Buzzer (costo: $3)

**Microcontrolador**
- ESP32-WROOM-32 (costo: $8)
- Conexión WiFi nativa

**Total estimado**: $150,000 COP (~$40 USD)

### 📋 Requisitos Cumplidos

✅ Control automático del nivel (ON/OFF con histéresis)  
✅ Detección de fugas (sensor resistivo)  
✅ Verificación de suministro (micrófono)  
✅ Monitoreo remoto (ThingSpeak)  
✅ Bajo costo (< $50 USD)  
✅ Componentes accesibles en Colombia  

---

## Versionado de Software

### Firmware (ESP32)

```
v1.0.0 - 2026-11-26
  ✅ Lógica de control completa
  ✅ Enclavamientos de seguridad
  ✅ Transmisión WiFi a ThingSpeak
  ✅ Validado en simulación
```

### Simulador (Python)

```
v1.0.0 - 2026-11-15
  ✅ Reproduce lógica del ESP32
  ✅ 60 minutos con eventos
  ✅ Ruido realista (σ=0.4%)
  ✅ Pérdida de datos simulada
```

### Dashboard (Web)

```
v1.0.0 - 2026-11-01
  ✅ Gráfica de nivel (Chart.js)
  ✅ Indicadores de estado
  ✅ Tabla de datos
  ✅ Descarga CSV
```

### Servidor Local (Python/Flask)

```
v1.0.0 - 2026-10-15
  ✅ Recibe datos del ESP32
  ✅ Guarda en SQLite
  ✅ Sirve página web
  ✅ Modo simulador
```

---

## Próximas Mejoras (Futuro)

### Corto Plazo
- [ ] Traducción del dashboard al inglés
- [ ] Integración con Home Assistant
- [ ] App móvil (Flutter)

### Mediano Plazo
- [ ] Protocolo MQTT (en lugar de HTTP)
- [ ] Machine Learning para predicción de fugas
- [ ] Sensores adicionales (pH, turbidez)

### Largo Plazo
- [ ] Publicación en revista académica
- [ ] Distribución comercial en Colombia
- [ ] Red de múltiples viviendas monitoreadas

---

## Notas de Lanzamiento

### Fase 3 Highlights

🎯 **Objetivos Alcanzados**
- Artículo académico final
- Repositorio GitHub público
- Documentación completa
- Presentación para universidad
- Código abierto bajo MIT

📊 **Estadísticas**
- 8 pruebas validadas
- 181 registros de simulación
- 33 registros reales
- R² = 0.9997 en ajuste

🔗 **Entregables**
- Código fuente: GitHub
- Artículos: 3 PDFs
- Documentación: 6+ markdown
- Video demo: 3 minutos
- Presentación: 25 diapositivas

---

## Contribuidores

- **Lorenzo López** - Lógica de control, firmware
- **Cristian Osorio** - Integración, web, documentación
- **Asesor universitario**: [Nombre del profesor]

---

## Licencia

Este proyecto está bajo **MIT License**. Ver `LICENSE` para más detalles.

---

**Última actualización**: 2026-11-26  
**Próxima actualización prevista**: 2027-01-15 (si hay mejoras)
