#pragma once

#include <Arduino.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Samsung.h>

// LED IR emissor (placa YwRobot): DAT -> GPIO 4 ; VCC -> 5V(VIN) ; GND -> GND
extern IRSamsungAc ac;

void acControlBegin();

// Envia o estado atual pelo IR.
//   powerChanged=true  -> usa o frame especial de liga/desliga do Samsung.
//   powerChanged=false -> envia so a mudanca de ajuste (temp/modo/fan).
void acSendState(bool powerChanged);

// ---- Conversao entre constantes da lib e nomes usados na pagina/JSON/Telegram ----
String acModeName(uint8_t m);
uint8_t acModeFromName(const String &s);
String acFanName(uint8_t f);
uint8_t acFanFromName(const String &s);

String acStateJson();
