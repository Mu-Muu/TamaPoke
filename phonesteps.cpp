#include "phonesteps.h"
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include "config.h"     // MDNS_HOST
#include "pet.h"        // REWARD_PTS_REQ
#include "playtimer.h"  // descanso de los padres

static WebServer *srv = nullptr;
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t pendSteps = 0;
static bool pendNew = false;
static uint16_t pendHockey = 0;  // minutos de hockey que aun no ha recogido el bucle principal
static uint8_t pendReward = 0;   // puntos del premio de casa que aun no ha recogido
static uint8_t pendTimerCmd = 0;  // 0 nada, 1 empezar, 2 parar
static uint16_t pendPlay = 30, pendRest = 30;
static uint16_t code = 0;

uint16_t phoneStepsCode() {
  if (code) return code;
  Preferences p;
  p.begin("phone", false);
  code = p.getUShort("code", 0);
  if (code < 1000 || code > 9999) {
    code = 1000 + esp_random() % 9000;
    p.putUShort("code", code);
  }
  p.end();
  return code;
}

// GET /steps?n=8123&k=1234 (n puede venir con decimales: la suma de Salud)
static void pasos() {
  if (!srv->hasArg("k") || srv->arg("k").toInt() != phoneStepsCode()) {
    srv->send(403, "application/json", "{\"ok\":false,\"error\":\"code\"}");
    return;
  }
  float n = srv->hasArg("n") ? srv->arg("n").toFloat() : -1;
  if (n < 0 || n > 200000) {
    srv->send(400, "application/json", "{\"ok\":false,\"error\":\"n\"}");
    return;
  }
  portENTER_CRITICAL(&mux);
  pendSteps = (uint32_t)(n + 0.5f);
  pendNew = true;
  portEXIT_CRITICAL(&mux);
  char r[48];
  snprintf(r, sizeof(r), "{\"ok\":true,\"steps\":%lu}", (unsigned long)(uint32_t)(n + 0.5f));
  srv->send(200, "application/json", r);
}

// GET /hockey?min=15&k=1234: minutos de practica de hockey (SuperDeker)
static void hockey() {
  if (!srv->hasArg("k") || srv->arg("k").toInt() != phoneStepsCode()) {
    srv->send(403, "application/json", "{\"ok\":false,\"error\":\"code\"}");
    return;
  }
  long m = srv->hasArg("min") ? srv->arg("min").toInt() : 0;
  if (m < 1 || m > 180) {
    srv->send(400, "application/json", "{\"ok\":false,\"error\":\"min\"}");
    return;
  }
  portENTER_CRITICAL(&mux);
  pendHockey = pendHockey + m > 600 ? 600 : pendHockey + m;
  portEXIT_CRITICAL(&mux);
  char r[40];
  snprintf(r, sizeof(r), "{\"ok\":true,\"min\":%ld}", m);
  srv->send(200, "application/json", r);
}

// GET /reward?pts=5&k=1234: premio de casa (un padre, por lo que quiera); el tope del dia lo
// pone la mascota (Pet::reward)
static void premio() {
  if (!srv->hasArg("k") || srv->arg("k").toInt() != phoneStepsCode()) {
    srv->send(403, "application/json", "{\"ok\":false,\"error\":\"code\"}");
    return;
  }
  long n = srv->hasArg("pts") ? srv->arg("pts").toInt() : 0;
  if (n < 0 || n > REWARD_PTS_REQ) {
    srv->send(400, "application/json", "{\"ok\":false,\"error\":\"pts\"}");
    return;
  }
  if (n > 0) {  // 0: bien, pero nada que dar
    portENTER_CRITICAL(&mux);
    pendReward = pendReward + n > 250 ? 250 : pendReward + n;  // uint8_t: dos de 100 seguidos caben
    portEXIT_CRITICAL(&mux);
  }
  char r[40];
  snprintf(r, sizeof(r), "{\"ok\":true,\"pts\":%ld}", n);
  srv->send(200, "application/json", r);
}

// entero sin signo puro (sin signos, espacios, decimales ni letras): toInt() aceptaria "30abc" o ""
static bool wholeNum(const String &s, uint16_t &out) {
  if (s.length() == 0) return false;
  uint32_t v = 0;
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c < '0' || c > '9') return false;
    v = v * 10u + (uint32_t)(c - '0');
    if (v > 65535u) return false;
  }
  out = (uint16_t)v;
  return true;
}

