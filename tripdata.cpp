#include "tripdata.h"
#include <Arduino.h>
#include <SD_MMC.h>
#include "i18n.h"
#include "mapbook.h"
#include "sdmon.h"
#include "travel.h"

static uint16_t le16(const uint8_t *p) { return p[0] | p[1] << 8; }
static uint32_t le32(const uint8_t *p) { return le16(p) | (uint32_t)le16(p + 2) << 16; }
static uint16_t be16(const uint8_t *p) { return p[0] << 8 | p[1]; }  // los de las fuentes van al reves

enum : uint8_t { EN_NADA, EN_TARJETA, EN_PLACA };
struct Donde {   // el mapa de un sitio
  uint16_t i;    // su numero en el indice del paquete
  uint8_t en;    // EN_*
  uint8_t roto;  // leido entero, y no vale: como si no estuviera
};
struct Datos {
  uint8_t *file = nullptr;  // trips.bin tal cual (ya comprobado), o nullptr: los sitios de la placa
  const uint8_t *plac = nullptr, *zone = nullptr, *name = nullptr, *glyf = nullptr;  // sus partes
  uint8_t *mem = nullptr;   // una sola reserva, con las tablas de abajo
  TravelPlace *place = nullptr;
  MapZone *zona = nullptr;
  MapDot *dot = nullptr;
  Donde *donde = nullptr;
  int places = 0, zones = 0;
  PlaceEntry *dir[TRIP_ZONES_MAX + 1] = {};
  TripFile info[TRIP_ZONES_MAX + 1];
};
static Datos hoy;              // lo que se usa
static bool quieta = false;    // la ultima lectura no acabo: los indices pueden no ser ya los de la tarjeta
static bool hayMons = false;   // se ha visto /mons: si luego no esta, es que no se lee la tarjeta

// ---------- los ficheros ----------
static File paq;             // el unico de los viajes que hay abierto
static uint8_t paqZona = 0;  // el paquete de que zona es (0: ninguno)
static bool paqLee(uint32_t off, void *dst, uint32_t n) { return paq.seek(off) && paq.read((uint8_t *)dst, n) == n; }

void tripClose() {
  paq.close();
  paq = File();
  paqZona = 0;
}

static void ruta(char p[24], int z, bool root) {
  const char *dir = root ? "" : "/mons";
  if (z) snprintf(p, 24, "%s/trip%02d.bin", dir, z);
  else snprintf(p, 24, "%s/trips.bin", dir);
}

static bool verMons() {
  bool esta = SD_MMC.exists("/mons");
  hayMons |= esta;
  return esta || !hayMons;
}

static int16_t fallo = CARD_NOFAIL;  // el primer trozo que no se dejo leer (tripFail)
// no se ha podido leer ese trozo. true: ya paso antes de montarla otra vez, y la tarjeta esta: el malo es el
static bool malo(int16_t spot) {
  if (gCard.again(spot) && verMons()) {
    gCard.skip(spot);
    return true;
  }
  if (fallo == CARD_NOFAIL) fallo = spot;
  return false;
}
// como quedo un fichero, para lee()
static uint8_t leido(int z, bool root, uint8_t st) {
  if (st == TF_READ) return malo(CARD_FILE(z, root)) ? TF_NONE : TF_READ;
  if (st != TF_MEM) gCard.fine(CARD_FILE(z, root));
  return st;
}
int16_t tripFail() {
  const int16_t f = fallo;
  fallo = CARD_NOFAIL;
  return f;
}

// lo abre en paq. TF_NONE: no esta, si la tarjeta sigue ahi (lo mira lee() al acabar)
static uint8_t abre(int z, bool root) {
  if (gCard.skipped(CARD_FILE(z, root))) return TF_NONE;
  char p[24];
  ruta(p, z, root);
  tripClose();
  paq = root ? SD_MMC.open(p, FILE_READ) : sdOpenTrip(p);
  if (paq) return TF_OK;
  if (SD_MMC.exists(p)) return TF_READ;
  return !root && SD_MMC.exists(String(p) + ".new") ? TF_READ : TF_NONE;
}

