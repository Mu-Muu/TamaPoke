#include "board.h"
#include "framework.h"
#include "shim/TouchDrvCSTXXX.hpp"
#include "shim/esp_sleep.h"
#include "../../pin_config.h"
#include "../../places.h"
#include "../../power.h"
#include "../../audio.h"
#include <atomic>
#include <condition_variable>
#include <dirent.h>
#include <exception>
#include <math.h>
#include <mutex>
#include <signal.h>
#include <sys/mman.h>
#include <sys/wait.h>
#include <thread>
#include <time.h>
#include <unistd.h>

void setup();
void loop();

// ---------- lo que comparten las dos placas (y la prueba): un diario por placa, que la otra lee ----------
#define DIARIO (24u << 20)
struct Comun {
  uint32_t apuntes[64];
  std::atomic<uint32_t> reloj[2], n[2];
  std::atomic<bool> fin[2];
  uint8_t d[2][DIARIO];
};
static Comun *comun = nullptr;
static bool dos = false;
static int yo = 0;
int turnoDe() { return yo; }
uint32_t &apunta(int i) { return comun->apuntes[i]; }
static struct ApuntesACero { ApuntesACero() { gAntesDeCada = [] { if (comun) memset(comun->apuntes, 0, sizeof(comun->apuntes)); }; } } apuntesACero;

static uint8_t miId = 1;
// en la placa la zona horaria es UTC (rtcbat.cpp cuenta con ello con mktime)
static struct PonUtc { PonUtc() { setenv("TZ", "UTC0", 1), tzset(); } } ponUtc;
static int64_t horaCero = 0;  // la de pared cuando millis() era 0
int64_t boardWall() { return horaCero + millis() / 1000; }
void boardSetWall(int64_t e) { horaCero = e - millis() / 1000; }
void horaSalta(int64_t s) { horaCero += s; }
static uint32_t rnd = 1;
uint32_t esp_random() { return rnd = rnd * 1664525u + 1013904223u; }

// time() de la placa: la UTC que puso el NTP (net.cpp); sin el, cuenta desde el encendido
extern int64_t gUtcCero;
#ifndef __THROW
#define __THROW
#endif
extern "C" time_t time(time_t *t) __THROW {
  const time_t v = gUtcCero + millis() / 1000;
  if (t) *t = v;
  return v;
}

// ---------- el tiempo y las dos tareas: solo corre una cada vez, y se turnan al esperar ----------
static std::mutex mx;
static std::condition_variable cv;
static int turno = 0;  // 0 el bucle, 1 la tarea de red
static thread_local int soy = 0;
static bool hayTarea = false;
static uint32_t despierta = 0;
static std::exception_ptr rota;  // lo que lanzo la tarea (un corte, un reinicio)

static void cede(int a) {
  std::unique_lock<std::mutex> l(mx);
  turno = a;
  cv.notify_all();
  cv.wait(l, [] { return turno == soy; });
}
static void tareaTurno() {
  if (!hayTarea || (int32_t)(millis() - despierta) < 0) return;
  cede(1);
  if (rota) std::rethrow_exception(rota);
}
int xTaskCreatePinnedToCore(void (*f)(void *), const char *, uint32_t, void *arg, int, TaskHandle_t *out, int) {
  static int h;
  if (out) *out = &h;
  if (hayTarea) abort();  // solo hay una
  hayTarea = true;
  despierta = millis() + 1;
  std::thread([=] {
    soy = 1;
    {
      std::unique_lock<std::mutex> l(mx);
      cv.wait(l, [] { return turno == 1; });
    }
    try { f(arg); } catch (...) { rota = std::current_exception(); }
    cede(0);  // y ya no vuelve
  }).detach();
  return pdPASS;
}
// De las dos placas corre solo una: la que va mas atrasada, y a la par la primera. Asi todo sale igual siempre, por
// ocupado que este el ordenador
static void miTurno() {
  const uint32_t t = millis();
  comun->reloj[yo].store(t);
  while (!comun->fin[!yo]) {
    const int32_t va = (int32_t)(comun->reloj[!yo].load() - t);
    if (va > 0 || (va == 0 && yo == 0)) break;
    usleep(20);
  }
}
void radioReparte();  // net.cpp
static void avanza(uint32_t ms) {  // aqui, y solo aqui, pasa el tiempo
  while (ms) {
    const uint32_t d = std::min(ms, 10u);
    mockAdvanceMillis(d);
    ms -= d;
    if (dos) miTurno();
    radioReparte();
    tareaTurno();
  }
}
static void espera(uint32_t ms) {
  if (!soy) return avanza(ms);
  despierta = millis() + (ms ? ms : 1);
  cede(0);
}

