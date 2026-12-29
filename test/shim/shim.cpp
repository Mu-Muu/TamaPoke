#include "Arduino.h"
#include "Preferences.h"
#include "WiFi.h"
#include "nvs.h"
#include "../../audio.h"
#include <algorithm>
#include <map>
#include <set>
#include <vector>
#include <stdarg.h>

// ---------------- reloj falso ----------------
static uint32_t gMillis = 0;
uint32_t gMockDelay = 0;
void (*gMockOnDelay)(uint32_t) = nullptr;
uint32_t millis() { return gMillis; }
void mockSetMillis(uint32_t ms) { gMillis = ms; }
void mockAdvanceMillis(uint32_t ms) { gMillis += ms; }

// ---------------- random determinista ----------------
// LCG propio: reproducible entre plataformas (no depende de rand()).
static uint32_t gSeed = 12345;
static bool gForced = false;
static long gForcedValue = 0;

void randomSeed(unsigned long seed) { gSeed = seed ? (uint32_t)seed : 1; }
void mockForceRandom(long value) { gForced = true; gForcedValue = value; }
void mockClearForcedRandom() { gForced = false; }

static uint32_t nextRand() {
  gSeed = gSeed * 1664525u + 1013904223u;
  return gSeed >> 1;
}

long random(long howbig) {
  if (howbig <= 0) return 0;
  if (gForced) return gForcedValue < howbig ? gForcedValue : howbig - 1;
  return (long)(nextRand() % (uint32_t)howbig);
}

long random(long howsmall, long howbig) {
  if (howsmall >= howbig) return howsmall;
  return howsmall + random(howbig - howsmall);
}

// ---------------- Serial ----------------
MockSerial Serial;
static bool gQuiet = true;
void mockSerialSilence(bool quiet) { gQuiet = quiet; }

static bool gCapture = false;
static std::string gOut, gIn;
static size_t gInPos = 0;
static uint32_t gTimeout = 1000;
void mockSerialCapture(bool on) { gCapture = on; gOut.clear(); }
std::string mockSerialOutput() { return gOut; }
void mockSerialInput(const std::string &bytes) { gIn = bytes; gInPos = 0; }
size_t mockSerialPending() { return gIn.size() - gInPos; }
uint32_t mockSerialTimeout() { return gTimeout; }
void MockSerial::setTimeout(unsigned long ms) { gTimeout = ms; }
size_t MockSerial::readBytes(uint8_t *dst, size_t n) {
  if (n > mockSerialPending()) {
    n = mockSerialPending();
    gMillis += gTimeout;
  }
  memcpy(dst, gIn.data() + gInPos, n);
  gInPos += n;
  return n;
}

int MockSerial::available() { return (int)mockSerialPending(); }
uint32_t gMockSerialLineMs = 0;
std::string MockSerial::readStringUntil(char fin) {
  gMillis += gMockSerialLineMs;
  size_t a = gInPos, b = gIn.find(fin, a);
  gInPos = b == std::string::npos ? gIn.size() : b + 1;
  return gIn.substr(a, b == std::string::npos ? b : b - a);
}
size_t MockSerial::write(const uint8_t *src, size_t n) {
  if (gCapture) gOut.append((const char *)src, n);
  return n;
}

static char gSerialLast[256] = "";
const char *mockSerialLast() { return gSerialLast; }
int MockSerial::printf(const char *fmt, ...) {
  va_list ap;
  if (gCapture) {
    char line[512];
    va_start(ap, fmt);
    vsnprintf(line, sizeof(line), fmt, ap);
    va_end(ap);
    gOut += line;
  }
  va_start(ap, fmt);
  vsnprintf(gSerialLast, sizeof(gSerialLast), fmt, ap);
  va_end(ap);
  if (gQuiet) return 0;
  va_start(ap, fmt);
  int n = vprintf(fmt, ap);
  va_end(ap);
  return n;
}
void MockSerial::print(const char *s) {
  if (gCapture) gOut += s;
  if (!gQuiet) fputs(s, stdout);
}
void MockSerial::println(const char *s) {
  print(s);
  print("\n");
}
void MockSerial::begin(unsigned long) {}

