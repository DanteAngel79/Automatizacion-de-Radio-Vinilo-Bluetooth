#include "Libreria.h"

WiFiServer telnetServer(23);  // Puerto 23 para telnet
WiFiClient telnetClient;
unsigned long ultimaLecturaTelnetMs = 0;
String bufferComandoTelnet = "";
bool modoMonitoreoActivo = false;
bool modoDebugActivo = false;  // Diferencia entre 'm' (monitoreo) y 'd' (debug)

// Funciones de debug: envían a Serial + Telnet (si conectado)
// Usan setNoDelay y verifican conexión para no bloquear los timings de relés
void debugPrint(const char* msg) {
  Serial.print(msg);
  if (telnetClient && telnetClient.connected()) {
    telnetClient.setNoDelay(true);
    telnetClient.print(msg);
  }
}

void debugPrintln(const char* msg) {
  Serial.println(msg);
  if (telnetClient && telnetClient.connected()) {
    telnetClient.setNoDelay(true);
    telnetClient.println(msg);
  }
}

void debugPrintln() {
  Serial.println();
  if (telnetClient && telnetClient.connected()) {
    telnetClient.setNoDelay(true);
    telnetClient.println();
  }
}

// Función auxiliar para mostrar voltaje digital (0V o 3.3V)
float leerVoltajeDigital() {
  int digital = digitalRead(13);  // D7 (GPIO13)
  return digital ? 3.3 : 0.0;
}

void iniciarServidorTelnet() {
  telnetServer.begin();
  debugPrintln("Servidor Telnet iniciado en puerto 23");
  debugPrintln("Pin Digital: D7 (GPIO13)");
  debugPrintln("Lectura: 0 (BAJO/0V) o 1 (ALTO/3.3V)");
  debugPrintln("Usa comando 'd' en telnet para monitoreo en tiempo real");
}

void mostrarMenuTelnet() {
  telnetClient.println("\n=== Servidor Telnet Debug - ChekPower Digital ===");
  telnetClient.println("Comandos disponibles:");
  telnetClient.println("  v      - Ver estado D7 (ALTO/BAJO)");
  telnetClient.println("  d      - Monitoreo D7 cada 200ms (presiona q)");
  telnetClient.println("  r      - Lectura instantanea D7");
  telnetClient.println("  m      - Monitoreo cada 1 seg (presiona q)");
  telnetClient.println("  q      - Detener monitoreo");
  telnetClient.println("  ?      - Ver estado actual");
  telnetClient.println("  h      - Ver este menu");
  telnetClient.println("================================================\n");
  telnetClient.print("telnet> ");
}

void procesarComandoTelnet(String comando) {
  comando.trim();
  comando.toLowerCase();

  if (comando.length() == 0) return;

  char cmd = comando[0];

  switch (cmd) {
    case 'r': {  // Leer estado actual de D7
      int digital = digitalRead(13);  // D7 (GPIO13)
      float voltaje = digital ? 3.3 : 0.0;

      telnetClient.println("\n--- Lectura Actual D7 (GPIO13) ---");
      telnetClient.print("Estado Digital: ");
      telnetClient.print(digital ? "ALTO (1)" : "BAJO (0)");
      telnetClient.print(" | Voltaje: ");
      telnetClient.print(voltaje, 1);
      telnetClient.println("V");
      telnetClient.print("Estado Lógico Sistema: ");
      telnetClient.println(estadoLogico ? "ENCENDIDO" : "APAGADO");
      telnetClient.println("--------------------\n");
      break;
    }

    case 'v': {  // Ver SOLO voltaje (digital: 0V o 3.3V)
      int digital = digitalRead(13);  // D7 (GPIO13)
      float voltaje = digital ? 3.3 : 0.0;

      telnetClient.print("D7 (GPIO13): ");
      telnetClient.print(digital ? "ALTO" : "BAJO");
      telnetClient.print(" | Voltaje: ");
      telnetClient.print(voltaje, 1);
      telnetClient.println("V");
      break;
    }

    case 'd': {  // DEBUG: Voltaje real en tiempo real (sin promediado)
      modoMonitoreoActivo = true;
      modoDebugActivo = true;  // Flag para modo debug
      telnetClient.println("\n=== DEBUG: VOLTAJE REAL EN TIEMPO REAL ===");
      telnetClient.println("Monitoreo cada 200ms (presiona 'q' para salir)");
      telnetClient.println("Timestamp (ms) | ADC Raw | Voltaje (V)");
      telnetClient.println("-------------------------------------");
      ultimaLecturaTelnetMs = millis();
      break;
    }

    case 'm': {  // Modo monitoreo
      modoMonitoreoActivo = true;
      telnetClient.println("Monitoreo iniciado (presiona 'q' para salir)");
      telnetClient.println("ADC  | Voltaje | Estado | Umbr.Act | Umbr.Sil | Comparación");
      telnetClient.println("----------------------------------------------------------------------");
      ultimaLecturaTelnetMs = millis();
      break;
    }

    case 'q': {  // Salir de monitoreo o debug
      modoMonitoreoActivo = false;
      modoDebugActivo = false;
      telnetClient.println("\nMonitoreo detenido");
      break;
    }

    case '?': {  // Estado actual
      int digital = digitalRead(13);
      float voltaje = digital ? 3.3 : 0.0;

      telnetClient.println("\n============ ESTADO ACTUAL ============");
      telnetClient.println("\n--- D7 (GPIO13) ---");
      telnetClient.print("Digital: ");
      telnetClient.print(digital ? "ALTO" : "BAJO");
      telnetClient.print(" | Voltaje: ");
      telnetClient.print(voltaje, 1);
      telnetClient.println("V");

      telnetClient.println("\n--- Sistema ---");
      telnetClient.print("Estado Lógico: ");
      telnetClient.println(estadoLogico ? "ENCENDIDO" : "APAGADO");
      telnetClient.print("Modo Activo: ");
      telnetClient.println(modoActivo);

      telnetClient.println("=====================================\n");
      break;
    }

    case 'h': {  // Help
      mostrarMenuTelnet();
      return;
    }

    default:
      telnetClient.println("Comando desconocido. Escribe 'h' para ayuda");
      break;
  }

  if (cmd != 'm') {
    telnetClient.print("telnet> ");
  }
}

