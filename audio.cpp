#include "audio.h"
#include "pin_config.h"
#include <Arduino.h>
#include <Wire.h>
#include <ESP_I2S.h>
#include <Preferences.h>

// ---------------------------------------------------------------------------
// Audio del TamaPoke: códec ES8311 (DAC -> amplificador PA -> altavoz) por I2S.
// Init del ES8311 portado del driver oficial de Espressif (esp-bsp), fijado a
// MCLK=4.096MHz (256*fs), 16kHz, 16-bit, esclavo I2S. Los efectos son tonos
// cuadrados (estilo Game Boy) sintetizados en una tarea aparte para no
// bloquear el loop de juego.
// ---------------------------------------------------------------------------

#define ES8311_ADDR 0x18
#define ES7210_ADDR 0x40  // los microfonos
#define SAMPLE_RATE 16000

static I2SClass i2s;
static bool gReady = false;
static bool gOn = true;
static bool gSleeping = false;
static uint8_t gVol = 0;           // nivel de volumen (audio.h): 0 alto, 1 medio, 2 bajo
static bool gIdle = false;          // sin interaccion reciente (ver power.h): el amplificador consume en reposo
static uint32_t gAmpHoldUntil = 0;  // un efecto pedido en reposo mantiene el amplificador encendido hasta aqui
static bool gAmpHold = false;       // (indicador aparte: asi la comparacion no falla al dar la vuelta millis())
static uint32_t gAmpOnAt = 0;       // cuando se encendio el amplificador
static uint32_t gVoiceUntil = 0;    // una voz de un amigo: amplificador encendido hasta aqui, aun durmiendo
static bool gVoiceHold = false;
static QueueHandle_t gQ = nullptr;
struct AudioReq {
  uint8_t id;    // efecto (SFX_*)
  int16_t *pcm;  // o una voz: muestras mono en PSRAM, que se liberan al acabar
  uint32_t n;
  uint32_t voz;  // la cuenta de voiceStop al pedirla: si ya es otra, no suena
  bool graba;    // al reves: llenar pcm con los microfonos (y no es suyo: no lo libera)
  bool mensaje;  // un mensaje grabado: con su volumen (msgAmp)
};
static volatile uint32_t gVoz = 0;
static volatile bool gMic = false, gMicStop = false;  // grabando (o a punto); que pare
static volatile uint32_t gMicN = 0;
static volatile int gMicPeak = 0;

// El NS4150B tarda bastante mas de 8 ms en estabilizarse tras cada apagado, asi
// que encenderlo justo antes de cada efecto se comia los cortos: el jingle de
// arranque (440 ms) se oia y los pitidos de 35 ms no. Se deja encendido mientras
// haya sonido y la mascota este despierta, como en el ejemplo verificado de
// Waveshare, y solo se apaga al dormir o al silenciar.
static void updateAmplifierPower() {
  // gReady evita encenderlo en una placa donde el codec no arranco: ahi el
  // amplificador solo aportaria siseo, porque no va a sonar nada.
  if (gAmpHold && (int32_t)(gAmpHoldUntil - millis()) <= 0) gAmpHold = false;
  if (gVoiceHold && (int32_t)(gVoiceUntil - millis()) <= 0) gVoiceHold = false;
  bool idleOff = gIdle && !gAmpHold;
  static int last = -1;  // solo se escribe el pin si cambia
  int want = (gReady && gOn && !gMic && ((!gSleeping && !idleOff) || gVoiceHold)) ? HIGH : LOW;
  if (want != last) {
    last = want;
    if (want == HIGH) gAmpOnAt = millis();
    digitalWrite(PA, want);
  }
}

// ---- I2C del códec ----
static bool chipW(uint8_t chip, uint8_t reg, uint8_t val) {
  Wire.beginTransmission(chip);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}
