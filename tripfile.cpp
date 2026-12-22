#include "tripfile.h"
#include "places.h"
#include <Arduino.h>
#ifdef ESP_PLATFORM
#include <esp_rom_crc.h>
#else  // los tests
#include <zlib.h>
#endif

uint32_t tripCrc(uint32_t crc, const void *p, size_t n) {
#ifdef ESP_PLATFORM
  return esp_rom_crc32_le(crc, (const uint8_t *)p, n);
#else
  return crc32(crc, (const Bytef *)p, n);
#endif
}

static uint16_t le16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return le16(p) | (uint32_t)le16(p + 2) << 16; }
static uint16_t be16(const uint8_t *p) { return p[0] << 8 | p[1]; }  // los de las fuentes van al reves
// sin sumar: off + len puede dar la vuelta
static bool fits(uint32_t off, uint32_t len, uint32_t total) { return off <= total && len <= total - off; }

TripKind tripKind(const char *path) {
  if (!strcmp(path, "/mons/trips.bin")) return TRIPK_TABLE;
  char p[24];
  for (int z = 1; z <= TRIP_ZONES_MAX; z++) {
    snprintf(p, sizeof(p), "/mons/trip%02d.bin", z);
    if (!strcmp(path, p)) return TRIPK_PACK;
  }
  return TRIPK_NONE;
}

// ---------- tripNN.bin ----------
#define RAW_MIN offsetof(PlaceMap, run)
#define RAW_MAX 1000000  // un mapa, comprimido o no

static TripCheck packCheck(File &f) {
  uint8_t h[16];
  PlaceEntry e;
  uint32_t total = f.size();
  if (total < sizeof(h)) return TRIPF_BAD;
  if (!f.seek(0) || f.read(h, sizeof(h)) != sizeof(h)) return TRIPF_READ;
  uint32_t n = le16(h + 6), first = sizeof(h) + n * sizeof(e);
  if (memcmp(h, "TPMP", 4) || le16(h + 4) != PLACES_VERSION || !n || n > TRIP_PLACES_MAX) return TRIPF_BAD;
  if (le32(h + 8) != total || first > total) return TRIPF_BAD;
  uint32_t crc = tripCrc(0, h, 12);
  bool ok = true;
  for (uint32_t i = 0; i < n; i++) {  // de una en una: el indice entero son hasta 40 KB
    if (f.read((uint8_t *)&e, sizeof(e)) != sizeof(e)) return TRIPF_READ;
    crc = tripCrc(crc, &e, sizeof(e));
    ok &= e.id[0] && !e.id[sizeof(e.id) - 1] && e.off >= first && fits(e.off, e.zsize, total) &&
          e.zsize >= 1 && e.zsize <= RAW_MAX && e.size >= RAW_MIN && e.size <= RAW_MAX;
  }
  return ok && crc == le32(h + 12) ? TRIPF_OK : TRIPF_BAD;
}

// ---------- trips.bin ----------
enum { SEC_PLAC, SEC_ZONE, SEC_NAME, SEC_GLYF, SEC_N };
struct Sec { const uint8_t *p; uint32_t n; };

static const uint8_t REGION[TRIP_ZONES_MAX] = { 0, 1, 2, 3, 3, 4, 5, 6, 7, 8 };  // de cada zona (make_places.py)

const TripsFp TRIPS_FP[TRIPS_FPS] = { { 76, 0x1CA1E10Au }, { 201, 0xD41237B5u } };

#define LANGS 11
#define NAME_LEN_MAX 48
#define DOT_MAX 465  // la pantalla

// un dibujo de letra, leido como lo lee la libreria grafica: hasta llenar el alto. n: los bytes que tiene
static bool glyphOk(const uint8_t *font, const uint8_t *d, uint32_t n) {
  uint32_t bit = 0, end = n * 8;
  bool ok = true;
  auto get = [&](uint8_t cnt) {
    uint32_t v = 0;
    if (cnt > end - bit) { ok = false; bit = end; return v; }
    for (uint8_t i = 0; i < cnt; i++, bit++) v |= (uint32_t)(d[bit >> 3] >> (bit & 7) & 1) << i;
    return v;
  };
  uint32_t w = get(font[4]), h = get(font[5]);
  for (int i = 6; i <= 8; i++) get(font[i]);  // x, y y avance
  if (!ok || !w) return ok;
  for (uint32_t px = 0;;) {
    uint32_t run = get(font[2]);
    run += get(font[3]);
    do px += run; while (get(1));
    // la libreria cuenta las filas en 8 bits: mas de 127 podrian dar la vuelta y no acabar
    if (!ok || px / w > 127) return false;
    if (px / w >= h) return true;
  }
}

