#include "telegram.h"

#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

#include "ac_control.h"
#include "secrets.h"

static String urlEncode(const String &s) {
  String out;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s.charAt(i);
    if (isalnum((unsigned char)c) || c == '-' || c == '_' || c == '.' || c == '~') {
      out += c;
    } else {
      char buf[4];
      snprintf(buf, sizeof(buf), "%%%02X", (unsigned char)c);
      out += buf;
    }
  }
  return out;
}

// Nao valida o certificado do servidor (setInsecure) para manter isso simples;
// falha de rede aqui so gera um log, nunca trava o boot.
void telegramNotify(const String &text) {
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;
  String url = "https://api.telegram.org/bot" + String(TELEGRAM_BOT_TOKEN) +
               "/sendMessage?chat_id=" + String(TELEGRAM_CHAT_ID) +
               "&text=" + urlEncode(text);
  if (https.begin(client, url)) {
    int code = https.GET();
    Serial.print("Telegram: HTTP ");
    Serial.println(code);
    https.end();
  } else {
    Serial.println("Telegram: falha ao iniciar conexao HTTPS");
  }
}

static long long lastTelegramUpdateId = 0;
static unsigned long lastTelegramPoll = 0;
static const unsigned long kTelegramPollIntervalMs = 3000;

// Interpreta um comando de texto recebido e aplica no ar-condicionado,
// reaproveitando a mesma logica dos endpoints da API web.
static void handleTelegramCommand(const String &textRaw) {
  String text = textRaw;
  text.trim();
  String cmd = text;
  String arg = "";
  int sp = text.indexOf(' ');
  if (sp >= 0) {
    cmd = text.substring(0, sp);
    arg = text.substring(sp + 1);
    arg.trim();
  }
  cmd.toLowerCase();

  String reply;
  if (cmd == "/ligar" || cmd == "/on") {
    ac.setPower(true);
    acSendState(true);
    reply = "Ligado.";
  } else if (cmd == "/desligar" || cmd == "/off") {
    ac.setPower(false);
    acSendState(true);
    reply = "Desligado.";
  } else if (cmd == "/temp") {
    int v = constrain(arg.toInt(), 16, 30);
    ac.setTemp(v);
    if (ac.getPower()) acSendState(false);
    reply = "Temperatura definida para " + String(v) + "C.";
  } else if (cmd == "/modo") {
    ac.setMode(acModeFromName(arg));
    if (ac.getPower()) acSendState(false);
    reply = "Modo: " + acModeName(ac.getMode());
  } else if (cmd == "/ventilacao" || cmd == "/fan") {
    ac.setFan(acFanFromName(arg));
    if (ac.getPower()) acSendState(false);
    reply = "Ventilacao: " + acFanName(ac.getFan());
  } else if (cmd == "/windfree") {
    if (arg == "on") ac.setBreeze(true);
    else if (arg == "off") ac.setBreeze(false);
    else reply = "Uso: /windfree on|off";
    if (reply.isEmpty()) {
      if (ac.getPower()) acSendState(false);
      reply = "WindFree: " + String(ac.getBreeze() ? "on" : "off");
    }
  } else if (cmd == "/display") {
    if (arg == "on") ac.setDisplay(true);
    else if (arg == "off") ac.setDisplay(false);
    else reply = "Uso: /display on|off";
    if (reply.isEmpty()) {
      if (ac.getPower()) acSendState(false);
      reply = "Display: " + String(ac.getDisplay() ? "on" : "off");
    }
  } else if (cmd == "/status") {
    reply = "Power: " + String(ac.getPower() ? "ligado" : "desligado") +
            "\nTemp: " + String(ac.getTemp()) + "C" +
            "\nModo: " + acModeName(ac.getMode()) +
            "\nVentilacao: " + acFanName(ac.getFan()) +
            "\nWindFree: " + String(ac.getBreeze() ? "on" : "off") +
            "\nDisplay: " + String(ac.getDisplay() ? "on" : "off");
  } else if (cmd == "/help" || cmd == "/start") {
    reply = "Comandos:\n/ligar\n/desligar\n/temp <16-30>\n"
            "/modo auto|cool|dry|fan|heat\n"
            "/ventilacao auto|low|med|high|turbo\n"
            "/windfree on|off\n/display on|off\n/status";
  } else {
    reply = "Comando desconhecido. Envie /help.";
  }
  telegramNotify(reply);
}

void telegramPoll() {
  if (millis() - lastTelegramPoll < kTelegramPollIntervalMs) return;
  lastTelegramPoll = millis();

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;
  char offsetBuf[24];
  snprintf(offsetBuf, sizeof(offsetBuf), "%lld", lastTelegramUpdateId + 1);
  String url = "https://api.telegram.org/bot" + String(TELEGRAM_BOT_TOKEN) +
               "/getUpdates?timeout=0&offset=" + String(offsetBuf);
  if (!https.begin(client, url)) return;
  int code = https.GET();
  if (code != HTTP_CODE_OK) {
    https.end();
    return;
  }
  String payload = https.getString();
  https.end();

  JsonDocument doc;
  if (deserializeJson(doc, payload) != DeserializationError::Ok) return;

  long long allowedChatId = strtoll(TELEGRAM_CHAT_ID, nullptr, 10);
  for (JsonObject update : doc["result"].as<JsonArray>()) {
    long long updateId = update["update_id"].as<long long>();
    if (updateId > lastTelegramUpdateId) lastTelegramUpdateId = updateId;

    JsonObject message = update["message"];
    if (message.isNull()) continue;
    long long chatId = message["chat"]["id"].as<long long>();
    if (chatId != allowedChatId) continue;
    String text = message["text"] | "";
    if (text.length() == 0) continue;
    handleTelegramCommand(text);
  }
}