// ---------------- memoria ----------------
MockEsp ESP;
void MockEsp::restart() { throw MockReboot(); }
static int gPsFail = 0;
void mockPsFailAt(int n) { gPsFail = n; }
void *ps_malloc(size_t n) { return gPsFail && !--gPsFail ? nullptr : malloc(n); }
// ---------------- cerrojos ----------------
int gMockTaken = 0;
static std::vector<void *> gHeld;                     // los cogidos, en orden
static std::set<std::pair<void *, void *> > gOrder;  // (a, b): alguna vez se cogio b teniendo a
SemaphoreHandle_t xSemaphoreCreateMutex() { return new char(0); }
int (*gMockTake)(SemaphoreHandle_t, uint32_t) = nullptr;
void (*gMockGive)(SemaphoreHandle_t) = nullptr;
int xSemaphoreTake(SemaphoreHandle_t m, uint32_t ms) {
  if (gMockTake) return gMockTake(m, ms);
  for (void *h : gHeld) {
    if (h == m || gOrder.count(std::make_pair(m, h))) abort();
    gOrder.insert(std::make_pair(h, m));
  }
  gHeld.push_back(m);
  gMockTaken++;
  return 1;
}
void xSemaphoreGive(SemaphoreHandle_t m) {
  if (gMockGive) return gMockGive(m);
  gHeld.erase(std::find(gHeld.begin(), gHeld.end(), m));
  gMockTaken--;
}

// ---------------- audio (stubs) ----------------
static bool gAudioOn = true;
void audioBegin() {}
int gMockSfx = -1;  // el ultimo sonido pedido
void sfxPlay(uint8_t id) { gMockSfx = id; }
void audioSetEnabled(bool on) { gAudioOn = on; }
bool audioEnabled() { return gAudioOn; }

// ---------------- Preferences en memoria ----------------
typedef std::map<std::string, std::vector<uint8_t> > KV;
static std::map<std::string, KV> gStore;

void mockNvsReset() { gStore.clear(); }
MockNvs mockNvsCopy() { return gStore; }
void mockNvsPaste(const MockNvs &n) { gStore = n; }
static int gCutAt = 0, gWrites = 0;
static bool gFull = false;
void mockNvsFull(bool si) { gFull = si; }
static int gCap = 0, gPeak = 0, gRefused = 0;
static int entries(size_t len) { return 2 + (int)((len + 31) / 32); }
int mockNvsUsed() {
  int n = 0;
  for (auto &s : gStore)
    for (auto &k : s.second) n += entries(k.second.size());
  return n;
}
void mockNvsCap(int n) { gCap = n; gPeak = gRefused = 0; }
int mockNvsPeak() { return gPeak; }
int mockNvsRefused() { return gRefused; }
void mockNvsCutAt(int n) { gCutAt = n; gWrites = 0; }
int mockNvsWrites() { return gWrites; }
static bool cutNow() {
  if (++gWrites != gCutAt) return false;
  gHeld.clear(), gMockTaken = 0;  // al irse la luz se sueltan los cerrojos
  return true;
}
static std::string gFail;
static int gFailN = 0, gFails = 0;
static bool gFailLen = false;
void mockNvsFail(const char *que, int veces, bool largo) { gFail = que ? que : "", gFailN = veces, gFailLen = largo, gFails = 0; }
void mockNvsFailOnce(const char *que) { mockNvsFail(que, 1); }
int mockNvsFails() { return gFails; }
static bool falla(const std::string &que, bool largo = false) {
  if (gFail.empty()) return false;
  const bool es = gFail == que || (gFail[0] == '?' && (gFail == "?" + que || "~" + gFail.substr(1) == que));
  if (!es || gFailLen != largo || gFails >= gFailN) return false;
  gFails++;
  return true;
}
static void (*gOther)() = nullptr;
void mockNvsOther(void (*f)()) { gOther = f; }
static void otra() {
  void (*f)() = gOther;
  gOther = nullptr;  // lo que escriba ella no la vuelve a llamar
  if (f) f();
  gOther = f;
}
size_t mockNvsKeyCount(const char *ns) {
  std::map<std::string, KV>::iterator it = gStore.find(ns);
  return it == gStore.end() ? 0 : it->second.size();
}

