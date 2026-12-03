// =====================================================
//  TANQUE DE AGUA INTELIGENTE - ESP32
//  Curso de Automatizacion y Control de Procesos
//  Los datos se guardan en ThingSpeak (base de datos en la nube)
// =====================================================

#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <Stepper.h>

// ---------------- CONFIGURACION (cambia aqui) ----------------

// Sensor de temperatura DS18B20 (ya conectado en D33)
#define USAR_TEMPERATURA 1

// Internet (ThingSpeak): hotspot del celular
const char* WIFI_NOMBRE    = "QaQs";
const char* WIFI_CLAVE     = "VCSiuG1T@12345678";
const char* THINGSPEAK_KEY = "9USO9TH7V9YKSEZS";   // Write API Key del canal

// Si prefieres compartir el Internet del PC por USB (USB Tethering),
// el ESP32 tambien conecta a esas redes usando la misma clave del hotspot.
const char* USB_NOMBRE     = "QaQs";
const char* USB_CLAVE      = "VCSiuG1T@12345678";

// Distancias del sensor ultrasonico (medidas en tu tanque)
float DIST_VACIO = 15.0;   // cm con el tanque vacio
float DIST_LLENO = 5.0;    // cm con el tanque lleno

// Reglas del control
const int NIVEL_MINIMO = 20;              // % en que se prende la bomba
const int UMBRAL_FUGA  = 500;             // valor del sensor de agua = fuga
const unsigned long TIEMPO_LLENADO    = 20000;  // ms de margen inicial sin revisar sonido
const unsigned long TIEMPO_SIN_SONIDO = 25000;  // ms de bomba sin sonido = falla
const unsigned long ESPERA_REINTENTO  = 15000;  // ms de espera antes de reintentar
const float TEMP_ALTA  = 35.0;            // grados C para alerta

// Servo: valvula simulada
const int SERVO_CERRADO = 170;
const int SERVO_ABIERTO = 90;

// Servidor local (opcional): envia los datos a una pagina de tu PC.
// Pon true cuando uses el servidor_local.py y el PC este en el mismo WiFi.
// La IP es la del PC (en Ubuntu: comando "hostname -I").
const bool USAR_SERVIDOR_LOCAL = true;
const char* SERVIDOR_LOCAL = "http://192.168.1.7:5000/datos";

// Si el sensor de sonido no es confiable, ponlo en false:
// la bomba ya no se bloquea por no escuchar agua (solo se reporta en la pagina).
const bool BLOQUEAR_SIN_SONIDO = false;

// Rele: true si la bomba prende con HIGH, false si prende con LOW
const bool RELE_ACTIVO_HIGH = true;

// PROTECCIÓN RELÉ: evita cambios muy rápidos que lo dañen
const unsigned long DEBOUNCE_RELE = 500;  // ms mínimo entre cambios
unsigned long ultimoCambioRele = 0;

// TIMEOUT BOMBA: evita que funcione más de 5 minutos sin parar
const unsigned long TIMEOUT_BOMBA = 300000;  // 5 minutos en ms

// Arranque suave: la bomba espera a que el servo y el motor se queden quietos.
// Evita el pico de corriente que reinicia el ESP32 (brownout).
const unsigned long ESPERA_ANTES_BOMBA = 1500;   // ms sin mover nada antes de prender
const unsigned long PAUSA_TRAS_APAGAR  = 4000;   // ms de descanso despues de apagar

// ---------------- PINES ----------------
const int PIN_TRIG    = 5;
const int PIN_ECHO    = 18;
const int PIN_AGUA    = 34;
const int PIN_SONIDO  = 35;
const int PIN_PERILLA = 32;
const int PIN_TEMP    = 33;
const int PIN_RELE    = 25;
const int PIN_SERVO   = 13;
const int PIN_BUZZER  = 27;
const int PIN_ROJO    = 26;
const int PIN_AMARILLO= 14;
const int PIN_VERDE   = 16;