// GET /timer?play=30&rest=60&k=PIN | ?off=1&k=PIN | ?k=PIN (codigo del padre, nunca phoneStepsCode)
static void timer() {
  if (!playPinSet()) {
    srv->send(409, "application/json", "{\"ok\":false,\"error\":\"nocode\"}");
    return;
  }
  String k = srv->hasArg("k") ? srv->arg("k") : String();
  PinResult res = playPinTry(k.c_str(), millis());
  if (res == PIN_WAIT) {
    srv->send(429, "application/json", "{\"ok\":false,\"error\":\"wait\"}");
    return;
  }
  if (res != PIN_OK) {
    srv->send(403, "application/json", "{\"ok\":false,\"error\":\"code\"}");
    return;
  }
  if (srv->hasArg("off") && srv->arg("off") == "1") {
    portENTER_CRITICAL(&mux);
    pendTimerCmd = 2;
    portEXIT_CRITICAL(&mux);
    srv->send(200, "application/json", "{\"ok\":true,\"state\":\"off\",\"left\":0}");
    return;
  }
  if (srv->hasArg("play") || srv->hasArg("rest")) {
    uint16_t pl = 30, rs = 30;
    if (srv->hasArg("play") && (!wholeNum(srv->arg("play"), pl) || pl > PT_PLAY_MAX)) {
      srv->send(400, "application/json", "{\"ok\":false,\"error\":\"min\"}");
      return;
    }
    if (srv->hasArg("rest") && (!wholeNum(srv->arg("rest"), rs) || rs < PT_REST_MIN || rs > PT_REST_MAX)) {
      srv->send(400, "application/json", "{\"ok\":false,\"error\":\"min\"}");
      return;
    }
    portENTER_CRITICAL(&mux);
    pendTimerCmd = 1;
    pendPlay = pl;
    pendRest = rs;
    portEXIT_CRITICAL(&mux);
    char r[64];
    snprintf(r, sizeof(r), "{\"ok\":true,\"state\":\"%s\",\"left\":%lu}",
             pl ? "play" : "rest", (unsigned long)(pl ? pl : rs) * 60UL);
    srv->send(200, "application/json", r);
    return;
  }
  // consulta: si aun hay una orden pendiente del bucle, se responde con lo que quedara al aplicarla
  uint8_t cmd;
  uint16_t pl, rs;
  portENTER_CRITICAL(&mux);
  cmd = pendTimerCmd;
  pl = pendPlay;
  rs = pendRest;
  portEXIT_CRITICAL(&mux);
  const char *st;
  uint32_t left;
  if (cmd == 2) {
    st = "off";
    left = 0;
  } else if (cmd == 1) {
    st = pl ? "play" : "rest";
    left = (uint32_t)(pl ? pl : rs) * 60UL;
  } else {
    static const char *const ST[3] = { "off", "play", "rest" };
    st = ST[playTimerPhase()];
    left = playTimerLeft();
  }
  char r[64];
  snprintf(r, sizeof(r), "{\"ok\":true,\"state\":\"%s\",\"left\":%lu}", st, (unsigned long)left);
  srv->send(200, "application/json", r);
}

void phoneStepsLoop() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (!srv) {
    phoneStepsCode();
    srv = new WebServer(80);
    srv->on("/steps", HTTP_GET, pasos);
    srv->on("/hockey", HTTP_GET, hockey);
    srv->on("/reward", HTTP_GET, premio);
    srv->on("/timer", HTTP_GET, timer);
    srv->onNotFound([] { srv->send(200, "text/plain", "TamaPoke"); });
    srv->begin();
    if (MDNS.begin(MDNS_HOST)) MDNS.addService("http", "tcp", 80);
    Serial.printf("pasos del movil: http://%s.local/steps (%s)\n", MDNS_HOST, WiFi.localIP().toString().c_str());
  }
  srv->handleClient();
}

void phoneStepsStop() {
  if (!srv) return;
  srv->stop();
  delete srv;
  srv = nullptr;
  MDNS.end();
}

bool phoneStepsOn() { return srv != nullptr; }

bool phoneHockeyTake(uint16_t &min) {
  portENTER_CRITICAL(&mux);
  min = pendHockey;
  pendHockey = 0;
  portEXIT_CRITICAL(&mux);
  return min > 0;
}

bool phoneRewardTake(uint8_t &pts) {
  portENTER_CRITICAL(&mux);
  pts = pendReward;
  pendReward = 0;
  portEXIT_CRITICAL(&mux);
  return pts > 0;
}

uint8_t phoneTimerTake(uint16_t &play, uint16_t &rest) {
  portENTER_CRITICAL(&mux);
  uint8_t cmd = pendTimerCmd;
  play = pendPlay;
  rest = pendRest;
  pendTimerCmd = 0;
  portEXIT_CRITICAL(&mux);
  return cmd;
}

bool phoneStepsTake(uint32_t &n) {
  bool hay;
  portENTER_CRITICAL(&mux);
  hay = pendNew;
  n = pendSteps;
  pendNew = false;
  portEXIT_CRITICAL(&mux);
  return hay;
}
