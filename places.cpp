#include "places.h"
#include "weather.h"
#include <Arduino.h>
#include <stddef.h>
#ifdef ESP_PLATFORM
#include <esp_partition.h>
#include <esp_rom_crc.h>
#include <miniz.h>
#define crcOf(c, p, n) esp_rom_crc32_le(c, (const uint8_t *)(p), n)
#else  // los tests
#include <zlib.h>
#define crcOf(c, p, n) (uint32_t) crc32(c, (const Bytef *)(p), n)
#endif

#define MAX_PLACE_SIZE 1000000  // comprimido o no
#define RUNS_AT offsetof(PlaceMap, run)

struct PackHead {
  char magic[4];
  uint16_t version, count;
  uint32_t size, crc;
};

const PlaceMap *placeMap = nullptr;
const PlaceSpan *placeFront = nullptr;
int placeFronts = 0, placeRings = 0;
uint16_t placeRing[2 * PLACE_RINGS];
bool placeSnowy = false;
uint32_t placeCrc = 0;
static PlaceRead rd = nullptr;
static PlaceEntry *dir = nullptr;
static uint16_t dirN = 0;

static bool dirOk(const PackHead &h, const PlaceEntry *dir) {
  uint32_t first = sizeof(h) + h.count * sizeof(PlaceEntry);
  if (crcOf(crcOf(0, &h, offsetof(PackHead, crc)), dir, h.count * sizeof(PlaceEntry)) != h.crc) return false;
  for (int i = 0; i < h.count; i++) {
    const PlaceEntry &e = dir[i];
    if (!e.id[0] || e.id[sizeof(e.id) - 1]) return false;
    if (e.off < first || e.off > h.size || e.zsize > h.size - e.off) return false;
    if (!e.zsize || e.zsize > MAX_PLACE_SIZE) return false;
    if (e.size < RUNS_AT || e.size > MAX_PLACE_SIZE) return false;
  }
  return true;
}

PlaceGet placesDir(PlaceRead read, uint32_t size, bool exact, PlaceEntry *&out, uint16_t &count) {
  PackHead h;
  if (size < sizeof(h)) return PLG_BAD;
  if (!read(0, &h, sizeof(h))) return PLG_READ;
  if (memcmp(h.magic, "TPMP", 4) || h.version != PLACES_VERSION || !h.count || h.count > PLACES_MAX) return PLG_BAD;
  uint32_t n = h.count * sizeof(PlaceEntry);
  if (exact ? h.size != size : h.size > size) return PLG_BAD;
  if (sizeof(h) + n > h.size) return PLG_BAD;
  PlaceEntry *dir = (PlaceEntry *)ps_malloc(n);
  if (!dir) return PLG_MEM;
  PlaceGet r = !read(sizeof(h), dir, n) ? PLG_READ : dirOk(h, dir) ? PLG_OK : PLG_BAD;
  if (r != PLG_OK) {
    free(dir);
    return r;
  }
  out = dir;
  count = h.count;
  return PLG_OK;
}

bool placesOpen(PlaceRead read, uint32_t size) {
  placeUnload();
  free(dir);
  dir = nullptr;
  dirN = 0;
  if (placesDir(read, size, false, dir, dirN) != PLG_OK) return false;
  rd = read;
  return true;
}

#ifdef ESP_PLATFORM
static const esp_partition_t *part = nullptr;
static bool partRead(uint32_t off, void *dst, uint32_t n) { return esp_partition_read(part, off, dst, n) == ESP_OK; }
bool placesBegin() {
  part = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_FAT, "ffat");
  return part && placesOpen(partRead, part->size);
}
#endif

int placesFind(const char *id) {
  for (int i = 0; i < dirN; i++)
    if (!strcmp(dir[i].id, id)) return i;
  return -1;
}

bool placesHas(const char *id) { return placesFind(id) >= 0; }

static PlaceGet inflateTo(const uint8_t *z, uint32_t zn, uint8_t *out, uint32_t n) {
#ifdef ESP_PLATFORM
  // el de la ROM. Sus 11 KB, en PSRAM: en la pila de loop() (8 KB) no caben
  tinfl_decompressor *t = (tinfl_decompressor *)ps_malloc(sizeof(*t));
  if (!t) return PLG_MEM;
  tinfl_init(t);
  size_t in = zn, got = n;
  tinfl_status st = tinfl_decompress(t, z, &in, out, out, &got, TINFL_FLAG_PARSE_ZLIB_HEADER | TINFL_FLAG_USING_NON_WRAPPING_OUTPUT_BUF);
  free(t);
  return st == TINFL_STATUS_DONE && got == n ? PLG_OK : PLG_BAD;
#else
  void *t = ps_malloc(11000);  // no se usa: es para probar que falte
  if (!t) return PLG_MEM;
  free(t);
  uLongf got = n;
  return uncompress(out, &got, z, zn) == Z_OK && got == n ? PLG_OK : PLG_BAD;
#endif
}