uint32_t gCerrojoMax = 0;
static std::map<void *, int> dueno;
static std::vector<void *> cogidos[2];
static std::set<std::pair<void *, void *>> orden;
static int coge(SemaphoreHandle_t m, uint32_t ms) {
  const uint32_t t0 = millis();
  while (dueno.count(m)) {
    if (dueno[m] == soy) { testFail(__FILE__, __LINE__, "la misma tarea coge dos veces un cerrojo"); abort(); }
    if (millis() - t0 >= ms) return 0;
    if (millis() - t0 > 120000) { testFail(__FILE__, __LINE__, "un cerrojo que no se suelta"); abort(); }
    espera(5);
  }
  if (!soy) gCerrojoMax = std::max(gCerrojoMax, millis() - t0);
  if (ms) {  // las que esperan, siempre en el mismo orden
    for (void *h : cogidos[soy]) {
      if (orden.count({ m, h })) testFail(__FILE__, __LINE__, "dos cerrojos cogidos en un orden y en el otro");
      orden.insert({ h, m });
    }
  }
  dueno[m] = soy;
  cogidos[soy].push_back(m);
  gMockTaken++;
  return 1;
}
static void suelta(SemaphoreHandle_t m) {
  dueno.erase(m);
  auto &v = cogidos[soy];
  v.erase(std::find(v.begin(), v.end(), m));
  gMockTaken--;
}

struct MockQueue { size_t cabe, mide; std::vector<std::string> v; };
QueueHandle_t xQueueCreate(int n, size_t size) { return new MockQueue{ (size_t)n, size, {} }; }
int xQueueSend(QueueHandle_t q, const void *v, uint32_t) {
  if (q->v.size() >= q->cabe) return pdFALSE;
  q->v.emplace_back((const char *)v, q->mide);
  return pdTRUE;
}
int xQueueReceive(QueueHandle_t q, void *v, uint32_t ms) {
  for (const uint32_t t0 = millis(); q->v.empty(); espera(10))
    if (millis() - t0 >= ms) return pdFALSE;
  memcpy(v, q->v[0].data(), q->mide);
  q->v.erase(q->v.begin());
  return pdTRUE;
}
void xQueueReset(QueueHandle_t q) { q->v.clear(); }
void xQueueOverwrite(QueueHandle_t q, const void *v) { q->v.clear(); xQueueSend(q, v, 0); }
void vQueueDelete(QueueHandle_t q) { delete q; }

