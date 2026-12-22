// Los viajes de la tarjeta (tripdata.h): que se usa de lo que hay en ella, y que nada roto, cortado o que no se deje
// leer estropea lo que ya habia
#include "framework.h"
#include "trip_card.h"
#include "../i18n.h"
#include "../mapbook.h"
#include "../places_data.h"
#include "../sdmon.h"
#include "../sport.h"
#include "../tripdata.h"
#include "../weather.h"
#include "../zhfont.h"
#include <SD_MMC.h>
#include <algorithm>
#include <set>

// ---------- la tarjeta y la placa ----------
static int cargado() { return placeMap ? placeMap->pal[0][0] : -1; }

static Raw enPlaca;
static bool placaFalla = false;
static bool leePlaca(uint32_t off, void *dst, uint32_t n) {
  if (placaFalla || off > enPlaca.size() || n > enPlaca.size() - off) return false;
  memcpy(dst, enPlaca.data() + off, n);
  return true;
}
// el paquete de la placa, con otros mapas: el del sitio i es el 1000 + i
static void ponPlaca(bool hay) {
  static const Raw b = [] {
    Lista v;
    for (int i = 0; i < PLACES_N; i++) v.push_back({ PLACES[i].id, mapaDe(1000 + i) });
    return paquete(v);
  }();
  enPlaca = hay ? b : Raw();
  placesOpen(leePlaca, enPlaca.size());
}

struct Banco {  // tarjeta vacia, y sin paquete en la placa. Al acabar, todo como en los demas tests
  Banco(bool placa = false) {
    mockSdReset();
    sdReady = true;
    placaFalla = false;
    ponPlaca(placa);
  }
  ~Banco() {
    mockPsFailAt(0);
    tripClose();
    mockSdReset();
    sdReady = false;
    ponPlaca(false);
    tripReload(true, nullptr);
    CHECK(travelPlaces() == PLACES_N && !placeMap);
    CHECK_EQ(mockSdOpen(), 0);
  }
};
static bool sitiosDePlaca() {
  int n;
  return travelPlace(0) == travelBoard(n) && travelPlaces() == n;
}
static int cambios = 0;
static void cambia() { cambios++; }

// ---------- pintar un nombre como lo pinta la libreria grafica (print con una fuente U8g2, en UTF-8) ----------
struct SePierde {};
struct Pluma {
  const uint8_t *f;
  size_t n, p = 0;
  uint8_t bit = 0, w = 0, h = 0, dx = 0, dy = 0;
  int pasos = 0, faltan = 0;
  Pluma(const uint8_t *f, size_t n) : f(f), n(n) {}
  uint8_t lee(size_t at) {
    if (at >= n || ++pasos > 300000) throw SePierde();
    return f[at];
  }
  uint16_t word(size_t at) { return lee(at) << 8 | lee(at + 1); }
  uint8_t get(uint8_t cnt) {
    uint8_t v = lee(p) >> bit, b = bit + cnt;
    if (b >= 8) {
      v |= lee(++p) << (8 - bit);
      b -= 8;
    }
    bit = b;
    return v & ((1u << cnt) - 1);
  }
  void tramo(uint8_t cnt) {
    for (;;) {
      uint8_t rem = w - dx;
      if (++pasos > 300000) throw SePierde();
      if (cnt < rem) break;
      cnt -= rem;
      dx = 0;
      dy++;
    }
    dx += cnt;
  }
  void letra(uint16_t code) {
    size_t q = 23, g = 0;
    if (code < 256) {
      q += code >= 'a' ? word(19) : code >= 'A' ? word(17) : 0;
      for (; lee(q + 1); q += lee(q + 1))
        if (lee(q) == code) g = q + 2;
    } else {
      size_t t = q += word(21);
      do q += word(t), t += 4;
      while (word(t - 2) < code);
      for (uint16_t e; !g && (e = word(q)); q += lee(q + 2))
        if (e == code) g = q + 3;
    }
    if (!g) { faltan++; return; }
    p = g;
    bit = dx = dy = 0;
    w = get(lee(4));
    h = get(lee(5));
    for (int i = 6; i <= 8; i++) get(lee(i));
    if (!w) return;
    do {
      uint8_t a = get(lee(2)), b = get(lee(3));
      do tramo(a), tramo(b);
      while (get(1));
    } while (dy < h);
  }
  int nombre(const char *s) {  // cuantas letras faltan
    int van = 0;
    uint16_t code = 0;
    faltan = 0;
    for (; *s; s++) {
      uint8_t c = *s;
      if (van) van--, code = code << 6 | (c & 0x3F);
      else {
        van = c >= 0xFC ? 5 : c >= 0xF8 ? 4 : c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        code = van ? c & (0x3F >> van) : c;
      }
      if (!van && code != '\n' && code != '\r') letra(code);
    }
    return faltan;
  }
};
static std::vector<uint32_t> letras(const char *s) {  // las de un nombre en UTF-8
  std::vector<uint32_t> v;
  for (; *s; s++)
    if ((*s & 0xC0) == 0x80) v.back() = v.back() << 6 | (*s & 0x3F);
    else v.push_back((uint8_t)*s < 0x80 ? *s : (uint8_t)*s < 0xE0 ? *s & 0x1F : *s & 0x0F);
  return v;
}

// usa todo lo que usaria el juego, con la tabla que haya. false: algo se pierde
static bool usaTodo() {
  size_t suma = 0;
  try {
    for (int i = 0; i < travelPlaces(); i++) {
      const TravelPlace &p = *travelPlace(i);
      suma += strlen(p.id) + strlen(p.zh) + strlen(p.en) + tripHas(i);
      uint8_t bebe[4];
      suma += tripDrink(i, bebe);
      for (int l = 0; l < LANG_COUNT; l++) {
        TripName n = tripName(i, l);
        suma += strlen(n.s);
        if (n.f16) Pluma(n.f16, 65536).nombre(n.s);
        if (n.f12) suma += Pluma(n.f12, 65536).nombre(n.s) * 1000000;  // si se ofrece la de 12, las tiene todas
      }
    }
    TravelState s;
    TravelBook b;
    TravelEnv e;
    e.local = 1799650800u;
    e.open = 9;
    e.art = [](int16_t) { return true; };
    travelDepart(s, b, e);
    for (int d = 0; d < 3; d++) {
      e.local += 86400;
      travelTick(s, b, e);
      travelStamp(s, b, e);
      suma += travelWeather(s.place, e.local);
    }
    static int16_t postales[TRAVEL_MAX];
    for (int z = 0; z < mapbookZones(); z++) {
      uint16_t n;
      const MapDot *d = mapbookDots(z, n);
      for (int k = 0; k < n; k++) suma += mapbookDotState(d[k].place, b) + travelPlace(d[k].place)->kind;
      suma += mapbookPostcards(z, b, postales, TRAVEL_MAX) + mapbookZoneCounts(z, b).stamped;
      for (const MapPoint &v : mapbookZone(z)->poly) suma += v.x + v.y;
    }
    tripDataInfo();
  } catch (SePierde &) {
    return false;
  }
  return suma < 1000000;
}