// todo lo que luego se usa sin mirar: los sitios, dentro del mapa, y los tramos, justo lo que ocupa
static bool placeOk(const PlaceMap *p, uint32_t size) {
  auto boxOk = [](const uint8_t *b) { return b[0] < b[2] && b[1] < b[3] && b[2] < PLACE_N && b[3] < PLACE_N; };
  if (!boxOk(p->stage) || !boxOk(p->landmark)) return false;
  if (p->lane >= PLACE_N) return false;
  for (auto &s : p->slot)
    if (s[0] >= PLACE_N || s[1] >= PLACE_N) return false;
  if (size - RUNS_AT < p->runs * sizeof(p->run[0])) return false;
  uint32_t cells = 0;
  for (int i = 0; i < p->runs; i++) {
    if (p->run[i][0] + p->run[i][1] > PLACE_CELLS) return false;
    cells += p->run[i][1];
  }
  if (cells > PLACE_CELLS) return false;  // no se pisan; y asi la cuenta de abajo no da la vuelta
  return size == RUNS_AT + p->runs * sizeof(p->run[0]) + cells * PLACE_FRAMES * (1 + p->nights);
}

// lo de delante, por tramos: asi no hay que recorrer el mapa en cada fotograma. false: sin memoria
static bool fronts(const PlaceMap *p, PlaceSpan *&out, int &n) {
  out = nullptr;
  for (int pass = 0; pass < 2; pass++) {  // primero se cuentan
    n = 0;
    for (int i = 0; i < PLACE_CELLS; i++) {
      uint8_t b = p->occ[i], x = i % PLACE_N;
      if (b <= p->lane) continue;
      if (x && p->occ[i - 1] == b) { if (out) out[n - 1].n++; }
      else if (out) out[n++] = { x, (uint8_t)(i / PLACE_N), 1, b };
      else n++;
    }
    if (!n) break;
    if (!pass && !(out = (PlaceSpan *)ps_malloc(n * sizeof(*out)))) return false;
  }
  return true;
}

static void rings(const PlaceMap *p) {  // y donde caen los aros de la lluvia
  uint32_t water = 0, seen = 0;
  for (uint8_t f : p->flags) water += (f & PLF_RINGS) != 0;
  placeRings = !water ? 0 : water < 600 ? 3 : water < PLACE_RINGS * 200 ? water / 200 : PLACE_RINGS;
  for (int i = 0, k = 0; i < PLACE_CELLS; i++) {  // repartidos, cada uno en un sitio cualquiera de su parte
    if (!(p->flags[i] & PLF_RINGS)) continue;
    while (k < 2 * placeRings && (k * 100u + k * 61u % 100) * water / (200u * placeRings) == seen) placeRing[k++] = i;
    seen++;
  }
}

uint8_t placeLook(bool snowy, bool winter, uint8_t light, uint8_t wx) {
  bool white = snowy && (winter || wx == WX_SNOW);
  if (light == PH_NIGHT) return white ? LOOK_WINTER_NIGHT : LOOK_NIGHT;
  if (light == PH_TWILIGHT) return white ? LOOK_WINTER_DUSK : LOOK_DUSK;
  return white ? LOOK_WINTER : wx == WX_RAIN || wx == WX_STORM ? LOOK_RAIN : LOOK_DAY;
}

PlaceGet placeTake(PlaceRead read, const PlaceEntry &e, PlaceMap **out) {
  uint8_t *z = (uint8_t *)ps_malloc(e.zsize);
  if (!z) return PLG_MEM;
  PlaceMap *p = nullptr;
  PlaceSpan *front = nullptr;
  int n = 0;
  PlaceGet r = !read(e.off, z, e.zsize) ? PLG_READ : crcOf(0, z, e.zsize) != e.crc ? PLG_BAD : PLG_OK;
  if (r == PLG_OK && !(p = (PlaceMap *)ps_malloc(e.size))) r = PLG_MEM;
  if (r == PLG_OK) r = inflateTo(z, e.zsize, (uint8_t *)p, e.size);
  free(z);
  if (r == PLG_OK && !placeOk(p, e.size)) r = PLG_BAD;
  if (r == PLG_OK && !out && !fronts(p, front, n)) r = PLG_MEM;
  if (r != PLG_OK) {
    free(p);
    return r;
  }
  if (out) {
    *out = p;
    return PLG_OK;
  }
  placeUnload();  // ahora si
  placeMap = p;
  placeFront = front;
  placeFronts = n;
  placeSnowy = memcmp(p->pal[LOOK_WINTER], p->pal[LOOK_DAY], sizeof(p->pal[0]));
  placeCrc = e.crc;
  rings(p);
  return PLG_OK;
}

PlaceGet placesTake(int i, PlaceMap **out) { return i >= 0 && i < dirN ? placeTake(rd, dir[i], out) : PLG_BAD; }

bool placeLoad(const char *id) {
  placeUnload();
  return placesTake(placesFind(id)) == PLG_OK;
}

void placeUnload() {
  free((void *)placeMap);
  free((void *)placeFront);
  placeMap = nullptr;
  placeFront = nullptr;
  placeFronts = placeRings = 0;
  placeCrc = 0;
}

void placeBase(uint8_t look, uint16_t *px, const PlaceMap *p) {
  const uint16_t *pal = p->pal[look];
  for (int i = 0; i < PLACE_CELLS; i++) px[i] = pal[p->idx[i]];
}

void placeFrame(uint8_t look, int n, uint16_t *px) {
  const uint16_t *pal = placeMap->pal[look], (*run)[2] = placeMap->run, (*end)[2] = run + placeMap->runs;
  const uint8_t *c = (const uint8_t *)end + n + (placeMap->nights && (look == LOOK_NIGHT || look == LOOK_WINTER_NIGHT) ? PLACE_FRAMES : 0);
  for (; run < end; run++)
    for (int i = 0; i < (*run)[1]; i++, c += PLACE_FRAMES * (1 + placeMap->nights)) px[(*run)[0] + i] = pal[*c];
}