static uint8_t leeTabla(bool root, uint8_t *&b, uint32_t &n) {
  uint8_t st = abre(0, root);
  if (st != TF_OK) return st;
  n = paq.size();
  if (n < 32 || n > TRIPS_MAX_SIZE) st = TF_BAD;
  else if (!(b = (uint8_t *)ps_malloc(n))) st = TF_MEM;
  else st = !paqLee(0, b, n) ? TF_READ : tripsOk(b, n) ? TF_OK : TF_BAD;
  tripClose();
  if (st == TF_OK) return st;
  free(b);
  b = nullptr;
  return st;
}

static uint8_t leeIndice(int z, bool root, PlaceEntry *&dir, TripFile &f) {
  uint8_t st = abre(z, root);
  if (st != TF_OK) return st;
  f.root = root;
  f.size = paq.size();
  PlaceGet r = placesDir(paqLee, f.size, true, dir, f.n);
  uint8_t h[6];
  if (r == PLG_BAD) f.other = paqLee(0, h, sizeof(h)) && !memcmp(h, "TPMP", 4) && le16(h + 4) != PLACES_VERSION;
  tripClose();
  return r == PLG_OK ? TF_OK : r == PLG_READ ? TF_READ : r == PLG_MEM ? TF_MEM : TF_BAD;
}

// ---------- las tablas ----------
static const uint8_t *fila(const Datos &d, int i) { return d.plac + 4 + i * le16(d.plac); }  // la del sitio i en PLAC

// el bloque de nombres de ese idioma, si esta y va escrito como toca
static const uint8_t *nombres(const Datos &d, uint8_t l) {
  const uint8_t *e = d.name + 4 + 12 * l;
  if (l >= d.name[0] || !le32(e) || e[8] != LANG_IS_UTF8(l) || e[9] != LANG_IS_CJK(l)) return nullptr;
  return d.name + le32(e);
}
static const char *nombre(const Datos &d, uint8_t l, int i) {
  const uint8_t *b = nombres(d, l);
  return b && le16(b + 2 * i) ? (const char *)b + le16(b + 2 * i) : nullptr;
}

static void suelta(Datos &d) {
  free(d.file);
  free(d.mem);
  for (PlaceEntry *e : d.dir) free(e);
  d = Datos();
}

// reserva y llena las tablas: con d.file, de el; si no, solo donde (los sitios y las zonas son los de la placa)
static bool monta(Datos &d) {
  int n;
  d.place = (TravelPlace *)travelBoard(n);  // solo se escribe en la de d.mem
  const uint8_t *b = d.file;
  d.places = b ? le16(b + 16) : n;
  d.zones = b ? b[18] : MAPBOOK_ZONES;
  const size_t tabla = b ? d.places * sizeof(TravelPlace) + d.zones * sizeof(MapZone) + d.places * sizeof(MapDot) : 0;
  const size_t at = (tabla + 3) & ~(size_t)3;
  d.mem = (uint8_t *)ps_malloc(at + d.places * sizeof(Donde));
  if (!d.mem) return false;
  d.donde = (Donde *)(d.mem + at);
  memset((void *)d.donde, 0, d.places * sizeof(Donde));
  if (!b) return true;
  for (int i = 0; i < le16(b + 6); i++) {
    const uint8_t *s = b + 32 + 12 * i, *p = b + le32(s + 4);
    if (!memcmp(s, "PLAC", 4)) d.plac = p;
    if (!memcmp(s, "ZONE", 4)) d.zone = p;
    if (!memcmp(s, "NAME", 4)) d.name = p;
    if (!memcmp(s, "GLYF", 4)) d.glyf = p;
  }
  d.place = (TravelPlace *)d.mem;  // lo que pide mas alineacion, primero
  d.zona = (MapZone *)(d.place + d.places);
  d.dot = (MapDot *)(d.zona + d.zones);
  for (int i = 0; i < d.places; i++) {
    const uint8_t *e = fila(d, i);
    const char *en = nombre(d, LANG_EN, i), *zh = nombre(d, LANG_ZH, i);
    d.place[i] = { (const char *)e, zh ? zh : en, en, e[24], e[25], e[26], e[27], e[28], e[29], e[30], { e[31], e[32], e[33] } };
  }
  uint16_t k = 0;
  for (int z = 0; z < d.zones; z++) {  // los puntos, juntos los de cada zona (en trips.bin van por numero de sitio)
    const uint8_t *e = d.zone + 4 + z * le16(d.zone);
    MapZone &m = d.zona[z];
    m.zone = e[0];
    m.region = e[1];
    m.first = k;
    m.count = le16(e + 2);
    static_assert(sizeof(m.poly) == 128, "el contorno se copia tal cual");
    memcpy(m.poly, e + 4, sizeof(m.poly));
    for (int i = 0; i < d.places; i++)
      if (d.place[i].zone == m.zone) d.dot[k++] = { (int16_t)i, le16(fila(d, i) + 20), le16(fila(d, i) + 22) };
  }
  return true;
}