// ---------- el diario (net.cpp): que y cuando; la otra lo ve pasados 20 ms ----------
void diarioEscribe(uint8_t que, const std::string &s) {
  std::atomic<uint32_t> &n = comun->n[yo];
  uint32_t p = n.load(), t = millis(), len = s.size();
  if (p + len + 9 > DIARIO) abort();
  uint8_t *b = comun->d[yo] + p;
  memcpy(b, &t, 4), b[4] = que, memcpy(b + 5, &len, 4), memcpy(b + 9, s.data(), len);
  n.store(p + 9 + len);
}
bool diarioLee(int de, uint32_t &p, uint8_t &que, std::string &s, uint32_t &t) {  // de: 0 el mio, 1 el de la otra
  const int k = de ? !yo : yo;
  if (p >= comun->n[k].load()) return false;
  const uint8_t *b = comun->d[k] + p;
  uint32_t len;
  memcpy(&t, b, 4);
  if ((int32_t)(millis() - t) < 20) return false;
  que = b[4];
  memcpy(&len, b + 5, 4);
  s.assign((const char *)b + 9, len);
  p += 9 + len;
  return true;
}
esp_err_t esp_read_mac(uint8_t *m, int) { const uint8_t v[6] = { 0x24, 0x58, 0x7C, 0, 0, miId }; memcpy(m, v, 6); return ESP_OK; }

// ---------- dedo, botones, bateria ----------
MockPmu gPmu;
void XPowersPMU::shutdown() { gPmu.apagada = true; }
static bool abajo = false;
static int dx = 0, dy = 0;
static void (*isr)() = nullptr;
void attachInterrupt(int, void (*f)(), int) { isr = f; }
int digitalRead(int pin) { return pin == TP_INT && abajo ? LOW : HIGH; }
uint8_t TouchDrvCST92xx::getPoint(int16_t *x, int16_t *y, uint8_t) { *x = dx, *y = dy; return abajo; }
void dedo(int x, int y) { abajo = true, dx = x, dy = y; if (isr) isr(); }
void levanta() { abajo = false; if (isr) isr(); }
void toca(int x, int y) { dedo(x, y); pasa(60); levanta(); pasa(60); }
void desliza(int x0, int y0, int x1, int y1, uint32_t ms) {
  const int n = ms / 20 + 1;
  for (int i = 0; i <= n; i++) dedo(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n), vuelta();
  levanta();
  pasa(60);
}
void botonPwr() { gPmu.corta = true; pasa(300); }

// ---------- acelerometro (QMI8658): la FIFO, a 62,5 Hz ----------
TwoWire Wire;
static float grav[3] = { 0, 0, FACE_UP_SIGN };  // boca arriba en la mesa
static uint32_t agitaHasta = 0, imuT = 0, imuN = 0;
static uint8_t dir = 0, reg = 0, ctrl9 = 0;
static int escritos = 0;
static std::string fifo;
static size_t fifoP = 0;
void gravedad(float x, float y, float z) { grav[0] = x, grav[1] = y, grav[2] = z; }
void agita(uint32_t ms) { agitaHasta = millis() + ms; pasa(ms); }
static uint32_t muestras() { return std::min((millis() - imuT) / 16, 128u); }
static void llenaFifo() {
  fifo.clear(), fifoP = 0;
  for (uint32_t n = muestras(); n; n--, imuN++)
    for (int e = 0; e < 3; e++) {
      const float a = grav[e] + ((int32_t)(agitaHasta - millis()) > 0 ? (imuN / 3 % 2 ? 2.6f : -2.6f) : 0);
      const int16_t v = (int16_t)std::max(-32768.f, std::min(32767.f, a * 4096));
      fifo += (char)(v & 0xFF);
      fifo += (char)(v >> 8);
    }
  imuT = millis();
}
void TwoWire::beginTransmission(int a) { dir = a, escritos = 0; }
void TwoWire::write(uint8_t v) {
  if (!escritos++) { reg = v; return; }
  if (reg == 0x0A) { ctrl9 = v; if (v == 5) llenaFifo(); }
}
int TwoWire::endTransmission(bool) { return 0; }
static std::string leido;
int TwoWire::requestFrom(int, int n) {
  leido.assign(n, 0);
  if (reg == 0x15) { const uint32_t w = muestras() * 3; leido[0] = (char)w; if (n > 1) leido[1] = (char)(w >> 8); }
  if (reg == 0x2D) leido[0] = ctrl9 ? (char)0x80 : 0;
  if (reg == 0x17)
    for (char &c : leido) c = fifoP < fifo.size() ? fifo[fifoP++] : 0;
  return n;
}
int TwoWire::read() { const uint8_t c = leido.empty() ? 0 : leido[0]; if (!leido.empty()) leido.erase(0, 1); return c; }

