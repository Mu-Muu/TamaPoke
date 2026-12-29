#include "playtimer.h"
#include "blobsafe.h"
#include "mailbox.h"  // nvsReadBlob
#include <Arduino.h>
#include <Preferences.h>
#include <nvs.h>
#include <string.h>

#ifndef portMUX_INITIALIZER_UNLOCKED
typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(m) (void)(m)
#define portEXIT_CRITICAL(m) (void)(m)
#endif

// Bloque guardado en NVS "ptimer" bajo "st": version y suma de comprobacion para descartar basura.
#define PT_NS "ptimer"
#define PT_VER 1

struct PtBlob {
  uint8_t ver;
  uint8_t phase;
  uint16_t pad;
  uint32_t restSec;
  uint32_t leftSec;
  uint32_t anchorRtc;
  uint32_t crc;
};

static portMUX_TYPE ptMux = portMUX_INITIALIZER_UNLOCKED;

static PlayPhase gPhase = PT_OFF;
static uint32_t gRestSec = 0;
static uint32_t gLeftMs = 0;
static uint32_t gGraceMs = 0;
static uint32_t gLastMs = 0;
static uint32_t gAnchorRtc = 0;
static uint32_t gAnchorMs = 0;
static bool gWarn5 = false;
static bool gWarn1 = false;
// dos lecturas seguidas coherentes del RTC para confirmar un cambio de hora real y no un fallo puntual
static uint8_t gDriftCnt = 0;
static uint32_t gDriftRtc = 0;
static uint32_t gDriftMs = 0;
// lo ultimo no se pudo guardar: se repite, pero no cada segundo (gasta la flash y congela la pantalla)
#define SAVE_RETRY_MS 30000UL
static bool gSavePend = false;
static uint32_t gSaveAt = 0;

// codigo del padre en RAM (lo lee tambien la tarea de red en playPinTry)
static bool gHasPin = false;
static char gPin[5] = "";
static uint8_t gPinFails = 0;
static bool gPinWait = false;
static uint32_t gPinWaitAt = 0;

static uint32_t blobCrc(const PtBlob &b) {
  const uint8_t *p = (const uint8_t *)&b;
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < offsetof(PtBlob, crc); i++) h = (h ^ p[i]) * 16777619u;
  return h;
}

static bool pinValid(const char *s) {
  if (!s) return false;
  for (int i = 0; i < 4; i++)
    if (s[i] < '0' || s[i] > '9') return false;
  return s[4] == '\0';
}

static bool blobValid(const PtBlob &b) {
  if (b.ver != PT_VER || b.pad != 0 || b.crc != blobCrc(b)) return false;
  if (b.phase == PT_OFF) return b.restSec == 0 && b.leftSec == 0;
  if (b.phase != PT_PLAY && b.phase != PT_REST) return false;
  if (b.restSec < (uint32_t)PT_REST_MIN * 60u || b.restSec > (uint32_t)PT_REST_MAX * 60u) return false;
  if (b.phase == PT_PLAY && b.leftSec > (uint32_t)PT_PLAY_MAX * 60u) return false;
  if (b.phase == PT_REST && b.leftSec > b.restSec) return false;
  return true;
}

// quitada, o no estaba. Primero quitar: isKey tambien dice "no esta" cuando no la puede leer
static bool quita(Preferences &p, const char *key) { return p.remove(key) || !p.isKey(key); }

static bool saveBlob(PlayPhase ph, uint32_t restSec, uint32_t leftSec, uint32_t rtc) {
  Preferences p;
  if (!p.begin(PT_NS, false)) return false;
  bool ok;
  if (ph == PT_OFF) {
    // quitar las claves libera espacio incluso con la NVS llena. La copia antes: sola, al arrancar volveria
    ok = quita(p, "~st") && quita(p, "st");
  } else {
    PtBlob b = {};
    b.ver = PT_VER;
    b.phase = (uint8_t)ph;
    b.restSec = restSec;
    b.leftSec = leftSec;
    b.anchorRtc = rtc;
    b.crc = blobCrc(b);
    ok = blobPut(p, "st", &b, sizeof(b)) == sizeof(b);
  }
  p.end();
  return ok;
}