static int busca(const PlaceEntry *dir, int n, const char *id) {
  for (int k = 0; k < n; k++)
    if (!strcmp(dir[k].id, id)) return k;
  return -1;
}

// cuantos sitios de la zona tienen su mapa en ese indice; con trips.bin, solo si es el que el dice
static int cuadran(const Datos &d, int z, const PlaceEntry *dir, int n) {
  int c = 0;
  for (int i = 0; dir && i < d.places; i++) {
    if (d.place[i].zone != z) continue;
    int k = busca(dir, n, d.place[i].id);
    if (k >= 0) c += !d.file || (dir[k].crc && dir[k].crc == le32(fila(d, i) + 40));
  }
  return c;
}

static uint8_t peor(uint8_t a, uint8_t b) { return a > b ? a : b; }  // ninguno de los dos vale: lo mas grave (el orden de TF_*)

// de cada fichero hay dos sitios donde mirar: se usa el que vale y, si valen los dos, el de fuera solo si trae mas
static uint8_t lee(Datos &d, bool boot) {
  uint8_t duda = TF_OK;
  // lo que no se pudo leer no dice nada. Al arrancar se sigue sin ello; si no, no hay mas que mirar
  auto sigue = [&](uint8_t st) {
    if (st == TF_READ || (st == TF_MEM && duda == TF_OK)) duda = st;
    return boot || st < TF_READ;
  };
  auto estaMons = [] {
    const bool si = verMons();
    if (!si && fallo == CARD_NOFAIL) fallo = CARD_ALL;
    return si;
  };
  if (sdReady && !estaMons() && !sigue(TF_READ)) return duda;
  uint8_t *b[2] = {}, st[2] = {};
  uint32_t n[2] = {};
  bool ok = true;
  for (int r = 0; r < 2 && ok && sdReady; r++) ok = sigue(st[r] = leido(0, r, leeTabla(r, b[r], n[r])));
  int r = b[1] && (!b[0] || le16(b[1] + 16) > le16(b[0] + 16));
  free(b[!r]);
  d.file = b[r];
  if (!ok) return duda;
  if (d.file) {
    d.info[0].st = TF_OK;
    d.info[0].root = r;
    d.info[0].n = le16(d.file + 16);
    d.info[0].size = n[r];
  } else {
    d.info[0].st = peor(st[0], st[1]);
  }
  if (!monta(d)) {
    if (!sigue(TF_MEM)) return duda;
    if (d.file) {  // sin el, quiza quepa
      free(d.file);
      d.file = nullptr;
      d.info[0] = TripFile();
      d.info[0].st = TF_MEM;
      monta(d);
    }
    if (!d.mem) return duda;  // ni eso: sin mapas
  }
  for (int k = 0; k < d.zones; k++) {
    const int z = d.file ? d.zona[k].zone : MAPBOOK_ZONE[k].zone;
    PlaceEntry *dir[2] = {};
    TripFile f[2];
    int c[2] = {};
    for (int r = 0; r < 2 && ok && sdReady; r++) {
      ok = sigue(f[r].st = leido(z, r, leeIndice(z, r, dir[r], f[r])));
      c[r] = cuadran(d, z, dir[r], f[r].n);
    }
    int r = dir[1] && (!dir[0] || c[1] > c[0]);
    free(dir[!r]);
    d.dir[z] = dir[r];
    if (!ok) return duda;
    if (dir[r]) d.info[z] = f[r];
    else d.info[z].st = peor(f[0].st, f[1].st), d.info[z].other = f[0].other || f[1].other;
    if (d.file) d.info[z].same = c[r];
  }
  if (sdReady && !estaMons() && !sigue(TF_READ)) return duda;  // "no esta" solo vale si la tarjeta sigue ahi
  int placa;
  travelBoard(placa);
  for (int i = 0; i < d.places; i++) {
    const TravelPlace &p = d.place[i];
    TripFile &f = d.info[p.zone];
    if (d.file) f.want += le32(fila(d, i) + 40) != 0;
    Donde &o = d.donde[i];
    int k = d.dir[p.zone] && !gCard.skipped(i) ? busca(d.dir[p.zone], f.n, p.id) : -1;
    if (k >= 0) o.en = EN_TARJETA;
    else if (i < placa && (k = placesFind(p.id)) >= 0) o.en = EN_PLACA;
    if (k >= 0) o.i = k;
  }
  return duda;
}