// Motor paso a paso (aguja): IN1=19, IN2=23, IN3=4, IN4=17
const int PINES_MOTOR[4] = {19, 23, 4, 17};
const int PASOS_VUELTA = 2048;
const int PASOS_ESCALA = 1024;   // media vuelta = 0% a 100%
Stepper motor(PASOS_VUELTA, 19, 4, 23, 17);

#if USAR_TEMPERATURA
#include <OneWire.h>
#include <DallasTemperature.h>
OneWire oneWire(PIN_TEMP);
DallasTemperature sensorTemp(&oneWire);
bool tempLista = false;
#endif

Servo servo;

// ---------------- VARIABLES ----------------
bool bombaOn = false;
bool fallaSuministro = false;
unsigned long inicioBomba = 0;
unsigned long ultimoSonido = 0;
unsigned long momentoFalla = 0;
unsigned long ultimoEnvio = 0;
unsigned long ultimoPrint = 0;
unsigned long ultimoWifi = 0;
unsigned long ultimoApagadoBomba = 0;
unsigned long ultimaActividadMotor = 0;
unsigned long ultimaTemp = 0;
unsigned long ultimoErrorTemp = 0;
bool sonidoVisto = false;
unsigned long ultimoReintentoTemp = 0;
int posAguja = 0;
float temperatura = 0;
int anguloServo = -1;
unsigned long servoMovido = 0;
bool servoConectado = false;

