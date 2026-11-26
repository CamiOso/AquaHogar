# Tanque de agua inteligente

Maqueta IoT que llena sola un tanque, detecta fugas, verifica que el agua caiga y guarda todo en la nube.
Proyecto del curso de Automatización y Control de Procesos.

## Qué hay en esta carpeta

```
tanque-inteligente/
├── esp32/tanque_inteligente.ino   Código del ESP32
├── web/index.html                 Página del tablero (lo que se ve en la nube)
├── web/config.js                  Canal y Read Key de ThingSpeak (uso local)
├── api/config.js                  Entrega la configuración en Vercel (sin poner claves en el código)
├── servidor_local.py              Servidor local (sin Internet): guarda en datos.sqlite y muestra la página
├── vercel.json                    Hace que /config.js use api/config.js en Vercel
```

## Cómo funciona en la nube

```
 Sensores > ESP32 > WiFi > ThingSpeak (base de datos) > pagina web (Vercel)
                relé, servo, aguja, semáforo, buzzer
```

- El ESP32 envía 6 campos cada 20 segundos: 1 Nivel %, 2 Bomba, 3 Fuga, 4 Agua cayendo, 5 Temperatura, 6 Alarma.
- ThingSpeak guarda cada dato con la fecha y la hora (es la base de datos).
- La página lee ThingSpeak cada 20 segundos y muestra tanque, luces, gráfica y tabla.
- La página también tiene el gráfico oficial de ThingSpeak (con zoom y descarga PNG) y un botón para bajar todo el historial en CSV (útil para el artículo y las pruebas).

## 1. Crear el canal en ThingSpeak

1. Entra a https://thingspeak.com y crea tu cuenta.
2. `Channels -> New Channel`. Nombre: `Tanque de agua inteligente`.
3. Activa 6 campos y escribe el nombre de cada uno (importante para que el gráfico oficial salga con nombres):
   1. Nivel %, 2. Bomba, 3. Fuga, 4. Agua cayendo, 5. Temperatura, 6. Alarma.
4. `Save Channel`.
5. En la pestaña `API Keys`:
   - `Write API Key`: va en el `.ino` (constante `THINGSPEAK_KEY`).
   - `Read API Key`: va en la página (`config.js` o variables de Vercel).
   - El `Channel ID` es el número que aparece en la URL del canal.

## 2. Configurar el ESP32

En `esp32/tanque_inteligente.ino`, sección CONFIGURACIÓN:

- `WIFI_NOMBRE` y `WIFI_CLAVE`: el hotspot del celular (`QaQs`). Primero intenta esta red.
- `USB_NOMBRE` y `USB_CLAVE`: red alternativa (por ejemplo, si compartes el Internet del computador). Si no se conecta al hotspot, prueba con esta.
- `THINGSPEAK_KEY`: tu Write API Key.
- `DIST_VACIO` y `DIST_LLENO`: distancias medidas en tu tanque (cm).
- `RELE_ACTIVO_HIGH`: `true` si el relé prende con HIGH.

Si el WiFi se cae, el ESP32 lo reintenta solo cada 10 segundos y sigue controlando el tanque mientras tanto.
La hora se sincroniza automáticamente por internet, así la página muestra la hora de Colombia.

Librerías del Arduino IDE: **ESP32Servo** y **Stepper** (la incluye el entorno; si no, instálala desde el Gestor de Librerías).
Con el DS18B20: cambia `#define USAR_TEMPERATURA 1` e instala **OneWire** y **DallasTemperature**.

## 3. Probar la página en el computador

1. En `web/config.js` pon tu `channelId` y tu `readKey`.
2. Abre `web/index.html` con Live Server o súbela a internet.
3. Enciende el ESP32 y espera 20 segundos: el tanque y las luces deben cambiar.

Nota: abierta desde `file://` o Live Server se usa la gráfica de Chart.js; en internet se usa el gráfico oficial de ThingSpeak.

## 4. Publicar la página en Vercel

1. Sube el repositorio a GitHub (sin claves de WiFi y con `THINGSPEAK_KEY` de vuelta a `"TU_WRITE_API_KEY"`).
2. En https://vercel.com entra con GitHub y elige `Add New -> Project`, luego tu repositorio.
3. Deja el **Root Directory** en la raíz del repositorio (no en `web`). No hace falta configurar build.
4. En `Settings -> Environment Variables` agrega:
   - `THINGSPEAK_CHANNEL_ID` = tu número de canal
   - `THINGSPEAK_READ_KEY` = tu Read API Key
5. `Deploy`. Te da un enlace público que puedes abrir desde cualquier celular.

Así las claves quedan en Vercel y no en el código. Si prefieres no usar variables de entorno, borra `vercel.json` y pon los datos directamente en `web/config.js`.

## 4b. Modo local (sin Internet)

Sirve si la red de la universidad bloquea ThingSpeak. El PC y el ESP32 deben estar en el mismo WiFi (por ejemplo, los dos en el hotspot `QaQs`).

1. En el PC: `sudo apt install python3-flask` (una sola vez) y luego `python3 servidor_local.py`.
2. Mira la IP del PC con `hostname -I` y ponla en el `.ino`:
   `const char* SERVIDOR_LOCAL = "http://192.168.1.7:5000/datos";`
   (mantén `USAR_SERVIDOR_LOCAL = true`). El ESP32 sigue enviando a ThingSpeak y además al PC.
3. Abre en el PC o el celular: `http://IP_DEL_PC:5000`.
4. Los datos quedan en `datos.sqlite` y se pueden bajar en CSV desde el botón de la página.

Para volver solo a la nube: pon `USAR_SERVIDOR_LOCAL = false`.

## 5. Pruebas recomendadas para el artículo

- **Precisión del nivel:** con una regla, compara el nivel calculado con el nivel real en varias marcas (25 %, 50 %, 75 %) y anota la diferencia.
- **Tiempo de llenado:** con cronómetro, desde el 20 % hasta el corte; repite 3 veces.
- **Respuesta ante fuga:** moja el sensor de agua y mira cuántos segundos tarda en apagarse la bomba (debe ser casi inmediato).
- **Falla de suministro:** desconecta la manguera con la bomba prendida: a los 10 segundos sin sonido debe saltar la alarma.
- Para el artículo, descarga el CSV del historial y grafica esos datos.

## Importante antes de subir a GitHub

- Borra tu clave de WiFi del `.ino` (deja `"CLAVE_DE_TU_WIFI"`).
- La Write API Key permite escribir datos: no la publiques.
- La Read API Key solo permite leer, así que puede quedar.
