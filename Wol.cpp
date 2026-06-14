#include "Libreria.h"

/*
* Send a Wake-On-LAN packet for the given MAC address, to the given IP
* address. Often the IP address will be the local broadcast.
*/
void sendWOL(const IPAddress ip, const byte mac[]) {
  byte preamble[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  udp.beginPacket(ip, 9);
  udp.write(preamble, 6);
  for (uint8_t i = 0; i < 16; i++) {
    udp.write(mac, 6);
  }
  udp.endPacket();
}


byte valFromChar(char c) {
  if (c >= 'a' && c <= 'f') return ((byte)(c - 'a') + 10) & 0x0F;
  if (c >= 'A' && c <= 'F') return ((byte)(c - 'A') + 10) & 0x0F;
  if (c >= '0' && c <= '9') return ((byte)(c - '0')) & 0x0F;
  return 0;
}

/*
* Very simple converter from a String representation of a MAC address to
* 6 bytes. Does not handle errors or delimiters, but requires very little
* code space and no libraries.
*/
void macStringToBytes(const String mac, byte *bytes) {
  if (mac.length() >= 12) {
    for (int i = 0; i < 6; i++) {
      bytes[i] = (valFromChar(mac.charAt(i * 2)) << 4) | valFromChar(mac.charAt(i * 2 + 1));
    }
  }
}


void enviarPeticionApagarComputador(String mac) {
  WiFiClient client;
  HTTPClient http;
  String url = "";

  mac.toLowerCase();

  if (mac == "AQUI_TU_MAC") {
    url = "http://AQUI_TU_IP_LOCAL:3000/apagar";
  } else if (mac == "AQUI_TU_MAC") {
    url = "http://AQUI_TU_IP_LOCAL:3000/apagar";
  } else {
    return;
  }

  if (http.begin(client, url)) {
    http.setTimeout(3000);
    http.GET();
    http.end();
  }
}

void enviarWoL(String mac) {
  int bcast = 255;
  IPAddress target_ip;
  target_ip = WiFi.localIP();
  target_ip[3] = bcast;

  byte target_mac[6];
  macStringToBytes(mac, target_mac);

  sendWOL(target_ip, target_mac);
}