// una fuente U8g2 de make_zh_font.py, de punta a punta: al buscar una letra la libreria no mira donde acaba
static bool fontOk(const uint8_t *f, uint32_t n) {
  const uint32_t HEAD = 23;
  if (n < 31) return false;
  if (f[2] < 2 || f[2] > 8 || f[3] < 2 || f[3] > 8) return false;
  for (int i = 4; i <= 8; i++)
    if (f[i] < 1 || f[i] > 8) return false;  // la libreria lee como mucho 8 bits de una vez
  uint32_t posA = HEAD + be16(f + 17), posa = HEAD + be16(f + 19), table = HEAD + be16(f + 21);
  if (table > n) return false;
  bool sawA = false, sawa = false;
  uint32_t p = HEAD;
  for (;; p += f[p + 1]) {  // codigo, largo, dibujo
    if (!fits(p, 2, table)) return false;
    if (!f[p + 1]) break;
    if (f[p + 1] < 3 || !fits(p, f[p + 1], table)) return false;
    sawA |= p == posA;
    sawa |= p == posa;
    if (!glyphOk(f, f + p + 2, f[p + 1] - 2)) return false;
  }
  if (f[p] || p + 2 != table || !sawA || !sawa) return false;

  uint32_t t = table;  // la tabla: lo que hay que saltar hasta cada grupo y su ultimo codigo
  do {
    if (!fits(t, 4, n)) return false;
    t += 4;
  } while (be16(f + t - 2) != 0xFFFF);
  const uint32_t first = t;
  uint32_t entry = table, group = table + be16(f + table), last = 255;
  for (p = first;; p += f[p + 2]) {  // codigo (2), largo, dibujo
    if (!fits(p, 2, n)) return false;
    while (entry < first && group == p) {  // los grupos, a la par: cada uno empieza justo en una letra
      entry += 4;
      if (entry < first) group += be16(f + entry);
    }
    if (entry < first && group < p) return false;
    uint32_t code = be16(f + p);
    if (!code) break;
    if (code <= last || !fits(p, 3, n) || f[p + 2] < 4 || !fits(p, f[p + 2], n)) return false;
    last = code;
    if (!glyphOk(f, f + p + 3, f[p + 2] - 3)) return false;
  }
  return p + 2 == n && entry == first;
}

static bool zoneOk(const Sec &s, uint32_t zones, uint16_t count[TRIP_ZONES_MAX + 1]) {
  uint32_t rec = le16(s.p), n = le16(s.p + 2);
  if (rec < 132 || rec % 4 || n != zones || n < 1 || n > TRIP_ZONES_MAX || n > (s.n - 4) / rec) return false;
  int last = 0;
  for (uint32_t i = 0; i < n; i++) {
    const uint8_t *z = s.p + 4 + i * rec;
    if (z[0] <= last || z[0] > TRIP_ZONES_MAX || z[1] != REGION[z[0] - 1]) return false;
    last = z[0];
    count[z[0]] = le16(z + 2);
    for (int k = 0; k < 64; k++)
      if (le16(z + 4 + 2 * k) > DOT_MAX) return false;
  }
  return true;
}

// want: cuantos sitios dice ZONE que hay en cada zona (0 en las que no estan)
static bool placOk(const Sec &s, uint32_t count, const uint16_t want[TRIP_ZONES_MAX + 1], const bool has[TRIP_ZONES_MAX + 1]) {
  static const uint8_t MAXV[5] = { 2, 15, 9, 8, 1 };  // clase, suelo, clima, agua, fuente
  uint32_t rec = le16(s.p), n = le16(s.p + 2);
  if (rec < 44 || rec % 4 || n != count || n < 76 || n > TRIP_PLACES_MAX || n > (s.n - 4) / rec) return false;
  uint16_t seen[TRIP_ZONES_MAX + 1] = {};
  uint32_t crc = 0;
  for (uint32_t i = 0; i < n; i++) {
    const uint8_t *e = s.p + 4 + i * rec;
    if (!e[0] || e[19] || le16(e + 20) > DOT_MAX || le16(e + 22) > DOT_MAX) return false;
    if (e[24] < 1 || e[24] > TRIP_ZONES_MAX || !has[e[24]] || e[25] != REGION[e[24] - 1]) return false;
    seen[e[24]]++;
    for (int k = 0; k < 5; k++)
      if (e[26 + k] > MAXV[k]) return false;
    for (int k = 0; k < 3; k++)
      if (e[31 + k] > 17 && (!k || e[31 + k] != 0xFF)) return false;
    for (int k = 0; k < 4; k++)
      if (e[34 + k] >= PLACE_N) return false;
    crc = tripCrc(tripCrc(crc, e, strlen((const char *)e)), "\n", 1);
    for (const TripsFp &fp : TRIPS_FP)
      if (fp.n == i + 1 && fp.crc != crc) return false;
  }
  return !memcmp(seen, want, sizeof(seen));
}