static bool esW(uint8_t reg, uint8_t val) { return chipW(ES8311_ADDR, reg, val); }
static uint8_t esR(uint8_t reg) {
  Wire.beginTransmission(ES8311_ADDR);
  Wire.write(reg);
  Wire.endTransmission(false);
  Wire.requestFrom(ES8311_ADDR, 1);
  return Wire.available() ? Wire.read() : 0;
}

// Secuencia de init VERIFICADA EN ESTA PLACA (proyecto PlaneRadar2.0, misma
// Waveshare 1.75). Clave: reloj DERIVADO DEL BCLK (reg01=0xBF, sin MCLK externo)
// y referencia interna que alimenta el DAC (reg44=0x58); sin esos dos el codec
// respondia por I2C pero no salia audio. 16kHz, 16-bit, esclavo I2S.
static bool es8311Init() {
  Wire.beginTransmission(ES8311_ADDR);
  if (Wire.endTransmission() != 0) return false;

  // open()
  esW(0x0D, 0xFA); esW(0x44, 0x08); esW(0x44, 0x08);  // power up + quirk de 1a escritura
  esW(0x01, 0x30); esW(0x02, 0x00); esW(0x03, 0x10); esW(0x16, 0x24);
  esW(0x04, 0x10); esW(0x05, 0x00); esW(0x0B, 0x00); esW(0x0C, 0x00);
  esW(0x10, 0x1F); esW(0x11, 0x7F);
  esW(0x00, 0x80); esW(0x00, 0x80);                   // reset clock, esclavo
  esW(0x01, 0xBF);                                    // clk src = BCLK (sin MCLK externo)
  { uint8_t r = esR(0x06); r &= ~0x20; esW(0x06, r); }  // SCLK no invertido
  esW(0x13, 0x10); esW(0x1B, 0x0A); esW(0x1C, 0x6A);
  esW(0x44, 0x58);                                    // referencia interna -> alimenta el DAC

  // config_sample(): BCLK*8 = DIG_MCLK
  esW(0x02, 0x18); esW(0x05, 0x00); esW(0x03, 0x10); esW(0x04, 0x20);
  { uint8_t r = esR(0x07); r &= 0xC0; esW(0x07, r); }
  esW(0x08, 0xFF);
  { uint8_t r = esR(0x06); r &= 0xE0; r |= 0x03; esW(0x06, r); }  // bclk_div=4

  // formato I2S 16-bit
  esW(0x09, 0x0C); esW(0x0A, 0x0C);

  // start() DAC esclavo
  esW(0x00, 0x80); esW(0x01, 0xBF); esW(0x09, 0x0C); esW(0x0A, 0x0C);
  esW(0x17, 0xBF); esW(0x0E, 0x02); esW(0x12, 0x00); esW(0x14, 0x1A);
  esW(0x0D, 0x01); esW(0x15, 0x40); esW(0x37, 0x08); esW(0x45, 0x00);

  // volumen + unmute
  esW(0x32, 0xBF);                                    // volumen DAC ~0 dB
  { uint8_t r = esR(0x31); r &= 0x9F; esW(0x31, r); }  // unmute
  return true;
}

