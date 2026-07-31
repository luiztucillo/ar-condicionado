#include "ac_control.h"

const uint16_t kIrLedPin = 4;
IRSamsungAc ac(kIrLedPin);

void acControlBegin() {
  ac.begin();
  ac.setMode(kSamsungAcCool);
  ac.setTemp(24);
  ac.setFan(kSamsungAcFanAuto);
  ac.setSwing(false);
  ac.setPower(false);
}

void acSendState(bool powerChanged) {
  if (powerChanged) {
    if (ac.getPower()) ac.sendOn();
    else ac.sendOff();
  } else {
    ac.send();
  }
}

String acModeName(uint8_t m) {
  switch (m) {
    case kSamsungAcAuto: return "auto";
    case kSamsungAcCool: return "cool";
    case kSamsungAcDry:  return "dry";
    case kSamsungAcFan:  return "fan";
    case kSamsungAcHeat: return "heat";
  }
  return "cool";
}
uint8_t acModeFromName(const String &s) {
  if (s == "auto") return kSamsungAcAuto;
  if (s == "dry")  return kSamsungAcDry;
  if (s == "fan")  return kSamsungAcFan;
  if (s == "heat") return kSamsungAcHeat;
  return kSamsungAcCool;
}
String acFanName(uint8_t f) {
  switch (f) {
    case kSamsungAcFanAuto:  return "auto";
    case kSamsungAcFanLow:   return "low";
    case kSamsungAcFanMed:   return "med";
    case kSamsungAcFanHigh:  return "high";
    case kSamsungAcFanTurbo: return "turbo";
  }
  return "auto";
}
uint8_t acFanFromName(const String &s) {
  if (s == "low")   return kSamsungAcFanLow;
  if (s == "med")   return kSamsungAcFanMed;
  if (s == "high")  return kSamsungAcFanHigh;
  if (s == "turbo") return kSamsungAcFanTurbo;
  return kSamsungAcFanAuto;
}

String acStateJson() {
  String j = "{";
  j += "\"power\":"; j += ac.getPower() ? "true" : "false";
  j += ",\"temp\":"; j += String(ac.getTemp());
  j += ",\"mode\":\""; j += acModeName(ac.getMode()); j += "\"";
  j += ",\"fan\":\"";  j += acFanName(ac.getFan());   j += "\"";
  j += ",\"breeze\":";  j += ac.getBreeze()  ? "true" : "false";
  j += ",\"display\":"; j += ac.getDisplay() ? "true" : "false";
  j += "}";
  return j;
}
