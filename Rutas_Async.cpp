
#include "Libreria.h"
void Prepara_Rutas() {
  webServer.on("/", [](AsyncWebServerRequest *request){mostrarInterfazHTML(request, true); });// Muestra la interfaz principal
  webServer.on("/domotica", [](AsyncWebServerRequest *request){mostrarInterfazHTML(request, false); });// Muestra la otra interfaz
  webServer.on("/ModoBluetooth", RutaBluetooth);
  webServer.on("/Smart-tv", SoloreleCine);
  webServer.on("/Hi_FI", SoloreleHiFi);
  webServer.on("/ModoCine", RutaCine);
  webServer.on("/ModoVinilo", RutaVinilo);
  webServer.on("/RadioFM", RutaSintonizador);
  webServer.on("/apagarRadio", RutaApagar);
  webServer.on("/encenderRadio", [](AsyncWebServerRequest *request){
    request->redirect("/");
  });
  webServer.on("/wol", rutaWakeOnLan);
  webServer.on("/apagaComputador", rutaApagaComputador);

  webServer.onNotFound([](AsyncWebServerRequest *request) {
    request->redirect("/");
  });

  webServer.begin();
}


void HandleMillis() {
  unsigned long currentMillis = millis();

  if (evitarDeepSleep) {
    return;
  }

  if (processingBluetooth) {
    processBluetooth(currentMillis);
  }

  if (processingCine) {
    processCine(currentMillis);
  }
  if (processingCast) {
    processCast(currentMillis);
  }

  if (processingApagar) {
    processApagar(currentMillis);
  }

  if (processingVinilo) {
    processVinilo(currentMillis);
  }

  if (processingSintonizador) {
    processSintonizador(currentMillis);
  }

  if (bluetoothPendiente && bluetoothResetMillis > 0) {
    if (currentMillis - bluetoothResetMillis >= 4000) {
      bluetoothPendiente = false;
      bluetoothResetMillis = 0;
      processingBluetooth = true;
      bluetoothStep = 0;
      modoActivo = "bluetooth";
    }
  }

  if (cinePendiente && cineResetMillis > 0) {
    if (currentMillis - cineResetMillis >= 4000) {
      cinePendiente = false;
      cineResetMillis = 0;
      processingCine = true;
      cineStep = 0;
      modoActivo = "cine";
    }
  }

  if (castPendiente && castResetMillis > 0) {
    if (currentMillis - castResetMillis >= 4000) {
      castPendiente = false;
      castResetMillis = 0;
      processingCast = true;
      castStep = 0;
      modoActivo = "streaming";
    }
  }

  if (viniloPendiente && viniloResetMillis > 0) {
    if (currentMillis - viniloResetMillis >= 4000) {
      viniloPendiente = false;
      viniloResetMillis = 0;
      processingVinilo = true;
      viniloStep = 0;
      modoActivo = "vinilo";
    }
  }

  if (sintonizadorPendiente && sintonizadorResetMillis > 0) {
    if (currentMillis - sintonizadorResetMillis >= 4000) {
      sintonizadorPendiente = false;
      sintonizadorResetMillis = 0;
      processingSintonizador = true;
      sintonizadorStep = 0;
      modoActivo = "sintonizador";
    }
  }
}