void handleTelnet() {
  // Aceptar nuevas conexiones
  if (telnetServer.hasClient()) {
    if (!telnetClient || !telnetClient.connected()) {
      if (telnetClient) {
        telnetClient.stop();
      }
      telnetClient = telnetServer.available();
      bufferComandoTelnet = "";
      modoMonitoreoActivo = false;
      mostrarMenuTelnet();
    }
  }

  // Procesar datos recibidos
  if (telnetClient && telnetClient.connected()) {
    while (telnetClient.available()) {
      char c = telnetClient.read();

      if (c == '\r' || c == '\n') {
        if (bufferComandoTelnet.length() > 0) {
          telnetClient.println();  // Nueva línea solo si hay comando
          procesarComandoTelnet(bufferComandoTelnet);
          bufferComandoTelnet = "";
          if (!modoMonitoreoActivo) {
            telnetClient.print("telnet> ");
          }
        }
      } else if (c >= 32 && c <= 126) {
        bufferComandoTelnet += c;
      } else if (c == 127 || c == 8) {  // Backspace
        if (bufferComandoTelnet.length() > 0) {
          bufferComandoTelnet.remove(bufferComandoTelnet.length() - 1);
        }
      }
    }
  }

  // Monitoreo: MODO DEBUG (lectura digital cada 200ms)
  unsigned long ahora = millis();

  if (modoDebugActivo && telnetClient && telnetClient.connected() &&
      ahora - ultimaLecturaTelnetMs >= 200) {
    ultimaLecturaTelnetMs = ahora;

    // Lectura digital
    int digital = digitalRead(13);  // D7 (GPIO13)
    float voltaje = digital ? 3.3 : 0.0;

    // Mostrar con timestamp
    telnetClient.print(ahora);
    telnetClient.print("ms | D7: ");
    telnetClient.print(digital ? "ALTO" : "BAJO");
    telnetClient.print(" | ");
    telnetClient.print(voltaje, 1);
    telnetClient.println("V");
  }

  // Monitoreo: MODO NORMAL (cada 1 segundo - digital)
  if (modoMonitoreoActivo && !modoDebugActivo && telnetClient && telnetClient.connected() &&
      ahora - ultimaLecturaTelnetMs >= 1000) {
    ultimaLecturaTelnetMs = ahora;

    // Lectura digital
    int digital = digitalRead(13);  // D7 (GPIO13)
    float voltaje = digital ? 3.3 : 0.0;

    // Mostrar lectura formateada
    telnetClient.print("D7: ");
    telnetClient.print(digital ? "ALTO" : "BAJO");
    telnetClient.print(" | V: ");
    telnetClient.print(voltaje, 1);
    telnetClient.print("V | Estado: ");
    telnetClient.println(estadoLogico ? "ENCENDIDO" : "APAGADO");
  }
}