// ---------- sin tarjeta, como siempre ----------
// >>> resumen
static bool arteTodo(int16_t) { return true; }
static bool arteAlgunos(int16_t i) { return i % 5 != 2; }
// los sitios, por donde se viaja y lo que pinta el mapa de viajes, todo en un numero
static uint32_t resumen(bool (*arte)(int16_t)) {
  uint32_t c = 0;
  auto mete = [&](uint32_t v) { c = tripCrc(c, &v, 4); };
  mete(travelPlaces());
  for (int i = 0; i < travelPlaces(); i++) {
    const TravelPlace &p = *travelPlace(i);
    for (const char *s : { p.id, p.zh, p.en }) c = tripCrc(c, s, strlen(s) + 1);
    for (uint8_t v : { p.zone, p.region, p.kind, p.ground, p.climate, p.water, p.fountain, p.types[0], p.types[1], p.types[2] }) mete(v);
  }
  for (int open = 1; open <= 9; open += 2)
    for (uint32_t seed : { 1u, 77u, 123456u }) {
      TravelState s;
      TravelBook b;
      TravelEnv e;
      e.local = 1799650800u;
      e.seed = seed;
      e.open = open;
      e.art = arte;
      mete(travelDepart(s, b, e));
      for (int d = 0; d < 150; d++) {
        e.local += 86400;
        mete(travelTick(s, b, e));
        mete(s.place);
        if (d % 3 == 0) mete(travelStamp(s, b, e));
        mete(travelWeather(s.place, e.local));
        uint8_t ve[2] = {};
        mete(travelScenes(s.place, s.day, ve));
        mete(ve[0]);
      }
      mete(mapbookZones());
      mete(mapbookTotalStamps(b));
      for (int z = 0; z < mapbookZones(); z++) {
        const MapZone &m = *mapbookZone(z);
        MapZoneCounts n = mapbookZoneCounts(z, b);
        for (uint32_t v : { (uint32_t)m.zone, (uint32_t)m.region, (uint32_t)n.total, (uint32_t)n.been, (uint32_t)n.stamped }) mete(v);
        for (const MapPoint &v : m.poly) mete(v.x), mete(v.y);
        uint16_t k;
        const MapDot *dot = mapbookDots(z, k);
        for (int i = 0; i < k; i++) mete(dot[i].place), mete(dot[i].x), mete(dot[i].y), mete(mapbookDotState(dot[i].place, b));
        int16_t post[256];
        k = mapbookPostcards(z, b, post, 256);
        for (int i = 0; i < k; i++) mete(post[i]);
        mete(mapbookZoneOpen(z, open));
        mete(mapbookPageOfZone(m.zone));
      }
    }
  return c;
}
// <<< resumen
// los numeros salieron de travel.cpp y mapbook.cpp de antes de que hubiera nada en la tarjeta
static bool comoSiempre() { return resumen(arteTodo) == 0xE089EB0Eu && resumen(arteAlgunos) == 0x578676CDu; }

TEST(tripdata, sin_tarjeta_o_sin_trips_todo_es_como_siempre) {
  Banco banco(true);
  sdReady = false;
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  CHECK_EQ(mockSdOps(), 0);
  CHECK(comoSiempre() && sitiosDePlaca());
  for (int i = 0; i < PLACES_N; i++) CHECK(tripHas(i) && tripMapLoad(i) == PLG_OK && cargado() == 1000 + i);
  CHECK(!tripHas(-1) && !tripHas(PLACES_N) && tripMapLoad(PLACES_N) == PLG_BAD && tripBadCount() == 0);
  CHECK_EQ(cargado(), 1000 + PLACES_N - 1);
  for (int l = 0; l < LANG_COUNT; l++) {
    TripName n = tripName(3, l);
    CHECK(!strcmp(n.s, l == LANG_ZH ? PLACES[3].zh : PLACES[3].en) && !n.f16 && !n.f12);
  }
  CHECK(!*tripName(76, 0).s && !*tripName(-1, 0).s && !tripGlyphHas(0, 'a'));
  sdReady = true;  // con tarjeta, y vacia
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  CHECK(comoSiempre() && tripFileInfo(0).st == TF_NONE && tripFileInfo(6).st == TF_NONE);
  mockSdFaultAt(1, SDF_FAIL, 1 << 30);  // ni siquiera tiene /mons
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  CHECK(comoSiempre());
  mockSdPowerOn();
  mockSdPut("/mons/trips.bin", "TPTR y poco mas");
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  CHECK(comoSiempre() && tripFileInfo(0).st == TF_BAD);
  int zonas, mala;
  CHECK(tripZonesOk(zonas, mala) == 0 && zonas == 0 && mala == 0);
  // la placa sin paquete: sitios si, mapas no
  ponPlaca(false);
  tripReload(true, nullptr);
  CHECK(comoSiempre() && !tripHas(0) && tripMapLoad(0) == PLG_BAD && tripBadCount() == 0);
}

// falta trips.bin, pero estan los paquetes: los sitios de siempre, con los mapas de la tarjeta
TEST(tripdata, sin_trips_se_usan_los_mapas_de_los_paquetes) {
  for (bool placa : { false, true }) {
    Banco banco(placa);
    nuevo().pon();
    CHECK(SD_MMC.remove("/mons/trips.bin") && SD_MMC.remove("/mons/trip03.bin"));
    CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
    CHECK(comoSiempre());
    for (int i = 0; i < PLACES_N; i++) {
      const bool tarjeta = PLACES[i].zone != 3;
      CHECK_EQ(tripHas(i), tarjeta || placa);
      if (tripHas(i)) CHECK(tripMapLoad(i) == PLG_OK && cargado() == (tarjeta ? i : 1000 + i));
    }
    uint8_t p[4];
    CHECK(!tripDrink(75, p));
  }
}

// ---------- la tabla ----------
static Raw leeFichero(const char *path) {
  Raw b;
  FILE *f = fopen(path, "rb");
  if (!f) return b;
  char tmp[65536];
  for (size_t n; (n = fread(tmp, 1, sizeof tmp, f)) > 0;) b.append(tmp, n);
  fclose(f);
  return b;
}
static std::vector<std::vector<Raw>> leeCsv(const char *path) {  // sin comillas dentro
  std::vector<std::vector<Raw>> v;
  std::istringstream in(leeFichero(path));
  for (Raw l; std::getline(in, l);) {
    if (!l.empty() && l.back() == '\r') l.pop_back();
    v.emplace_back(1);
    for (char c : l)
      if (c == ',') v.back().emplace_back();
      else v.back().back() += c;
  }
  return v;
}

TEST(tripdata, las_huellas_de_los_numeros_son_las_de_places_lock) {
  std::istringstream in(leeFichero("../tools/places.lock"));
  std::vector<std::pair<int, uint32_t>> lock;
  for (Raw l; std::getline(in, l);) {
    int n;
    uint32_t c;
    if (sscanf(l.c_str(), "%d %x", &n, &c) == 2) lock.push_back({ n, c });
  }
  CHECK_EQ((int)lock.size(), TRIPS_FPS);
  for (int i = 0; i < TRIPS_FPS && i < (int)lock.size(); i++) CHECK(TRIPS_FP[i].n == lock[i].first && TRIPS_FP[i].crc == lock[i].second);
  CHECK_EQ((int)TRIPS_FP[TRIPS_FPS - 1].n, 201);
  uint32_t c = 0;
  int n = 0;
  for (const ListaDot &d : listaDots()) {
    if (n < PLACES_N) CHECK_STREQ(d.id.c_str(), PLACES[n].id);
    c = tripCrc(c, (d.id + "\n").data(), d.id.size() + 1);
    n++;
    for (const TripsFp &f : TRIPS_FP)
      if (f.n == n) CHECK_EQ(c, f.crc);
  }
  CHECK_EQ(n, 201);
  Banco banco;  // un id del 7 o del 150 cambiado, y bien firmado: no vale
  for (int i : { 7, 150, 200 }) {
    Juego j = nuevo();
    j.trips[j.fila(i) + 2] ^= 1;
    j.trips = tripsSign(j.trips);
    j.pon();
    tripReload(true, nullptr);
    CHECK(tripFileInfo(0).st == TF_BAD && comoSiempre());
  }
}

