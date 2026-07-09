#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <IRremoteESP8266.h>
#include <IRsend.h>
#include <ir_Samsung.h>
#include "secrets.h"

// ---------------------------------------------------------------------------
// Controle do ar-condicionado Samsung WindFree via pagina web local (Wi-Fi).
//
// LED IR emissor (placa YwRobot): DAT -> GPIO 4 ; VCC -> 5V(VIN) ; GND -> GND
//
// Ao ligar, o monitor serial mostra o IP. Acesse pelo navegador do celular:
//   http://<IP>            ou   http://arcondicionado.local
// (celular/PC precisam estar na mesma rede Wi-Fi do ESP32.)
// ---------------------------------------------------------------------------

const uint16_t kIrLedPin = 4;
IRSamsungAc ac(kIrLedPin);
WebServer server(80);

// Envia o estado atual pelo IR.
//   powerChanged=true  -> usa o frame especial de liga/desliga do Samsung.
//   powerChanged=false -> envia so a mudanca de ajuste (temp/modo/fan).
void sendState(bool powerChanged) {
  if (powerChanged) {
    if (ac.getPower()) ac.sendOn();
    else ac.sendOff();
  } else {
    ac.send();
  }
}

// ---- Conversao entre constantes da lib e nomes usados na pagina/JSON ----
String modeName(uint8_t m) {
  switch (m) {
    case kSamsungAcAuto: return "auto";
    case kSamsungAcCool: return "cool";
    case kSamsungAcDry:  return "dry";
    case kSamsungAcFan:  return "fan";
    case kSamsungAcHeat: return "heat";
  }
  return "cool";
}
uint8_t modeFromName(const String &s) {
  if (s == "auto") return kSamsungAcAuto;
  if (s == "dry")  return kSamsungAcDry;
  if (s == "fan")  return kSamsungAcFan;
  if (s == "heat") return kSamsungAcHeat;
  return kSamsungAcCool;
}
String fanName(uint8_t f) {
  switch (f) {
    case kSamsungAcFanAuto:  return "auto";
    case kSamsungAcFanLow:   return "low";
    case kSamsungAcFanMed:   return "med";
    case kSamsungAcFanHigh:  return "high";
    case kSamsungAcFanTurbo: return "turbo";
  }
  return "auto";
}
uint8_t fanFromName(const String &s) {
  if (s == "low")   return kSamsungAcFanLow;
  if (s == "med")   return kSamsungAcFanMed;
  if (s == "high")  return kSamsungAcFanHigh;
  if (s == "turbo") return kSamsungAcFanTurbo;
  return kSamsungAcFanAuto;
}

String stateJson() {
  String j = "{";
  j += "\"power\":"; j += ac.getPower() ? "true" : "false";
  j += ",\"temp\":"; j += String(ac.getTemp());
  j += ",\"mode\":\""; j += modeName(ac.getMode()); j += "\"";
  j += ",\"fan\":\"";  j += fanName(ac.getFan());   j += "\"";
  j += ",\"breeze\":";  j += ac.getBreeze()  ? "true" : "false";
  j += ",\"display\":"; j += ac.getDisplay() ? "true" : "false";
  j += "}";
  return j;
}
void sendJson() { server.send(200, "application/json", stateJson()); }

// ---- Endpoints da API ----
void handleState() { sendJson(); }

void handlePower() {
  ac.setPower(server.arg("on") == "1");
  sendState(true);
  sendJson();
}
void handleTemp() {
  int v = constrain(server.arg("v").toInt(), 16, 30);
  ac.setTemp(v);
  if (ac.getPower()) sendState(false);  // so envia se estiver ligado
  sendJson();
}
void handleMode() {
  ac.setMode(modeFromName(server.arg("v")));
  if (ac.getPower()) sendState(false);
  sendJson();
}
void handleFan() {
  ac.setFan(fanFromName(server.arg("v")));
  if (ac.getPower()) sendState(false);
  sendJson();
}
void handleBreeze() {   // WindFree
  ac.setBreeze(server.arg("on") == "1");
  if (ac.getPower()) sendState(false);
  sendJson();
}
void handleDisplay() {
  ac.setDisplay(server.arg("on") == "1");
  if (ac.getPower()) sendState(false);
  sendJson();
}
void handleResend() {
  sendState(false);
  sendJson();
}