void processBluetooth(unsigned long currentMillis) {
  switch (bluetoothStep) {
    case 0: // Inicio - verificar si sistema ya está encendido
      if (Mod_Estado == 0) {
        EnciendeSistema();
        bluetoothStepMillis = currentMillis;
        bluetoothStep = 1;
      } else {
        bluetoothStep = 2; // Saltar encendido
      }
      break;
      
    case 1: // Esperar 800ms después de encender
      if (currentMillis - bluetoothStepMillis >= intervalo800) {
        bluetoothStep = 2;
      }
      break;
      
    case 2: // Iniciar ciclo de 7 pulsaciones
      bluetoothStepMillis = currentMillis;
      bluetoothStep = 3;
      contadooR = 0;
      break;
      
    case 3: // Pulso LOW
      digitalWrite(Rele_Modo, LOW);
      debugPrintln("Rele_Modo LOW");
      bluetoothStepMillis = currentMillis;
      bluetoothStep = 4;
      break;

    case 4: // Esperar 290ms
      if (currentMillis - bluetoothStepMillis >= intervalo290) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        bluetoothStepMillis = currentMillis;
        bluetoothStep = 5;
      }
      break;
      
    case 5: // Esperar delay variable
      {
        unsigned long delayTime = (contadooR == 6) ? intervalo750 : intervalo250;
        if (currentMillis - bluetoothStepMillis >= delayTime) {
          contadooR++;
          if (contadooR < 7) {
            bluetoothStep = 3; // Repetir ciclo
          } else {
            bluetoothStepMillis = currentMillis;
            bluetoothStep = 6;
            SiblueTooth = 1; // Mover aquí para que se ejecute una sola vez
          }
        }
      }
      break;
      
    case 6: // Esperar 250ms antes del pulso final
      if (currentMillis - bluetoothStepMillis >= intervalo250) {
        digitalWrite(Rele_Modo, LOW);
        debugPrintln("Rele_Modo LOW");
        bluetoothStepMillis = currentMillis;
        bluetoothStep = 7;
      }
      break;

    case 7: // Esperar 390ms
      if (currentMillis - bluetoothStepMillis >= intervalo390) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        debugPrintln("Bluetooth activado");
        setLEDColor(strip.Color(0, 0, 255)); // Azul
        ledApagadoActivo = false;
        processingBluetooth = false;
        bluetoothStep = 0;
      }
      break;
  }
}

void processCine(unsigned long currentMillis) {
  switch (cineStep) {
    case 0: // Verificar si necesita encender sistema
      if (Mod_Estado == 0) {
        EnciendeSistema();
        cineStepMillis = currentMillis;
        cineStep = 1;
      } else {
        cineStep = 2; // Saltar al modo cine
      }
      break;

    case 1: // Esperar 1900ms después de encender
      if (currentMillis - cineStepMillis >= intervaloCine1900) {
        cineStep = 2;
      }
      break;

    case 2: // Primera secuencia - LOW
      digitalWrite(Rele_Modo, LOW);
      debugPrintln("Rele_Modo LOW");
      cineStepMillis = currentMillis;
      cineStep = 3;
      break;

    case 3: // Esperar 350ms
      if (currentMillis - cineStepMillis >= intervaloCine350) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        cineStepMillis = currentMillis;
        cineStep = 4;
      }
      break;

    case 4: // Esperar 550ms
      if (currentMillis - cineStepMillis >= intervaloCine550) {
        digitalWrite(Rele_Modo, LOW);
        debugPrintln("Rele_Modo LOW");
        cineStepMillis = currentMillis;
        cineStep = 5;
      }
      break;

    case 5: // Esperar 450ms
      if (currentMillis - cineStepMillis >= intervaloCine450) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        cineStepMillis = currentMillis;
        cineStep = 6;
      }
      break;

    case 6: // Esperar 650ms final y activar relé de audio
      if (currentMillis - cineStepMillis >= intervaloCine650) {
        digitalWrite(RelePowerAudioCine, LOW);
        debugPrintln("RelePowerAudioCine LOW");
        debugPrintln("Cine activado");
        setLEDColor(strip.Color(255, 0, 0)); // Rojo
        ledApagadoActivo = false;
        processingCine = false;
        cineStep = 0;
        SiCine = 2;
        switchCineHiFi = false;
      }
      break;
  }
}

void processCast(unsigned long currentMillis) {
  switch (castStep) {
    case 0: // Verificar si necesita encender sistema
      if (Mod_Estado == 0) {
        EnciendeSistema();
        castStepMillis = currentMillis;
        castStep = 1;
      } else {
        castStep = 2; // Saltar al modo cast
      }
      break;

    case 1: // Esperar 1900ms después de encender
      if (currentMillis - castStepMillis >= intervaloCine1900) {
        castStep = 2;
      }
      break;

    case 2: // Primera secuencia - LOW
      digitalWrite(Rele_Modo, LOW);
      debugPrintln("Rele_Modo LOW");
      castStepMillis = currentMillis;
      castStep = 3;
      break;

    case 3: // Esperar 350ms
      if (currentMillis - castStepMillis >= intervaloCine350) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        castStepMillis = currentMillis;
        castStep = 4;
      }
      break;

    case 4: // Esperar 550ms
      if (currentMillis - castStepMillis >= intervaloCine550) {
        digitalWrite(Rele_Modo, LOW);
        debugPrintln("Rele_Modo LOW");
        castStepMillis = currentMillis;
        castStep = 5;
      }
      break;

    case 5: // Esperar 450ms
      if (currentMillis - castStepMillis >= intervaloCine450) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        castStepMillis = currentMillis;
        castStep = 6;
      }
      break;

    case 6: // Esperar 650ms final y activar relés
      if (currentMillis - castStepMillis >= intervaloCine650) {
        // Activar modo Cast: apagar Smart-TV, apagar AudioCine y encender HiFi
        digitalWrite(RelePowerADIO, HIGH);   // Apagar Smart-TV
        debugPrintln("Rele Smart-TV: APAGADO (HIGH)");
        digitalWrite(RelePowerAudioCine, HIGH);  // Apagar AudioCine (Cast usa HiFi)
        debugPrintln("RelePowerAudioCine: APAGADO (HIGH)");
        digitalWrite(ReleHi_FI, HIGH);        // Encender HiFi
        debugPrintln("Rele HiFi: ENCENDIDO (HIGH)");
        debugPrintln("Cast activado");
        setLEDColor(strip.Color(255, 165, 0)); // Naranja para Cast
        ledApagadoActivo = false;
        processingCast = false;
        castStep = 0;
        SiCine = 2;
        switchCineHiFi = true;  // Cast usa HiFi
      }
      break;
  }
}