static void miraTabla(const Raw &b, const TripsAt &at) {  // lo que da el juego, contra los bytes
  const int n = get16(b, 16), rec = get16(b, at.plac), zrec = get16(b, at.zone);
  CHECK_EQ(travelPlaces(), n);
  CHECK(!travelPlace(n) && !travelPlace(-1));
  CHECK_EQ(mapbookZones(), (int)(uint8_t)b[18]);
  std::vector<int> visto(n);
  for (int z = 0; z < mapbookZones(); z++) {
    const char *e = &b[at.zone + 4 + zrec * z];
    const MapZone &m = *mapbookZone(z);
    CHECK(m.zone == (uint8_t)e[0] && m.region == (uint8_t)e[1] && m.count == get16(b, at.zone + 4 + zrec * z + 2));
    CHECK(!memcmp(m.poly, e + 4, 128));
    uint16_t k;
    const MapDot *d = mapbookDots(z, k);
    CHECK_EQ(k, m.count);
    for (int i = 0; i < k; i++) {
      const size_t p = at.plac + 4 + rec * d[i].place;
      CHECK(!visto[d[i].place]++ && (!i || d[i - 1].place < d[i].place));
      CHECK(travelPlace(d[i].place)->zone == m.zone && d[i].x == get16(b, p + 20) && d[i].y == get16(b, p + 22));
    }
    CHECK_EQ(mapbookPageOfZone(m.zone), z);
  }
  for (int i = 0; i < n; i++) {
    const TravelPlace &p = *travelPlace(i);
    const char *e = &b[at.plac + 4 + rec * i];
    CHECK(visto[i] == 1 && !strcmp(p.id, e));
    const uint8_t v[] = { p.zone, p.region, p.kind, p.ground, p.climate, p.water, p.fountain, p.types[0], p.types[1], p.types[2] };
    CHECK(!memcmp(v, e + 24, sizeof v));
  }
}

TEST(tripdata, la_tabla_de_la_tarjeta_campo_a_campo) {
  Banco banco;
  for (int n : { 76, 201, 365, 1027, 1104 }) {
    TripsSpec t;
    t.zones = n > 201 ? 10 : 6;
    t.plcRec = n == 365 ? 48 : 44;  // campos que aun no existen
    t.zoneRec = n == 365 ? 136 : 132;
    t.extraSection = n == 365;
    const Juego j(n, 0, t);
    j.pon();
    cambios = 0;
    CHECK_EQ((int)tripReload(false, cambia), (int)TF_OK);
    CHECK_EQ(cambios, 1);
    CHECK(tripFileInfo(0).st == TF_OK && tripFileInfo(0).n == n && tripFileInfo(0).size == j.trips.size() && !tripFileInfo(0).root);
    miraTabla(j.trips, j.at);
    CHECK(usaTodo());
    // los 76 primeros, como en la placa
    for (int i = 0; i < PLACES_N; i++) {
      const TravelPlace &p = *travelPlace(i), &q = PLACES[i];
      CHECK(!strcmp(p.id, q.id) && !strcmp(p.zh, q.zh) && !strcmp(p.en, q.en) && !memcmp(&p.zone, &q.zone, 10));
    }
    for (const MapDot &d : MAPBOOK_DOTS) {
      uint16_t k;
      const MapDot *v = mapbookDots(mapbookPageOfZone(PLACES[d.place].zone), k);
      CHECK(std::count_if(v, v + k, [&](const MapDot &x) { return x.place == d.place && x.x == d.x && x.y == d.y; }) == 1);
    }
    for (int z = 0; z < MAPBOOK_ZONES; z++) CHECK(!memcmp(mapbookZone(z)->poly, MAPBOOK_ZONE[z].poly, 128));
    if (n == 76) CHECK(comoSiempre());  // los mismos sitios, vengan de donde vengan: los mismos viajes
  }
}

// ---------- los nombres ----------
static Raw utf8(int c) { return w8(0xE0 | c >> 12) + w8(0x80 | (c >> 6 & 63)) + w8(0x80 | (c & 63)); }
static TripsSpec conNombres(int places = 76) {  // chino, japones y coreano con letras de miniFont; aleman y ruso
  TripsSpec t;
  std::vector<Raw> v[11];
  for (auto &l : v) l.resize(places);
  for (int i : { 3, 40, places - 1 }) {
    v[LANG_JA][i] = utf8(0x4E00 + 7 * (i % 60)) + "a" + utf8(0x4E00);
    v[LANG_KO][i] = utf8(0x4E00 + 7 * 69) + "Z";  // la 69 no esta en la de 12
    v[LANG_RU][i] = "Парусная";
    v[LANG_DE][i] = "Stra\341e";
  }
  for (int l : { LANG_JA, LANG_KO, LANG_RU, LANG_DE }) t.names[l] = nameBlock(v[l]);
  return t;
}

TEST(tripdata, los_nombres_en_su_idioma_o_en_ingles) {
  Banco banco;
  const Juego j(201, 0, conNombres(201));
  j.pon();
  tripReload(true, nullptr);
  for (int i = 0; i < 201; i++)
    for (int l = 0; l < LANG_COUNT; l++) {
      TripName n = tripName(i, l);
      const bool suyo = l == LANG_ZH || ((l == LANG_JA || l == LANG_KO || l == LANG_RU || l == LANG_DE) && (i == 3 || i == 40 || i == 200));
      if (!suyo) {
        CHECK(!strcmp(n.s, travelPlace(i)->en) && !n.f16 && !n.f12);  // el ingles, con las letras de la placa
      } else if (l == LANG_RU || l == LANG_DE) {
        CHECK(!strcmp(n.s, l == LANG_RU ? "Парусная" : "Stra\341e") && !n.f16 && !n.f12);
      } else {
        CHECK(n.f16 && !strcmp(n.s, l == LANG_ZH ? travelPlace(i)->zh : l == LANG_JA ? (utf8(0x4E00 + 7 * (i % 60)) + "a" + utf8(0x4E00)).c_str() : (utf8(0x4E00 + 7 * 69) + "Z").c_str()));
        if (l == LANG_JA) CHECK(n.f12 && !Pluma(n.f16, 65536).nombre(n.s) && !Pluma(n.f12, 65536).nombre(n.s));
        if (l == LANG_KO) CHECK(!n.f12 && !Pluma(n.f16, 65536).nombre(n.s));
      }
    }
  CHECK(!*tripName(201, LANG_JA).s && !strcmp(tripName(5, 200).s, travelPlace(5)->en));
  // escrito de otra manera que la suya: como si no estuviera
  const size_t name = j.at.name;
  for (int l : { LANG_ZH, LANG_JA, LANG_RU, LANG_DE })
    for (int que : { 8, 9 }) {
      Juego k = j;
      k.trips[name + 4 + 12 * l + que] ^= 1;
      k.trips = tripsSign(k.trips);
      k.pon();
      tripReload(true, nullptr);
      TripName n = tripName(3, l);
      CHECK(travelPlaces() == 201 && !strcmp(n.s, travelPlace(3)->en) && !n.f16);
      CHECK(!strcmp(tripName(3, LANG_KO).s, (utf8(0x4E00 + 7 * 69) + "Z").c_str()));
      if (l == LANG_ZH) CHECK_STREQ(travelPlace(3)->zh, travelPlace(3)->en);
    }
}

