#include "Libreria.h"

// =====================================================================
//  Integracion Alexa via MQTT + TecnomaticoSkill
//  Migrado desde emulacion local WeMoSwitch (ver Upgrade_Mqqt.md).
//
//  - El Lambda publica comandos en  alexa/cmd/<endpointId>  (ON|OFF|STATE)
//  - El ESP responde con estado retenido en  alexa/state/<endpointId>
//  - endpointId estable, no reutilizar ni renombrar tras exponer a Alexa
// =====================================================================

// Cliente TLS dedicado para el broker (HiveMQ Cloud, puerto 8883).
// Reutiliza un unico cliente MQTT por firmware (regla de memoria del ESP).
static WiFiClientSecure espClientSecure;
PubSubClient mqttClient(espClientSecure);  // definicion del extern de Libreria.h

// Control de reconexion no bloqueante
static unsigned long lastMQTTAttempt = 0;

// Detecta cambios de modo para publicar estado solo cuando cambia
static const char *prevModoActivo = "";

// ---------------------------------------------------------------------
//  Aplica un comando de Alexa al modo correspondiente.
//  Replica la logica del antiguo alexaCallback() de WeMoSwitch: solo
//  levanta las banderas; la maquina de estados de Rutas_Async las procesa.
// ---------------------------------------------------------------------
static void aplicarComandoAlexa(const char *endpointId, bool state)
{
  // Si algo esta procesando, ignorar comandos (igual que antes)
  if (processingBluetooth || processingCine || processingCast ||
      processingApagar || processingVinilo || processingSintonizador) {
    return;
  }

  if (strcmp(endpointId, EP_CINE) == 0) {
    ActivaCine = true;
    EstadoDeseadoCine = state;
  } else if (strcmp(endpointId, EP_STREAMING) == 0) {
    ActivaCast = true;
    EstadoDeseadoCast = state;
  } else if (strcmp(endpointId, EP_AUDIO) == 0) {
    ActivaBluetooth = true;
    EstadoDeseadoBluetooth = state;
  } else if (strcmp(endpointId, EP_VINILO) == 0) {
    ActivaVinilo = true;
    EstadoDeseadoVinilo = state;
  } else if (strcmp(endpointId, EP_SINTONIZADOR) == 0) {
    ActivaSintonizador = true;
    EstadoDeseadoSintonizador = state;
  } else {
    // Comando desconocido: solo log, nunca reinicio ni bloqueo
    debugPrint("[MQTT] endpoint desconocido: ");
    debugPrintln(endpointId);
  }
}

// ---------------------------------------------------------------------
//  Publica un estado retenido para un endpoint.
//  Payload compacto: {"deviceId":"<id>","power":"ON|OFF","source":"esp"}
// ---------------------------------------------------------------------
static void publicarUnEstado(const char *endpointId, bool on)
{
  char topic[48];
  snprintf(topic, sizeof(topic), "alexa/state/%s", endpointId);

  char payload[96];
  snprintf(payload, sizeof(payload),
           "{\"deviceId\":\"%s\",\"power\":\"%s\",\"source\":\"esp\"}",
           endpointId, on ? "ON" : "OFF");

  mqttClient.publish(topic, payload, true);  // retain = true
}

// ---------------------------------------------------------------------
//  Publica el estado de los 5 modos segun modoActivo.
//  Cine y Streaming comparten la vista HTML, pero no el estado Alexa: usan
//  reles distintos y deben reportarse como endpoints independientes.
// ---------------------------------------------------------------------
void publicarEstadosAlexa()
{
  if (!mqttClient.connected()) {
    return;
  }

  publicarUnEstado(EP_CINE,         strcmp(modoActivo, "cine") == 0);
  publicarUnEstado(EP_STREAMING,    strcmp(modoActivo, "streaming") == 0);
  publicarUnEstado(EP_AUDIO,        strcmp(modoActivo, "bluetooth") == 0);
  publicarUnEstado(EP_VINILO,       strcmp(modoActivo, "vinilo") == 0);
  publicarUnEstado(EP_SINTONIZADOR, strcmp(modoActivo, "sintonizador") == 0);
}