// lo que hay ahora en la RAM. La hora de referencia es la del reloj llevada hasta ahora con millis()
static void saveNow(uint32_t ms) {
  gSaveAt = ms;
  gSavePend = !saveBlob(gPhase, gRestSec, (gLeftMs + 999u) / 1000u, gAnchorRtc ? gAnchorRtc + gAnchorMs / 1000u : 0);
}

void playTimerBegin(uint32_t ms, uint32_t rtc) {
  char pinBuf[8] = "";
  PtBlob b = {};
  bool hasBlob = false;

  // con nvs.h, que distingue "no esta" de "no se deja leer". Un fallo puede ser de una vez: tres intentos
  nvs_handle_t h;
  esp_err_t e = ESP_FAIL;
  for (int i = 0; i < 3 && e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND; i++) e = nvs_open(PT_NS, NVS_READONLY, &h);
  if (e == ESP_OK) {
    hasBlob = nvsReadBlob(h, "st", &b, sizeof(b)) > 0 && blobValid(b);
    e = ESP_FAIL;
    for (int i = 0; i < 3 && e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND; i++) {
      size_t n = sizeof(pinBuf);
      e = nvs_get_str(h, "pin", pinBuf, &n);
    }
    nvs_close(h);
  }
  // hay codigo y no se puede leer: sigue puesto y ninguno vale. Si no, un niño pondria el suyo
  const bool hasPin = e != ESP_ERR_NVS_NOT_FOUND;
  if (e != ESP_OK || !pinValid(pinBuf)) pinBuf[0] = '\0';

  PlayPhase ph = PT_OFF;
  uint32_t restSec = 0, leftSec = 0;
  bool needSave = false;

  if (hasBlob && b.phase != PT_OFF) {
    ph = (PlayPhase)b.phase;
    restSec = b.restSec;
    // si el reloj se paro o retrocedio, nunca se alarga lo que quedaba
    uint32_t elapsed = (rtc > 0 && b.anchorRtc > 0 && rtc >= b.anchorRtc) ? (rtc - b.anchorRtc) : 0;
    if (ph == PT_PLAY) {
      if (elapsed >= b.leftSec) {
        uint32_t over = elapsed - b.leftSec;
        if (over >= restSec) {
          ph = PT_OFF;
          leftSec = 0;
        } else {
          ph = PT_REST;
          leftSec = restSec - over;
        }
      } else {
        leftSec = b.leftSec - elapsed;
      }
    } else {
      if (elapsed >= b.leftSec) {
        ph = PT_OFF;
        leftSec = 0;
      } else {
        leftSec = b.leftSec - elapsed;
      }
    }
    // guardar solo si cambio de fase apagada o si el reloj se perdio/llego
    if (ph != (PlayPhase)b.phase || (ph != PT_OFF && rtc > 0 && (b.anchorRtc == 0 || rtc < b.anchorRtc)))
      needSave = true;
  }

  portENTER_CRITICAL(&ptMux);
  gPhase = ph;
  gRestSec = ph == PT_OFF ? 0 : restSec;
  gLeftMs = leftSec * 1000UL;
  gGraceMs = 0;
  gLastMs = ms;
  gAnchorRtc = rtc;
  gAnchorMs = 0;
  gWarn5 = ph != PT_PLAY || leftSec <= 300u;
  gWarn1 = ph != PT_PLAY || leftSec <= 60u;
  gDriftCnt = 0;
  gSavePend = false;
  gHasPin = hasPin;
  memcpy(gPin, pinBuf, 5);
  gPinFails = 0;
  gPinWait = false;
  gPinWaitAt = 0;
  portEXIT_CRITICAL(&ptMux);
  if (needSave) saveNow(ms);
}