// la busqueda de una letra, contra decode_font de tools/make_zh_font.py: una de cada 7, y las de los nombres
static void contraPython(const Raw &trips, const Raw &tmp) {
  FILE *f = fopen((tmp + ".bin").c_str(), "wb");
  fwrite(trips.data(), 1, trips.size(), f);
  fclose(f);
  CHECK_EQ(system(("python3 trip_glyphs.py " + tmp + ".bin " + tmp + ".txt").c_str()), 0);
  int set, tiene, n = 0, si = 0, mal = 0;
  unsigned code;
  f = fopen((tmp + ".txt").c_str(), "r");
  while (f && fscanf(f, "%d %x %d", &set, &code, &tiene) == 3) {
    mal += tripGlyphHas(set, code) != tiene;
    n++;
    si += tiene;
  }
  if (f) fclose(f);
  CHECK_EQ(mal, 0);
  CHECK(n > 18000 && si > 100 && si < n);
}

TEST(tripdata, busca_las_letras_como_la_libreria) {
  Banco banco;
  TripsSpec t = conNombres();
  t.font12 = Raw((const char *)u8g2_font_tp_zh12, sizeof(u8g2_font_tp_zh12));
  const Juego j(76, 0, t);
  j.pon();
  tripReload(true, nullptr);
  CHECK(tripFileInfo(0).st == TF_OK);
  contraPython(j.trips, "build/letras");
  for (int s : { 0, 1 }) CHECK(tripGlyphHas(s, 'A') && tripGlyphHas(s, '~') && !tripGlyphHas(s, 0) && !tripGlyphHas(s, 200) && !tripGlyphHas(s, 0x10041));
  CHECK(!tripGlyphHas(-1, 'A') && !tripGlyphHas(2, 'A'));
}

// ---------- 6b: los dos sitios, el .new, y el mejor de cada ----------
TEST(tripdata, de_trips_se_usa_el_mejor_de_los_dos_sitios) {
  const Raw a = viejo().trips, b = nuevo().trips;
  Raw roto = b, v2 = b;
  roto[5000] ^= 1;
  v2[4] = 2;
  v2 = tripsSign(v2);
  struct { Raw mons, root; int n; bool fuera; } casos[] = {
    { a, b, 201, true }, { b, a, 201, false }, { b, b, 201, false }, { a, a, 76, false }, { roto, b, 201, true }, { b, roto, 201, false },
    { v2, b, 201, true }, { "", b, 201, true }, { b, "", 201, false }, { roto, a, 76, true }, { roto, v2, 0, false }, { "", v2, 0, false },
  };
  for (auto &c : casos) {
    Banco banco;
    if (!c.mons.empty()) mockSdPut("/mons/trips.bin", c.mons);
    if (!c.root.empty()) mockSdPut("/trips.bin", c.root);
    CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
    CHECK_EQ(travelPlaces(), c.n ? c.n : 76);
    const TripFile &f = tripFileInfo(0);
    CHECK(f.st == (c.n ? TF_OK : TF_BAD) && f.root == c.fuera && f.n == c.n);
    if (!c.n) CHECK(comoSiempre());
  }
}

TEST(tripdata, de_un_paquete_se_usa_el_que_mas_cuadra) {
  const Raw nom = Juego::nombre(1), bien = nuevo().paq[1], corto = viejo().paq[1];  // al viejo le faltan los de 76 para arriba
  Lista otra = nuevo().lista[1];
  for (auto &e : otra) e.second = mapaDe(2000);  // los mismos sitios, con otros mapas
  const Raw otros = paquete(otra);
  Raw roto = bien;
  roto[20] ^= 1;
  const int todos = nuevo().lista[1].size(), pocos = viejo().lista[1].size();
  struct { Raw mons, root; int same; bool fuera; } casos[] = {
    { corto, bien, todos, true }, { bien, corto, todos, false }, { bien, bien, todos, false }, { roto, bien, todos, true }, { bien, roto, todos, false },
    { otros, corto, pocos, true }, { corto, otros, pocos, false }, { otros, "", 0, false }, { "", bien, todos, true }, { otros, otros, 0, false },
    { roto, "", -1, false }, { roto, roto, -1, false }, { "", "", -1, false },
  };
  for (auto &c : casos) {
    Banco banco;
    mockSdPut("/mons/trips.bin", nuevo().trips);
    if (!c.mons.empty()) mockSdPut("/mons" + nom, c.mons);
    if (!c.root.empty()) mockSdPut(nom, c.root);
    CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
    const TripFile &f = tripFileInfo(1);
    CHECK_EQ((int)f.st, (int)(c.same >= 0 ? TF_OK : c.mons.empty() ? TF_NONE : TF_BAD));
    CHECK(f.root == c.fuera && f.want == todos && f.same == max(c.same, 0));
    int zonas, mala;
    CHECK_EQ(tripZonesOk(zonas, mala), (int)(c.same == todos));
    CHECK(zonas == 6 && mala == (c.same == todos ? 2 : 1));
    // el que este, se usa, sea el que dice trips.bin o no
    const bool son = c.same >= 0 && (c.fuera ? c.root : c.mons) == otros;
    CHECK_EQ(tripHas(0), c.same >= 0);
    if (tripHas(0)) CHECK(tripMapLoad(0) == PLG_OK && cargado() == (son ? 2000 : 0));
  }
}

TEST(tripdata, sirve_lo_que_quedo_en_new_aunque_no_se_deje_renombrar) {
  int sinRenombrar = 0;
  for (int k = 0, ops = 1; k <= ops; k++) {  // falla la operacion k (0: ninguna)
    Banco banco;
    viejo().pon();
    tripReload(true, nullptr);
    mockSdReset();
    mockSdPut("/mons/trips.bin.new", nuevo().trips);
    mockSdPut("/mons/trip01.bin.new", nuevo().paq[1]);
    mockSdFaultAt(k, SDF_FAIL);
    const uint8_t r = tripReload(false, nullptr);
    if (!k) ops = mockSdOps();
    mockSdPowerOn();
    CHECK(r == TF_OK || r == TF_READ);
    if (r != TF_OK) { CHECK_EQ(travelPlaces(), 76); continue; }
    CHECK(travelPlaces() == 201 && tripFileInfo(1).st == TF_OK && !tripFileInfo(1).root);
    CHECK(tripMapLoad(76) == PLG_OK && tripMapLoad(0) == PLG_OK && cargado() == 0);
    sinRenombrar += mockSdHas("/mons/trips.bin.new") + mockSdHas("/mons/trip01.bin.new");
  }
  CHECK(sinRenombrar >= 1);
}

