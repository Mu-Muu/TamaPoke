#include "travel.h"
#include <math.h>
#include <string.h>
#include <time.h>
#include "holiday.h"
#include "persona.h"
#include "places_data.h"
#include "regions.h"
#include "weather.h"

static_assert(PLACES_N <= TRAVEL_MAX, "no caben en el libro");
#define B(x) (1u << (x))

static const TravelPlace *sitios = PLACES;  // la tabla que vale ahora
static int nSitios = PLACES_N;

int travelPlaces() { return nSitios; }
const TravelPlace *travelPlace(int16_t i) { return i >= 0 && i < nSitios ? &sitios[i] : nullptr; }
const TravelPlace *travelBoard(int &n) {
  n = PLACES_N;
  return PLACES;
}
void travelUse(const TravelPlace *t, int n) {
  sitios = t ? t : PLACES;
  nSitios = t ? n : PLACES_N;
}

static uint32_t mezcla(uint32_t x) {  // revuelve los bits (murmur3)
  x = (x ^ x >> 16) * 0x85EBCA6Bu;
  x = (x ^ x >> 13) * 0xC2B2AE35u;
  return x ^ x >> 16;
}
// el azar sale siempre de lo mismo: si se apaga antes de guardar, al volver toca igual
static uint32_t azar(uint32_t a, uint32_t b, uint32_t c) { return mezcla(mezcla(mezcla(a) + b) + c); }

static struct tm fecha(uint16_t day) {
  time_t t = (time_t)day * 86400;
  struct tm tm;
  gmtime_r(&t, &tm);
  return tm;
}

// ---------- sitios que se buscan (fiestas y cosas que ver) ----------
struct Busca {  // en bits; 0 = da igual
  uint8_t kinds;
  uint16_t grounds, climates, waters;
  uint32_t types;
  bool fountain;
};
#define AGUA (B(WA_SEA) | B(WA_LAKE) | B(WA_RIVER))
#define VERDE (B(GR_MEADOW) | B(GR_FOREST) | B(GR_FARM))
#define FUERA (uint16_t)~(B(GR_CAVE) | B(GR_INDOOR))
#define FRIO (B(CLI_COLD) | B(CLI_SNOWY))

static bool vive(const TravelPlace &p, uint8_t type) { return p.types[0] == type || p.types[1] == type || p.types[2] == type; }

static bool pega(const Busca &b, const TravelPlace &p) {
  bool tipo = !b.types;
  for (uint8_t t = 0; !tipo && t < TY_COUNT; t++) tipo = (b.types & B(t)) && vive(p, t);
  return tipo && (!b.kinds || b.kinds & B(p.kind)) && (!b.grounds || b.grounds & B(p.ground)) && (!b.climates || b.climates & B(p.climate)) &&
         (!b.waters || b.waters & B(p.water)) && (!b.fountain || p.fountain);
}

// por orden: se va a la primera fila que tenga algun sitio
static const struct { uint8_t hol; Busca b; } FIESTAS[] = {
  // fiesta              clase            suelo         clima agua  tipos                        fuente
  { HOL_NEWYEAR,      { B(PLK_TOWN),     0,            0,    0,    0,                           false } },
  { HOL_CNY,          { B(PLK_TOWN),     0,            0,    0,    0,                           false } },
  { HOL_LANTERN,      { B(PLK_TOWN),     0,            0,    AGUA, 0,                           false } },
  { HOL_LANTERN,      { B(PLK_TOWN),     0,            0,    0,    0,                           true } },
  { HOL_VALENTINE,    { 0,               0,            0,    0,    B(TY_FAIRY),                 false } },
  { HOL_EASTER,       { 0,               VERDE,        0,    0,    0,                           false } },
  { HOL_MOTHER,       { 0,               VERDE,        0,    0,    0,                           false } },
  { HOL_DRAGONBOAT,   { 0,               0,            0,    AGUA, 0,                           false } },
  { HOL_FATHER,       { 0,               0,            0,    AGUA, 0,                           false } },
  { HOL_CANADA,       { B(PLK_NATURE),   0,            0,    0,    0,                           false } },
  { HOL_MIDAUTUMN,    { 0,               0,            0,    AGUA, 0,                           false } },
  { HOL_THANKSGIVING, { 0,               B(GR_FARM),   0,    0,    0,                           false } },
  { HOL_HALLOWEEN,    { 0,               0,            0,    0,    B(TY_GHOST) | B(TY_DARK),    false } },
  { HOL_CHRISTMAS,    { B(PLK_TOWN),     B(GR_SNOW),   0,    0,    0,                           false } },
  { HOL_CHRISTMAS,    { 0,               B(GR_SNOW),   0,    0,    0,                           false } },
  { HOL_BIRTHDAY,     { 0,               0,            0,    0,    0,                           true } },
};