void processApagar(unsigned long currentMillis) {
  switch (apagarStep) {
    case 0: // Apagar RelePowerAMpli
      digitalWrite(RelePowerAMpli, HIGH);
      debugPrintln("RelePowerAMpli Apagado");
      Global_State_Pin5 = 0;
      apagarStepMillis = currentMillis;
      // Si viene de ChekPower, saltar pulso RelePowerADIO (ya está apagado)
      if (apagarDesdeChekPower) {
        debugPrintln("[processApagar] Saltando pulso RelePowerADIO (ChekPower)");
        apagarStep = 3;  // Ir directo a limpieza final
      } else {
        apagarStep = 1;  // Ruta normal con pulso RelePowerADIO
      }
      break;

    case 1: // Esperar 1300ms (solo ruta normal)
      if (currentMillis - apagarStepMillis >= intervaloApagar1300) {
        digitalWrite(RelePowerADIO, LOW);  // Invertido: LOW = encendido
        debugPrintln("RelePowerADIO LOW");
        apagarStepMillis = currentMillis;
        apagarStep = 2;
      }
      break;

    case 2: // Esperar 250ms (solo ruta normal)
      if (currentMillis - apagarStepMillis >= intervaloApagar250) {
        digitalWrite(RelePowerADIO, HIGH);  // Invertido: HIGH = apagado
        debugPrintln("RelePowerADIO HIGH");
        apagarStepMillis = currentMillis;
        apagarStep = 3;
      }
      break;

    case 3: // Esperar 1050ms final
      if (currentMillis - apagarStepMillis >= intervaloApagar1050) {
        Mod_Estado = 0;
        estado = 0;
        estadoDelLED = false;
        modoActivo = "ninguno";
        processingApagar = false;
        apagarDesdeChekPower = false;  // Resetear bandera
        apagarStep = 0;
        digitalWrite(RelePowerAudioCine, HIGH);
        digitalWrite(ReleHi_FI, LOW);        // Apagar HiFi
        debugPrintln("RelePowerAudioCine HIGH");
        switchCineHiFi = false;
        debugPrintln("ReleHi_FI LOW (Apagado)");
        debugPrintln("Sistema apagado");
        // Iniciar efecto arcoíris del LED
        ledApagadoActivo = true;
        ledApagadoStartMillis = currentMillis;
        ledArcoirisMillis = currentMillis;
        ledHue = 0;
        debugPrintln("Efecto arcoiris LED iniciado - 5 minutos");
        if (bluetoothPendiente) {
          bluetoothResetMillis = currentMillis;
        }
        if (cinePendiente) {
          cineResetMillis = currentMillis;
        }
        if (castPendiente) {
          castResetMillis = currentMillis;
        }
        if (viniloPendiente) {
          viniloResetMillis = currentMillis;
        }
        if (sintonizadorPendiente) {
          sintonizadorResetMillis = currentMillis;
        }
        SiCine = 0;
        SiblueTooth = 0;
        SiVinilo = 0;
        SiSintonizador = 0;
      }
      break;
  }
}