// ---------- 7: donde beber ----------
TEST(tripdata, se_bebe_solo_en_el_mapa_para_el_que_se_hizo_el_punto) {
  Banco banco;
  Juego j = viejo();
  auto punto = [&](int i, int a, int b, int c, int d) { j.trips.replace(j.fila(i) + 34, 4, w8(a) + w8(b) + w8(c) + w8(d)); };
  punto(1, 100, 120, 110, 118);
  punto(2, 0, 0, 0, 0);
  set32(j.trips, j.fila(3) + 40, mapaDe(4).crc);  // hecho para otro mapa
  set32(j.trips, j.fila(5) + 40, 0);              // no hay mapa
  j.trips = tripsSign(j.trips);
  j.pon();
  tripReload(true, nullptr);
  uint8_t p[4] = {};
  CHECK(!tripDrink(1, p));  // sin mapa cargado
  CHECK(tripMapLoad(1) == PLG_OK && tripDrink(1, p) && p[0] == 100 && p[1] == 120 && p[2] == 110 && p[3] == 118);
  CHECK(!tripDrink(0, p) && !tripDrink(-1, p) && !tripDrink(76, p));  // el cargado es el del 1
  for (int i : { 2, 3, 5 }) CHECK(tripMapLoad(i) == PLG_OK && cargado() == i && !tripDrink(i, p));
  // el mismo mapa, en el paquete de la placa: tambien
  for (bool mismo : { true, false }) {
    mockSdReset();
    mockSdPut("/mons/trips.bin", j.trips);
    Lista v;
    for (int i = 0; i < PLACES_N; i++) v.push_back({ PLACES[i].id, mapaDe(mismo ? i : 1000 + i) });
    enPlaca = paquete(v);
    CHECK(placesOpen(leePlaca, enPlaca.size()));
    tripReload(true, nullptr);
    CHECK(tripMapLoad(1) == PLG_OK && tripDrink(1, p) == mismo);
    placeUnload();
    CHECK(!tripDrink(1, p));
  }
}

// ---------- 8: lo roto ----------
static bool soloLaPlaca(int st) {  // trips.bin no vale: los sitios de la placa, y ningun mapa por roto
  return sitiosDePlaca() && mapbookZones() == MAPBOOK_ZONES && !memcmp(mapbookZone(5), &MAPBOOK_ZONE[5], sizeof(MapZone)) &&
         tripFileInfo(0).st == st && tripBadCount() == 0;
}

TEST(tripdata, un_trips_cortado_o_con_un_bit_cambiado_no_se_usa) {
  Banco banco;
  const Raw b = viejo().trips;
  for (size_t n = 0; n < b.size(); n++) {
    mockSdPut("/mons/trips.bin", b.substr(0, n));
    CHECK(tripReload(true, nullptr) == TF_OK && soloLaPlaca(TF_BAD));
  }
  for (size_t i = 0; i < b.size(); i++) {
    Raw m = b;
    m[i] ^= 1 << i % 8;
    mockSdPut("/mons/trips.bin", m);
    CHECK_MSG(tripReload(true, nullptr) == TF_OK && soloLaPlaca(TF_BAD), std::to_string(i));
  }
  CHECK(comoSiempre());
}

TEST(tripdata, un_paquete_cortado_o_con_un_bit_cambiado_no_estropea_nada) {
  Banco banco(true);
  mockSdPut("/mons/trips.bin", nuevo().trips);
  Lista v = nuevo().lista[1];
  v.resize(3);
  const int extra = 76;  // el 0, el 1 y uno que no tiene la placa
  CHECK(!strcmp(listaDots()[extra].id.c_str(), nuevo().lista[1][12].first.c_str()));
  v[2] = nuevo().lista[1][12];
  const Raw b = paquete(v), sitio = "/mons" + Juego::nombre(1);
  auto con = [&](const Raw &m) {
    mockSdPut(sitio, m);
    CHECK(tripReload(true, nullptr) == TF_OK && travelPlaces() == 201);
    return tripFileInfo(1).st == TF_OK;
  };
  CHECK(con(b) && tripHas(extra) && tripMapLoad(extra) == PLG_OK && cargado() == extra);
  for (size_t n = 0; n < b.size(); n++) {
    CHECK(!con(b.substr(0, n)) && tripFileInfo(1).st == TF_BAD);
    CHECK(tripHas(0) && !tripHas(extra));
    if (n % 16 == 0) CHECK(tripMapLoad(0) == PLG_OK && cargado() == 1000 && tripBadCount() == 0);
  }
  int rotos = 0;
  for (size_t i = 0; i < b.size(); i++) {
    Raw m = b;
    m[i] ^= 1 << i % 8;
    const bool indice = i < 16 + 3 * 36;
    CHECK_EQ(con(m), !indice);
    if (indice) { CHECK(!tripHas(extra) && tripHas(0)); continue; }
    // solo cae el mapa tocado; si la placa lo tiene, el suyo, y no cuenta como roto
    const size_t d1 = get32(b, 16 + 36 + 20), d2 = get32(b, 16 + 72 + 20);
    const int cual = i < d1 ? 0 : i < d2 ? 1 : extra;
    for (int k : { 0, 1, extra }) {
      const PlaceGet r = tripMapLoad(k);
      CHECK(r == (k == cual && k == extra ? PLG_BAD : PLG_OK));
      if (r == PLG_OK) CHECK_EQ(cargado(), k == cual ? 1000 + k : k);
    }
    CHECK(tripBadCount() == (cual == extra) && tripHas(extra) == (cual != extra));
    rotos += cual == extra;
  }
  CHECK(rotos > 50);
}

// el CRC bien puesto: lo que se acepte se usa entero, y nada se sale ni se pierde
TEST(tripdata, un_campo_cambiado_y_bien_firmado_no_hace_perderse) {
  Banco banco;
  const Juego j(76, 0, conNombres());
  const Raw &b = j.trips;
  const TripsAt &at = j.at;
  int si = 0, no = 0;
  auto prueba = [&](size_t p, int v) {
    if ((uint8_t)b[p] == (uint8_t)v) return;
    Raw m = b;
    m[p] = v;
    mockSdPut("/mons/trips.bin", tripsSign(m));
    CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
    const bool vale = tripFileInfo(0).st == TF_OK;
    if (!vale) CHECK(soloLaPlaca(TF_BAD));
    else CHECK_MSG(usaTodo(), std::to_string(p) + " = " + std::to_string(v));
    (vale ? si : no)++;
  };
  std::vector<size_t> donde;
  auto tramo = [&](size_t from, size_t n) { for (size_t i = 0; i < n; i++) donde.push_back(from + i); };
  tramo(0, 32 + 12 * 4);
  tramo(at.plac, 4 + 44);
  tramo(at.plac + 4 + 40 * 44, 44);
  tramo(at.plac + 4 + 75 * 44, 44);
  tramo(at.zone, 4 + 12);
  tramo(at.zone + 4 + 5 * 132, 12);
  tramo(at.name, 4 + 12 * 11);
  for (int l : { 0, 1, 4, 7, 8, 9 }) {
    const size_t bl = at.name + get32(b, at.name + 4 + 12 * l), n = get32(b, at.name + 4 + 12 * l + 4);
    for (int i : { 0, 3, 40, 75 }) tramo(bl + 2 * i, 2);
    tramo(bl + 2 * 76, 8);  // las letras del primer nombre
    tramo(bl + n - 2, 2);
  }
  tramo(at.glyf, 28);
  for (size_t p : donde)
    for (int v : { 0, 1, 0x7F, 0x80, 0xFE, 0xFF, b[p] ^ 1, b[p] + 1, b[p] - 1, b[p] + 4 }) prueba(p, v);
  for (int s : { 0, 1 }) {  // las fuentes: la cabecera, con todos los valores; la tabla y las primeras letras
    const size_t f = at.glyf + get32(b, at.glyf + 4 + 12 * s), t = f + 23 + (uint8_t)b[f + 21] * 256 + (uint8_t)b[f + 22];
    for (int i = 0; i < 23; i++)
      for (int v = 0; v < 256; v++) prueba(f + i, v);
    for (size_t p = f + 23; p < f + 23 + 20; p++)
      for (int v : { 0, 1, 2, 3, 4, 32, 0x7F, 0xFF }) prueba(p, v);
    for (size_t p = t; p < t + 12 + 24; p++)
      for (int v : { 0, 1, 2, 3, 4, 32, 0x7F, 0xFF }) prueba(p, v);
  }
  CHECK(si > 500 && no > 5000);
}