// ---------- lo guardado ----------
static void apunta(TravelBook &b, int16_t i) {
  b.been[i >> 3] |= 1 << (i & 7);
  b.lap[i >> 3] |= 1 << (i & 7);
}

bool travelLoad(TravelState &s, TravelBook &b, const void *rs, size_t ns, const void *rb, size_t nb, int top) {
  s = TravelState();
  b = TravelBook();
  if (rs && ns >= sizeof(s) && *(const uint8_t *)rs) memcpy(&s, rs, sizeof(s));
  if (rb && nb >= sizeof(b) && *(const uint8_t *)rb) memcpy(&b, rb, sizeof(b));
  s.ver = b.ver = TRAVEL_VER;
  if (s.mode > TRIP_BACK || s.place < (s.mode == TRIP_HOME ? TRAVEL_HOME : 0) || s.place >= top) s = TravelState();
  if (s.place < 0) return false;
  apunta(b, s.place);
  if (!s.inked || travelBit(b.stamp, s.place)) return false;
  b.stamp[s.place >> 3] |= 1 << (s.place & 7);
  return true;
}

// ---------- el viaje ----------
static bool vale(int16_t i, const TravelEnv &e) { return travelPlace(i) && sitios[i].region < e.open && e.art && e.art(i); }

// uno de los que cumplen, o TRAVEL_HOME
template <class F> static int16_t saca(uint32_t h, F puede) {
  int n = 0;
  for (int16_t i = 0; i < nSitios; i++) n += puede(i);
  if (!n) return TRAVEL_HOME;
  n = h % n;
  for (int16_t i = 0;; i++)
    if (puede(i) && !n--) return i;
}

static int16_t elige(const TravelState &s, TravelBook &b, const TravelEnv &e, uint16_t hoy) {
  bool estreno = true, nuevos = false, quedan = false;
  for (uint8_t x : b.been) estreno &= !x;
  if (estreno && vale(PLACE_FIRST, e)) return PLACE_FIRST;
  uint8_t ultima = 0;  // la ultima region abierta que tiene dibujos
  for (int16_t i = 0; i < nSitios; i++) {
    if (!vale(i, e)) continue;
    if (sitios[i].region > ultima) ultima = sitios[i].region;
    nuevos |= !travelBit(b.been, i);
    quedan |= !travelBit(b.lap, i);
  }
  if (!quedan) {  // empieza otra vuelta
    for (int i = 0; i < nSitios; i++) b.lap[i >> 3] &= ~(1 << (i & 7));  // los de fuera de la tabla no se han mirado
    if (s.place >= 0) apunta(b, s.place);
  }
  // mientras quede alguno sin conocer, solo esos; luego, los que faltan de esta vuelta
  auto otro = [&](int16_t i) { return i != s.place && vale(i, e); };
  auto puede = [&](int16_t i) { return otro(i) && !travelBit(nuevos ? b.been : b.lap, i); };
  uint32_t h = azar(e.seed, hoy, 0);
  struct tm tm = fecha(hoy);
  uint8_t fiesta = holidayOn(tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, e.bdayM, e.bdayD);
  int16_t r = TRAVEL_HOME;
  for (const auto &f : FIESTAS)
    if (r < 0 && f.hol == fiesta) r = saca(h, [&](int16_t i) { return puede(i) && pega(f.b, sitios[i]); });
  for (const auto &f : FIESTAS)  // conocidos todos, una fiesta vale una repeticion
    if (r < 0 && !nuevos && f.hol == fiesta) r = saca(h, [&](int16_t i) { return otro(i) && pega(f.b, sitios[i]); });
  if (r < 0 && nuevos) {  // un dia de cada dos, a lo ultimo que se abrio
    bool nueva = azar(e.seed, hoy, 1) & 1;
    r = saca(h, [&](int16_t i) { return puede(i) && (sitios[i].region == ultima) == nueva; });
  }
  if (r < 0) r = saca(h, puede);
  return r < 0 && vale(s.place, e) ? s.place : r;  // no hay mas que ese
}