bool Preferences::begin(const char *name, bool readOnly) {
  if (falla(name)) return false;
  ns_ = name;
  ro_ = readOnly;
  open_ = true;
  return true;
}
void Preferences::end() { open_ = false; }
bool Preferences::clear() {
  if (!open_ || ro_) return false;
  gStore[ns_].clear();
  return true;
}
bool Preferences::isKey(const char *key) {
  if (!open_) return false;
  KV &kv = gStore[ns_];
  return kv.find(key) != kv.end() && !falla(key);  // como la libreria: si no la lee, "no esta"
}
bool Preferences::remove(const char *key) {
  if (!open_ || ro_ || !gStore[ns_].count(key)) return false;
  otra();
  if (falla(std::string("-") + key)) return false;
  if (cutNow()) throw MockCut();
  return gStore[ns_].erase(key) > 0;
}

static size_t rawPut(std::map<std::string, KV> &store, const std::string &ns, bool open,
                     bool ro, const char *k, const void *v, size_t len, bool blob = false) {
  if (!open || ro) return 0;
  if (!*k || strlen(k) > 15) {  // la de verdad no la guarda, y quien llama no suele mirarlo
    fprintf(stderr, "NVS: clave de mas de 15 letras: %s\n", k);
    abort();
  }
  otra();
  const uint8_t *p = (const uint8_t *)v;
  KV::iterator it = store[ns].find(k);
  if (it != store[ns].end() && it->second == std::vector<uint8_t>(p, p + len)) return len;
  if (blob && gFull) { gRefused++; return 0; }
  if (falla(std::string("+") + (k + (k[0] == '~')))) return 0;
  if (blob && gCap) {
    int pide = mockNvsUsed() + entries(len);
    if (pide > gPeak) gPeak = pide;
    if (pide > gCap) { gRefused++; return 0; }
  }
  if (cutNow()) {
    if (blob) store[ns].erase(k);  // Page::mLoadEntryTable (ver blobsafe.h)
    throw MockCut();
  }
  store[ns][k].assign(p, p + len);
  return len;
}

template <class T>
static size_t putScalar(std::map<std::string, KV> &store, const std::string &ns, bool open,
                        bool ro, const char *k, T v) {
  return rawPut(store, ns, open, ro, k, &v, sizeof(T));
}

template <class T>
static T getScalar(std::map<std::string, KV> &store, const std::string &ns, bool open,
                   const char *k, T def) {
  if (!open) return def;
  KV &kv = store[ns];
  KV::iterator it = kv.find(k);
  if (it == kv.end() || it->second.size() != sizeof(T) || falla(k)) return def;
  T out;
  memcpy(&out, &it->second[0], sizeof(T));
  return out;
}

