# Automatización de Radio / Vinilo / Multimedia + Wake-on-LAN (ESP8266)

Centro de control domótico para un **sistema HiFi / multimedia** basado en **ESP8266**. Conmuta entre fuentes de audio/video mediante relés y enciende equipos remotos por red:

- 🎚️ **Modos de fuente**: Bluetooth, Cine (Smart-TV / HiFi), Vinilo (tornamesa), Sintonizador y Cast
- 💻 **Wake-on-LAN (WOL)**: encendido de PCs por la red mediante paquete mágico
- 🗣️ **Integración con Alexa** vía MQTT + TLS (`TecnomaticoSkill`)
- 🌐 **Interfaz web asíncrona** + **PWA** instalable (ver `pwa_DOMOTICA.zip`)
- 📡 **OTA**, **mDNS** y **Telnet** para depuración remota
- 💡 LED RGB de estado

## 🔌 Hardware

- ESP8266 (NodeMCU 1.0 / ESP-12E)
- Módulo de relés para conmutar fuentes/amplificador
- LED RGB (WS2812B / NeoPixel) de estado
- IP estática recomendada (por defecto `AQUI_TU_IP_LOCAL`)

## 📚 Librerías necesarias

- `ESP8266` board package
- `ESPAsyncWebServer` + `ESPAsyncTCP`
- `Adafruit NeoPixel`
- `PubSubClient` (MQTT)
- `NTPClient`
- `ArduinoOTA`, `ESP8266mDNS`, `ESP8266HTTPClient` (incluidas en el core)

## ⚙️ Configuración

Edita [`Libreria.h`](Libreria.h) y reemplaza los marcadores de WiFi, MQTT y OTA:

```cpp
#define STA_SSID   "AQUI_TU_RED"
#define STA_PASS   "AQUI_TU_PASSWORD_WIFI"
#define MQTT_HOST  "AQUI_TU_HOST_MQTT"
#define MQTT_USER  "AQUI_TU_USUARIO_MQTT"
#define MQTT_PASS  "AQUI_TU_PASSWORD_MQTT"
#define OTA_PASSWORD "AQUI_TU_PASSWORD_OTA"
```

Configura también las **MAC** de los PCs a despertar por WOL y los pines de relé según tu hardware.

## 🚀 Carga del firmware

1. Abre `Radio_Wol_Multimedia1.4.ino` en Arduino IDE (con todos los `.cpp`/`.h` en la misma carpeta).
2. Placa **NodeMCU 1.0 (ESP-12E)**, selecciona el puerto.
3. Compila y sube por USB; luego puedes actualizar por **OTA**.
4. La interfaz web queda en `http://<IP-del-ESP>:81`. La PWA está en `pwa_DOMOTICA.zip`.

## 📁 Estructura

| Archivo | Función |
|---|---|
| `Radio_Wol_Multimedia1.4.ino` | Lógica principal y máquina de estados de modos |
| `Rutas_Async.cpp` | Rutas del servidor web asíncrono |
| `HTML_SERVER.cpp` | Interfaz web |
| `Setuo_Alexa.cpp` | Integración Alexa (MQTT) |
| `Wol.cpp` | Wake-on-LAN |
| `Ota.cpp` | Actualización OTA |
| `Telnet_Debug.cpp` | Depuración por Telnet |
| `LED_Control.cpp` | LED RGB de estado |
| `pwa_DOMOTICA.zip` | App web progresiva (PWA) |