static void llega(TravelState &s, TravelBook &b, int16_t i, uint16_t hoy, bool card) {
  s.mode = TRIP_AWAY;
  s.place = i;
  s.day = s.last = hoy;
  s.card = card;
  s.inked = 0;
  s.seen[0] = s.seen[1] = SCN_NONE;
  apunta(b, i);
}

uint8_t travelTick(TravelState &s, TravelBook &b, const TravelEnv &e) {
  if (!e.local || s.mode == TRIP_HOME) return TV_NONE;
  if (s.mode == TRIP_AWAY && !travelKnown(s)) return TV_NONE;  // sin su tabla, espera donde esta
  uint16_t hoy = travelDayOf(e.local);
  if (hoy == s.day) return TV_NONE;
  if (hoy < s.day || hoy == s.last) {  // el reloj se fue atras, o ya esta otra vez en su sitio
    s.day = hoy;
    return TV_SAVE;
  }
  if (s.mode == TRIP_BACK) {
    s.mode = TRIP_HOME;
    s.card = 0;
    return TV_HOME;
  }
  int16_t i = elige(s, b, e, hoy);
  if (i < 0) return TV_NONE;  // sin dibujos no se mueve: ya lo hara cuando los haya
  bool otro = i != s.place;
  llega(s, b, i, hoy, otro || s.card);
  return otro ? TV_PLACE : TV_SAVE;
}

bool travelDepart(TravelState &s, TravelBook &b, const TravelEnv &e) {
  if (!e.local || s.mode != TRIP_HOME) return false;
  uint16_t hoy = travelDayOf(e.local);
  int16_t i = elige(s, b, e, hoy);
  if (i >= 0) llega(s, b, i, hoy, true);
  return i >= 0;
}

bool travelGoHome(TravelState &s, uint32_t local) {
  if (!local || s.mode != TRIP_AWAY) return false;
  s.mode = TRIP_BACK;
  s.day = s.last = travelDayOf(local);
  return true;
}

bool travelKeepGoing(TravelState &s) {
  if (s.mode != TRIP_BACK) return false;
  s.mode = TRIP_AWAY;
  return true;
}

int16_t travelAt(const TravelState &s, const TravelEnv &e) {
  return s.mode != TRIP_HOME && travelPlace(s.place) && e.art && e.art(s.place) ? s.place : TRAVEL_HOME;
}

bool travelStamp(const TravelState &s, TravelBook &b, const TravelEnv &e) {
  int16_t i = travelAt(s, e);
  if (i < 0 || travelBit(b.stamp, i)) return false;
  b.stamp[i >> 3] |= 1 << (i & 7);
  return true;
}

