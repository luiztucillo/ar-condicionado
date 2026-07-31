#include "api_server.h"
#include "ac_control.h"
#include "web_ui.h"

WebServer server(80);

static void sendJson() { server.send(200, "application/json", acStateJson()); }

static void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

// ---- Endpoints da API ----
static void handleState() { sendJson(); }

static void handlePower() {
  ac.setPower(server.arg("on") == "1");
  acSendState(true);
  sendJson();
}
static void handleTemp() {
  int v = constrain(server.arg("v").toInt(), 16, 30);
  ac.setTemp(v);
  if (ac.getPower()) acSendState(false);  // so envia se estiver ligado
  sendJson();
}
static void handleMode() {
  ac.setMode(acModeFromName(server.arg("v")));
  if (ac.getPower()) acSendState(false);
  sendJson();
}
static void handleFan() {
  ac.setFan(acFanFromName(server.arg("v")));
  if (ac.getPower()) acSendState(false);
  sendJson();
}
static void handleBreeze() {   // WindFree
  ac.setBreeze(server.arg("on") == "1");
  if (ac.getPower()) acSendState(false);
  sendJson();
}
static void handleDisplay() {
  ac.setDisplay(server.arg("on") == "1");
  if (ac.getPower()) acSendState(false);
  sendJson();
}
static void handleResend() {
  acSendState(false);
  sendJson();
}

void apiServerBegin() {
  server.on("/", handleRoot);
  server.on("/api/state", handleState);
  server.on("/api/power", handlePower);
  server.on("/api/temp", handleTemp);
  server.on("/api/mode", handleMode);
  server.on("/api/fan", handleFan);
  server.on("/api/breeze", handleBreeze);
  server.on("/api/display", handleDisplay);
  server.on("/api/resend", handleResend);
  server.begin();
}