// ---------- dormir y reiniciar ----------
static uint32_t duermeMs = 0;
static bool porSw = false;
void esp_sleep_enable_timer_wakeup(uint64_t us) { duermeMs = us / 1000; }
void esp_light_sleep_start() { avanza(duermeMs); }
esp_reset_reason_t esp_reset_reason() { return porSw ? ESP_RST_SW : ESP_RST_POWERON; }

// ---------- sonido: solo que se pide ----------
static uint8_t volumen = 0;
void audioSetVolume(uint8_t v) { volumen = v; }
uint8_t audioVolume() { return volumen; }
void audioSetSleeping(bool) {}
bool audioBusy() { return false; }
void audioSetIdle(bool) {}
uint32_t gVoces = 0;
std::vector<int16_t> gVozOida;
bool gVozMensaje = false;  // la ultima pidio el volumen de los mensajes
bool voicePlay(int16_t *pcm, uint32_t n, bool mensaje) { gVozMensaje = mensaje; gVozOida.assign(pcm, pcm + n); free(pcm); gVoces++; return true; }
uint32_t gVozCortes = 0;
void voiceStop() { gVozCortes++; }
// el microfono: un tono que cambia con cada grabacion, al ritmo del reloj
bool gMicRoto = false;
static int16_t *micPcm = nullptr;
static uint32_t micCap = 0, micT0 = 0, micN = 0, micVez = 0;
static bool micVa = false;
static void micAvanza() {
  if (!micVa) return;
  const uint32_t hay = min((millis() - micT0) * 16, micCap);
  for (; micN < hay; micN++) micPcm[micN] = (int16_t)(200 + 3000 * sinf(micN * (0.10f + 0.013f * (micVez % 7))));
  if (micN == micCap) micVa = false;
}
bool micStart(int16_t *pcm, uint32_t cap) {
  if (gMicRoto || micVa) return false;
  micPcm = pcm, micCap = cap, micT0 = millis(), micN = 0, micVez++, micVa = true;
  return true;
}
void micStop() { micAvanza(); micVa = false; }
bool micOn() { micAvanza(); return micVa; }
uint32_t micCount() { micAvanza(); return micN; }
int micPeak() { return micVa ? 3000 : 0; }

// ---------- los mapas grabados en la particion ----------
static FILE *mapas = nullptr;
static bool mapaLee(uint32_t off, void *dst, uint32_t n) { return !fseek(mapas, off, SEEK_SET) && fread(dst, 1, n, mapas) == n; }
static std::string rutaMapas;
bool placesBegin() {
  if (mapas) fclose(mapas);
  mapas = rutaMapas.empty() ? nullptr : fopen(rutaMapas.c_str(), "rb");
  if (!mapas) return false;
  fseek(mapas, 0, SEEK_END);
  return placesOpen(mapaLee, ftell(mapas));
}

// ---------- vueltas ----------
uint32_t gVueltas = 0;
void (*gVigila)() = nullptr;
void vuelta() {
  const uint32_t t0 = millis();
  if (abajo && isr) isr();  // con el dedo puesto el chip no deja de avisar
  loop();
  if (gPmu.apagada) throw F_APAGADA;
  if (millis() - t0 < 20) avanza(20 - (millis() - t0));
  gVueltas++;
  if (gVigila) gVigila();
}
void pasa(uint32_t ms) { for (const uint32_t t0 = millis(); millis() - t0 < ms;) vuelta(); }
bool pasaHasta(uint32_t ms, const std::function<bool()> &ya) {
  for (const uint32_t t0 = millis(); !ya(); vuelta())
    if (millis() - t0 >= ms) return false;
  return true;
}
std::string consola(const std::string &o) {
  mockSerialCapture(true);
  mockSerialInput(o + "\n");
  vuelta();
  std::string s = mockSerialOutput();
  mockSerialCapture(false);
  return s;
}

