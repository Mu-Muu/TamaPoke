// audio.cpp de verdad, con el codec, el I2S y la cola de mentira: lo que sale por el altavoz y lo que entra
// por los microfonos. La tarea corre cuando se le dice (tarea()) y vuelve cuando no le queda nada
#include "framework.h"
#include <Arduino.h>
#include <Preferences.h>
#include <deque>
#include <string>
#include <vector>

namespace placa {
static std::vector<int16_t> suena;  // lo que ha salido (el canal izquierdo)
static int16_t entra = 0;           // lo que oyen los microfonos: una cuenta que sube
static uint32_t paraEn = 0;         // a las tantas lecturas, sueltan el boton (0: nunca)
static int amp = -1;
static void soltar();

struct {
  void beginTransmission(int) {}
  void write(int) {}
  int endTransmission(bool = true) { return 0; }
  void requestFrom(int, int) {}
  int available() { return 1; }
  int read() { return 0; }
} Wire;
enum { I2S_MODE_STD, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH };
struct I2SClass {
  void setPins(int, int, int, int, int) {}
  bool begin(int, int, int, int, int) { return true; }
  size_t write(const uint8_t *b, size_t n) {
    for (size_t i = 0; i + 3 < n; i += 4) suena.push_back(((const int16_t *)b)[i / 2]);
    return n;
  }
  size_t readBytes(char *b, size_t n) {
    for (size_t i = 0; i < n / 4; i++, entra++) ((int16_t *)b)[i * 2] = ((int16_t *)b)[i * 2 + 1] = entra;
    if (paraEn && !--paraEn) soltar();
    return n;
  }
};
typedef std::deque<std::string> *QueueHandle_t;
struct Vacia {};
#ifndef pdTRUE
enum { pdTRUE = 1 };
#endif
#ifndef portMAX_DELAY
enum { portMAX_DELAY = 0 };
#endif
enum { LOW, HIGH };
static size_t largo;
static QueueHandle_t xQueueCreate(int, size_t n) { largo = n; return new std::deque<std::string>; }
static int xQueueSend(QueueHandle_t q, const void *p, int) {
  if (q->size() >= 8) return 0;
  q->push_back(std::string((const char *)p, largo));
  return pdTRUE;
}
static int xQueueReceive(QueueHandle_t q, void *p, int) {
  if (q->empty()) throw Vacia();
  memcpy(p, q->front().data(), largo);
  q->pop_front();
  return pdTRUE;
}
#define xTaskCreatePinnedToCore(...) ((void)0)
#define vTaskDelay(ms) ((void)0)
#define pdMS_TO_TICKS(ms) (ms)
#define pinMode(...) ((void)0)
#define digitalWrite(pin, v) (amp = (v))
#include "../audio.cpp"
#undef digitalWrite
#undef pinMode

static void soltar() { gMicStop = true; }
static void tarea() {
  try { audioTask(nullptr); } catch (Vacia &) {}
}
static void enciende(uint8_t vol) {
  if (!gReady) audioBegin();
  tarea();
  audioSetEnabled(true);
  audioSetVolume(vol);
  audioSetSleeping(false);
  audioSetIdle(false);
  suena.clear();
}
static int16_t *voz(uint32_t n) {
  int16_t *p = (int16_t *)malloc(n * 2);
  for (uint32_t i = 0; i < n; i++) p[i] = 10000;
  return p;
}
}  // namespace placa
using namespace placa;

TEST(audio, cada_sonido_con_su_volumen) {
  const int PITIDO[] = { 5000, 2000, 700 }, VOZ[] = { 10000, 4000, 1400 }, MENSAJE[] = { 10000, 8000, 4400 };
  for (int v = 0; v < 3; v++) {
    enciende(v);
    placa::sfxPlay(placa::SFX_TAP);
    tarea();
    CHECK_EQ((int)suena.size(), 35 * 16);
    CHECK_EQ(abs((int)suena[200]), PITIDO[v]);
    for (bool mensaje : { false, true }) {
      suena.clear();
      CHECK(placa::voicePlay(voz(3000), 3000, mensaje));
      tarea();
      CHECK_EQ((int)suena.size(), 3000);
      CHECK_EQ((int)suena[1500], mensaje ? MENSAJE[v] : VOZ[v]);
      CHECK(abs((int)suena[0]) < 200 && abs((int)suena[2999]) < 200);  // sin chasquido
    }
  }
}

TEST(audio, en_silencio_no_suena_nada) {
  enciende(0);
  placa::audioSetEnabled(false);
  int16_t *p = voz(500);
  CHECK(!placa::voicePlay(p, 500, true));
  free(p);
  placa::sfxPlay(placa::SFX_TAP);
  tarea();
  CHECK(suena.empty());
  CHECK_EQ(amp, (int)LOW);
}

TEST(audio, grabar_llena_lo_que_se_le_da_y_no_lo_suelta) {
  enciende(0);
  std::vector<int16_t> pcm(4001, -7);  // la ultima no es suya
  entra = 0;
  for (int vez = 0; vez < 2; vez++) {  // y otra vez detras
    const int16_t desde = entra;
    CHECK(placa::micStart(pcm.data(), 4000));
    CHECK(placa::micOn());
    CHECK_EQ(amp, (int)LOW);  // el altavoz, callado
    CHECK(!placa::micStart(pcm.data(), 4000));
    int16_t *p = voz(100);
    CHECK(!placa::voicePlay(p, 100, true));
    free(p);
    placa::sfxPlay(placa::SFX_TAP);
    tarea();
    CHECK(!placa::micOn());
    placa::micStop();
    CHECK_EQ(placa::micCount(), 4000u);
    CHECK_EQ((int)pcm[0], desde + 8 * 256);  // sin los 128 ms de antes
    CHECK_EQ((int)pcm[3999], desde + 8 * 256 + 3999);
    CHECK_EQ((int)pcm[4000], -7);
    CHECK_EQ(placa::micPeak(), (int)pcm[3999]);
    CHECK(suena.empty());
  }
  CHECK(placa::voicePlay(voz(100), 100, true));  // y despues, suena
  tarea();
  CHECK_EQ((int)suena.size(), 100);
}

TEST(audio, soltar_el_boton_corta_ahi) {
  enciende(0);
  std::vector<int16_t> pcm(16000);
  paraEn = 8 + 5;
  CHECK(placa::micStart(pcm.data(), 16000));
  tarea();
  CHECK(!placa::micOn());
  CHECK_EQ(placa::micCount(), 5u * 256);
}

TEST(audio, voiceStop_calla_lo_que_esperaba) {
  enciende(0);
  CHECK(placa::voicePlay(voz(500), 500, true));
  placa::voiceStop();
  CHECK(placa::voicePlay(voz(300), 300, true));
  tarea();
  CHECK_EQ((int)suena.size(), 300);
}