static bool nameOk(const Sec &s, uint32_t langs, uint32_t count) {
  if (s.p[0] != langs || langs < 2 || 4 + 12 * langs > s.n) return false;
  for (uint32_t l = 0; l < langs && l < LANGS; l++) {
    const uint8_t *d = s.p + 4 + 12 * l;
    uint32_t off = le32(d), len = le32(d + 4);
    if (!off && l) continue;  // ese idioma no esta; el ingles, siempre
    if (off % 4 || off < 4 + 12 * langs || !fits(off, len, s.n)) return false;
    if (len < 2 * count + 1 || len > 65535) return false;
    if (!l && (d[8] || d[9])) return false;
    const uint8_t *b = s.p + off;
    if (b[len - 1]) return false;
    for (uint32_t i = 0; i < count; i++) {
      uint32_t at = le16(b + 2 * i);
      if (!at && l) continue;
      if (at < 2 * count || at >= len) return false;
      size_t n = strlen((const char *)b + at);  // el ultimo byte del bloque es 0
      if (n < 1 || n > NAME_LEN_MAX) return false;
    }
  }
  return true;
}

static bool glyfOk(const Sec &s) {
  const uint32_t first = 4 + 12 * 2;
  if (s.p[0] != 2 || s.n < first) return false;
  for (int i = 0; i < 2; i++) {
    const uint8_t *d = s.p + 4 + 12 * i;
    uint32_t off = le32(d), len = le32(d + 4);
    if (d[8] != (i ? 12 : 16) || off % 4 || off < first || !fits(off, len, s.n) || !fontOk(s.p + off, len)) return false;
  }
  return true;
}

bool tripsOk(const uint8_t *b, uint32_t n) {
  if (n < 32 || n > TRIPS_MAX_SIZE || n % 4) return false;
  if (memcmp(b, "TPTR", 4) || le16(b + 4) != 1 || le32(b + 8) != n) return false;
  if (tripCrc(tripCrc(0, b, 12), b + 16, n - 16) != le32(b + 12)) return false;
  uint32_t nsec = le16(b + 6), first = 32 + 12 * nsec;
  if (nsec < 4 || nsec > 16 || first > n) return false;
  static const char TAGS[SEC_N][5] = { "PLAC", "ZONE", "NAME", "GLYF" };
  Sec sec[SEC_N] = {};
  for (uint32_t i = 0; i < nsec; i++) {
    const uint8_t *d = b + 32 + 12 * i;
    uint32_t off = le32(d + 4), len = le32(d + 8);
    if (off % 4 || off < first || !fits(off, len, n)) return false;
    for (int k = 0; k < SEC_N; k++) {
      if (memcmp(d, TAGS[k], 4)) continue;
      if (sec[k].p || len < 4) return false;
      sec[k] = { b + off, len };
    }
  }
  for (const Sec &s : sec)
    if (!s.p) return false;
  uint32_t count = le16(b + 16);
  uint16_t want[TRIP_ZONES_MAX + 1] = {};
  bool has[TRIP_ZONES_MAX + 1] = {};
  if (!zoneOk(sec[SEC_ZONE], b[18], want)) return false;
  for (uint32_t i = 0; i < b[18]; i++) has[sec[SEC_ZONE].p[4 + i * le16(sec[SEC_ZONE].p)]] = true;
  return placOk(sec[SEC_PLAC], count, want, has) && nameOk(sec[SEC_NAME], b[19], count) && glyfOk(sec[SEC_GLYF]);
}

static TripCheck tableCheck(File &f) {
  uint32_t n = f.size();
  if (n < 32 || n > TRIPS_MAX_SIZE) return TRIPF_BAD;
  uint8_t *b = (uint8_t *)ps_malloc(n);
  if (!b) return TRIPF_MEM;
  TripCheck r = !f.seek(0) || f.read(b, n) != n ? TRIPF_READ : tripsOk(b, n) ? TRIPF_OK : TRIPF_BAD;
  free(b);
  return r;
}

TripCheck tripFileCheck(TripKind kind, File &f) { return kind == TRIPK_PACK ? packCheck(f) : tableCheck(f); }