// ---------- encender: un proceso por encendido; al acabar cuenta lo que queda guardado ----------
static void pon(std::string &b, const std::string &s) { uint32_t n = s.size(); b.append((char *)&n, 4); b += s; }
static std::string saca(const std::string &b, size_t &p) {
  uint32_t n = 0;
  if (p + 4 > b.size()) return "";
  memcpy(&n, b.data() + p, 4);
  p += 4 + n;
  return b.substr(p - n, n);
}
static std::string empaqueta(Fin fin) {
  std::string b;
  pon(b, std::to_string(fin));
  pon(b, std::to_string(boardWall()));
  pon(b, std::to_string(gAssertCount));
  const auto fallos = testFailures();
  pon(b, std::to_string(fallos.size()));
  for (auto &f : fallos) pon(b, f);
  const MockNvs n = mockNvsCopy();
  size_t k = 0;
  for (auto &s : n) k += s.second.size();
  pon(b, std::to_string(k));
  for (auto &s : n)
    for (auto &e : s.second) pon(b, s.first), pon(b, e.first), pon(b, std::string(e.second.begin(), e.second.end()));
  const MockSdCopy c = mockSdCopy();
  pon(b, std::to_string(c.dirs.size()));
  for (auto &d : c.dirs) pon(b, d);
  pon(b, std::to_string(c.files.size()));
  for (auto &f : c.files) pon(b, f.first), pon(b, f.second.host), pon(b, f.second.bytes);
  pon(b, "fin");
  return b;
}
static Fin desempaqueta(const std::string &b, Placa &p) {
  size_t i = 0;
  auto num = [&] { return atoll(saca(b, i).c_str()); };
  const Fin fin = (Fin)num();
  p.hora = num();
  gAssertCount += (int)num();
  for (long long n = num(); n > 0; n--) testFailRaw(saca(b, i));
  p.nvs.clear();
  for (long long n = num(); n > 0; n--) {
    const std::string ns = saca(b, i), k = saca(b, i), v = saca(b, i);
    p.nvs[ns][k].assign(v.begin(), v.end());
  }
  p.sd = MockSdCopy();
  for (long long n = num(); n > 0; n--) p.sd.dirs.insert(saca(b, i));
  for (long long n = num(); n > 0; n--) {
    const std::string f = saca(b, i), host = saca(b, i);
    p.sd.files[f] = { saca(b, i), host };
  }
  if (saca(b, i) != "fin") {
    testFail(__FILE__, __LINE__, "el encendido no ha dicho como acabo");
    return F_ROTA;
  }
  p.reinicio = fin == F_REINICIO;
  return fin;
}

