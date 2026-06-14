#ifndef Libreria_h
#define Libreria_h

#include <Arduino.h>  // Es buena práctica incluir esto
#include <WiFiUdp.h>
#include <NTPClient.h>
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <ESPAsyncWebServer.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoOTA.h>
#include <ESP8266HTTPClient.h>
#include <string.h>
#include <strings.h>
#include <Adafruit_NeoPixel.h>

#define STA_SSID "AQUI_TU_RED"
#define STA_PASS "AQUI_TU_PASSWORD_WIFI"

// RELES
#define RelePowerADIO 4
#define Rele_Modo 2
#define RelePowerAMpli 5
#define RelePowerAudioCine 0
#define ReleHi_FI 14 //d5 REle Hifi
// FIN RELES

// ENTRADAS DIGITALES
#define pinDigital 13  // D7 (GPIO13) - Entrada Digital para ChekPower
// FIN ENTRADAS DIGITALES

// LED RGB
#define LED_PIN 12
#define NUM_LEDS 14
#define LED_BRIGHTNESS 204  // 80% de 255
#define LED_TYPE (NEO_GRB + NEO_KHZ800)  // WS2812B (más común)

// Definiciones Alexa (friendlyName mostrado en la app)
#define CINE "Modo Cine"
#define AUDIO "Modo Audio"
#define VINILO "Modo Vinilo"
#define SINTONIZADOR "Modo Sintonizador"
#define CAST "Modo Streaming"

// MQTT / TecnomaticoSkill - endpointId estables (minusculas, sin espacios)
// No cambiar despues de exponerlos a Alexa: crear otro id genera un dispositivo nuevo.
#define EP_CINE          "modo_cine"
#define EP_AUDIO         "modo_audio"
#define EP_VINILO        "modo_vinilo"
#define EP_SINTONIZADOR  "modo_sintonizador"
#define EP_STREAMING     "modo_streaming"

// Broker MQTT compartido del ecosistema TecnomaticoSkill (mismo broker que el Lambda)
#define MQTT_HOST   "AQUI_TU_HOST_MQTT"
#define MQTT_PORT   8883          // TLS
#define MQTT_USER   "AQUI_TU_USUARIO_MQTT"
#define MQTT_PASS   "AQUI_TU_PASSWORD_MQTT"
#define MQTT_RETRY_INTERVAL 5000  // ms entre reintentos de conexion
// Constantes de tiempo para secuencias
// Tiempos para Bluetooth
const unsigned long intervalo800 = 800;
const unsigned long intervalo290 = 290;
const unsigned long intervalo750 = 750;
const unsigned long intervalo250 = 250;
const unsigned long intervalo390 = 390;

// Para la funcion chekPower()
extern int Global_State_Pin5;
extern int estadoLogico; // 0 = Apagado, 1 = Encendido
extern unsigned long tiempoDeteccion;
extern bool autoApagarEjecutado;
extern bool apagarDesdeChekPower;


// Tiempos para Cine
const unsigned long intervaloCine1900 = 1900;
const unsigned long intervaloCine350 = 350;
const unsigned long intervaloCine550 = 550;
const unsigned long intervaloCine450 = 450;
const unsigned long intervaloCine650 = 650;

// Tiempos para Apagar
const unsigned long intervaloApagar1300 = 1300;
const unsigned long intervaloApagar250 = 350;
const unsigned long intervaloApagar1050 = 1050;

// Tiempos para Vinilo
const unsigned long intervaloVinilo600 = 600;

// Tiempos para LED
const unsigned long intervaloLEDArcoiris = 100;  // Velocidad del efecto arcoíris (optimizado para bajo consumo)
const unsigned long tiempoApagadoLED = 60000;  // 1 minuto en milisegundos

// Variables globales - usando extern para evitar múltiples definiciones
extern int contadooR;
extern int Mod_Estado;
extern int SiblueTooth;
extern int SiCine;
extern int SiVinilo;
extern int SiSintonizador;
extern int estado;
extern const char *modoActivo;
extern bool ActivaBluetooth;
extern bool ActivaCine;
extern bool ActivaVinilo;
extern bool ActivaSintonizador;
extern bool ActivaCast;
extern bool estadoDelLED;
extern bool EstadoDeseadoBluetooth;
extern bool EstadoDeseadoCine;
extern bool EstadoDeseadoVinilo;
extern bool EstadoDeseadoSintonizador;
extern bool EstadoDeseadoCast;
extern bool bluetoothPendiente;
extern bool viniloPendiente;
extern bool sintonizadorPendiente;