// Los microfonos: los registros del driver de Espressif (esp-bsp, es7210.c) para 16 kHz, 16 bits, I2S y MCLK de
// 4,096 MHz, con 30 dB de ganancia. Probado en esta placa: en silencio -65 dBFS, y una voz normal 30 dB por encima
static bool es7210Init() {
  static const uint8_t R[][2] = {
    { 0x00, 0xFF }, { 0x00, 0x32 }, { 0x09, 0x30 }, { 0x0A, 0x30 }, { 0x23, 0x2A }, { 0x22, 0x0A }, { 0x21, 0x2A },
    { 0x20, 0x0A }, { 0x11, 0x60 }, { 0x12, 0x00 }, { 0x40, 0xC3 }, { 0x41, 0x70 }, { 0x42, 0x70 },
    { 0x43, 0x1A }, { 0x44, 0x1A }, { 0x45, 0x1A }, { 0x46, 0x1A },  // ganancia
    { 0x47, 0x08 }, { 0x48, 0x08 }, { 0x49, 0x08 }, { 0x4A, 0x08 },
    { 0x07, 0x20 }, { 0x02, 0xC1 }, { 0x04, 0x01 }, { 0x05, 0x00 }, { 0x06, 0x04 }, { 0x4B, 0x0F }, { 0x4C, 0x0F },
    { 0x00, 0x71 }, { 0x00, 0x41 } };
  for (auto &r : R)
    if (!chipW(ES7210_ADDR, r[0], r[1])) return false;
  return true;
}
static void es7210Off() {  // apagados del todo: solo gastan mientras se graba
  static const uint8_t R[][2] = { { 0x47, 0xFF }, { 0x48, 0xFF }, { 0x49, 0xFF }, { 0x4A, 0xFF }, { 0x4B, 0xFF },
                                  { 0x4C, 0xFF }, { 0x40, 0xC0 }, { 0x01, 0x7F }, { 0x06, 0x07 } };
  for (auto &r : R) chipW(ES7210_ADDR, r[0], r[1]);
}

// ---- sintetizador de tono cuadrado ----
struct Note { uint16_t f, ms; };

static const Note N_TAP[]    = {{880, 35}};
static const Note N_EAT[]    = {{660, 45}, {0, 12}, {660, 45}};
static const Note N_PLAY[]   = {{784, 45}, {988, 60}};
static const Note N_HEART[]  = {{1047, 55}, {1319, 90}};
static const Note N_HATCH[]  = {{523, 80}, {659, 80}, {784, 110}, {1047, 170}};
static const Note N_EVOLVE[] = {{523, 80}, {659, 80}, {784, 80}, {1047, 90}, {1319, 230}};
static const Note N_MEDAL[]  = {{784, 70}, {0, 25}, {784, 70}, {0, 25}, {1047, 200}};
static const Note N_DENY[]   = {{300, 110}, {200, 170}};
static const Note N_BYE[]    = {{784, 150}, {659, 150}, {523, 280}};
static const Note N_LEVEL[]  = {{784, 70}, {1047, 130}};

struct SfxDef { const Note *n; uint8_t len; };
static const SfxDef SFX[SFX_COUNT] = {
  {N_TAP, 1}, {N_EAT, 3}, {N_PLAY, 2}, {N_HEART, 2}, {N_HATCH, 4},
  {N_EVOLVE, 5}, {N_MEDAL, 5}, {N_DENY, 2}, {N_BYE, 3}, {N_LEVEL, 2},
};

static int16_t buf[256 * 2];  // estéreo intercalado (L=R)

// reproduce un tono (o silencio si f==0) con rampa de ataque/caida anti-click
static void playTone(uint16_t f, uint16_t ms) {
  int total = SAMPLE_RATE * ms / 1000;
  int half = f ? (SAMPLE_RATE / (2 * f)) : 0;  // medio periodo en muestras
  const int16_t amp = sfxAmp(gVol);
  int phase = 0, done = 0;
  bool high = true;
  while (done < total) {
    int n = total - done; if (n > 256) n = 256;
    for (int i = 0; i < n; i++) {
      int16_t s = 0;
      if (f) {
        s = high ? amp : -amp;
        int idx = done + i;
        if (idx < 64) s = (int16_t)(s * idx / 64);                 // ataque
        else if (idx > total - 96) s = (int16_t)(s * (total - idx) / 96);  // caida
        if (++phase >= half) { phase = 0; high = !high; }
      }
      buf[i * 2] = s; buf[i * 2 + 1] = s;
    }
    i2s.write((uint8_t *)buf, n * 4);
    done += n;
  }
}

