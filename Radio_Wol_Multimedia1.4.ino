#define DEBUG_ESP_PORT Serial
#undef DEBUG_ESP_PORT
#include "Libreria.h"

AsyncWebServer webServer(81);
WiFiUDP udp;  // UDP object for Wake-on-LAN
Adafruit_NeoPixel strip = Adafruit_NeoPixel(NUM_LEDS, LED_PIN, LED_TYPE);

// Inicialización de variables

//Para la funcion ChekPower()

unsigned long tiempoDeteccion = 0; // Para medir el minuto
bool autoApagarEjecutado = false;  // Evita que ejecutarRutaApagar() se repita tras el primer disparo
bool apagarDesdeChekPower = false; // true = apagado viene de ChekPower, salta pulso RelePowerADIO
int Global_State_Pin5 = 0; // 0 = Amplificador apagado, 1 = Amplificador encendido
int estadoLogico = 2; // 0 = Apagado, 1 = Encendido
///////////////////////////////////////////////////////////////////////////


int contadooR = 0;
bool estadoDelLED = false;
bool EstadoDeseadoBluetooth = false;
bool EstadoDeseadoCine = false;
bool EstadoDeseadoVinilo = false;
bool EstadoDeseadoSintonizador = false;
bool EstadoDeseadoCast = false;
bool ActivaBluetooth = false;
bool ActivaCine = false;
bool ActivaVinilo = false;
bool ActivaSintonizador = false;
bool ActivaCast = false;
bool bluetoothPendiente = false;
bool cinePendiente = false;
bool castPendiente = false;
bool viniloPendiente = false;
bool sintonizadorPendiente = false;
bool evitarDeepSleep = false;

// Variables para manejo de delays con millis()
unsigned long bluetoothStepMillis = 0;
unsigned long cineStepMillis = 0;
unsigned long castStepMillis = 0;
unsigned long apagarStepMillis = 0;
unsigned long viniloStepMillis = 0;
unsigned long sintonizadorStepMillis = 0;
unsigned long bluetoothResetMillis = 0;
unsigned long cineResetMillis = 0;
unsigned long castResetMillis = 0;
unsigned long viniloResetMillis = 0;
unsigned long sintonizadorResetMillis = 0;
int bluetoothStep = 0;
int cineStep = 0;
int castStep = 0;
int apagarStep = 0;
int viniloStep = 0;
int sintonizadorStep = 0;
bool processingBluetooth = false;
bool processingCine = false;
bool processingCast = false;
bool processingApagar = false;
bool processingVinilo = false;
bool processingSintonizador = false;
bool wifiWasConnected = false;  // Variable para detectar cambios de estado WiFi
// Variables para peticiones HTTP diferidas
String pendingHTTPMac = "";
unsigned long pendingHTTPMillis = 0;
bool hasPendingHTTP = false;
//IPAddress local_IP(192, 168, 0, 8);
IPAddress local_IP(192, 168, 0, 8);
//IPAddress gateway(192, 168, 0, 1);
IPAddress gateway(192, 168, 0, 1);
IPAddress subnet(255, 255, 255, 0);
IPAddress primaryDNS(8, 8, 8, 8);   // DNS primario
IPAddress secondaryDNS(1, 0, 0, 1); // DNS secundario
int SiblueTooth = 0;          // 0: Modo Bluetooth inactivo
int SiCine = 0;               // 0: Modo Cine inactivo
int SiVinilo = 0;             // 0: Modo Vinilo inactivo
int SiSintonizador = 0;       // 0: Modo Sintonizador inactivo
int estado = 0;               // 0: Radio apagada
const char* modoActivo = "ninguno";
int Mod_Estado = 0;
// Variables para LED RGB
unsigned long ledApagadoStartMillis = 0;
unsigned long ledArcoirisMillis = 0;
bool ledApagadoActivo = false;
int ledHue = 0;
// Variable para el estado del switch Cine (false = Smart-TV, true = HiFi)
bool switchCineHiFi = false;

void setup()
{
  Serial.begin(115200);

  pinMode(RelePowerADIO, OUTPUT);
  pinMode(Rele_Modo, OUTPUT);
  pinMode(RelePowerAMpli, OUTPUT);
  pinMode(RelePowerAudioCine, OUTPUT);
  pinMode(ReleHi_FI, OUTPUT);
  pinMode(pinDigital, INPUT);  // D7 (GPIO13) - Lectura estado sistema para ChekPower

  digitalWrite(RelePowerADIO, HIGH);       // Iniciar apagado (HIGH = apagado, lógica invertida)
  digitalWrite(RelePowerAMpli, HIGH);      // Iniciar apagado (HIGH = apagado)
  Global_State_Pin5 = 0;
  digitalWrite(Rele_Modo, HIGH);           // Iniciar en reposo
  digitalWrite(RelePowerAudioCine, HIGH);  // Iniciar apagado (HIGH = apagado)
  digitalWrite(ReleHi_FI, LOW);            // Iniciar apagado (LOW = apagado)
  estadoDelLED = false;

  setupLED();

  WiFi.hostname("Media_2025");
  WiFi.mode(WIFI_STA);

  // Habilitar reconexión automática del ESP8266
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);

  // IP FIJA
  WiFi.config(local_IP, gateway, subnet, primaryDNS, secondaryDNS);
  debugPrint("Connecting to ");
  debugPrintln(STA_SSID);
  // comienza STA
  WiFi.begin(STA_SSID, STA_PASS);

  unsigned long startAttempt = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 10000)
  {
    debugPrint(".");
    delay(100);
    
  }

  if (WiFi.status() == WL_CONNECTED)
  {
    Prepara_Rutas();
    MDNS.begin("Equipo");
    MDNS.addService("http", "tcp", 81);
    setupOTA();
    setupAlexa();
    iniciarServidorTelnet();
    wifiWasConnected = true;
    debugPrintln("");
    debugPrintln("WiFi connected");
    debugPrintln("IP address: ");
    debugPrintln(WiFi.localIP().toString().c_str());
    debugPrintln("Servicios activos:");
    debugPrintln("OTA, MDNS, ALEXA, TELNET");
    delay(300);
  }
  else
  {
    wifiWasConnected = false;
    debugPrintln("Sin Poder Conectar");
  }

  // Seguridad: Apagar LED al finalizar setup
  strip.clear();
  strip.show();
  debugPrintln("LED apagado por seguridad");
}