void processVinilo(unsigned long currentMillis) {
  switch (viniloStep) {
    case 0: // Pulso LOW en RelePowerADIO
      digitalWrite(RelePowerADIO, LOW);
      debugPrintln("RelePowerADIO LOW");
      viniloStepMillis = currentMillis;
      viniloStep = 1;
      break;

    case 1: // Esperar 600ms
      if (currentMillis - viniloStepMillis >= intervaloVinilo600) {
        digitalWrite(RelePowerADIO, HIGH);
        debugPrintln("RelePowerADIO HIGH");
        viniloStepMillis = currentMillis;
        viniloStep = 2;
      }
      break;

    case 2: // Activar RelePowerAMpli
      digitalWrite(RelePowerAMpli, LOW);
      debugPrintln("RelePowerAMpli Encendido");
      debugPrintln("Vinilo activado");
      estadoDelLED = true;
      estado = 1;
      Mod_Estado = 1;
      setLEDColor(strip.Color(128, 0, 128)); // Púrpura/Morado
      ledApagadoActivo = false;
      processingVinilo = false;
      Global_State_Pin5 = 1;
      viniloStep = 0;
      SiVinilo = 1;
      break;
  }
}

void processSintonizador(unsigned long currentMillis) {
  switch (sintonizadorStep) {
    case 0: // Inicio - verificar si sistema ya está encendido
      if (Mod_Estado == 0) {
        EnciendeSistema();
        sintonizadorStepMillis = currentMillis;
        sintonizadorStep = 1;
      } else {
        sintonizadorStep = 2; // Saltar encendido
      }
      break;

    case 1: // Esperar 800ms después de encender
      if (currentMillis - sintonizadorStepMillis >= intervalo800) {
        sintonizadorStep = 2;
      }
      break;

    case 2: // Iniciar ciclo de 5 pulsaciones (dos menos que Bluetooth)
      sintonizadorStepMillis = currentMillis;
      sintonizadorStep = 3;
      contadooR = 0;
      break;

    case 3: // Pulso LOW
      digitalWrite(Rele_Modo, LOW);
      debugPrintln("Rele_Modo LOW");
      sintonizadorStepMillis = currentMillis;
      sintonizadorStep = 4;
      break;

    case 4: // Esperar 290ms
      if (currentMillis - sintonizadorStepMillis >= intervalo290) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        sintonizadorStepMillis = currentMillis;
        sintonizadorStep = 5;
      }
      break;

    case 5: // Esperar delay variable
      {
        unsigned long delayTime = (contadooR == 2) ? intervalo750 : intervalo250;
        if (currentMillis - sintonizadorStepMillis >= delayTime) {
          contadooR++;
          if (contadooR < 3) {  // 3 pulsaciones + 1 final = 4 total
            sintonizadorStep = 3; // Repetir ciclo
          } else {
            sintonizadorStepMillis = currentMillis;
            sintonizadorStep = 6;
          }
        }
      }
      break;

    case 6: // Esperar 250ms antes del pulso final
      if (currentMillis - sintonizadorStepMillis >= intervalo250) {
        digitalWrite(Rele_Modo, LOW);
        debugPrintln("Rele_Modo LOW");
        sintonizadorStepMillis = currentMillis;
        sintonizadorStep = 7;
      }
      break;

    case 7: // Esperar 390ms
      if (currentMillis - sintonizadorStepMillis >= intervalo390) {
        digitalWrite(Rele_Modo, HIGH);
        debugPrintln("Rele_Modo HIGH");
        debugPrintln("Sintonizador activado");
        setLEDColor(strip.Color(0, 255, 0)); // Verde
        ledApagadoActivo = false;
        processingSintonizador = false;
        sintonizadorStep = 0;
        SiSintonizador = 1;
      }
      break;
  }
}



void mostrarInterfazHTML(AsyncWebServerRequest *request, bool principal)
{
    if (principal) {
        request->send(200, "text/html; charset=utf-8", obtenerInterfaz());
    } else {
        enviarPortal(request);
    }
}

void RutaBluetooth(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Bluetooth durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }

    ejecutarActiva_Bluetooth();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Modo Bluetooth...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}

void ejecutarActiva_Bluetooth(){
  if (evitarDeepSleep) {
    return;
  }

  if ((SiblueTooth != 0 || SiCine != 0 || SiVinilo != 0 || SiSintonizador != 0) && !processingApagar) {
    processingApagar = true;
    apagarStep = 0;
    bluetoothPendiente = true;
    bluetoothResetMillis = 0;
    return;
  }

  if (!processingBluetooth && !bluetoothPendiente) {
    processingBluetooth = true;
    bluetoothStep = 0;
    modoActivo = "bluetooth";
  }
}