// ---------------------------------------------------------------------
//  Callback de mensajes MQTT entrantes (alexa/cmd/<endpointId>).
// ---------------------------------------------------------------------
static void mqttCallback(char *topic, byte *payload, unsigned int length)
{
  // Derivar endpointId desde el ultimo segmento del topico
  const char *endpointId = strrchr(topic, '/');
  endpointId = endpointId ? endpointId + 1 : topic;

  // Copiar payload (PubSubClient no lo termina en nulo)
  char cmd[16];
  unsigned int n = length < sizeof(cmd) - 1 ? length : sizeof(cmd) - 1;
  for (unsigned int i = 0; i < n; i++) cmd[i] = (char)payload[i];
  cmd[n] = '\0';

  debugPrint("[MQTT] cmd ");
  debugPrint(endpointId);
  debugPrint(" -> ");
  debugPrintln(cmd);

  // STATE: responder con estado sin accionar hardware
  if (strcasecmp(cmd, "STATE") == 0) {
    publicarEstadosAlexa();
    return;
  }

  if (strcasecmp(cmd, "ON") == 0) {
    aplicarComandoAlexa(endpointId, true);
  } else if (strcasecmp(cmd, "OFF") == 0) {
    aplicarComandoAlexa(endpointId, false);
  } else {
    debugPrintln("[MQTT] payload no reconocido (ignorado)");
  }
}

// ---------------------------------------------------------------------
//  setupAlexa(): configura el cliente MQTT.  Mantiene el nombre para no
//  tocar setup() ni reiniciarServicios() en el .ino.  La conexion real
//  la maneja loopMQTTAlexa() de forma no bloqueante.
// ---------------------------------------------------------------------
void setupAlexa()
{
  espClientSecure.setInsecure();  // TLS sin validar cert (MQTT_TLS_INSECURE=true en Lambda)

  // Reducir los buffers TLS de BearSSL (default 16KB) via MFLN para liberar
  // heap.  Sin esto AsyncWebServer se queda sin memoria y devuelve respuestas
  // web corruptas (volcado de heap).  Mismo valor probado en Toyotomi_2025_Fauxmo.
  espClientSecure.setBufferSizes(1024, 512);

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
  mqttClient.setBufferSize(256);

  lastMQTTAttempt = 0;  // forzar primer intento inmediato
  prevModoActivo = "";  // forzar publicacion inicial de estados
}

// ---------------------------------------------------------------------
//  Conexion no bloqueante al broker.  Suscribe los 5 topicos de comando
//  (no se usa wildcard para no recibir el resto de dispositivos del hogar).
// ---------------------------------------------------------------------
static void conectarMQTT(unsigned long now)
{
  if (now - lastMQTTAttempt < MQTT_RETRY_INTERVAL) {
    return;
  }
  lastMQTTAttempt = now;

  char clientId[20];
  sprintf(clientId, "Radio-%X", ESP.getChipId());

  if (mqttClient.connect(clientId, MQTT_USER, MQTT_PASS)) {
    debugPrintln("[MQTT] Conectado al broker");

    mqttClient.subscribe("alexa/cmd/" EP_CINE);
    mqttClient.subscribe("alexa/cmd/" EP_AUDIO);
    mqttClient.subscribe("alexa/cmd/" EP_VINILO);
    mqttClient.subscribe("alexa/cmd/" EP_SINTONIZADOR);
    mqttClient.subscribe("alexa/cmd/" EP_STREAMING);

    // Publicar todos los estados al (re)conectar para que el Lambda
    // pueda responder ReportState sin esperar al ESP en ese momento.
    publicarEstadosAlexa();
    prevModoActivo = modoActivo;
  } else {
    debugPrint("[MQTT] Fallo conexion, estado=");
    char st[8];
    sprintf(st, "%d", mqttClient.state());
    debugPrintln(st);
  }
}

// ---------------------------------------------------------------------
//  Bombeo principal de MQTT, llamado desde loop().
// ---------------------------------------------------------------------
void loopMQTTAlexa(unsigned long now)
{
  if (!mqttClient.connected()) {
    conectarMQTT(now);
    return;
  }

  mqttClient.loop();

  // Publicar estado solo cuando el modo cambia (evita trafico innecesario)
  if (strcmp(modoActivo, prevModoActivo) != 0) {
    publicarEstadosAlexa();
    prevModoActivo = modoActivo;
  }
}