bool playTimerStart(uint16_t play, uint16_t rest, uint32_t ms, uint32_t rtc) {
  if (play > PT_PLAY_MAX || rest < PT_REST_MIN || rest > PT_REST_MAX) return false;
  uint32_t playSec = (uint32_t)play * 60u;
  uint32_t restSec = (uint32_t)rest * 60u;
  if (!saveBlob(PT_PLAY, restSec, playSec, rtc)) return false;

  portENTER_CRITICAL(&ptMux);
  gPhase = PT_PLAY;
  gRestSec = restSec;
  gLeftMs = playSec * 1000UL;
  gGraceMs = 0;
  gLastMs = ms;
  gAnchorRtc = rtc;
  gAnchorMs = 0;
  gWarn5 = play <= 5;
  gWarn1 = play <= 1;
  gDriftCnt = 0;
  gSavePend = false;
  portEXIT_CRITICAL(&ptMux);
  return true;
}

bool playTimerStop() {
  if (!saveBlob(PT_OFF, 0, 0, 0)) return false;

  portENTER_CRITICAL(&ptMux);
  gPhase = PT_OFF;
  gRestSec = 0;
  gLeftMs = 0;
  gGraceMs = 0;
  gAnchorRtc = 0;
  gAnchorMs = 0;
  gDriftCnt = 0;
  gSavePend = false;
  portEXIT_CRITICAL(&ptMux);
  return true;
}

void playTimerClockMoves() {
  if (gPhase == PT_OFF) return;
  gAnchorRtc = gAnchorMs = 0;  // la hora de antes ya no vale: playTimerTick toma la nueva y la guarda
  gDriftCnt = 0;
  saveNow(gLastMs);
}

PlayEvent playTimerTick(uint32_t ms, uint32_t rtc, bool busy) {
  if (gPhase == PT_OFF) {
    if (gSavePend && ms - gSaveAt >= SAVE_RETRY_MS) saveNow(ms);  // acabo y no se pudo quitar
    return PTE_NONE;
  }

  // con signo: el bucle toma `now` antes que el toque que la empieza, y salian 49 dias
  const int32_t since = (int32_t)(ms - gLastMs);
  const uint32_t dms = since > 0 ? (uint32_t)since : 0;
  ms = gLastMs += dms;
  gAnchorMs += dms;

  // detectar saltos reales de hora (NTP, otra ciudad, reloj recuperado) ignorando lecturas malas (0)
  bool reanchor = false;
  if (rtc > 0) {
    bool jump = gAnchorRtc == 0;
    if (!jump) {
      int64_t diff = (int64_t)rtc - (int64_t)(gAnchorRtc + gAnchorMs / 1000u);
      jump = diff >= 10 || diff <= -10;
    }
    if (jump) {
      if (gDriftCnt == 0) {
        gDriftRtc = rtc;
        gDriftMs = ms;
        gDriftCnt = 1;
      } else {
        uint32_t dt = (ms - gDriftMs + 500u) / 1000u;
        int64_t d2 = (int64_t)rtc - (int64_t)(gDriftRtc + dt);
        if (d2 >= -5 && d2 <= 5) {
          reanchor = true;
          gDriftCnt = 0;
        } else {
          gDriftRtc = rtc;
          gDriftMs = ms;
          gDriftCnt = 1;
        }
      }
    } else {
      gDriftCnt = 0;
    }
  }

  PlayPhase nextPh = gPhase;
  uint32_t nextLeftMs = gLeftMs;
  uint32_t nextGraceMs = gGraceMs;
  PlayEvent ev = PTE_NONE;
  bool phaseChanged = false;

  if (gPhase == PT_PLAY) {
    if (nextLeftMs > dms) {
      nextLeftMs -= dms;
    } else {
      uint32_t over = dms - nextLeftMs;
      nextLeftMs = 0;
      nextGraceMs += over;
    }
    if (nextLeftMs == 0 && (!busy || nextGraceMs >= (uint32_t)PT_GRACE_S * 1000UL)) {
      nextPh = PT_REST;
      nextLeftMs = gRestSec * 1000UL;
      nextGraceMs = 0;
      ev = PTE_REST;
      phaseChanged = true;
    } else if (nextLeftMs > 0) {
      uint32_t leftSec = (nextLeftMs + 999u) / 1000u;
      if (!gWarn1 && leftSec <= 60u) {
        gWarn1 = gWarn5 = true;
        ev = PTE_WARN1;
      } else if (!gWarn5 && leftSec <= 300u) {
        gWarn5 = true;
        ev = PTE_WARN5;
      }
    }
  } else if (gPhase == PT_REST) {
    if (nextLeftMs > dms) {
      nextLeftMs -= dms;
    } else {
      nextPh = PT_OFF;
      nextLeftMs = 0;
      ev = PTE_FREE;
      phaseChanged = true;
    }
  }

  if (phaseChanged || reanchor) {
    gAnchorRtc = nextPh == PT_OFF ? 0 : rtc;
    gAnchorMs = 0;
    gDriftCnt = 0;
  }

  portENTER_CRITICAL(&ptMux);
  gPhase = nextPh;
  gLeftMs = nextLeftMs;
  gGraceMs = nextGraceMs;
  if (nextPh == PT_OFF) gRestSec = 0;
  portEXIT_CRITICAL(&ptMux);

  if (phaseChanged || reanchor || (gSavePend && ms - gSaveAt >= SAVE_RETRY_MS)) saveNow(ms);
  return ev;
}