// un indice bien firmado, pero mapas que por dentro no valen: rotos solo ellos
TEST(tripdata, un_mapa_que_no_vale_se_apunta_solo_el) {
  Raw corto = mapaRaw(9), caja = mapaRaw(9);
  corto.pop_back();
  ((PlaceMap *)&caja[0])->lane = 233;
  Mapa basura = mapaDe(9), largo = mapaDe(9), otroCrc = mapaDe(9), mal = comprime(caja);
  basura.z.replace(4, 40, Raw(40, 'x'));
  basura.crc = crcRaw(basura.z);
  largo.size++;
  otroCrc.crc ^= 1;
  Mapa menos = comprime(corto);
  menos.size++;  // dice el tamaño bueno
  for (const Mapa &m : { basura, largo, otroCrc, mal, menos })
    for (bool placa : { false, true }) {
      Banco banco(placa);
      Juego j = viejo();
      j.lista[1][5].second = m;
      j.paq[1] = paquete(j.lista[1]);
      j.pon();
      tripReload(true, nullptr);
      CHECK(tripFileInfo(1).st == TF_OK && tripMapLoad(4) == PLG_OK && cargado() == 4);
      if (placa) {
        CHECK(tripMapLoad(5) == PLG_OK && cargado() == 1005 && tripBadCount() == 0 && tripHas(5));
        mockSdFaultAt(0, SDF_FAIL);
        CHECK(tripMapLoad(5) == PLG_OK && mockSdOps() == 0);  // ya no se mira en la tarjeta
        // y si es la placa la que no se deja leer, no es que este roto
        tripReload(true, nullptr);
        placaFalla = true;
        CHECK(tripMapLoad(5) == PLG_READ && cargado() == 1005 && tripBadCount() == 0);
        placaFalla = false;
        CHECK(tripMapLoad(5) == PLG_OK);
      } else {
        CHECK(tripMapLoad(5) == PLG_BAD && cargado() == 4 && tripBadCount() == 1 && !tripHas(5));  // en pantalla sigue el otro
        CHECK(tripMapLoad(6) == PLG_OK && cargado() == 6 && tripHas(4));
        CHECK(tripMapLoad(5) == PLG_BAD && tripBadCount() == 1);
        tripReload(false, nullptr);  // al releer se olvida
        CHECK(tripBadCount() == 0 && tripHas(5));
      }
    }
}

// ---------- 8: lo que no se deja leer, o no hay memoria ----------
static bool sigueElViejo() {  // nada ha cambiado, y los mapas de la tarjeta dicen que no se pueden leer, sin tocarla
  mockSdFaultAt(0, SDF_FAIL);
  const int antes = cargado();
  const bool ok = travelPlaces() == 76 && !sitiosDePlaca() && tripFileInfo(0).n == 76 && tripFileInfo(1).st == TF_OK && tripHas(0) &&
                  tripMapLoad(0) == PLG_READ && cargado() == antes && tripBadCount() == 0 && mockSdOps() == 0;
  return ok && comoSiempre();
}
static bool estaElNuevo() {
  if (travelPlaces() != 201 || tripBadCount()) return false;
  int zonas, mala;
  if (tripZonesOk(zonas, mala) != 6) return false;
  for (int i : { 0, 60, 76, 200 })
    if (tripMapLoad(i) != PLG_OK || cargado() != i) return false;
  return true;
}

TEST(tripdata, si_algo_no_se_lee_al_releer_sigue_todo_lo_de_antes) {
  // que falle una operacion; que falle todo desde ella (se ha sacado la tarjeta); o que falte la memoria
  enum { UNA, TODAS, MEMORIA };
  for (int que : { UNA, TODAS, MEMORIA }) {
    Banco banco;
    int malas = 0;
    bool quedan = true;
    for (int k = 1; quedan; k++) {
      mockSdReset();
      viejo().pon();
      CHECK_EQ((int)tripReload(false, nullptr), (int)TF_OK);
      CHECK(tripMapLoad(60) == PLG_OK);
      nuevo().pon();
      nuevo().pon("");
      cambios = 0;
      if (que == MEMORIA) mockPsFailAt(k);
      else mockSdFaultAt(k, SDF_FAIL, que == TODAS ? 1 << 30 : 1);
      const uint8_t r = tripReload(false, cambia);
      const int ops = mockSdOps();
      mockSdPowerOn();
      if (que == MEMORIA) {  // si no se ha gastado, ya no quedan mas
        free(ps_malloc(1));
        void *p = ps_malloc(1);
        quedan = r != TF_OK;
        free(p);
        mockPsFailAt(0);
      } else {
        quedan = ops >= k;
      }
      CHECK_EQ(cambios, (int)(r == TF_OK));
      if (r == TF_OK) {
        CHECK(estaElNuevo());
        continue;
      }
      malas++;
      CHECK_EQ((int)r, (int)(que == MEMORIA ? TF_MEM : TF_READ));
      CHECK_MSG(sigueElViejo() && cargado() == 60, std::to_string(que) + " " + std::to_string(k));
      CHECK(tripReload(false, nullptr) == TF_OK && estaElNuevo());  // y a la siguiente, bien
    }
    CHECK(malas >= (que == MEMORIA ? 10 : 20));
  }
}

TEST(tripdata, si_algo_no_se_lee_al_arrancar_se_arranca_sin_ello) {
  for (int memoria = 0; memoria < 2; memoria++) {
    Banco banco(true);
    nuevo().pon();
    int malas = 0;
    for (int k = 1, van = 0; van < 3; k++) {
      if (memoria) mockPsFailAt(k);
      else mockSdFaultAt(k, SDF_FAIL);
      const uint8_t r = tripReload(true, nullptr);
      const int ops = mockSdOps();
      mockPsFailAt(0);
      mockSdPowerOn();
      van = r == TF_OK ? van + (memoria || ops < k) : 0;
      malas += r != TF_OK;
      CHECK(r == TF_OK || r == (memoria ? TF_MEM : TF_READ));
      CHECK(travelPlaces() == 201 || travelPlaces() == 76);
      CHECK(tripBadCount() == 0);
      if (tripFileInfo(0).st != TF_OK) CHECK(comoSiempre());
      for (int i : { 0, 60, 200 }) {
        const PlaceGet g = tripMapLoad(i);
        CHECK(g == PLG_OK ? cargado() == i || cargado() == 1000 + i : !tripHas(i));
      }
      CHECK(tripBadCount() == 0 && usaTodo());
      if (r != TF_OK) CHECK(tripReload(false, nullptr) == TF_OK && estaElNuevo());
      if (k > 400) break;
    }
    CHECK(malas >= 8);
  }
}

