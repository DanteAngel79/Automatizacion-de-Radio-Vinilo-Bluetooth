#include "Libreria.h"

void setupLED() {
  strip.begin();
  strip.setBrightness(LED_BRIGHTNESS);  // Establecer brillo al 80%
  strip.clear();
  strip.show();  // Inicializa todos los píxeles apagados
}

void setLEDColor(uint32_t color) {
  for(int i=0; i<NUM_LEDS; i++) {  // Usar constante para optimizar
    strip.setPixelColor(i, color);
  }
  strip.show();
}

// Función auxiliar para generar colores del arcoíris (optimizada para bajo consumo)
uint32_t Wheel(byte WheelPos) {
  WheelPos = 255 - WheelPos;
  if(WheelPos < 85) {
    // Reducir intensidad para menor consumo
    return strip.Color((255 - WheelPos * 3) >> 1, 0, (WheelPos * 3) >> 1);
  }
  if(WheelPos < 170) {
    WheelPos -= 85;
    return strip.Color(0, (WheelPos * 3) >> 1, (255 - WheelPos * 3) >> 1);
  }
  WheelPos -= 170;
  return strip.Color((WheelPos * 3) >> 1, (255 - WheelPos * 3) >> 1, 0);
}

void handleLEDApagado() {
  unsigned long currentMillis = millis();

  // Si el efecto de apagado está activo
  if (ledApagadoActivo) {
    // Verificar si han pasado 5 minutos
    if (currentMillis - ledApagadoStartMillis >= tiempoApagadoLED) {
      // Apagar el LED completamente
      strip.clear();
      strip.show();
      ledApagadoActivo = false;
      debugPrintln("LED apagado");
    } else {
      // Efecto arcoíris optimizado
      if (currentMillis - ledArcoirisMillis >= intervaloLEDArcoiris) {
        ledArcoirisMillis = currentMillis;

        // Reducir cálculos usando menos LEDs
        for(int i=0; i<NUM_LEDS; i++) {
          strip.setPixelColor(i, Wheel(((i * 256 / NUM_LEDS) + ledHue) & 255));
        }
        strip.show();

        // Incrementar más lento para suavizar el efecto y reducir actualizaciones
        ledHue += 2;
        if(ledHue >= 256) {
          ledHue = 0;
        }
      }
    }
  }
}
