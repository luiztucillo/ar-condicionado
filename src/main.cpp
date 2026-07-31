#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "secrets.h"
#include "ac_control.h"
#include "api_server.h"
#include "telegram.h"

// ---------------------------------------------------------------------------
// Controle do ar-condicionado Samsung WindFree via pagina web local (Wi-Fi)
// e via comandos no Telegram.
//
// Ao ligar, o monitor serial mostra o IP. Acesse pelo navegador do celular:
//   http://<IP>            ou   http://arcondicionado.local
// (celular/PC precisam estar na mesma rede Wi-Fi do ESP32.)
// ---------------------------------------------------------------------------

void setup() {
  Serial.begin(115200);
  delay(200);

  acControlBegin();

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
  Serial.print("MAC Wi-Fi: ");
  Serial.println(WiFi.macAddress());
  // IP fixo (192.168.15.3) vem da reserva de DHCP configurada no roteador,
  // entao aqui so usamos DHCP normal - o roteador sempre entrega o mesmo IP.
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
  Serial.print("Wi-Fi conectado! Acesse:  http://");
  Serial.println(WiFi.localIP());
  Serial.print("Ou:  http://");
  Serial.print(HOSTNAME);
  Serial.println(".local");

  telegramNotify("Ar-condicionado conectado! IP: " + WiFi.localIP().toString());

  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
  }

  apiServerBegin();
  Serial.println("Servidor web iniciado.");
}

void loop() {
  server.handleClient();
  telegramPoll();
}