TEST(tripdata, si_un_mapa_no_se_lee_o_no_cabe_sigue_el_que_habia) {
  for (int memoria = 0; memoria < 2; memoria++)
    for (int abierto = 0; abierto < 2; abierto++) {  // de otra zona (hay que abrir su paquete) o de la misma
      Banco banco(true);
      nuevo().pon();
      tripReload(true, nullptr);
      int malas = 0;
      for (int k = 1; k < 100; k++) {
        CHECK(tripMapLoad(abierto ? 77 : 60) == PLG_OK);
        CHECK(travelPlace(77)->zone == travelPlace(76)->zone || !abierto);
        const int antes = cargado();
        const PlaceSpan *frente = placeFront;
        if (memoria) mockPsFailAt(k);
        else mockSdFaultAt(k, SDF_FAIL);
        const PlaceGet r = tripMapLoad(76);
        mockPsFailAt(0);
        mockSdPowerOn();
        CHECK(tripBadCount() == 0 && tripHas(76));
        if (r == PLG_OK) {
          CHECK_EQ(cargado(), 76);
          if (memoria) break;
        } else {
          malas++;
          CHECK(r == (memoria ? PLG_MEM : PLG_READ) && cargado() == antes && placeFront == frente && placeFronts == 1);
          CHECK(tripMapLoad(76) == PLG_OK && cargado() == 76);
        }
      }
      CHECK_RANGE(malas, 1, 8);
      if (memoria) CHECK_EQ(malas, 4);  // lo comprimido, el mapa, el descompresor y lo de delante
    }
}

TEST(tripdata, cambia_un_paquete_y_aun_no_se_ha_releido) {
  Banco banco(true);
  nuevo().pon();
  tripReload(true, nullptr);
  CHECK(tripMapLoad(76) == PLG_OK);
  Lista v = nuevo().lista[1];
  std::reverse(v.begin(), v.end());
  tripClose();  // antes de recibirlo
  mockSdPut("/mons" + Juego::nombre(1), paquete(v));
  // sin releer: ya no es el del indice, asi que ni roto ni otro mapa
  CHECK(tripMapLoad(0) == PLG_READ && cargado() == 76 && tripBadCount() == 0);
  mockPsFailAt(1);  // al releer falta memoria
  CHECK_EQ((int)tripReload(false, nullptr), (int)TF_MEM);
  mockSdFaultAt(0, SDF_FAIL);
  for (int i : { 0, 76, 77 }) CHECK(tripMapLoad(i) == PLG_READ);
  CHECK(tripBadCount() == 0 && mockSdOps() == 0 && cargado() == 76);
  CHECK(tripReload(false, nullptr) == TF_OK && estaElNuevo());
  tripClose();
  sdReady = false;  // la tarjeta, fuera: ni se toca, y lo de memoria sigue
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(tripMapLoad(0) == PLG_READ && travelPlaces() == 201 && tripHas(0) && mockSdOps() == 0);
  CHECK_EQ((int)tripReload(false, nullptr), (int)TF_READ);
  CHECK(travelPlaces() == 201 && tripBadCount() == 0 && mockSdOps() == 0);
}

// solo hay un fichero abierto a la vez: el del ultimo mapa
TEST(tripdata, un_solo_fichero_abierto) {
  Banco banco;
  nuevo().pon();
  tripReload(true, nullptr);
  CHECK_EQ(mockSdOpen(), 0);
  for (int i = 0; i < 201; i++) {
    CHECK(tripMapLoad(i) == PLG_OK);
    CHECK_EQ(mockSdOpen(), 1);
  }
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(tripMapLoad(0) == PLG_OK);
  const int abrir = mockSdOps();
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(tripMapLoad(1) == PLG_OK && mockSdOps() == 1 && abrir > 1);  // de la misma zona: ya esta abierto
  tripClose();
  CHECK_EQ(mockSdOpen(), 0);
}

// ---------- 10d: trips.bin nuevo y paquetes viejos ----------
TEST(tripdata, con_paquetes_viejos_no_se_va_a_los_sitios_nuevos) {
  Banco banco;
  const Juego j(201, 76);
  j.pon();
  tripReload(true, nullptr);
  int zonas, mala;
  CHECK_EQ(tripZonesOk(zonas, mala), 1);
  CHECK(zonas == 6 && mala == 1 && tripFileInfo(1).st == TF_OK && tripFileInfo(6).same == tripFileInfo(6).want);
  for (int i = 0; i < 201; i++) CHECK_EQ(tripHas(i), i < 76);
  TravelState s;
  TravelBook b;
  TravelEnv e;
  e.local = 1799650800u;
  e.open = 9;
  e.art = tripHas;
  CHECK(travelDepart(s, b, e));
  std::set<int> idos;
  for (int d = 0; d < 200; d++) {
    CHECK(s.place >= 0 && s.place < 76 && tripMapLoad(s.place) == PLG_OK);
    idos.insert(s.place);
    e.local += 86400;
    CHECK_EQ((int)travelTick(s, b, e), (int)TV_PLACE);
  }
  CHECK_EQ((int)idos.size(), 76);
  CHECK_EQ(tripBadCount(), 0);
}

// ---------- 9.2: elegir adonde ir no mira la tarjeta ----------
TEST(tripdata, elegir_entre_1027_sitios_no_toca_la_tarjeta) {
  Banco banco;
  TripsSpec t;
  t.zones = 10;
  Juego(1027, 1027, t).pon();
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  int zonas, mala;
  CHECK(tripZonesOk(zonas, mala) == 10 && zonas == 10 && mala == 0);
  TravelState s;
  TravelBook b;
  TravelEnv e;
  e.local = 1799650800u;
  e.open = 9;
  e.art = tripHas;
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(travelDepart(s, b, e));
  int lejos = 0;
  for (int d = 0; d < 60; d++) {
    e.local += 86400;
    CHECK_EQ((int)travelTick(s, b, e), (int)TV_PLACE);
    lejos += s.place >= 201;
  }
  CHECK(lejos > 30);
  CHECK_EQ(mockSdOps(), 0);
  CHECK(tripMapLoad(s.place) == PLG_OK && mockSdOps() > 0);  // y que se cuentan
}

// ---------- la tabla encoge ----------
TEST(tripdata, si_la_tabla_encoge_el_sitio_de_antes_no_existe) {
  Banco banco;
  nuevo().pon();
  tripReload(true, nullptr);
  TravelState s;
  s.mode = TRIP_AWAY;
  s.place = 150;
  TravelBook b;
  b.been[150 >> 3] |= 1 << (150 & 7);
  TravelEnv e;
  e.local = 1799650800u;
  e.open = 9;
  e.art = tripHas;
  s.day = s.last = travelDayOf(e.local);
  CHECK_EQ(travelAt(s, e), (int16_t)150);
  mockSdReset();
  viejo().pon();
  CHECK_EQ((int)tripReload(false, nullptr), (int)TF_OK);
  const TravelState s0 = s;
  const TravelBook b0 = b;
  CHECK(travelAt(s, e) == TRAVEL_HOME && !travelKnown(s) && !travelPlace(150) && !tripHas(150));
  CHECK(tripMapLoad(150) == PLG_BAD && tripBadCount() == 0 && !*tripName(150, LANG_ZH).s);
  CHECK_EQ(mapbookDotState(150, b), MDOT_UNSEEN);
  uint8_t ve[2];
  CHECK(travelScenes(150, 5, ve) == 0 && travelWeather(150, e.local) == WX_UNKNOWN && travelScene(s, e, PH_DAY) == SCN_NONE);
  CHECK(!travelStamp(s, b, e));
  EggAsk q = {};
  q.place = 150;
  q.open = 9;
  EggAsk casa = q;
  casa.place = TRAVEL_HOME;
  CHECK_EQ(travelEggPick(q, 12345), travelEggPick(casa, 12345));  // como puesto en casa
  for (int d = 1; d < 5; d++) {
    e.local += 86400;
    CHECK_EQ((int)travelTick(s, b, e), (int)TV_NONE);
  }
  CHECK(!memcmp((void *)&s, (void *)&s0, sizeof s) && !memcmp((void *)&b, (void *)&b0, sizeof b));
  CHECK(travelGoHome(s, e.local) && s.mode == TRIP_BACK);
  e.local += 86400;
  CHECK_EQ((int)travelTick(s, b, e), (int)TV_HOME);
  CHECK(!memcmp((void *)&b, (void *)&b0, sizeof b));
}