uint8_t tripReload(bool boot, void (*antes)()) {
  tripClose();
  fallo = CARD_NOFAIL;
  if (boot) hayMons = false;
  Datos d;
  uint8_t r = sdReady || boot ? lee(d, boot) : (uint8_t)TF_READ;
  if (r != TF_OK && !boot) {
    suelta(d);
    quieta = true;
    return r;
  }
  if (antes) antes();
  Datos viejo = hoy;
  hoy = d;
  quieta = false;
  travelUse(hoy.file ? hoy.place : nullptr, hoy.places);
  mapbookUse(hoy.file ? hoy.zona : nullptr, hoy.zones, hoy.dot);
  suelta(viejo);
  return r;
}

const TripFile &tripFileInfo(int z) { return hoy.info[z >= 0 && z <= TRIP_ZONES_MAX ? z : 0]; }

int tripZonesOk(int &zones, int &bad) {
  int ok = 0;
  zones = hoy.file ? hoy.zones : 0;
  bad = 0;
  for (int k = 0; k < zones; k++) {
    const TripFile &f = hoy.info[hoy.zona[k].zone];
    if (f.st == TF_OK && f.same == f.want) ok++;
    else if (!bad) bad = hoy.zona[k].zone;
  }
  return ok;
}

bool tripFilesOld() {
  bool v = hoy.info[0].st == TF_BAD;
  for (const TripFile &f : hoy.info) v |= f.other;
  return v;
}

void tripDataInfo() {
  static const char *const POR[] = { "no esta", "", "no vale", "no se pudo leer", "sin memoria" };
  for (int k = 0; k <= mapbookZones(); k++) {
    const int z = k ? mapbookZone(k - 1)->zone : 0;
    const TripFile &f = hoy.info[z];
    char p[24];
    ruta(p, z, f.root);
    if (f.st != TF_OK) Serial.printf("%s: %s%s\n", p, POR[f.st], z ? "" : ", se usan los sitios de la placa");
    else if (!z) Serial.printf("%s: %u sitios, %u bytes\n", p, f.n, (unsigned)f.size);
    else if (!hoy.file) Serial.printf("%s: %u mapas, %u bytes\n", p, f.n, (unsigned)f.size);
    else Serial.printf("%s: %u mapas, %u bytes, al dia %u de %u\n", p, f.n, (unsigned)f.size, f.same, f.want);
  }
  int en[3] = {};
  for (int i = 0; hoy.donde && i < hoy.places; i++) en[hoy.donde[i].en]++;
  Serial.printf("sitios %d, con mapa en la tarjeta %d, en la placa %d, rotos %d%s\n", travelPlaces(), en[EN_TARJETA], en[EN_PLACA],
                tripBadCount(), quieta ? ", tarjeta sin releer" : "");
}

// ---------- los mapas ----------
bool tripHas(int16_t i) { return hoy.donde && i >= 0 && i < hoy.places && hoy.donde[i].en != EN_NADA && !hoy.donde[i].roto; }

int tripBadCount() {
  int n = 0;
  for (int i = 0; hoy.donde && i < hoy.places; i++) n += hoy.donde[i].roto;
  return n;
}