// ---------------- FUNCIONES ----------------
float medirDistancia() {
  digitalWrite(PIN_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long d = pulseIn(PIN_ECHO, HIGH, 30000);
  if (d == 0) return -1;
  return d * 0.0343 / 2;
}

// Mide 5 veces y usa la del medio, para evitar saltos
float distanciaUltima = 0;

float medirNivel() {
  float v[5];
  int n = 0;
  for (int i = 0; i < 5; i++) {
    float d = medirDistancia();
    if (d > 0) v[n++] = d;
    delay(15);
  }
  if (n == 0) return -1;
  for (int i = 0; i < n - 1; i++)
    for (int j = i + 1; j < n; j++)
      if (v[j] < v[i]) { float t = v[i]; v[i] = v[j]; v[j] = t; }
  float dist = v[n / 2];
  distanciaUltima = dist;
  float nivel = (DIST_VACIO - dist) / (DIST_VACIO - DIST_LLENO) * 100.0;
  return constrain(nivel, 0, 100);
}

void ponerBomba(bool on) {
  unsigned long ahora = millis();

  // PROTECCIÓN: No permitir cambios muy rápidos (debounce)
  if (on != bombaOn && ahora - ultimoCambioRele < DEBOUNCE_RELE) {
    return;  // Ignora cambio muy rápido
  }

  // PROTECCIÓN: Timeout máximo (si lleva > 5 min, apaga por seguridad)
  if (on && ahora - inicioBomba > TIMEOUT_BOMBA) {
    Serial.println("TIMEOUT: Bomba lleva > 5 min, apagando por seguridad");
    on = false;
  }

  if (on && !bombaOn) {
    inicioBomba = ahora;
    ultimoSonido = ahora;
    Serial.println("BOMBA: Encendiendo");
  }
  if (!on && bombaOn) {
    ultimoApagadoBomba = ahora;
    Serial.println("BOMBA: Apagando");
  }

  // Solo cambia si realmente hay cambio
  if (on == bombaOn) return;

  bombaOn = on;
  ultimoCambioRele = ahora;

  // LÓGICA CORRECTA del relé
  bool pinValue = (on == RELE_ACTIVO_HIGH) ? HIGH : LOW;
  digitalWrite(PIN_RELE, pinValue);

  Serial.print("RELÉ: ");
  Serial.print(on ? "ENCENDIDO" : "APAGADO");
  Serial.print(" (PIN_RELE=");
  Serial.print(pinValue ? "HIGH" : "LOW");
  Serial.println(")");
}

void semaforo(bool r, bool a, bool v) {
  digitalWrite(PIN_ROJO, r);
  digitalWrite(PIN_AMARILLO, a);
  digitalWrite(PIN_VERDE, v);
}

// Mueve la aguja poco a poco hacia el nivel, por tandas cortas
void moverAguja(float nivel) {
  int objetivo = (int)(nivel * PASOS_ESCALA / 100.0);
  int diferencia = objetivo - posAguja;
  if (abs(diferencia) < 3) return;
  int paso = constrain(diferencia, -12, 12);
  if (paso != 0) {
    motor.step(paso);
    posAguja += paso;
    ultimaActividadMotor = millis();
  }
  // Soltar el motor para que no gaste energia mientras esta quieto
  for (int i = 0; i < 4; i++) digitalWrite(PINES_MOTOR[i], LOW);
}

// Mueve el servo solo cuando cambia, y luego lo relaja para ahorrar energia
void moverServo(int angulo) {
  if (angulo != anguloServo) {
    if (!servoConectado) { servo.attach(PIN_SERVO); servoConectado = true; }
    servo.write(angulo);
    anguloServo = angulo;
    servoMovido = millis();
    ultimaActividadMotor = millis();
  } else if (servoConectado && millis() - servoMovido > 800) {
    servo.detach();
    servoConectado = false;
  }
}

// ---------------- INTERNET ----------------
// Se llama cada 10 s: reconecta solo si se cae el WiFi
void revisarWiFi(bool forzar) {
  unsigned long ahora = millis();
  if (WiFi.status() == WL_CONNECTED) return;
  if (!forzar && ahora - ultimoWifi < 5000) return;
  ultimoWifi = ahora;

  Serial.println("WiFi caido, reconectando...");

  // 1) intenta el hotspot del celular
  WiFi.begin(WIFI_NOMBRE, WIFI_CLAVE);
  for (int i = 0; i < 12 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    // 2) intenta la red compartida (USB tethering u otro compartir de Internet)
    WiFi.begin(USB_NOMBRE, USB_CLAVE);
    for (int i = 0; i < 12 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Conectado a "); Serial.print(WiFi.SSID());
    Serial.print(" IP "); Serial.println(WiFi.localIP());
    configTime(-5 * 3600, 0, "pool.ntp.org", "time.google.com");   // hora Colombia
  } else {
    Serial.println("Sin internet. Sigo controlando el tanque igual.");
  }
}

void enviarThingSpeak(float nivel, bool fuga, bool sonido, bool alarma) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=" + String(THINGSPEAK_KEY);
  url += "&field1=" + String(nivel, 1);       // Nivel %
  url += "&field2=" + String(bombaOn ? 1 : 0);  // Bomba
  url += "&field3=" + String(fuga ? 1 : 0);     // Fuga
  url += "&field4=" + String(sonido ? 1 : 0);   // Agua cayendo
  url += "&field5=" + String(temperatura, 1);   // Temperatura
  url += "&field6=" + String(alarma ? 1 : 0);   // Alarma
  http.begin(url);
  int codigo = http.GET();
  http.end();
  Serial.print("ThingSpeak: ");
  if (codigo == 200) {
    Serial.println("enviado");
  } else {
    Serial.print("error "); Serial.println(codigo);
  }
}

void enviarLocal(float nivel, bool fuga, bool sonido, bool alarma,
                 float distancia, int aguaCrudo, int perilla, int nivelMaximo,
                 bool valvulaCerrada) {
  if (!USAR_SERVIDOR_LOCAL) return;
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = String(SERVIDOR_LOCAL) + "?nivel=" + String(nivel, 1) +
               "&bomba=" + String(bombaOn ? 1 : 0) +
               "&fuga=" + String(fuga ? 1 : 0) +
               "&sonido=" + String(sonido ? 1 : 0) +
               "&temp=" + String(temperatura, 1) +
               "&alarma=" + String(alarma ? 1 : 0) +
               "&distancia=" + String(distancia, 1) +
               "&agua=" + String(aguaCrudo) +
               "&sonido_crudo=" + String(sonido ? 1 : 0) +
               "&perilla=" + String(perilla) +
               "&maximo=" + String(nivelMaximo) +
               "&valvula=" + String(valvulaCerrada ? 1 : 0) +
               "&origen=esp32";
  http.begin(url);
  http.setTimeout(3000);
  int codigo = http.GET();
  http.end();
  if (codigo != 200) {
    Serial.print("Servidor local: error "); Serial.println(codigo);
  }
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(9600);

  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_SONIDO, INPUT);
  pinMode(PIN_RELE, OUTPUT);
  pinMode(PIN_ROJO, OUTPUT);
  pinMode(PIN_AMARILLO, OUTPUT);
  pinMode(PIN_VERDE, OUTPUT);

  ponerBomba(false);
  moverServo(SERVO_CERRADO);
  motor.setSpeed(6);
  ultimaActividadMotor = millis();
  ultimoApagadoBomba = millis() - PAUSA_TRAS_APAGAR;

#if USAR_TEMPERATURA
  sensorTemp.begin();
  sensorTemp.setResolution(12);
  sensorTemp.setWaitForConversion(false);
  sensorTemp.setCheckForConversion(false);

  // Busca el sensor: si no aparece, avisa y sigue funcionando sin temperatura
  sensorTemp.requestTemperatures();
  float prueba = sensorTemp.getTempCByIndex(0);
  if (prueba == DEVICE_DISCONNECTED_C) {
    Serial.println("DS18B20 NO detectado. Revisa: VCC a 3.3V, GND, DAT a D33, y resistencia de 4.7k entre DAT y 3.3V.");
    tempLista = false;
  } else {
    tempLista = true;
    Serial.print("DS18B20 listo. Temperatura: "); Serial.print(prueba, 1); Serial.println(" C");
  }
#endif

  // Prueba de luces al iniciar
  semaforo(1, 0, 0); delay(300);
  semaforo(0, 1, 0); delay(300);
  semaforo(0, 0, 1); delay(300);
  semaforo(0, 0, 0);

  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  ultimoWifi = millis() - 10000;
  revisarWiFi(true);

  Serial.println("Sistema listo. La aguja debe estar en 0% al encender.");
}