void EnciendeSistema(){
  estadoDelLED = true;
  estado = 1;
  digitalWrite(RelePowerADIO, LOW);
  debugPrintln("RelePowerADIO LOW");
  delayMicroseconds(150000);
  digitalWrite(RelePowerADIO, HIGH);
  debugPrintln("RelePowerADIO HIGH");
  digitalWrite(RelePowerAMpli, LOW);
  debugPrintln("RelePowerAMpli Encendido");
  debugPrintln("Sistema encendido");
  Mod_Estado = 1;
  Global_State_Pin5 = 1;
}

void SoloreleCine(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Cine durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }
    
    ejecutarS_Cine();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Modo Cine...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}


void SoloreleHiFi(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Cine durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }
    
    ejecutarS_HiFi();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Modo HiFi...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}
void RutaCine(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Cine durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }
    
    ejecutarActiva_Cine();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Modo Cine...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}

void RutaVinilo(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Vinilo durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }

    ejecutarActiva_Vinilo();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Modo Vinilo...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}

void ejecutarActiva_Vinilo(){
  if (evitarDeepSleep) {
    return;
  }

  if ((SiblueTooth != 0 || SiCine != 0 || SiVinilo != 0 || SiSintonizador != 0) && !processingApagar) {
    processingApagar = true;
    apagarStep = 0;
    viniloPendiente = true;
    viniloResetMillis = 0;
    return;
  }

  if (!processingVinilo && !viniloPendiente) {
    processingVinilo = true;
    viniloStep = 0;
    modoActivo = "vinilo";
  }
}

void RutaSintonizador(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede activar Radio FM durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }

    ejecutarActiva_Sintonizador();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Activando Radio FM...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}

void ejecutarActiva_Sintonizador(){
  if (evitarDeepSleep) {
    return;
  }

  if ((SiblueTooth != 0 || SiCine != 0 || SiVinilo != 0 || SiSintonizador != 0) && !processingApagar) {
    processingApagar = true;
    apagarStep = 0;
    sintonizadorPendiente = true;
    sintonizadorResetMillis = 0;
    return;
  }

  if (!processingSintonizador && !sintonizadorPendiente) {
    processingSintonizador = true;
    sintonizadorStep = 0;
    modoActivo = "sintonizador";
  }
}
void ejecutarS_Cine() {
  // Activar Smart-TV: apagar HiFi, encender AudioCine y encender Smart-TV
  digitalWrite(ReleHi_FI, LOW);       // Apagar HiFi
  debugPrintln("Rele HiFi: APAGADO (LOW)");

  digitalWrite(RelePowerAudioCine, LOW);  // Encender AudioCine
  debugPrintln("RelePowerAudioCine: ENCENDIDO (LOW)");

  digitalWrite(RelePowerADIO, LOW);    // Encender Smart-TV
  debugPrintln("Rele Smart-TV: ENCENDIDO (LOW)");

  switchCineHiFi = false;              // Guardar estado: Smart-TV activo
  modoActivo = "cine";
}

void ejecutarS_HiFi() {
  // Activar HiFi: apagar Smart-TV, apagar AudioCine y encender HiFi
  digitalWrite(RelePowerADIO, HIGH);   // Apagar Smart-TV
  debugPrintln("Rele Smart-TV: APAGADO (HIGH)");

  digitalWrite(RelePowerAudioCine, HIGH);  // Apagar AudioCine
  debugPrintln("RelePowerAudioCine: APAGADO (HIGH)");

  digitalWrite(ReleHi_FI, HIGH);        // Encender HiFi
  debugPrintln("Rele HiFi: ENCENDIDO (HIGH)");

  switchCineHiFi = true;               // Guardar estado: HiFi activo
  modoActivo = "streaming";
}

void ejecutarActiva_Cine(){
  if (evitarDeepSleep) {
    return;
  }

  if ((SiblueTooth != 0 || SiCine != 0 || SiVinilo != 0 || SiSintonizador != 0) && !processingApagar) {
    processingApagar = true;
    apagarStep = 0;
    cinePendiente = true;
    cineResetMillis = 0;
    return;
  }

  if (!processingCine && !cinePendiente) {
    processingCine = true;
    cineStep = 0;
    modoActivo = "cine";
  }
}

