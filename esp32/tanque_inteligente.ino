// TANQUE DE AGUA INTELIGENTE - ESP32
// Curso de Automatizacion y Control de Procesos

#include <WiFi.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <Stepper.h>

// ===== CONFIGURACION =====
#define USAR_TEMPERATURA 1

const char* WIFI_NOMBRE    = "QaQs";
const char* WIFI_CLAVE     = "VCSiuG1T@12345678";
const char* THINGSPEAK_KEY = "9USO9TH7V9YKSEZS";

const char* USB_NOMBRE     = "QaQs";
const char* USB_CLAVE      = "VCSiuG1T@12345678";

float DIST_VACIO = 15.0;
float DIST_LLENO = 5.0;

const int NIVEL_MINIMO = 20;
const int UMBRAL_FUGA  = 500;
const unsigned long TIEMPO_LLENADO    = 20000;
const unsigned long TIEMPO_SIN_SONIDO = 25000;
const unsigned long ESPERA_REINTENTO  = 15000;
const float TEMP_ALTA  = 35.0;

const int SERVO_CERRADO = 170;
const int SERVO_ABIERTO = 90;

const bool USAR_SERVIDOR_LOCAL = true;
const char* SERVIDOR_LOCAL = "http://192.168.1.7:5000/datos";

const bool BLOQUEAR_SIN_SONIDO = false;
const bool RELE_ACTIVO_HIGH = true;

// PROTECCION RELE: evita cambios muy rapidos que lo danien
const unsigned long DEBOUNCE_RELE = 500;
unsigned long ultimoCambioRele = 0;

// TIMEOUT BOMBA: evita que funcione mas de 5 minutos sin parar
const unsigned long TIMEOUT_BOMBA = 300000;

const unsigned long ESPERA_ANTES_BOMBA = 1500;
const unsigned long PAUSA_TRAS_APAGAR  = 4000;

// ===== PINES =====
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

const int PINES_MOTOR[4] = {19, 23, 4, 17};
const int PASOS_VUELTA = 2048;
const int PASOS_ESCALA = 1024;
Stepper motor(PASOS_VUELTA, 19, 4, 23, 17);

#if USAR_TEMPERATURA
#include <OneWire.h>
#include <DallasTemperature.h>
OneWire oneWire(PIN_TEMP);
DallasTemperature sensorTemp(&oneWire);
bool tempLista = false;
#endif

Servo servo;

// ===== VARIABLES =====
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
unsigned long ultimoReintentoTemp = 0;
bool sonidoVisto = false;
int posAguja = 0;
float temperatura = 0;
int anguloServo = -1;
unsigned long servoMovido = 0;
bool servoConectado = false;

// ===== FUNCIONES =====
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

  // PROTECCION: No permitir cambios muy rapidos (debounce)
  if (on != bombaOn && ahora - ultimoCambioRele < DEBOUNCE_RELE) {
    return;
  }

  // PROTECCION: Timeout maximo
  if (on && ahora - inicioBomba > TIMEOUT_BOMBA) {
    Serial.println("TIMEOUT: Bomba lleva > 5 min, apagando");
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

  if (on == bombaOn) return;

  bombaOn = on;
  ultimoCambioRele = ahora;

  // Logica correcta del rele
  bool pinValue = (on == RELE_ACTIVO_HIGH) ? HIGH : LOW;
  digitalWrite(PIN_RELE, pinValue);

  Serial.print("RELE: ");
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
  for (int i = 0; i < 4; i++) digitalWrite(PINES_MOTOR[i], LOW);
}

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

void revisarWiFi(bool forzar) {
  unsigned long ahora = millis();
  if (WiFi.status() == WL_CONNECTED) return;
  if (!forzar && ahora - ultimoWifi < 5000) return;
  ultimoWifi = ahora;

  Serial.println("WiFi caido, reconectando...");

  WiFi.begin(WIFI_NOMBRE, WIFI_CLAVE);
  for (int i = 0; i < 12 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.begin(USB_NOMBRE, USB_CLAVE);
    for (int i = 0; i < 12 && WiFi.status() != WL_CONNECTED; i++) delay(250);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("Conectado a "); Serial.print(WiFi.SSID());
    Serial.print(" IP "); Serial.println(WiFi.localIP());
    configTime(-5 * 3600, 0, "pool.ntp.org", "time.google.com");
  } else {
    Serial.println("Sin internet. Sigo controlando el tanque igual.");
  }
}