// una voz grabada (16 kHz mono): al volumen de ajustes (amp: sfxAmp, o msgAmp si es un mensaje;
// 5000 es entera) y con rampa al principio y al final, que no chasque. Se corta si se silencia
static void playPcm(const int16_t *s, uint32_t total, uint32_t voz, int32_t amp) {
  for (uint32_t done = 0; done < total && gOn && gVoz == voz;) {
    uint32_t n = total - done;
    if (n > 256) n = 256;
    for (uint32_t i = 0; i < n; i++) {
      uint32_t idx = done + i;
      int32_t v = (int32_t)s[idx] * amp / 5000;
      if (idx < 64) v = v * (int32_t)idx / 64;
      else if (idx + 64 > total) v = v * (int32_t)(total - idx) / 64;
      buf[i * 2] = (int16_t)v;
      buf[i * 2 + 1] = (int16_t)v;
    }
    i2s.write((uint8_t *)buf, n * 4);
    done += n;
  }
}

// los dos microfonos juntos, a mono
static void recPcm(int16_t *pcm, uint32_t cap) {
  // lo que ya estaba en la cola del I2S es de antes (y al encenderse, un chasquido): fuera, 128 ms
  for (int k = 0; k < 8 && !gMicStop; k++) i2s.readBytes((char *)buf, sizeof(buf));
  int vacio = 0;
  uint32_t n = 0;
  while (n < cap && !gMicStop && vacio < 3) {
    uint32_t b = i2s.readBytes((char *)buf, sizeof(buf)) / 4;
    vacio = b ? 0 : vacio + 1;  // no llega nada: no se queda esperando para siempre
    int top = 0;
    for (uint32_t i = 0; i < b && n < cap; i++, n++) {
      int v = (buf[i * 2] + buf[i * 2 + 1]) / 2;
      pcm[n] = (int16_t)v;
      if (v < 0) v = -v;
      if (v > top) top = v;
    }
    if (top > gMicPeak) gMicPeak = top;
    gMicN = n;
  }
  gMic = false;
}

static void audioTask(void *) {
  AudioReq r;
  for (;;) {
    if (!xQueueReceive(gQ, &r, portMAX_DELAY)) continue;
    if (r.graba) {
      recPcm(r.pcm, r.n);
      continue;
    }
    // los efectos callan con la mascota dormida; la voz de un amigo no: la pide quien abre su correo
    bool suena = gOn && gReady && (r.pcm ? true : !gSleeping && r.id < SFX_COUNT);
    if (suena) {
      // el NS4150B tarda mas de 8 ms en estabilizarse: si se acaba de encender, el efecto espera
      int32_t since = (int32_t)(millis() - gAmpOnAt);
      if (since >= 0 && since < 50) vTaskDelay(pdMS_TO_TICKS(50 - since));
      if (r.pcm) playPcm(r.pcm, r.n, r.voz, r.mensaje ? msgAmp(gVol) : sfxAmp(gVol));
      else
        for (uint8_t i = 0; i < SFX[r.id].len; i++) playTone(SFX[r.id].n[i].f, SFX[r.id].n[i].ms);
    }
    free(r.pcm);  // la voz se libera siempre (tambien si al final no sono)
  }
}