// ---------- el tiempo ----------
// % de sol, nubes, niebla, lluvia, nieve y tormenta (el orden de WX_*), en primavera, verano, otoño e invierno
static const uint8_t CIELO[CLI_COUNT][4][6] = {
  { { 45, 22, 5, 24, 0, 4 }, { 52, 20, 2, 14, 0, 12 }, { 42, 24, 10, 22, 0, 2 }, { 32, 26, 6, 8, 28, 0 } },     // templado
  { { 22, 24, 34, 18, 0, 2 }, { 28, 24, 28, 14, 0, 6 }, { 20, 22, 38, 18, 0, 2 }, { 16, 24, 32, 6, 22, 0 } },   // de nieblas
  { { 52, 18, 2, 22, 0, 6 }, { 46, 16, 2, 22, 0, 14 }, { 50, 18, 2, 24, 0, 6 }, { 58, 22, 4, 14, 0, 2 } },      // tropical
  { { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 } },           // interior: ahi dentro no cae nada
  { { 60, 20, 12, 6, 0, 2 }, { 66, 16, 12, 3, 0, 3 }, { 60, 20, 14, 5, 0, 1 }, { 54, 26, 12, 2, 6, 0 } },       // seco
  { { 34, 28, 8, 14, 16, 0 }, { 44, 26, 8, 18, 0, 4 }, { 32, 28, 12, 18, 10, 0 }, { 26, 24, 6, 2, 42, 0 } },    // frio
  { { 34, 22, 6, 0, 38, 0 }, { 42, 24, 8, 0, 26, 0 }, { 32, 22, 6, 0, 40, 0 }, { 26, 20, 4, 0, 50, 0 } },       // nieves eternas
  { { 54, 20, 14, 8, 0, 4 }, { 58, 16, 12, 6, 0, 8 }, { 54, 20, 14, 8, 0, 4 }, { 52, 26, 14, 8, 0, 0 } },       // calido
  { { 16, 22, 10, 44, 0, 8 }, { 20, 20, 6, 42, 0, 12 }, { 14, 22, 14, 44, 0, 6 }, { 14, 24, 12, 36, 14, 0 } },  // lluvioso
  { { 18, 24, 6, 30, 0, 22 }, { 18, 20, 4, 28, 0, 30 }, { 16, 24, 8, 32, 0, 20 }, { 16, 28, 8, 26, 12, 10 } },  // de tormentas
};

// tramos del dia: 7-12, 12-17, 17-20 y 20-7 h
static int tramoDe(uint32_t local) {
  int h = local < 25200 ? 23 : (int)((local - 25200) % 86400 / 3600);
  return h < 5 ? 0 : h < 10 ? 1 : h < 13 ? 2 : 3;
}

static uint8_t estacion(uint16_t day) { return seasonOf(fecha(day).tm_mon + 1); }

static uint8_t tiempo(int16_t i, uint16_t day, int tramo) {
  const uint8_t *pct = CIELO[sitios[i].climate][estacion(day)];
  uint8_t w = WX_UNKNOWN;
  for (int k = 0; k <= tramo; k++) {
    uint32_t h = azar(0x7E3A0000u + i, day, k);
    if (k && h % 100 < 60) continue;  // casi siempre sigue como estaba
    int r = h / 100 % 100;
    for (w = WX_CLEAR; w < WX_STORM && r >= pct[w - 1]; w++) r -= pct[w - 1];
  }
  return w == WX_SNOW && sitios[i].ground == GR_DESERT ? (uint8_t)WX_CLOUDY : w;  // en la arena no cuaja
}

uint8_t travelWeather(int16_t place, uint32_t local) {
  return travelPlace(place) ? tiempo(place, travelDayOf(local), tramoDe(local)) : (uint8_t)WX_UNKNOWN;
}