void ejecutarActiva_Cast(){
  if (evitarDeepSleep) {
    return;
  }

  if ((SiblueTooth != 0 || SiCine != 0 || SiVinilo != 0 || SiSintonizador != 0) && !processingApagar) {
    processingApagar = true;
    apagarStep = 0;
    castPendiente = true;
    castResetMillis = 0;
    return;
  }

  if (!processingCast && !castPendiente) {
    processingCast = true;
    castStep = 0;
    modoActivo = "streaming";
  }
}

void RutaApagar(AsyncWebServerRequest *request)
{
    if (evitarDeepSleep) {
        String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Operación OTA en curso...</h2><p>No se puede apagar sistema durante actualización OTA. Redirigiendo en 2 segundos...</p></body></html>";
        request->send(503, "text/html", response);
        return;
    }
    
    ejecutarRutaApagar();
    String response = "<html><head><meta http-equiv='refresh' content='2;url=/'></head><body style='text-align:center;padding:50px;'><h2>Apagando Sistema...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
    request->send(200, "text/html", response);
}

void ejecutarRutaApagar(){
  if (evitarDeepSleep) {
    return;
  }

  if (!processingApagar) {
    if (estadoLogico == 1){processingApagar = true;}
    if (estadoLogico == 0){processingApagar = false;}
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

void rutaWakeOnLan(AsyncWebServerRequest *request)
{
    if (request->hasParam("mac")) {
        String mac = request->getParam("mac")->value();
        if (mac.length() >= 12 && mac.length() <= 12) {
            String response = "<html><head><meta http-equiv='refresh' content='2;url=/domotica'></head><body style='text-align:center;padding:50px;'><h2>Encendiendo Computador...</h2><p>Enviando señal Wake-on-LAN<br>Redirigiendo en 2 segundos...</p></body></html>";
            request->send(200, "text/html", response);
            enviarWoL(mac);
        } else {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"MAC address invalid\"}");
        }
    } else {
        request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"MAC parameter missing\"}");
    }
}

void rutaApagaComputador(AsyncWebServerRequest *request)
{
    if (request->hasParam("mac")) {
        String mac = request->getParam("mac")->value();
        if (mac.length() >= 12 && mac.length() <= 12) {
            String response = "<html><head><meta http-equiv='refresh' content='2;url=/domotica'></head><body style='text-align:center;padding:50px;'><h2>Apagando Computador...</h2><p>Redirigiendo en 2 segundos...</p></body></html>";
            request->send(200, "text/html", response);
            pendingHTTPMac = mac;
            pendingHTTPMillis = millis();
            hasPendingHTTP = true;
        } else {
            request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"MAC address invalid\"}");
        }
    } else {
        request->send(400, "application/json", "{\"status\":\"error\",\"message\":\"MAC parameter missing\"}");
    }
}

void handleBluetooth()
{
    if (!ActivaBluetooth)
        return;

    if (evitarDeepSleep) {
        ActivaBluetooth = false;
        return;
    }

    if (EstadoDeseadoBluetooth  == true)
    {
        ejecutarActiva_Bluetooth();
    }
    else
    {
        ejecutarRutaApagar();
    }

    ActivaBluetooth = false;
}

void handleCine()
{
    if (!ActivaCine)
        return;

    if (evitarDeepSleep) {
        ActivaCine = false;
        return;
    }

    if (EstadoDeseadoCine == true)
    {
        ejecutarActiva_Cine();
    }
    else
    {
        ejecutarRutaApagar();
    }

    ActivaCine = false;
}
void handleCast()
{
    if (!ActivaCast)
        return;

    if (evitarDeepSleep) {
        ActivaCast = false;
        return;
    }

    if (EstadoDeseadoCast == true)
    {
        ejecutarActiva_Cast();
    }
    else
    {
        ejecutarRutaApagar();
    }

    ActivaCast = false;
}
void handleVinilo()
{
    if (!ActivaVinilo)
        return;

    if (evitarDeepSleep) {
        ActivaVinilo = false;
        return;
    }

    if (EstadoDeseadoVinilo == true)
    {
        ejecutarActiva_Vinilo();
    }
    else
    {
        ejecutarRutaApagar();
    }

    ActivaVinilo = false;
}

void handleSintonizador()
{
    if (!ActivaSintonizador)
        return;

    if (evitarDeepSleep) {
        ActivaSintonizador = false;
        return;
    }

    if (EstadoDeseadoSintonizador == true)
    {
        ejecutarActiva_Sintonizador();
    }
    else
    {
        ejecutarRutaApagar();
    }

    ActivaSintonizador = false;
}