void audioBegin() {
  // I2S primero: arranca el MCLK que necesita el códec para engancharse
  pinMode(PA, OUTPUT);
  digitalWrite(PA, LOW);   // hasta saber si el sonido esta activado

  i2s.setPins(I2S_BCK_IO, I2S_WS_IO, I2S_DO_IO, I2S_DI_IO, I2S_MCK_IO);
  if (!i2s.begin(I2S_MODE_STD, SAMPLE_RATE, I2S_DATA_BIT_WIDTH_16BIT,
                 I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
    Serial.println("I2S begin fallo");
    return;
  }
  if (!es8311Init()) { Serial.println("ES8311 no responde (audio off)"); return; }
  es7210Off();  // un reinicio en plena grabacion los dejaba encendidos

  Preferences p;
  p.begin("tamapoke", true);
  gOn = p.getBool("snd", true);
  gVol = p.getUChar("vol", 0) % VOL_LEVELS;
  p.end();

  gReady = true;
  updateAmplifierPower();
  gQ = xQueueCreate(8, sizeof(AudioReq));
  xTaskCreatePinnedToCore(audioTask, "audio", 4096, nullptr, 1, nullptr, 0);
  sfxPlay(SFX_HATCH);  // jingle de arranque (confirma que suena)
}

bool audioBusy() {
  return gMic || (gAmpHold && (int32_t)(gAmpHoldUntil - millis()) > 0) ||
         (gVoiceHold && (int32_t)(gVoiceUntil - millis()) > 0);  // una voz sonando tampoco deja dormir la CPU
}

void sfxPlay(uint8_t id) {
  if (gReady && gOn && gQ && !gMic) {
    if (gIdle) {  // un aviso en reposo (p. ej. "listo para evolucionar") tiene que oirse
      gAmpHoldUntil = millis() + 4000;
      gAmpHold = true;
      updateAmplifierPower();
    }
    AudioReq r = { id, nullptr, 0, 0, false, false };
    xQueueSend(gQ, &r, 0);  // descarta si la cola esta llena
  }
}

bool voicePlay(int16_t *pcm, uint32_t n, bool mensaje) {
  if (!pcm || !n || !gReady || !gOn || !gQ || gMic) return false;
  // en reposo, o con la mascota dormida, el amplificador esta apagado: que se encienda lo que dura
  // la voz, contando desde lo que ya tenga por delante (otra voz en cola: nunca se acorta)
  uint32_t now = millis(), antes = gVoiceUntil;
  bool habia = gVoiceHold && (int32_t)(gVoiceUntil - now) > 0;
  gVoiceUntil = (habia ? gVoiceUntil : now) + n / (SAMPLE_RATE / 1000) + 1500;
  gVoiceHold = true;
  updateAmplifierPower();
  AudioReq r = { 0, pcm, n, gVoz, false, mensaje };
  if (xQueueSend(gQ, &r, 0) == pdTRUE) return true;
  gVoiceUntil = antes;  // no entro en la cola: lo de antes, como estaba
  gVoiceHold = habia;
  updateAmplifierPower();
  return false;
}

void voiceStop() {
  gVoz = gVoz + 1;
  gVoiceHold = false;
}

bool micStart(int16_t *pcm, uint32_t cap) {
  if (!pcm || !gReady || !gQ || gMic) return false;
  voiceStop();
  if (!es7210Init()) return false;
  gMicStop = false;
  gMicN = 0;
  gMicPeak = 0;
  gMic = true;
  updateAmplifierPower();  // el altavoz, callado
  AudioReq r = { 0, pcm, cap, 0, true, false };
  if (xQueueSend(gQ, &r, 0) == pdTRUE) return true;
  gMic = false;
  es7210Off();
  return false;
}
void micStop() {
  gMicStop = true;
  for (int i = 0; i < 100 && gMic; i++) delay(2);  // acaba el trozo que lleva (16 ms) antes de apagarlos
  es7210Off();
}
bool micOn() { return gMic; }
uint32_t micCount() { return gMicN; }
int micPeak() {
  int p = gMicPeak;
  gMicPeak = 0;
  return p;
}

void audioSetEnabled(bool on) {
  gOn = on;
  updateAmplifierPower();
  Preferences p;
  p.begin("tamapoke", false);
  p.putBool("snd", on);
  p.end();
}
bool audioEnabled() { return gOn; }

void audioSetVolume(uint8_t level) {
  gVol = level % VOL_LEVELS;
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("vol", gVol);
  p.end();
}
uint8_t audioVolume() { return gVol; }

void audioSetSleeping(bool sleeping) {
  if (gSleeping == sleeping) return;
  gSleeping = sleeping;
  updateAmplifierPower();  // durmiendo no hay efectos: amp apagado, sin consumo
}

void audioSetIdle(bool idle) {
  gIdle = idle;
  updateAmplifierPower();  // tambien cuando vence el mantenimiento de un aviso
}