// Función para reiniciar todos los servicios tras reconexión WiFi
void reiniciarServicios()
{
  webServer.end();
  Prepara_Rutas();
  MDNS.end();
  MDNS.begin("Equipo");
  MDNS.addService("http", "tcp", 81);
  setupOTA();
  setupAlexa();
}

// Función envoltorio que bloquea llamadas a ESP.deepSleep()
void prevenirDeepSleep(uint64_t tiempo)
{

}

void ChekPower() {
  // BLOQUEO TOTAL: No ejecutar mientras se procesa cualquier modo o secuencia
  // Si se activa un modo (Alexa/Server), se cancela cualquier countdown activo
  if (processingBluetooth || processingCine || processingCast ||
      processingApagar || processingVinilo || processingSintonizador ||
      bluetoothPendiente || cinePendiente || castPendiente ||
      viniloPendiente || sintonizadorPendiente) {
    // Cancelar countdown completamente - el usuario activó algo intencionalmente
    autoApagarEjecutado = true;  // Bloquear disparo hasta próxima transición real HIGH→LOW
    estadoLogico = 2;            // Estado neutro: forzar re-detección limpia al volver
    return;
  }

  // Solo ejecutamos la lectura cada 300 milisegundos
  static unsigned long ultimaLecturaEnergia = 0;
  if (millis() - ultimaLecturaEnergia < 300) {
    return;
  }
  ultimaLecturaEnergia = millis();

  // Lectura digital (D7/GPIO13): 0=BAJO (apagado), 1=ALTO (encendido)
  int lecturaDigital = digitalRead(pinDigital);

  // --- MÁQUINA DE ESTADOS: Detectar transiciones y actualizar estado ---
  if (lecturaDigital == HIGH) {  // Pin ALTO = Sistema ENCENDIDO
    if (estadoLogico != 1) {
      debugPrintln("[ChekPower] Sistema ENCENDIDO");
    }
    estadoLogico = 1;
    autoApagarEjecutado = true;  // No hay nada que apagar si D7 está HIGH
  }
  else if (lecturaDigital == LOW) {  // Pin BAJO = Sistema APAGADO
    if (estadoLogico == 1) {
      // Transición HIGH→LOW: Sistema acaba de apagarse externamente
      // SOLO iniciar countdown si el amplificador está encendido
      if (Global_State_Pin5 == 1) {
        tiempoDeteccion = millis();
        autoApagarEjecutado = false;
        debugPrintln("[ChekPower] Sistema APAGADO - Countdown 30s iniciado");
      }
    }
    estadoLogico = 0;
  }

  // APAGADO AUTOMÁTICO: Solo cuando:
  //   1. pinDigital == LOW (estadoLogico == 0)
  //   2. RelePowerAMpli == LOW (Global_State_Pin5 == 1) - amplificador encendido
  //   3. Han pasado >= 30 segundos desde la transición HIGH→LOW
  //   4. No se ha ejecutado ya (disparo único)
  if (estadoLogico == 0 && Global_State_Pin5 == 1 && !autoApagarEjecutado) {
    if (millis() - tiempoDeteccion >= 30000) {
      autoApagarEjecutado = true;
      apagarDesdeChekPower = true;  // Saltar pulso RelePowerADIO (ya está apagado)
      debugPrintln("[ChekPower] APAGADO AUTOMATICO - Sin senal D7 por 30s con amplificador activo");
      processingApagar = true;
      apagarStep = 0;
      modoActivo = "ninguno";
      bluetoothPendiente = false;
      cinePendiente = false;
      castPendiente = false;
      viniloPendiente = false;
      sintonizadorPendiente = false;
      bluetoothResetMillis = 0;
      cineResetMillis = 0;
      castResetMillis = 0;
      viniloResetMillis = 0;
      sintonizadorResetMillis = 0;
    }
  }
}

void loop()
{
  ChekPower();
  // Detectar cambios en el estado de conexión WiFi
  bool wifiCurrentlyConnected = (WiFi.status() == WL_CONNECTED);

  // Detectar reconexión WiFi (pasó de desconectado a conectado)
  if (wifiCurrentlyConnected && !wifiWasConnected)
  {
    reiniciarServicios();
  }

  // Actualizar estado anterior
  wifiWasConnected = wifiCurrentlyConnected;

  // Procesar OTA (solo si STA está conectado)
  if (wifiCurrentlyConnected)
  {
    ArduinoOTA.handle();
    // Manejar mDNS para mantener la detección de Alexa
    MDNS.update();

    // Manejar Alexa via MQTT (conexion/reconexion no bloqueante + estado)
    loopMQTTAlexa(millis());

    handleBluetooth();
    handleCine();
    handleCast();
    handleVinilo();
    handleSintonizador();
    handleLEDApagado();
    handleTelnet();

    // Procesar peticiones HTTP diferidas (100ms después de programarse)
    if (hasPendingHTTP && (millis() - pendingHTTPMillis >= 100)) {
      enviarPeticionApagarComputador(pendingHTTPMac);
      hasPendingHTTP = false;
      pendingHTTPMac = "";
    }
  }

  HandleMillis();
}