void enviarThingSpeak(float nivel, bool fuga, bool sonido, bool alarma) {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  String url = "http://api.thingspeak.com/update?api_key=" + String(THINGSPEAK_KEY);
  url += "&field1=" + String(nivel, 1);
  url += "&field2=" + String(bombaOn ? 1 : 0);
  url += "&field3=" + String(fuga ? 1 : 0);
  url += "&field4=" + String(sonido ? 1 : 0);
  url += "&field5=" + String(temperatura, 1);
  url += "&field6=" + String(alarma ? 1 : 0);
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

  sensorTemp.requestTemperatures();
  float prueba = sensorTemp.getTempCByIndex(0);
  if (prueba == DEVICE_DISCONNECTED_C) {
    Serial.println("DS18B20 NO detectado. Revisa VCC, GND, DAT y resistencia de 4.7k");
    tempLista = false;
  } else {
    tempLista = true;
    Serial.print("DS18B20 listo. Temperatura: "); Serial.print(prueba, 1); Serial.println(" C");
  }
#endif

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

void loop() {
  unsigned long ahora = millis();

  // 1. LEER SENSORES
  bool sonido = digitalRead(PIN_SONIDO) == HIGH;
  if (sonido) ultimoSonido = ahora;
  if (sonido) sonidoVisto = true;

  float nivel = medirNivel();
  bool errorSensor = (nivel < 0);

  int perilla = map(analogRead(PIN_PERILLA), 0, 4095, 0, 100);
  bool modoParada = (perilla < 10);
  int nivelMaximo = map(constrain(perilla, 10, 100), 10, 100, 50, 95);

  int aguaCrudo = analogRead(PIN_AGUA);
  bool fuga = aguaCrudo > UMBRAL_FUGA;

#if USAR_TEMPERATURA
  if (tempLista && ahora - ultimaTemp > 3000) {
    sensorTemp.requestTemperatures();
    float t = sensorTemp.getTempCByIndex(0);
    if (t > -50.0 && t < 100.0) {
      temperatura = t;
    } else {
      ultimoReintentoTemp = ahora;
      sensorTemp.begin();
      Serial.println("DS18B20: lectura invalida, reintentando...");
    }
    ultimaTemp = ahora;
  }
#endif
  bool tempAlta = USAR_TEMPERATURA && temperatura > TEMP_ALTA;

  // 2. REVISAR FALLAS
  if (BLOQUEAR_SIN_SONIDO && bombaOn &&
      ahora - inicioBomba > TIEMPO_LLENADO &&
      ahora - ultimoSonido > TIEMPO_SIN_SONIDO) {
    fallaSuministro = true;
    momentoFalla = ahora;
    Serial.println("FALLA: la bomba lleva rato prendida y no se escucha agua.");
  }
  if (fallaSuministro && ahora - momentoFalla > ESPERA_REINTENTO) {
    fallaSuministro = false;
  }

  bool alarma = fuga || fallaSuministro || errorSensor || tempAlta;

  // 3. DECIDIR
  bool valvulaCerrada = modoParada || fuga;

  bool quietoServo = !servoConectado || (ahora - servoMovido > 500);
  bool quietoMotor = (ahora - ultimaActividadMotor > ESPERA_ANTES_BOMBA);
  bool descansoOk = (ahora - ultimoApagadoBomba > PAUSA_TRAS_APAGAR);

  // LOGICA DE CONTROL CON PROTECCIONES
  if (valvulaCerrada || fallaSuministro || errorSensor) {
    ponerBomba(false);
  }
  else if (bombaOn && nivel >= nivelMaximo) {
    ponerBomba(false);
  }
  else if (!bombaOn && nivel < NIVEL_MINIMO && quietoServo && quietoMotor && descansoOk) {
    ponerBomba(true);
  }

  // Si la bomba esta prendida pero no sube nivel en 2 minutos = problema
  if (bombaOn && ahora - inicioBomba > 120000 && nivel < 10) {
    Serial.println("ADVERTENCIA: Bomba prendida pero nivel sigue bajo");
    ponerBomba(false);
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
    if (bombaOn)          semaforo(0, 1, 0);
    else if (modoParada)  semaforo(0, parpadeo, 0);
    else                  semaforo(0, 0, 1);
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

  // 7. REVISAR WIFI CADA 10 SEGUNDOS
  revisarWiFi(false);

  delay(15);
}