// ---------- cosas que se ven ----------
struct Cosa {
  uint8_t secs, weight;
  uint8_t now, before;  // tiempo que hace y el del tramo anterior (bits WX_*; 0 = da igual)
  uint8_t seasons;
  int8_t light;  // 1: de dia; -1: de noche; 0: da igual
  bool moon;     // con luna llena
  Busca b;
};
#define SERENO (B(WX_CLEAR) | B(WX_CLOUDY))
static const Cosa COSAS[SCN_COUNT] = {  // en el orden de SCN_*
  { 40, 20, SERENO, B(WX_RAIN) | B(WX_STORM), 0, 1, false, { 0, FUERA, 0, 0, 0, false } },            // arcoiris
  { 25, 4, B(WX_SNOW), 0, 0, 0, false, { 0, FUERA, 0, 0, 0, false } },                               // copos grandes
  { 40, 8, B(WX_CLEAR), 0, 0, -1, false, { 0, FUERA, FRIO, 0, 0, false } },                          // aurora
  { 10, 5, B(WX_CLEAR), 0, 0, -1, false, { 0, FUERA, 0, 0, 0, false } },                             // estrella fugaz
  { 30, 30, B(WX_CLEAR), 0, 0, -1, true, { 0, FUERA, 0, 0, 0, false } },                             // luna llena
  { 30, 8, SERENO, 0, B(SEASON_SUMMER), -1, false, { 0, VERDE | B(GR_SWAMP), 0, 0, 0, false } },     // luciernagas
  { 25, 3, SERENO, 0, B(SEASON_SPRING), 1, false, { 0, VERDE | B(GR_TOWN), 0, 0, 0, false } },       // petalos
  { 25, 3, SERENO, 0, B(SEASON_AUTUMN), 1, false, { 0, VERDE | B(GR_TOWN), 0, 0, 0, false } },       // hojas secas
  { 12, 3, (uint8_t)~B(WX_STORM), 0, 0, 1, false, { 0, FUERA, (uint16_t)~FRIO, AGUA | B(WA_POND), 0, false } },  // un pez salta
  { 15, 2, SERENO, 0, 0, 1, false, { 0, FUERA, 0, 0, 0, false } },                                   // pasan pajaros
  { 12, 4, 0, 0, 0, 0, false, { 0, B(GR_CAVE), 0, 0, 0, false } },                                   // eco
  { 15, 0, 0, 0, 0, 0, false, { 0, 0, 0, 0, 0, false } },                                            // brilla lo del sitio: si no hay otra
};

uint8_t travelSceneSecs(uint8_t sc) { return sc < SCN_COUNT ? COSAS[sc].secs : 0; }

// la noche que empieza ese dia, o la de antes o la de despues. Luna nueva: 6-1-2000 18:14 UTC
static bool lunaLlena(uint16_t day) { return fabs(fmod(day + 1 - 10962.76, 29.530588) - 14.765) < 1.25; }

static bool cumple(const Cosa &c, int16_t i, uint16_t day, int tramo) {
  return pega(c.b, sitios[i]) && (!c.seasons || c.seasons & B(estacion(day))) && (!c.moon || lunaLlena(day)) &&
         (!c.now || c.now & B(tiempo(i, day, tramo))) && (!c.before || (tramo && c.before & B(tiempo(i, day, tramo - 1))));
}

// la primera, de las que se pueden ver antes de las 8 de la noche; la segunda, dos dias de cada tres, de todas
uint8_t travelScenes(int16_t place, uint16_t day, uint8_t out[2]) {
  if (!travelPlace(place)) return 0;
  uint8_t n = 0;
  for (; n < 2; n++) {
    uint32_t h = azar(0x5CE00000u + place, day, n);
    if (n && h % 3 == 0) break;
    int total = 0, peso[SCN_COUNT];
    for (int s = 0; s < SCN_COUNT; s++) {
      const Cosa &c = COSAS[s];
      // a las 17-20 h puede haber luz o no: con ese tramo no se cuenta para las que la miran
      uint8_t tramos = c.light > 0 ? B(0) | B(1) : c.light < 0 ? B(3) : B(0) | B(1) | B(2) | B(3);
      if (!n) tramos &= ~B(3);
      peso[s] = 0;
      for (int t = 0; t < 4; t++)
        if (tramos & B(t) && cumple(c, place, day, t)) peso[s] = c.weight;
      if (n && s == out[0]) peso[s] = 0;
      total += peso[s];
    }
    if (!total && n) break;
    out[n] = SCN_LANDMARK;
    if (!total) continue;
    int r = h / 3 % total;
    uint8_t s = 0;
    while (r >= peso[s]) r -= peso[s++];
    out[n] = s;
  }
  return n;
}

