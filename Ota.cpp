#include "Libreria.h"

void setupOTA() {
  ArduinoOTA.setHostname(OTA_HOSTNAME);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.setPort(8266);
  ArduinoOTA.onStart([]() {
    evitarDeepSleep = true;
  });
  ArduinoOTA.onEnd([]() {
    evitarDeepSleep = false;
  });
  ArduinoOTA.onError([](ota_error_t error) {
    evitarDeepSleep = false;
  });
  ArduinoOTA.begin();
}