size_t Preferences::putBool(const char *k, bool v)       { return putScalar(gStore, ns_, open_, ro_, k, (uint8_t)(v ? 1 : 0)); }
size_t Preferences::putUChar(const char *k, uint8_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putChar(const char *k, int8_t v)     { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putShort(const char *k, int16_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putUShort(const char *k, uint16_t v) { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putInt(const char *k, int32_t v)     { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putUInt(const char *k, uint32_t v)   { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putULong64(const char *k, uint64_t v) { return putScalar(gStore, ns_, open_, ro_, k, v); }
size_t Preferences::putBytes(const char *k, const void *v, size_t len) {
  return rawPut(gStore, ns_, open_, ro_, k, v, len, true);
}
size_t Preferences::putString(const char *k, const char *v) {
  return rawPut(gStore, ns_, open_, ro_, k, v, strlen(v) + 1);
}

bool Preferences::getBool(const char *k, bool def)         { return getScalar<uint8_t>(gStore, ns_, open_, k, def ? 1 : 0) != 0; }
uint8_t Preferences::getUChar(const char *k, uint8_t def)  { return getScalar(gStore, ns_, open_, k, def); }
int8_t Preferences::getChar(const char *k, int8_t def)     { return getScalar(gStore, ns_, open_, k, def); }
int16_t Preferences::getShort(const char *k, int16_t def)  { return getScalar(gStore, ns_, open_, k, def); }
uint16_t Preferences::getUShort(const char *k, uint16_t def){ return getScalar(gStore, ns_, open_, k, def); }
int32_t Preferences::getInt(const char *k, int32_t def)    { return getScalar(gStore, ns_, open_, k, def); }
uint32_t Preferences::getUInt(const char *k, uint32_t def) { return getScalar(gStore, ns_, open_, k, def); }

uint64_t Preferences::getULong64(const char *k, uint64_t def) { return getScalar(gStore, ns_, open_, k, def); }
size_t Preferences::getBytesLength(const char *k) {
  if (!open_ || !gStore[ns_].count(k) || falla(k, true)) return 0;  // como la libreria: 0 tambien si falla
  return gStore[ns_][k].size();
}
size_t Preferences::getBytes(const char *k, void *buf, size_t maxLen) {
  if (!open_) return 0;
  KV &kv = gStore[ns_];
  KV::iterator it = kv.find(k);
  if (it == kv.end()) return 0;   // como la NVS real: deja el buffer intacto
  size_t n = getBytesLength(k);
  if (!n || !maxLen) return n;
  if (n > maxLen || falla(k)) return 0;  // como la libreria: si no cabe entero, nada
  memcpy(buf, &it->second[0], n);
  return n;
}

size_t Preferences::getString(const char *k, char *buf, size_t maxLen) {
  if (!open_ || maxLen == 0) return 0;
  KV &kv = gStore[ns_];
  KV::iterator it = kv.find(k);
  if (it == kv.end()) { buf[0] = 0; return 0; }
  if (falla(k)) return 0;
  size_t n = it->second.size() < maxLen ? it->second.size() : maxLen - 1;
  memcpy(buf, &it->second[0], n);
  buf[n < maxLen ? n : maxLen - 1] = 0;
  return strlen(buf);
}

String Preferences::getString(const char *k, const char *def) {
  if (!open_ || !gStore[ns_].count(k) || falla(k)) return def;
  return (const char *)gStore[ns_][k].data();
}

// ---------------- recorrer la NVS (nvs.h) ----------------
struct nvs_opaque_iterator_t { const char *ns; std::map<std::string, KV>::iterator s; KV::iterator k; };
// sin copiar nada: hay tests que guardan cientos de miles de partidas. La primera desde k, o la del espacio que siga
static esp_err_t aqui(nvs_iterator_t *it) {
  nvs_iterator_t i = *it;
  while (i->k == i->s->second.end() || (i->ns && i->s->first != i->ns)) {
    if (++i->s == gStore.end()) {
      nvs_release_iterator(i);
      *it = nullptr;
      return ESP_ERR_NVS_NOT_FOUND;
    }
    i->k = i->s->second.begin();
  }
  return ESP_OK;
}
esp_err_t nvs_entry_find(const char *, const char *ns, nvs_type_t, nvs_iterator_t *out) {  // todas: el tipo no se guarda
  *out = nullptr;
  if (falla("nvs_entry_find")) return ESP_FAIL;
  if (gStore.empty()) return ESP_ERR_NVS_NOT_FOUND;
  *out = new nvs_opaque_iterator_t{ ns, gStore.begin(), gStore.begin()->second.begin() };
  return aqui(out);
}
esp_err_t nvs_entry_next(nvs_iterator_t *it) {
  if (falla("nvs_entry_next")) {
    nvs_release_iterator(*it);
    *it = nullptr;
    return ESP_FAIL;
  }
  ++(*it)->k;
  return aqui(it);
}
esp_err_t nvs_entry_info(nvs_iterator_t it, nvs_entry_info_t *o) {
  strcpy(o->namespace_name, it->s->first.c_str());
  strcpy(o->key, it->k->first.c_str());
  // el tipo no se guarda: texto si lo parece; si no, el del tamaño
  const std::vector<uint8_t> &v = it->k->second;
  if (v.size() > 1 && !v.back() && std::all_of(v.begin(), v.end() - 1, [](uint8_t c) { return c >= ' '; })) o->type = NVS_TYPE_STR;
  else switch (v.size()) {
    case 1: o->type = NVS_TYPE_U8; break;
    case 2: o->type = NVS_TYPE_U16; break;
    case 4: o->type = NVS_TYPE_U32; break;
    case 8: o->type = NVS_TYPE_U64; break;
    default: o->type = NVS_TYPE_BLOB;
  }
  return ESP_OK;
}
void nvs_release_iterator(nvs_iterator_t it) { delete it; }

esp_err_t nvs_get_stats(const char *, nvs_stats_t *o) {
  *o = nvs_stats_t();
  o->used_entries = mockNvsUsed();
  o->available_entries = !gCap ? 1000 : gCap > mockNvsUsed() ? gCap - mockNvsUsed() : 0;
  return ESP_OK;
}

// ---------------- leer bloques (nvs.h) ----------------
static std::vector<std::string> gHandles;  // el numero es su puesto + 1
esp_err_t nvs_open(const char *ns, nvs_open_mode_t, nvs_handle_t *out) {
  if (falla(ns)) return ESP_FAIL;
  gHandles.push_back(ns);
  *out = gHandles.size();
  return ESP_OK;
}
void nvs_close(nvs_handle_t h) { gHandles.resize(h - 1); }
esp_err_t nvs_get_blob(nvs_handle_t h, const char *key, void *out, size_t *len) {
  KV &kv = gStore[gHandles[h - 1]];
  KV::iterator it = kv.find(key);
  if (it == kv.end()) return ESP_ERR_NVS_NOT_FOUND;
  if (falla(key, !out)) return ESP_FAIL;
  if (out && *len < it->second.size()) return ESP_ERR_NVS_INVALID_LENGTH;
  *len = it->second.size();
  if (out) memcpy(out, it->second.data(), *len);
  return ESP_OK;
}

// ---------------- lo demas de nvs.h (backup.cpp) ----------------
static esp_err_t rawSet(nvs_handle_t h, const char *key, const void *v, size_t n, bool blob = false) {
  return rawPut(gStore, gHandles[h - 1], true, false, key, v, n, blob) == n ? ESP_OK : ESP_FAIL;
}
#define MOCK_NVS_NUM(n, T)                                                                      \
  esp_err_t nvs_get_##n(nvs_handle_t h, const char *key, T *out) {                              \
    KV &kv = gStore[gHandles[h - 1]];                                                           \
    KV::iterator it = kv.find(key);                                                             \
    if (it == kv.end() || it->second.size() != sizeof(T)) return ESP_ERR_NVS_NOT_FOUND;         \
    if (falla(key)) return ESP_FAIL;                                                            \
    memcpy(out, it->second.data(), sizeof(T));                                                  \
    return ESP_OK;                                                                              \
  }                                                                                             \
  esp_err_t nvs_set_##n(nvs_handle_t h, const char *key, T v) { return rawSet(h, key, &v, sizeof(v)); }
MOCK_NVS_NUM(u8, uint8_t) MOCK_NVS_NUM(i8, int8_t) MOCK_NVS_NUM(u16, uint16_t) MOCK_NVS_NUM(i16, int16_t)
MOCK_NVS_NUM(u32, uint32_t) MOCK_NVS_NUM(i32, int32_t) MOCK_NVS_NUM(u64, uint64_t) MOCK_NVS_NUM(i64, int64_t)
esp_err_t nvs_get_str(nvs_handle_t h, const char *key, char *out, size_t *len) { return nvs_get_blob(h, key, out, len); }
esp_err_t nvs_set_str(nvs_handle_t h, const char *key, const char *v) { return rawSet(h, key, v, strlen(v) + 1); }
esp_err_t nvs_set_blob(nvs_handle_t h, const char *key, const void *v, size_t len) { return rawSet(h, key, v, len, true); }
esp_err_t nvs_erase_all(nvs_handle_t h) {
  gStore[gHandles[h - 1]].clear();
  return ESP_OK;
}
esp_err_t nvs_commit(nvs_handle_t) { return ESP_OK; }
esp_err_t nvs_get_used_entry_count(nvs_handle_t h, size_t *n) {
  *n = 0;
  for (auto &k : gStore[gHandles[h - 1]]) *n += entries(k.second.size());
  return ESP_OK;
}
const char *esp_err_to_name(esp_err_t) { return "error"; }