// ---- Pagina web (HTML+CSS+JS embutidos) ----
const char INDEX_HTML[] PROGMEM = R"HTML(<!DOCTYPE html>
<html lang="pt-br">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Ar Condicionado</title>
<style>
:root{--bg:#0f172a;--card:#1e293b;--fg:#e2e8f0;--mut:#94a3b8;--acc:#38bdf8;--on:#22c55e;--off:#475569;}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif;}
body{margin:0;background:var(--bg);color:var(--fg);display:flex;justify-content:center;min-height:100vh;}
.wrap{width:100%;max-width:430px;padding:18px;}
h1{font-size:1.15rem;text-align:center;font-weight:600;margin:8px 0 18px;}
.card{background:var(--card);border-radius:16px;padding:18px;margin-bottom:14px;box-shadow:0 4px 16px rgba(0,0,0,.25);}
.temp{font-size:4.5rem;font-weight:700;text-align:center;line-height:1;}
.temp small{font-size:1.5rem;color:var(--mut);vertical-align:super;}
.temp input{width:2.4em;background:transparent;border:none;border-bottom:2px dashed transparent;color:var(--fg);font-size:4.5rem;font-weight:700;text-align:center;-moz-appearance:textfield;}
.temp input:focus{outline:none;border-bottom-color:var(--acc);}
.temp input::-webkit-outer-spin-button,.temp input::-webkit-inner-spin-button{-webkit-appearance:none;margin:0;}
.slider{width:100%;margin:14px 0 2px;accent-color:var(--acc);height:28px;}
.row{display:flex;gap:10px;justify-content:center;margin-top:14px;flex-wrap:wrap;}
button{border:0;border-radius:12px;padding:14px;font-size:1rem;background:#334155;color:var(--fg);cursor:pointer;flex:1;transition:transform .1s,background .15s;-webkit-tap-highlight-color:transparent;}
button:active{transform:scale(.95);}
button.sel{background:var(--acc);color:#04263a;font-weight:600;}
.big{font-size:1.8rem;font-weight:700;max-width:90px;}
.power{width:100%;padding:18px;font-size:1.1rem;font-weight:600;background:var(--off);}
.power.on{background:var(--on);color:#052e16;}
.lbl{color:var(--mut);font-size:.75rem;text-transform:uppercase;letter-spacing:.06em;margin-bottom:10px;}
.mut{color:var(--mut);text-align:center;font-size:.8rem;margin-top:6px;}
</style>
</head>
<body>
<div class="wrap">
  <h1>❄️ Ar Condicionado Samsung</h1>
  <div class="card"><button id="power" class="power" onclick="togglePower()">—</button></div>
  <div class="card">
    <div class="temp"><input id="temp" type="number" min="16" max="30" inputmode="numeric" value="24"><small>°C</small></div>
    <input id="slider" class="slider" type="range" min="16" max="30" value="24">
    <div class="row">
      <button class="big" onclick="adj(-1)">−</button>
      <button class="big" onclick="adj(1)">+</button>
    </div>
  </div>
  <div class="card"><div class="lbl">Modo</div><div class="row" id="modes"></div></div>
  <div class="card"><div class="lbl">Ventilação</div><div class="row" id="fans"></div></div>
  <div class="card"><div class="lbl">Extras</div><div class="row">
    <button id="breeze" onclick="toggle('breeze')">WindFree</button>
    <button id="display" onclick="toggle('display')">Display</button>
  </div></div>
  <div class="mut" id="status">conectando...</div>
</div>
<script>
const MODES=[['cool','Cool'],['heat','Heat'],['dry','Dry'],['fan','Fan'],['auto','Auto']];
const FANS=[['auto','Auto'],['low','Baixa'],['med','Média'],['high','Alta']];
let st={power:false,temp:24,mode:'cool',fan:'auto'};

function build(id,items,cb){
  const el=document.getElementById(id);el.innerHTML='';
  items.forEach(([v,label])=>{
    const b=document.createElement('button');
    b.textContent=label;b.dataset.k=v;b.onclick=()=>cb(v);
    el.appendChild(b);
  });
}
function render(){
  document.getElementById('temp').value=st.temp;
  document.getElementById('slider').value=st.temp;
  const p=document.getElementById('power');
  p.textContent=st.power?'Ligado':'Desligado';
  p.className='power'+(st.power?' on':'');
  document.querySelectorAll('#modes [data-k]').forEach(b=>b.classList.toggle('sel',b.dataset.k===st.mode));
  document.querySelectorAll('#fans [data-k]').forEach(b=>b.classList.toggle('sel',b.dataset.k===st.fan));
  document.getElementById('breeze').classList.toggle('sel',st.breeze);
  document.getElementById('display').classList.toggle('sel',st.display);
}
async function api(path){
  try{
    const r=await fetch('/api'+path);
    st=await r.json();
    document.getElementById('status').textContent='ok';
    render();
  }catch(e){ document.getElementById('status').textContent='erro de conexão'; }
}
function togglePower(){ api('/power?on='+(st.power?0:1)); }
function toggle(k){ api('/'+k+'?on='+(st[k]?0:1)); }
function setTemp(v){ v=Math.min(30,Math.max(16,parseInt(v)||24)); api('/temp?v='+v); }
function adj(d){ setTemp(st.temp+d); }

const tempInput=document.getElementById('temp');
tempInput.onchange=()=>setTemp(tempInput.value);
const slider=document.getElementById('slider');
slider.oninput=()=>{tempInput.value=slider.value;};   // atualiza o numero enquanto arrasta
slider.onchange=()=>setTemp(slider.value);            // envia so ao soltar

build('modes',MODES,v=>api('/mode?v='+v));
build('fans',FANS,v=>api('/fan?v='+v));
api('/state');
</script>
</body>
</html>)HTML";

void handleRoot() { server.send_P(200, "text/html", INDEX_HTML); }

void setup() {
  Serial.begin(115200);
  delay(200);

  ac.begin();
  ac.setMode(kSamsungAcCool);
  ac.setTemp(24);
  ac.setFan(kSamsungAcFanAuto);
  ac.setSwing(false);
  ac.setPower(false);

  WiFi.mode(WIFI_STA);
  WiFi.setHostname(HOSTNAME);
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

  if (MDNS.begin(HOSTNAME)) {
    MDNS.addService("http", "tcp", 80);
  }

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
  Serial.println("Servidor web iniciado.");
}

void loop() {
  server.handleClient();
}