// Configuración OTA
#define OTA_HOSTNAME "Equipo"
#define OTA_PASSWORD "AQUI_TU_PASSWORD_OTA"

// Puto ASKEY
extern IPAddress local_IP;
extern IPAddress gateway;
extern IPAddress subnet;
extern IPAddress primaryDNS;    // DNS primario
extern IPAddress secondaryDNS;  // DNS secundario

extern bool evitarDeepSleep;





// Variables para manejo de delays con millis()
extern unsigned long bluetoothStepMillis;
extern unsigned long cineStepMillis;
extern unsigned long castStepMillis;
extern unsigned long apagarStepMillis;
extern unsigned long viniloStepMillis;
extern unsigned long sintonizadorStepMillis;
extern unsigned long bluetoothResetMillis;
extern unsigned long cineResetMillis;
extern unsigned long viniloResetMillis;
extern unsigned long sintonizadorResetMillis;
extern int bluetoothStep;
extern int cineStep;
extern int castStep;
extern int apagarStep;
extern int viniloStep;
extern int sintonizadorStep;
extern bool processingBluetooth;
extern bool processingCine;
extern bool processingCast;
extern bool processingApagar;
extern bool processingVinilo;
extern bool processingSintonizador;
extern bool cinePendiente;
extern bool castPendiente;
extern unsigned long castResetMillis;
extern bool viniloPendiente;
extern bool sintonizadorPendiente;
// Variable para el estado del switch Cine (false = Smart-TV, true = HiFi)
extern bool switchCineHiFi;
// Variables para LED RGB
extern unsigned long ledApagadoStartMillis;
extern unsigned long ledArcoirisMillis;
extern bool ledApagadoActivo;
extern int ledHue;
// Variables para peticiones HTTP diferidas
extern String pendingHTTPMac;
extern unsigned long pendingHTTPMillis;
extern bool hasPendingHTTP;

extern AsyncWebServer webServer;
extern PubSubClient mqttClient;
extern WiFiUDP udp;  // UDP object for Wake-on-LAN
extern Adafruit_NeoPixel strip;

// Declaraciones de funciones
void Prepara_Rutas();
String obtenerInterfaz();
void enviarPortal(AsyncWebServerRequest *request);
void setupOTA();
void setupAlexa();
void loopMQTTAlexa(unsigned long now);
void publicarEstadosAlexa();
void enviarWoL(String mac);
void enviarPeticionApagarComputador(String mac);
void ejecutarEnciendeAire();
void ejecutarApagaAire();
void HandleMillis();
void processBluetooth(unsigned long currentMillis);
void processCine(unsigned long currentMillis);
void processCast(unsigned long currentMillis);
void processApagar(unsigned long currentMillis);
void processVinilo(unsigned long currentMillis);
void processSintonizador(unsigned long currentMillis);
// Function declarations for webServer setup (these will be defined in implementation files)
void mostrarInterfazHTML(AsyncWebServerRequest *request, bool principal);
void RutaBluetooth(AsyncWebServerRequest *request);
void ejecutarActiva_Bluetooth();
void EnciendeSistema();
void SoloreleCine(AsyncWebServerRequest *request);
void SoloreleHiFi(AsyncWebServerRequest *request);
void ejecutarS_Cine();
void ejecutarS_HiFi();
void RutaCine(AsyncWebServerRequest *request);
void ejecutarActiva_Cine();
void RutaVinilo(AsyncWebServerRequest *request);
void ejecutarActiva_Vinilo();
void RutaSintonizador(AsyncWebServerRequest *request);
void ejecutarActiva_Sintonizador();
void RutaApagar(AsyncWebServerRequest *request);
void ejecutarRutaApagar();
void rutaWakeOnLan(AsyncWebServerRequest *request);
void rutaApagaComputador(AsyncWebServerRequest *request);
void handleBluetooth();
void handleCine();
void handleCast();
void handleVinilo();
void handleSintonizador();
void sendWOL(const IPAddress ip, const byte mac[]);
byte valFromChar(char c);
void macStringToBytes(const String mac, byte *bytes);
void enviarWoL(String mac);
void setupLED();
void setLEDColor(uint32_t color);
void handleLEDApagado();
uint32_t Wheel(byte WheelPos);
void iniciarServidorTelnet();
void handleTelnet();
void debugPrint(const char* msg);
void debugPrintln(const char* msg);
void debugPrintln();


 //////////////////////////////

#endif  // Cierra el bloque #ifndef