PlayPhase playTimerPhase() {
  portENTER_CRITICAL(&ptMux);
  PlayPhase ph = gPhase;
  portEXIT_CRITICAL(&ptMux);
  return ph;
}

uint32_t playTimerLeft() {
  portENTER_CRITICAL(&ptMux);
  uint32_t left = gPhase == PT_OFF ? 0 : (gLeftMs + 999u) / 1000u;
  portEXIT_CRITICAL(&ptMux);
  return left;
}

bool playPinSet() {
  portENTER_CRITICAL(&ptMux);
  bool set = gHasPin;
  portEXIT_CRITICAL(&ptMux);
  return set;
}

bool playPinPut(const char *pin) {
  if (!pinValid(pin)) return false;
  Preferences p;
  if (!p.begin(PT_NS, false)) return false;
  bool ok = p.putString("pin", pin) > 0;
  p.end();
  if (!ok) return false;

  portENTER_CRITICAL(&ptMux);
  memcpy(gPin, pin, 5);
  gHasPin = true;
  gPinFails = 0;
  gPinWait = false;
  gPinWaitAt = 0;
  portEXIT_CRITICAL(&ptMux);
  return true;
}

PinResult playPinTry(const char *pin, uint32_t ms) {
  portENTER_CRITICAL(&ptMux);
  if (!gHasPin) {
    portEXIT_CRITICAL(&ptMux);
    return PIN_BAD;
  }
  if (gPinWait) {
    // con signo: la otra tarea pudo tomar su ms justo antes de que empezara la espera
    const int32_t since = (int32_t)(ms - gPinWaitAt);
    if (since > -(int32_t)PIN_WAIT_MS && since < (int32_t)PIN_WAIT_MS) {
      portEXIT_CRITICAL(&ptMux);
      return PIN_WAIT;
    }
    gPinWait = false;
    gPinFails = 0;
  }
  bool ok = pinValid(pin) && memcmp(pin, gPin, 4) == 0;
  if (ok) {
    gPinFails = 0;
    portEXIT_CRITICAL(&ptMux);
    return PIN_OK;
  }
  if (++gPinFails >= PIN_TRIES) {
    gPinWait = true;
    gPinWaitAt = ms;
  }
  portEXIT_CRITICAL(&ptMux);
  return PIN_BAD;
}

bool playTimerClear() {
  // primero la cuenta: un descanso sin el codigo que lo abre dejaria la placa cerrada
  if (!playTimerStop()) return false;
  Preferences p;
  if (!p.begin(PT_NS, false)) return false;
  const bool ok = quita(p, "pin");
  p.end();
  if (!ok) return false;

  portENTER_CRITICAL(&ptMux);
  gHasPin = false;
  gPin[0] = '\0';
  gPinFails = 0;
  gPinWait = false;
  gPinWaitAt = 0;
  portEXIT_CRITICAL(&ptMux);
  return true;
}