// ---------------- LOOP ----------------
void loop() {
  unsigned long ahora = millis();

  // 1. LEER SENSORES
  bool sonido = digitalRead(PIN_SONIDO) == HIGH;
  if (sonido) ultimoSonido = ahora;
  if (sonido) sonidoVisto = true;

  float nivel = medirNivel();
  bool errorSensor = (nivel < 0);

  int perilla = map(analogRead(PIN_PERILLA), 0, 4095, 0, 100);
  bool modoParada = (perilla < 10);   // perilla casi en cero = valvula cerrada
  int nivelMaximo = map(constrain(perilla, 10, 100), 10, 100, 50, 95);

  int aguaCrudo = analogRead(PIN_AGUA);
  bool fuga = aguaCrudo > UMBRAL_FUGA;

#if USAR_TEMPERATURA
  // Pide la temperatura cada 3 s sin detener el programa
  if (tempLista && ahora - ultimaTemp > 3000) {
    sensorTemp.requestTemperatures();
    float t = sensorTemp.getTempCByIndex(0);
    if (t > -50.0 && t < 100.0) {
      temperatura = t;
      ultimoErrorTemp = 0;
    } else {
      // Sensor desconectado o cable suelto: intenta reconectarlo
      ultimoErrorTemp = ahora;
      if (ahora - ultimoReintentoTemp > 5000) {
        ultimoReintentoTemp = ahora;
        sensorTemp.begin();
        Serial.println("DS18B20: lectura invalida, reintentando...");
      }
    }
    ultimaTemp = ahora;
  }
#endif
  bool tempAlta = USAR_TEMPERATURA && temperatura > TEMP_ALTA;

  // 2. REVISAR FALLAS
  // Solo se revisa el sonido despues de un margen de llenado
  if (BLOQUEAR_SIN_SONIDO && bombaOn &&
      ahora - inicioBomba > TIEMPO_LLENADO &&
      ahora - ultimoSonido > TIEMPO_SIN_SONIDO) {
    fallaSuministro = true;
    momentoFalla = ahora;
    Serial.println("FALLA: la bomba lleva rato prendida y no se escucha agua.");
  }
  if (fallaSuministro && ahora - momentoFalla > ESPERA_REINTENTO) {
    fallaSuministro = false;   // vuelve a intentar
  }

  bool alarma = fuga || fallaSuministro || errorSensor || tempAlta;

  // 3. DECIDIR (control ON/OFF con histeresis)
  // Valvula simulada: cerrada en modo parada o si hay fuga
  bool valvulaCerrada = modoParada || fuga;

  // Arranque suave: para prender la bomba el servo y el motor deben estar quietos
  bool quietoServo = !servoConectado || (ahora - servoMovido > 500);
  bool quietoMotor = (ahora - ultimaActividadMotor > ESPERA_ANTES_BOMBA);
  bool descansoOk = (ahora - ultimoApagadoBomba > PAUSA_TRAS_APAGAR);

  // LÓGICA DE CONTROL CON PROTECCIONES
  if (valvulaCerrada || fallaSuministro || errorSensor) {
    // EMERGENCIA: Cierra válvula y apaga bomba inmediatamente
    ponerBomba(false);
  }
  else if (bombaOn && nivel >= nivelMaximo) {
    // Tanque lleno: Apaga la bomba
    ponerBomba(false);
  }
  else if (!bombaOn && nivel < NIVEL_MINIMO && quietoServo && quietoMotor && descansoOk) {
    // Tanque bajo y todo quieto: Prende la bomba (con protección de debounce)
    ponerBomba(true);
  }

  // Si la bomba está prendida pero no sube nivel en 2 minutos = problema
  if (bombaOn && ahora - inicioBomba > 120000 && nivel < 10) {
    Serial.println("ADVERTENCIA: Bomba prendida pero nivel sigue bajo. Revisá manguera/bomba");
    ponerBomba(false);  // Apaga por seguridad
  }

  // El servo muestra la posicion de la valvula
  moverServo(valvulaCerrada ? SERVO_CERRADO : SERVO_ABIERTO);

  // 4. ACTUAR: semaforo, buzzer y aguja
  bool parpadeo = (ahora / 500) % 2;
  if (alarma) {
    semaforo(parpadeo, 0, 0);
    if (parpadeo) tone(PIN_BUZZER, 2700); else noTone(PIN_BUZZER);
  } else {
    noTone(PIN_BUZZER);
    if (bombaOn)          semaforo(0, 1, 0);          // llenando
    else if (modoParada)  semaforo(0, parpadeo, 0);   // valvula cerrada
    else                  semaforo(0, 0, 1);          // normal
  }

  if (!errorSensor) moverAguja(nivel);

  // 5. MOSTRAR EN EL MONITOR SERIE
  if (ahora - ultimoPrint > 1000) {
    ultimoPrint = ahora;
    Serial.print("Nivel: ");      Serial.print(errorSensor ? -1 : nivel, 0);
    Serial.print("% | Max: ");    Serial.print(nivelMaximo);
    Serial.print("% | Bomba: ");  Serial.print(bombaOn ? "ON" : "OFF");
    Serial.print(" | Fuga: ");    Serial.print(fuga ? "SI" : "no");
    Serial.print(" | Sonido: ");  Serial.print(sonido ? "SI" : "no");
    if (USAR_TEMPERATURA) { Serial.print(" | Temp: "); Serial.print(temperatura, 1); }
    Serial.print(valvulaCerrada ? " | VALVULA CERRADA" : " | Valvula abierta");
    if (fallaSuministro)  Serial.print(" | FALLA SUMINISTRO");
    if (errorSensor)      Serial.print(" | ERROR SENSOR");
    Serial.println();
  }

  // 6. ENVIAR A INTERNET CADA 20 SEGUNDOS
  if (ahora - ultimoEnvio > 20000) {
    ultimoEnvio = ahora;
    enviarThingSpeak(errorSensor ? -1 : nivel, fuga, sonido, alarma);
    enviarLocal(errorSensor ? -1 : nivel, fuga, sonido, alarma,
                distanciaUltima, aguaCrudo, perilla, nivelMaximo, valvulaCerrada);
  }

  // 7. REVISAR WIFI CADA 10 SEGUNDOS (se reconecta solo)
  revisarWiFi(false);

  // Bien rapido: mientras antes se complete la lectura, antes se prende la bomba
  delay(15);
}
