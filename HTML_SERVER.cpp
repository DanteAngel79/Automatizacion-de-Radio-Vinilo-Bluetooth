#include <Arduino.h>
#include <pgmspace.h>
#include "Libreria.h"

// --- 1. CABECERA Y ESTILOS (Global en Flash) ---
const char PAGINA_HEADER[] PROGMEM = R"=====(
<!DOCTYPE html><html lang='en'><head><meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1.0'>
<title>Control de Audio</title>
<style>
  @import url('https://fonts.googleapis.com/css?family=Roboto:400,700&display=swap');
  body { background: linear-gradient(135deg, #232526 0%, #414345 100%); color: #fff; font-family: 'Roboto', sans-serif; min-height: 100vh; display: flex; justify-content: center; align-items: center; margin: 0; }
  .card { background: rgba(40,44,52,0.96); box-shadow: 0 8px 32px 0 rgba(31,38,135,0.37); border-radius: 20px; padding: 2.5rem; width: 90%; max-width: 420px; text-align: center; border: 1.5px solid rgba(255,255,255,0.12); backdrop-filter: blur(2px); }
  h1 { font-weight: 700; font-size: 2.2rem; margin-bottom: 1rem; color: #F0F0F0; text-shadow: 0 2px 16px #0009; }
  p { font-size: 1.15rem; opacity: .88; margin-bottom: 1.6rem; }
  .btn { display: inline-block; font-weight: 600; text-align: center; padding: 0.9rem 1.8rem; font-size: 1.1rem; border-radius: 40px; margin: 0.4rem; border: none; cursor: pointer; transition: transform 0.19s, filter .22s; color: #fff; text-decoration: none; box-shadow: 0 3px 16px 0 rgba(0,0,0,0.18); }
  .btn-cine { background: linear-gradient(90deg, #ff7e5f 0%, #feb47b 100%); border: 2px solid #feb47b; }
  .btn-bt { background: linear-gradient(90deg, #00c6ff 0%, #0072ff 100%); border: 2px solid #00c6ff; }
  .btn-vinilo { background: linear-gradient(90deg, #a445b2 0%, #d41872 100%); border: 2px solid #a445b2; }
  .btn-radio { background: linear-gradient(90deg, #f7b733 0%, #fc4a1a 100%); border: 2px solid #fc4a1a; }
  .btn-success { background: linear-gradient(90deg, #43e97b 0%, #38f9d7 100%); border: 2px solid #38f9d7; color: #222; }
  .btn-danger { background: linear-gradient(90deg, #f85032 0%, #e73827 100%); border: 2px solid #e73827; }
  .btn:hover { filter: brightness(1.12); transform: scale(1.05) translateY(-2px); }
  
  /* ESTILOS SWITCH ÚNICO (Smart-TV vs Wifi-Hifi) */
  .selector-cine { display: flex; align-items: center; justify-content: center; gap: 15px; margin: 25px 0; padding: 15px; background: rgba(255,255,255,0.05); border-radius: 50px; border: 1px solid rgba(255,255,255,0.1); }
  .sw-text { font-size: 0.85rem; font-weight: bold; color: #aaa; transition: 0.3s; }
  .sw-active { color: #feb47b; text-shadow: 0 0 8px #ff7e5f55; }
  .switch { position: relative; display: inline-block; width: 60px; height: 30px; }
  .switch input { opacity: 0; width: 0; height: 0; }
  .slider { position: absolute; cursor: pointer; top: 0; left: 0; right: 0; bottom: 0; background-color: #444; transition: .4s; border-radius: 34px; }
  .slider:before { position: absolute; content: ''; height: 22px; width: 22px; left: 4px; bottom: 4px; background-color: white; transition: .4s; border-radius: 50%; }
  input:checked + .slider { background-color: #ff7e5f; }
  input:checked + .slider:before { transform: translateX(30px); }
</style></head><body><div class='card'><h1>Control de Audio</h1>
)=====";

// --- 2. HTML DEL PORTAL (Global en Flash) ---
const char PORTAL_HTML[] PROGMEM = R"=====(
<!DOCTYPE html><html lang='es'><head><meta charset='UTF-8'><meta name='viewport' content='width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no'><title>HOME CONTROL</title>
<style type='text/css'>
  * { box-sizing: border-box; }
  body {
    margin: 0; min-height: 100vh; display: flex; justify-content: center; align-items: center;
    background: radial-gradient(ellipse at center, #1a1a3e 0%, #0d0d1a 100%);
    font-family: 'Segoe UI', Arial, sans-serif;
  }
  .container { width: 100%; max-width: 760px; padding: 1rem; }
  .card {
    background: rgba(20, 20, 40, 0.55);
    border-radius: 24px;
    padding: 2rem;
    box-shadow: 0 20px 60px rgba(0,0,0,0.6), inset 0 1px 0 rgba(255,255,255,0.08);
  }
  h1 {
    text-align: center; color: #e8e8f0; font-size: 2.3rem; margin: 0 0 2rem 0;
    text-shadow: 0 3px 12px rgba(0,0,0,0.6); letter-spacing: 1px;
  }
  .grid {
    display: grid; grid-template-columns: repeat(2, 1fr); grid-template-rows: repeat(5, 1fr);
    grid-auto-flow: column; gap: 14px; margin-bottom: 1.6rem;
  }
  .btn {
    display: flex; align-items: center; gap: 12px;
    padding: 14px 16px; border-radius: 12px;
    text-decoration: none; font-weight: 700; font-size: 1.05rem; color: #fff;
    border: 1px solid rgba(255,255,255,0.12);
    box-shadow: 0 6px 12px rgba(0,0,0,0.35), inset 0 1px 0 rgba(255,255,255,0.22);
    transition: transform 0.18s, filter 0.18s, box-shadow 0.18s;
  }
  .btn:hover { transform: translateY(-3px) scale(1.02); filter: brightness(1.15); box-shadow: 0 10px 20px rgba(0,0,0,0.45); }
  .btn-green { background: linear-gradient(180deg, #5a9e38 0%, #376b22 100%); }
  .btn-blue { background: linear-gradient(180deg, #1e5cad 0%, #0f3566 100%); }
  .btn-red { background: linear-gradient(180deg, #c0392b 0%, #7a1c14 100%); }
  .icon { font-size: 1.7rem; line-height: 1; filter: drop-shadow(0 1px 2px rgba(0,0,0,0.4)); }
  .pc-section { display: grid; grid-template-columns: repeat(2, 1fr); gap: 14px; }
  .btn-install {
    display: inline-flex; align-items: center; justify-content: center; gap: 8px;
    padding: 10px 18px; border-radius: 20px; font-weight: 700; font-size: 0.95rem;
    color: #fff; text-decoration: none; margin: 0 auto 1.4rem auto;
    background: linear-gradient(90deg, #00c6ff 0%, #0072ff 100%);
    box-shadow: 0 3px 12px rgba(0,0,0,0.3); transition: transform 0.18s, filter 0.18s;
  }
  .btn-install:hover { transform: scale(1.05); filter: brightness(1.12); }
  @media (max-width: 768px) {
    .card { padding: 1.3rem; }
    h1 { font-size: 1.7rem; }
    .grid { grid-template-columns: 1fr; grid-template-rows: auto; grid-auto-flow: row; }
    .pc-section { grid-template-columns: 1fr; }
    .grid, .pc-section { gap: 12px; }
    .btn { font-size: 1rem; padding: 13px 14px; }
  }
</style></head><body><div class='container'><div class='card'><h1>Acceso Portal Domótica</h1>
<a href='https://AQUI_TU_DOMINIO/instalar.html?autoinstall=1' target='_blank' class='btn-install'>&#11015; Instalar AHORA</a>
<div class='grid'>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128161;</span>Luz Exterior</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128293;</span>Control Parrilla</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128031;</span>Control Acuario</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128250;</span>Control Luz Tele</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128293;</span>Control Toyotomi</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128266;</span>Control Multimedia</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128680;</span>Alarma Comunitaria</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128161;</span>Led Cocina</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128682;</span>Control Portón</a>
<a href='http://AQUI_TU_IP_LOCAL/' class='btn btn-green'><span class='icon'>&#128161;</span>Led Comedor</a>
</div>

<div class='pc-section'>
<a href='/wol?mac=AQUI_TU_MAC' target='_blank' class='btn btn-blue'><span class='icon'>&#128187;</span>Enciende PC Piso 1</a>
<a href='/apagaComputador?mac=AQUI_TU_MAC' target='_blank' class='btn btn-red'><span class='icon'>&#128187;</span>Apagar PC piso 1</a>
<a href='/wol?mac=AQUI_TU_MAC' target='_blank' class='btn btn-blue'><span class='icon'>&#128187;</span>Enciende PC Piso 2</a>
<a href='/apagaComputador?mac=AQUI_TU_MAC' target='_blank' class='btn btn-red'><span class='icon'>&#128187;</span>Apagar PC piso 2</a>
</div>
</div></div></body></html>
)=====";

// --- FUNCIÓN DE INTERFAZ PRINCIPAL ---
String obtenerInterfaz() {
  String html = String(FPSTR(PAGINA_HEADER));
  // Reservar de una vez para evitar reasignaciones que fragmentan el heap
  // (la pagina ronda los 4-5KB con cabecera + botones).
  html.reserve(6000);

  if (strcmp(modoActivo, "ninguno") == 0) {
    html += "<p>El sistema está <strong>apagado</strong></p>";
    html += "<a href='/ModoCine' class='btn btn-cine'>Modo Cine 🎬</a>";
    html += "<a href='/ModoBluetooth' class='btn btn-bt'>Modo Bluetooth 🎧</a>";
    html += "<a href='/ModoVinilo' class='btn btn-vinilo'>Modo Vinilo 💽</a>";
    html += "<a href='/RadioFM' class='btn btn-radio'>Radio FM 📻</a>";
  } else {
    String estadoTexto = (estado == 1) ? "encendido en modo " : "apagado en modo ";
    bool modoCineFamilia = (strcmp(modoActivo, "cine") == 0 || strcmp(modoActivo, "streaming") == 0);
    String modoTexto = String(modoActivo);
    modoTexto.toUpperCase();
    if(modoTexto == "SINTONIZADOR") modoTexto = "RADIO FM";

    html += "<p>El sistema está <strong>" + estadoTexto + modoTexto + "</strong></p>";

    // ÚNICO SELECTOR TIPO SWITCH PARA MODO CINE / STREAMING
    if (modoCineFamilia) {
      html += "<div class='selector-cine'>";
      html += "<span class='sw-text " + String(switchCineHiFi ? "" : "sw-active") + "'>Smart-TV</span>";
      html += "<label class='switch'><input type='checkbox' " + String(switchCineHiFi ? "checked" : "") + " onchange='toggleCineSource(this)'><span class='slider'></span></label>";
      html += "<span class='sw-text " + String(switchCineHiFi ? "sw-active" : "") + "'>Wifi-Hifi</span>";
      html += "</div>";
      html += "<script>function toggleCineSource(cb){if(cb.checked){window.location.href='/Hi_FI';}else{window.location.href='/Smart-tv';}}</script>";
    }

    if (!modoCineFamilia) html += "<a href='/ModoCine' class='btn btn-cine'>Modo Cine 🎬</a>";
    if (strcmp(modoActivo, "bluetooth") != 0) html += "<a href='/ModoBluetooth' class='btn btn-bt'>Modo Bluetooth 🎧</a>";
    if (strcmp(modoActivo, "vinilo") != 0) html += "<a href='/ModoVinilo' class='btn btn-vinilo'>Modo Vinilo 💽</a>";
    if (strcmp(modoActivo, "sintonizador") != 0) html += "<a href='/RadioFM' class='btn btn-radio'>Radio FM 📻</a>";

    html += "<br><br>";
    if (estado == 1) html += "<a href='/apagarRadio' class='btn btn-danger'>Apagar Sistema de Audio ⛔</a>";
    else html += "<a href='/encenderRadio' class='btn btn-success'>Encender Sistema de Audio ✅</a>";
  }

  html += "<div style='margin-top:1.5rem;'><a href='/domotica' style='color:#00c6ff;text-decoration:none;font-size:.95rem;'>&#127968; Portal Domótica</a></div>";
  html += "</div></body></html>";
  return html;
}

// Portal estatico servido directamente desde flash, sin copia a heap.
// beginResponse_P + strlen_P evita el volcado de heap / respuestas corruptas
// cuando queda poca memoria (mismo patron que Toyotomi_2025_Fauxmo).
void enviarPortal(AsyncWebServerRequest *request) {
  AsyncWebServerResponse *response = request->beginResponse_P(
    200, "text/html; charset=utf-8",
    reinterpret_cast<const uint8_t *>(PORTAL_HTML), strlen_P(PORTAL_HTML));
  response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
  request->send(response);
}