static PlaceGet deTarjeta(int16_t i, int z, const PlaceEntry &e, PlaceMap **out) {
  if (!sdReady || quieta) return PLG_READ;
  if (paqZona != z) {
    const TripFile &f = hoy.info[z];
    uint8_t h[16];
    // si ya no es el del indice que hay en memoria, el mapa no esta roto: es que no se puede leer
    if (abre(z, f.root) != TF_OK || paq.size() != f.size || !paqLee(0, h, sizeof(h)) ||
        le32(h + 12) != tripCrc(tripCrc(0, h, 12), hoy.dir[z], f.n * sizeof(PlaceEntry))) {
      tripClose();
      fallo = CARD_FILE(z, f.root);  // si es el fichero, lo dira la relectura
      return PLG_READ;
    }
    paqZona = z;
  }
  PlaceGet r = placeTake(paqLee, e, out);
  if (r == PLG_OK || r == PLG_BAD) gCard.fine(i);
  if (r != PLG_READ) return r;
  tripClose();
  return malo(i) ? PLG_BAD : PLG_READ;
}

PlaceGet tripMapLoad(int16_t i, PlaceMap **out) {
  fallo = CARD_NOFAIL;
  if (!tripHas(i)) return PLG_BAD;
  Donde &o = hoy.donde[i];
  const TravelPlace &p = hoy.place[i];
  PlaceGet r;
  if (o.en == EN_PLACA) {
    r = placesTake(o.i, out);
  } else {
    r = deTarjeta(i, p.zone, hoy.dir[p.zone][o.i], out);
    int n, k;
    travelBoard(n);
    if (r == PLG_BAD && i < n && (k = placesFind(p.id)) >= 0 && (r = placesTake(k, out)) == PLG_OK) o = { (uint16_t)k, EN_PLACA, 0 };
    if (r == PLG_BAD && gCard.skipped(i)) {  // no se deja leer: no es que este roto, es que no hay
      o.en = EN_NADA;
      return r;
    }
  }
  if (r == PLG_BAD) o.roto = 1;
  return r;
}

bool tripDrink(int16_t i, uint8_t out[4]) {
  if (!hoy.file || !placeMap || i < 0 || i >= hoy.places) return false;
  const uint8_t *e = fila(hoy, i);
  const uint32_t crc = le32(e + 40);
  if (!crc || crc != placeCrc || !le32(e + 34)) return false;
  memcpy(out, e + 34, 4);
  return true;
}

// ---------- los nombres ----------
static const uint8_t *fuente(int set) { return hoy.glyf + le32(hoy.glyf + 4 + 12 * set); }

bool tripGlyphHas(int set, uint32_t code) {  // busca como la libreria grafica; tripsOk ya miro que no se pierde
  if (!hoy.file || set < 0 || set > 1 || !code || code > 0xFFFF) return false;
  const uint8_t *f = fuente(set), *p = f + 23;
  if (code < 256) {
    p += code >= 'a' ? be16(f + 19) : code >= 'A' ? be16(f + 17) : 0;
    for (; p[1]; p += p[1])
      if (p[0] == code) return true;
    return false;
  }
  p += be16(f + 21);
  const uint8_t *t = p;
  do {
    p += be16(t);
    t += 4;
  } while (be16(t - 2) < code);
  for (; be16(p); p += p[2])
    if (be16(p) == code) return true;
  return false;
}

static uint32_t letra(const char *&s) {  // la siguiente, de UTF-8; 0: mal escrita
  uint8_t c = *s++;
  int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : -1;
  if (n < 0) return 0;
  uint32_t v = n ? c & (0x3F >> n) : c;
  for (; n; n--) {
    if ((*s & 0xC0) != 0x80) return 0;
    v = v << 6 | (*s++ & 0x3F);
  }
  return v;
}

TripName tripName(int16_t i, uint8_t lang) {
  const TravelPlace *p = travelPlace(i);
  if (!p) return { "", nullptr, nullptr };
  if (!hoy.file) return { lang == LANG_ZH ? p->zh : p->en, nullptr, nullptr };
  TripName t = { nombre(hoy, lang, i), nullptr, nullptr };
  if (!t.s) t.s = p->en;
  else if (LANG_IS_CJK(lang)) {
    t.f16 = fuente(0);
    t.f12 = fuente(1);
    for (const char *s = t.s; *s && t.f12;)
      if (!tripGlyphHas(1, letra(s))) t.f12 = nullptr;
  }
  return t;
}