#ifdef WHOLE_COV
extern "C" int __llvm_profile_write_file(void);
#endif
struct Hijo { pid_t pid; int fd; };
static Hijo nace(Placa &p, const std::function<void()> &que, int cual) {
  fflush(stdout);
  int tubo[2];
  if (pipe(tubo)) abort();
  const pid_t pid = fork();
  if (pid) { close(tubo[1]); return { pid, tubo[0] }; }
  close(tubo[0]);
  yo = cual;
  alarm(getenv("WHOLE_ALARM") ? atoi(getenv("WHOLE_ALARM")) : 300);  // colgada
  testFailuresClear();
  gAssertCount = 0;
  mockSerialSilence(!getenv("WHOLE_SERIAL"));
  mockNvsPaste(p.nvs);
  mockSdPaste(p.sd);
  mockSdCard(p.conTarjeta);
  miId = p.id;
  rnd = p.semilla * 2654435761u + p.id;
  randomSeed(p.semilla * 31 + p.id);
  horaCero = p.hora;
  porSw = p.reinicio;
  rutaMapas = p.mapas;
  gMockOnDelay = espera;
  gMockTake = coge;
  gMockGive = suelta;
  Fin fin = F_BIEN;
  if (dos) miTurno();
  try {
    setup();
    que();
  } catch (MockCut &) { fin = F_CORTE; }
  catch (MockReboot &) { fin = F_REINICIO; }
  catch (Fin f) { fin = f; }
  comun->fin[yo] = true;
  const std::string b = empaqueta(fin);
  for (size_t n = 0; n < b.size();) {
    const ssize_t k = write(tubo[1], b.data() + n, b.size() - n);
    if (k <= 0) break;
    n += k;
  }
  fflush(stdout);
#ifdef WHOLE_COV
  __llvm_profile_write_file();  // _exit no la escribe
#endif
  _exit(0);
}
static Fin acaba(Hijo h, Placa &p, const std::string &b) {
  int st = 0;
  waitpid(h.pid, &st, 0);
  if (WIFEXITED(st) && !WEXITSTATUS(st)) return desempaqueta(b, p);
  testFail(__FILE__, __LINE__, WIFSIGNALED(st) ? WTERMSIG(st) == SIGALRM ? "la placa se queda colgada" : "la placa se cae: señal " + std::to_string(WTERMSIG(st))
                                               : "la placa se cae: sale con " + std::to_string(WEXITSTATUS(st)));
  return F_ROTA;
}
static std::string todo(int fd) {
  std::string b;
  char t[65536];
  for (ssize_t n; (n = read(fd, t, sizeof(t))) > 0;) b.append(t, n);
  close(fd);
  return b;
}
static void prepara(bool parejas) {
  if (!comun) comun = (Comun *)mmap(nullptr, sizeof(Comun), PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANON, -1, 0);
  for (int i = 0; i < 2; i++) comun->reloj[i] = comun->n[i] = 0, comun->fin[i] = false;
  dos = parejas;
}
Fin Placa::enciendeYMira(const std::function<void()> &que) {
  prepara(false);
  const Hijo h = nace(*this, que, 0);
  return acaba(h, *this, todo(h.fd));
}
// lo que viniera despues de un reinicio no se ha probado: si nadie lo esperaba, es un fallo
static void entero(Fin f) {
  static const char *const COMO[] = { "", "se reinicia", "se queda sin luz", "se apaga" };
  if (f != F_BIEN && f != F_ROTA) testFail(__FILE__, __LINE__, std::string("la placa ") + COMO[f] + " y la prueba no llega al final");
}
void Placa::enciende(const std::function<void()> &que) { entero(enciendeYMira(que)); }
void enciendeDos(Placa &a, const std::function<void()> &fa, Placa &b, const std::function<void()> &fb, Fin *finB) {
  prepara(true);
  const Hijo ha = nace(a, fa, 0), hb = nace(b, fb, 1);
  std::string rb;
  std::thread lee([&] { rb = todo(hb.fd); });
  const std::string ra = todo(ha.fd);
  comun->fin[0] = true;  // si se cayo, la otra no se queda esperandola
  lee.join();
  entero(acaba(ha, a, ra));
  const Fin f = acaba(hb, b, rb);
  if (finB) *finB = f;
  else entero(f);
}

Placa::Placa() {
  static MockSdCopy sprites;
  if (sprites.files.empty()) {
    sprites.dirs = { "/mons" };
    const std::string dir = SDCARD_DIR "/mons";
    if (DIR *d = opendir(dir.c_str())) {
      while (dirent *e = readdir(d))
        if (e->d_name[0] != '.') sprites.files["/mons/" + std::string(e->d_name)] = { "", dir + "/" + e->d_name };
      closedir(d);
    }
  }
  sd = sprites;
  if (!comun) prepara(false);
}