// ---------- consola TRIP ----------
TEST(tripdata, la_consola_dice_que_ficheros_se_usan) {
  Banco banco(true);
  auto dice = [] {
    mockSerialCapture(true);
    tripDataInfo();
    Raw s = mockSerialOutput();
    mockSerialCapture(false);
    return s;
  };
  auto hay = [](const Raw &s, const Raw &que) { return s.find(que) != Raw::npos; };
  nuevo().pon("");
  mockSdPut("/mons/trip02.bin", viejo().paq[2]);
  tripReload(true, nullptr);
  Raw s = dice();
  CHECK_MSG(hay(s, "/trips.bin: 201 sitios, " + std::to_string(nuevo().trips.size()) + " bytes\n") && !hay(s, "/mons/trip"), s);
  CHECK_MSG(hay(s, "/trip06.bin: 16 mapas, " + std::to_string(nuevo().paq[6].size()) + " bytes, al dia 16 de 16\n") && !hay(s, "trip07"), s);
  mockSdReset();
  mockSdPut("/mons/trips.bin", "nada");
  mockSdPut("/mons/trip02.bin", viejo().paq[2]);
  tripReload(true, nullptr);
  s = dice();
  CHECK_MSG(hay(s, "/mons/trips.bin: no vale, se usan los sitios de la placa\n") && hay(s, "/mons/trip01.bin: no esta\n"), s);
  CHECK_MSG(hay(s, "/mons/trip02.bin: 12 mapas") && hay(s, "sitios 76, con mapa en la tarjeta 12, en la placa 64, rotos 0\n"), s);
}

// ---------- los de verdad (build/trips, que no va en el repositorio) ----------
TEST(tripdata, los_ficheros_de_verdad) {
  Raw f[7];
  for (int z = 0; z <= 6; z++) {
    const Raw p = "../build/trips" + (z ? Juego::nombre(z) : "/trips.bin");
    f[z] = leeFichero(p.c_str());
    if (f[z].empty()) { printf("  没查：缺 %s\n", p.c_str() + 3); return; }
  }
  Banco banco;
  mockSdPut("/mons/trips.bin", f[0]);
  for (int z = 1; z <= 6; z++) mockSdPut("/mons" + Juego::nombre(z), f[z]);
  CHECK_EQ((int)tripReload(true, nullptr), (int)TF_OK);
  int zonas, mala;
  CHECK(tripZonesOk(zonas, mala) == 6 && zonas == 6 && mala == 0);
  TripsAt at = {};
  for (uint32_t i = 0; i < get16(f[0], 6); i++) {
    const Raw tag = f[0].substr(32 + 12 * i, 4);
    const size_t off = get32(f[0], 32 + 12 * i + 4);
    (tag == "PLAC" ? at.plac : tag == "ZONE" ? at.zone : tag == "NAME" ? at.name : at.glyf) = off;
  }
  CHECK_EQ(travelPlaces(), 201);
  miraTabla(f[0], at);
  contraPython(f[0], "build/letras_de_verdad");
  // la lista: su punto, su nombre en chino y los de los idiomas en UTF-8 (los otros van en CP437)
  const auto lista = leeCsv("../tools/places.csv"), otros = leeCsv("../tools/place_names.csv");
  std::map<Raw, std::vector<Raw>> suyos;
  for (auto &r : otros) suyos[r[0]] = r;
  CHECK(lista.size() >= 202 && listaDots().size() == 201);
  int glifos = 0;
  for (int i = 0; i < travelPlaces() && i + 1 < (int)lista.size(); i++) {
    const TravelPlace &p = *travelPlace(i);
    const ListaDot &d = listaDots()[i];
    const size_t e = at.plac + 4 + get16(f[0], at.plac) * i;
    CHECK(p.id == d.id && p.id == lista[i + 1][3] && p.zh == lista[i + 1][2] && p.zone == d.zone);
    CHECK((int)get16(f[0], e + 20) == d.x && (int)get16(f[0], e + 22) == d.y);
    CHECK(!strcmp(tripName(i, LANG_ZH).s, p.zh) && !strcmp(tripName(i, LANG_EN).s, p.en));
    if (suyos.count(p.id) && suyos[p.id].size() == 10)
      for (int l : { LANG_JA, LANG_KO, LANG_RU }) {
        const Raw &n = suyos[p.id][l == LANG_JA ? 6 : l == LANG_KO ? 7 : 8];
        CHECK_MSG(tripName(i, l).s == (n.empty() ? Raw(p.en) : n), n);
      }
    for (int l : { LANG_ZH, LANG_JA, LANG_KO }) {
      const TripName n = tripName(i, l);
      if (!n.f16) continue;
      CHECK(!Pluma(n.f16, 65536).nombre(n.s) && (!n.f12 || !Pluma(n.f12, 65536).nombre(n.s)));
      for (uint32_t c : letras(n.s)) glifos += tripGlyphHas(0, c) ? 1 : -100000;
      CHECK(l == LANG_ZH ? n.f12 != nullptr : true);
    }
  }
  CHECK(glifos > 500);
  // y los mapas: todos, y los 76 primeros son byte a byte los de la placa
  std::vector<Raw> mapas(201);
  for (int i = 0; i < 201; i++) {
    CHECK_MSG(tripHas(i) && tripMapLoad(i) == PLG_OK, travelPlace(i)->id);
    CHECK_EQ(placeCrc, get32(f[0], at.plac + 4 + get16(f[0], at.plac) * i + 40));
    uint8_t p[4];
    CHECK_EQ(tripDrink(i, p), get32(f[0], at.plac + 4 + get16(f[0], at.plac) * i + 34) != 0);
    if (i < 76 && placeMap) mapas[i] = Raw((const char *)placeMap, offsetof(PlaceMap, run) + 4 * placeMap->runs);
  }
  CHECK_EQ(tripBadCount(), 0);
  enPlaca = leeFichero("../web/firmware/places.bin");
  if (enPlaca.empty()) { printf("  没查：缺 web/firmware/places.bin\n"); return; }
  CHECK(placesOpen(leePlaca, enPlaca.size()));
  mockSdReset();
  mockSdPut("/mons/trips.bin", f[0]);
  tripReload(true, nullptr);
  for (int i = 0; i < 201; i++) CHECK_EQ(tripHas(i), i < 76);
  for (int i = 0; i < 76; i++) {
    CHECK(tripMapLoad(i) == PLG_OK && placeCrc == get32(f[0], at.plac + 4 + get16(f[0], at.plac) * i + 40));
    CHECK(placeMap && !memcmp(mapas[i].data(), placeMap, mapas[i].size()));
  }
}