uint8_t travelScene(const TravelState &s, const TravelEnv &e, uint8_t phase) {
  int16_t i = travelAt(s, e);
  if (i < 0 || !e.local || s.seen[1] != SCN_NONE) return SCN_NONE;
  uint16_t day = travelDayOf(e.local);
  uint8_t hoy[2];
  int n = travelScenes(i, day, hoy);
  for (int k = 0; k < n; k++) {
    const Cosa &c = COSAS[hoy[k]];
    bool luz = phase != PH_NIGHT;
    if (hoy[k] != s.seen[0] && (!c.light || (c.light > 0) == luz) && cumple(c, i, day, tramoDe(e.local))) return hoy[k];
  }
  return SCN_NONE;
}

void travelSceneDone(TravelState &s, uint8_t sc) { s.seen[s.seen[0] != SCN_NONE] = sc; }

// ---------- los huevos ----------
// papeletas de una especie (0: no puede salir) y en que grupos entra (bits)
static int papeletas(const EggAsk &q, int16_t d, uint8_t &grupos) {
  uint8_t ra = DEX_TBL[d].rarity;
  grupos = 0;
  if (ra < R_COMUN || ra > R_LEGENDARIO || (q.tier && ra != q.tier) || (q.can && !q.can(d, q.ctx))) return 0;
  const TravelPlace *p = travelPlace(q.place);
  const Persona &f = personaOf(d);
  bool tipo = p && vive(*p, typeOf(d));
  grupos = B(2);
  if (tipo) grupos |= B(0);
  if (p && d >= REGIONS[p->region].first && d <= REGIONS[p->region].last) grupos |= B(1);
  return 1 << (tipo + (f.wx + 1 == q.wx) + (f.hour == q.hour));
}

static int16_t ultimaDex(const EggAsk &q) { return REGIONS[q.open < 1 ? 0 : q.open > REGION_COUNT ? REGION_COUNT - 1 : q.open - 1].last; }

EggRings travelEggRings(const EggAsk &q) {
  static const uint8_t PARTE[3] = { 50, 30, 20 };
  EggRings r = {};
  uint8_t g, pasa = 0;
  for (int16_t d = 1; d <= ultimaDex(q); d++) {
    int w = papeletas(q, d, g);
    for (int k = 0; k < 3; k++)
      if (g & B(k)) r.sum[k] += w;
  }
  for (int k = 0; k < 3; k++) {
    pasa += PARTE[k];
    if (!r.sum[k]) continue;
    r.pct[k] = pasa;
    pasa = 0;
  }
  return r;
}

float travelEggOdds(const EggAsk &q, const EggRings &r, int16_t dex) {
  if (dex < 1 || dex > ultimaDex(q)) return 0;
  uint8_t g;
  int w = papeletas(q, dex, g);
  float p = 0;
  for (int k = 0; k < 3; k++)
    if (g & B(k)) p += r.pct[k] / 100.f * w / r.sum[k];
  return p;
}

int16_t travelEggPick(const EggAsk &q, uint32_t rnd) {
  EggRings r = travelEggRings(q);
  if (!r.sum[2]) return 0;
  uint8_t pct = rnd % 100, k = 0, g;
  while (pct >= r.pct[k]) pct -= r.pct[k++];
  int n = rnd / 100 % r.sum[k];
  for (int16_t d = 1;; d++) {
    int w = papeletas(q, d, g);
    if (!(g & B(k))) continue;
    if (n < w) return d;
    n -= w;
  }
}

int travelEggPreview(const EggAsk &q, uint32_t salt, int16_t out[3]) {
  EggRings r = travelEggRings(q);
  float top[3] = {};
  int n = 0;
  for (int16_t d = 1; d <= ultimaDex(q); d++) {
    float p = travelEggOdds(q, r, d);
    if (p <= 0) continue;
    int k = n;  // su puesto
    while (k && (p > top[k - 1] || (p == top[k - 1] && azar(salt, d, 0) > azar(salt, out[k - 1], 0)))) k--;
    if (k > 2) continue;
    if (n < 3) n++;
    for (int j = n - 1; j > k; j--) top[j] = top[j - 1], out[j] = out[j - 1];
    top[k] = p;
    out[k] = d;
  }
  return n;
}
