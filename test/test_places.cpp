// El paquete de mapas (places.h): lo que hace make_places_pack.py se lee igual, y nada roto pasa.
#include "framework.h"
#include "../places.h"
#include "../weather.h"
#include <algorithm>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <sys/wait.h>
#include <zlib.h>

typedef std::vector<uint8_t> Bytes;
#define RUNS offsetof(PlaceMap, run)

// ---------- el paquete en memoria: cada lectura se sale -> false (y ASan mira el resto) ----------
static Bytes file;
static bool fileRead(uint32_t off, void *dst, uint32_t n) {
  if (off > file.size() || n > file.size() - off) return false;
  memcpy(dst, file.data() + off, n);
  return true;
}
static bool openFile(const Bytes &b) {
  file = b;
  return placesOpen(fileRead, file.size());
}

static uint32_t crcOf(const void *p, size_t n, uint32_t c = 0) { return crc32(c, (const Bytef *)p, n); }
static void put(Bytes &b, const void *p, size_t n) { b.insert(b.end(), (const uint8_t *)p, (const uint8_t *)p + n); }

// cabecera + indice + mapas; "fix" deja retocar el indice antes de firmarlo
static Bytes makePack(const std::vector<Bytes> &raws, std::function<void(std::vector<PlaceEntry> &)> fix = nullptr, int level = 6) {
  std::vector<PlaceEntry> dir;
  Bytes data;
  uint32_t first = 16 + raws.size() * sizeof(PlaceEntry);
  for (size_t i = 0; i < raws.size(); i++) {
    uLongf n = compressBound(raws[i].size());
    Bytes z(n);
    compress2(z.data(), &n, raws[i].data(), raws[i].size(), level);
    PlaceEntry e = {};
    snprintf(e.id, sizeof(e.id), "map_%d", (int)i);
    e.off = first + data.size();
    e.zsize = n;
    e.size = raws[i].size();
    e.crc = crcOf(z.data(), n);
    dir.push_back(e);
    put(data, z.data(), n);
  }
  if (fix) fix(dir);
  Bytes b;
  uint16_t v = PLACES_VERSION, cnt = raws.size();
  uint32_t size = first + data.size();
  put(b, "TPMP", 4);
  put(b, &v, 2);
  put(b, &cnt, 2);
  put(b, &size, 4);
  uint32_t c = crcOf(dir.data(), dir.size() * sizeof(PlaceEntry), crcOf(b.data(), 12));
  put(b, &c, 4);
  put(b, dir.data(), dir.size() * sizeof(PlaceEntry));
  put(b, data.data(), data.size());
  return b;
}

// un mapa inventado que vale: 150 tramos que se mueven, hasta la ultima celda
static Bytes makeRaw(int seed, int nights = 1) {
  srand(seed);
  Bytes b(RUNS);
  PlaceMap *p = (PlaceMap *)b.data();
  const uint8_t stage[4] = { 61, 138, 163, 158 };
  memcpy(p->stage, stage, 4);
  p->slot[0][0] = 48; p->slot[0][1] = 112; p->slot[1][0] = 166; p->slot[1][1] = 112;
  const uint8_t mark[4] = { 85, 60, 147, 106 };
  memcpy(p->landmark, mark, 4);
  p->lane = 114;
  p->nights = nights;
  p->runs = 150;
  for (int l = 0; l < LOOK_COUNT; l++)
    for (int i = 0; i < 256; i++) p->pal[l][i] = rand();
  for (int i = 0; i < PLACE_CELLS; i++) {
    p->idx[i] = (i / 7 + i / PLACE_N / 5) % 200;
    p->occ[i] = i % 50 ? 0 : i / PLACE_N;
    p->flags[i] = i / PLACE_N >= 100;
  }
  int cells = 0;
  for (int i = 0; i < 150; i++) {
    uint16_t n = 1 + rand() % 12, run[2] = { (uint16_t)(i < 149 ? i * 360 : PLACE_CELLS - n), n };
    put(b, run, sizeof(run));
    cells += n;
  }
  for (int i = 0; i < cells * PLACE_FRAMES * (1 + nights); i++) b.push_back(rand());
  return b;
}

// usa todo lo que usaria el juego, en un bufer justo
static uint32_t drawAll() {
  static uint16_t *px = (uint16_t *)malloc(PLACE_CELLS * 2);
  uint32_t c = 0;
  for (int l = 0; l < LOOK_COUNT; l++) {
    placeBase(l, px);
    for (int n = 0; n < PLACE_FRAMES; n++) {
      placeFrame(l, n, px);
      if (n % 5 == 0) c = crcOf(px, PLACE_CELLS * 2, c);
    }
  }
  return c;
}

static const Bytes &sample() {
  static const Bytes b = makePack({ makeRaw(1), makeRaw(2, 0), makeRaw(3) });
  return b;
}

TEST(places, abre_busca_y_suelta) {
  CHECK(openFile(sample()));
  CHECK(placesHas("map_0") && placesHas("map_2") && !placesHas("map_3") && !placesHas(""));
  CHECK(!placeMap);
  CHECK(placeLoad("map_1"));
  CHECK(!memcmp(placeMap, makeRaw(2, 0).data(), RUNS));
  uint32_t a = drawAll();
  CHECK(placeLoad("map_2"));
  CHECK(drawAll() != a);
  CHECK(!placeLoad("map_9"));
  CHECK(!placeMap);  // el anterior ya no esta: a casa
  CHECK(placeLoad("map_1"));
  CHECK_EQ(drawAll(), a);
  placeUnload();
  CHECK(!placeMap);
  CHECK(!openFile(Bytes(4096, 0xFF)));  // particion sin escribir
  CHECK(!placesHas("map_0") && !placeLoad("map_0"));
}

TEST(places, el_tamano_de_la_particion_manda) {
  Bytes b = sample();
  b.resize(b.size() + 5000, 0xFF);  // sobra sitio
  CHECK(openFile(b));
  CHECK(placeLoad("map_2"));
  CHECK(!placesOpen(fileRead, sample().size() - 1));  // no cabe
}

TEST(places, cortado_no_pasa) {
  const Bytes &b = sample();
  for (size_t n = 0; n < b.size(); n += n < 200 ? 1 : 997) CHECK(!openFile(Bytes(b.begin(), b.begin() + n)));
  Bytes half = b;  // a medio escribir: el resto, en blanco
  PlaceEntry e[3];
  memcpy(e, b.data() + 16, sizeof(e));
  std::fill(half.begin() + e[1].off + 100, half.end(), 0xFF);
  CHECK(openFile(half));
  CHECK(placeLoad("map_0"));
  CHECK(!placeLoad("map_1") && !placeLoad("map_2"));
}

TEST(places, un_bit_cambiado_se_nota) {
  const Bytes &b = sample();
  srand(5);
  int bad = 0;
  for (int i = 0; i < 1500; i++) {
    Bytes m = b;
    // la mitad, en la cabecera y el indice; si sobrevive al abrir, tiene que caer el mapa tocado
    size_t at = i % 2 ? rand() % (16 + 3 * sizeof(PlaceEntry)) : rand() % b.size();
    m[at] ^= 1 << rand() % 8;
    if (!openFile(m)) continue;
    bad += placeLoad("map_0") && placeLoad("map_1") && placeLoad("map_2");
  }
  CHECK_EQ(bad, 0);
}

// con el CRC bien puesto: aqui solo protegen las comprobaciones de places.cpp
TEST(places, cuentas_absurdas_no_pasan) {
  std::vector<Bytes> raws = { makeRaw(1), makeRaw(2, 0) };
  auto dirBad = [&](std::function<void(PlaceEntry &)> f) {
    return !openFile(makePack(raws, [&](std::vector<PlaceEntry> &d) { f(d[1]); }));
  };
  CHECK(!dirBad([](PlaceEntry &) {}));
  CHECK(dirBad([](PlaceEntry &e) { e.off = 0; }));
  CHECK(dirBad([](PlaceEntry &e) { e.off = 0xFFFFFFF0; }));
  CHECK(dirBad([](PlaceEntry &e) { e.zsize = 0xFFFFFFF0; }));
  CHECK(dirBad([](PlaceEntry &e) { e.zsize++; }));
  CHECK(dirBad([](PlaceEntry &e) { e.size = 0; }));
  CHECK(dirBad([](PlaceEntry &e) { e.size = 0x7FFFFFFF; }));
  CHECK(dirBad([](PlaceEntry &e) { e.id[0] = 0; }));
  CHECK(dirBad([](PlaceEntry &e) { memset(e.id, 'a', sizeof(e.id)); }));
  for (int d : { -1, 1, 1000 }) {  // el tamaño descomprimido no es el que dice
    CHECK(openFile(makePack(raws, [&](std::vector<PlaceEntry> &v) { v[1].size += d; })));
    CHECK(!placeLoad("map_1"));
  }
  Bytes shorter = raws[1];  // por dentro cuadra, pero faltan 100 bytes
  shorter.resize(shorter.size() - 100);
  CHECK(openFile(makePack({ shorter }, [](std::vector<PlaceEntry> &v) { v[0].size += 100; })));
  CHECK(!placeLoad("map_0"));
  CHECK(openFile(makePack(raws, [](std::vector<PlaceEntry> &v) { v[1].crc ^= 1; })));
  CHECK(placeLoad("map_0") && !placeLoad("map_1"));
  auto headBad = [&](std::function<void(uint8_t *)> f) {  // la cabecera tocada y vuelta a firmar
    Bytes b = makePack(raws);
    f(b.data());
    size_t n = (b[6] | b[7] << 8) * sizeof(PlaceEntry);
    uint32_t c = crcOf(b.data() + 16, std::min(n, b.size() - 16), crcOf(b.data(), 12));
    memcpy(&b[12], &c, 4);
    return !openFile(b);
  };
  CHECK(!headBad([](uint8_t *) {}));
  CHECK(headBad([](uint8_t *h) { h[0] = 't'; }));
  CHECK(headBad([](uint8_t *h) { h[4]++; }));  // de otra version
  CHECK(headBad([](uint8_t *h) { h[8]++; }));  // mas largo que el archivo
  for (int cnt : { 0, 3, 1999, 65535 }) CHECK(headBad([&](uint8_t *h) { h[6] = cnt; h[7] = cnt >> 8; }));

  auto mapBad = [](std::function<void(PlaceMap *, Bytes &)> f) {
    Bytes r = makeRaw(1);
    f((PlaceMap *)r.data(), r);
    CHECK(openFile(makePack({ r })));
    return !placeLoad("map_0");
  };
  CHECK(!mapBad([](PlaceMap *, Bytes &) {}));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->stage[2] = 233; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->stage[3] = 255; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->stage[0] = p->stage[2]; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->lane = 233; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->slot[1][0] = 240; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->landmark[3] = 233; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->landmark[2] = 250; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->landmark[0] = p->landmark[2]; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->landmark[1] = p->landmark[3] + 1; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->nights = 2; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->nights = 0; }));  // sobra la mitad
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->runs = 65535; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->runs--; }));
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->run[149][0]++; }));  // se sale del mapa
  CHECK(mapBad([](PlaceMap *p, Bytes &) { p->run[7][1]++; }));
  CHECK(mapBad([](PlaceMap *, Bytes &b) { b.pop_back(); }));
  CHECK(mapBad([](PlaceMap *, Bytes &b) { b.push_back(0); }));
  CHECK(mapBad([](PlaceMap *, Bytes &b) { b.resize(RUNS + 400); }));  // ni los tramos estan enteros
  CHECK(mapBad([](PlaceMap *p, Bytes &b) {  // 2^27 celdas a 32 bytes: el tamaño da la vuelta a 2^32 y "cuadra"
    uint32_t left = 1 << 27;
    p->runs = left / PLACE_CELLS + 1;
    b.resize(RUNS);
    while (left) {
      uint16_t run[2] = { 0, (uint16_t)std::min<uint32_t>(left, PLACE_CELLS) };
      put(b, run, sizeof(run));
      left -= run[1];
    }
  }));
}

// ---------- lo que se saca del mapa al cargarlo ----------
TEST(places, el_aspecto_sale_del_tiempo_la_hora_y_la_estacion) {
  for (int nieve = 0; nieve < 2; nieve++)
    for (int inv = 0; inv < 2; inv++)
      for (uint8_t luz : { PH_DAY, PH_TWILIGHT, PH_NIGHT })
        for (int wx = WX_UNKNOWN; wx <= WX_STORM; wx++) {
          uint8_t l = placeLook(nieve, inv, luz, wx);
          bool blanco = nieve && (inv || wx == WX_SNOW), moja = wx == WX_RAIN || wx == WX_STORM;
          CHECK_EQ((int)(l >= LOOK_WINTER), (int)blanco);  // donde no cuaja, ni con la estacion
          if (luz == PH_NIGHT) CHECK(l == LOOK_NIGHT || l == LOOK_WINTER_NIGHT);
          else if (luz == PH_TWILIGHT) CHECK(l == LOOK_DUSK || l == LOOK_WINTER_DUSK);
          else CHECK(l == (blanco ? LOOK_WINTER : moja ? LOOK_RAIN : LOOK_DAY));
        }
}

TEST(places, lo_de_delante_por_tramos_es_justo_lo_que_dice_el_mapa) {
  Bytes r = makeRaw(4);
  PlaceMap *p = (PlaceMap *)r.data();
  srand(4);
  for (int i = 0; i < PLACE_CELLS; i++) p->occ[i] = rand() % 5 ? (i ? p->occ[i - 1] : 0) : rand() % 3 ? 0 : 90 + rand() % 143;
  CHECK(openFile(makePack({ r })) && placeLoad("map_0"));
  std::vector<int> seen(PLACE_CELLS);
  for (int i = 0; i < placeFronts; i++) {
    const PlaceSpan &s = placeFront[i];
    CHECK(s.n && s.x + s.n <= PLACE_N && s.y < PLACE_N && s.base > placeMap->lane);
    for (int k = 0; k < s.n; k++) CHECK_EQ((int)placeMap->occ[s.y * PLACE_N + s.x + k], (int)(seen[s.y * PLACE_N + s.x + k]++, s.base));
  }
  for (int i = 0; i < PLACE_CELLS; i++) CHECK_EQ(seen[i], (int)(placeMap->occ[i] > placeMap->lane));
  placeUnload();
  CHECK(!placeFronts && !placeFront);
}

TEST(places, los_aros_de_la_lluvia_solo_en_su_agua) {
  for (int cells : { 0, 1, 150, 2000, 9000, PLACE_CELLS }) {
    Bytes r = makeRaw(5);
    PlaceMap *p = (PlaceMap *)r.data();
    for (int i = 0; i < cells; i++) p->flags[(i * 7) % PLACE_CELLS] |= PLF_RINGS;
    CHECK(openFile(makePack({ r })) && placeLoad("map_0"));
    CHECK_EQ((int)placeRings, cells ? std::min(std::max(cells / 200, 3), PLACE_RINGS) : 0);
    for (int i = 0; i < placeRings * 2; i++) CHECK(placeMap->flags[placeRing[i]] & PLF_RINGS);  // dos sitios por aro
  }
  placeUnload();
}

TEST(places, si_el_invierno_es_igual_que_el_dia_alli_no_nieva) {
  Bytes r = makeRaw(6);
  CHECK(openFile(makePack({ r })) && placeLoad("map_0") && placeSnowy);
  PlaceMap *p = (PlaceMap *)r.data();
  memcpy(p->pal[LOOK_WINTER], p->pal[LOOK_DAY], sizeof(p->pal[0]));
  CHECK(openFile(makePack({ r })) && placeLoad("map_0") && !placeSnowy);
  placeUnload();
}

TEST(places, golpes_al_azar) {
  srand(11);
  Bytes good = makeRaw(1);
  int loaded = 0;
  for (int i = 0; i < 400; i++) {  // bytes al azar en lo descomprimido, sobre todo en lo que manda
    Bytes r = good;
    for (int k = 0; k <= rand() % 4; k++) {
      size_t at = i % 3 == 0 ? rand() % 16 : i % 3 == 1 ? RUNS + rand() % (r.size() - RUNS) : rand() % r.size();
      r[at] = rand();
    }
    CHECK(openFile(makePack({ r }, nullptr, 1)));
    if (!placeLoad("map_0")) continue;
    loaded++;
    if (i % 4 == 0) drawAll();
  }
  CHECK_RANGE(loaded, 50, 390);
  Bytes b = makePack({ good });
  for (int i = 0; i < 600; i++) {  // y en lo comprimido, con su CRC rehecho
    Bytes m = b;
    PlaceEntry *e = (PlaceEntry *)&m[16];
    for (int k = 0; k <= rand() % 3; k++) m[e->off + (i % 2 ? rand() % 300 : rand() % e->zsize)] = rand();
    if (i % 5 == 0) e->zsize = rand() % e->zsize;
    e->crc = crcOf(&m[e->off], e->zsize);
    uint32_t c = crcOf(e, sizeof(*e), crcOf(m.data(), 12));
    memcpy(&m[12], &c, 4);
    CHECK(openFile(m));
    if (placeLoad("map_0") && i % 4 == 0) drawAll();
  }
  placeUnload();
}

// lo que escribe el empaquetador, celda a celda: test_places_pack.py deja el paquete y lo que debe salir
TEST(places, el_paquete_de_python_sale_igual) {
  int r = system("python3 test_places_pack.py build/places_test");
  if (WEXITSTATUS(r) == 3) {
    printf("  (sin travel-plan, Pillow o numpy: no se compara con el empaquetador)\n");
    return;
  }
  CHECK_EQ(r, 0);
  if (r) return;
  FILE *f = fopen("build/places_test/places.bin", "rb");
  CHECK(f);
  if (!f) return;
  Bytes b(8 << 20);
  b.resize(fread(b.data(), 1, b.size(), f));
  fclose(f);
  CHECK(openFile(b));
  f = fopen("build/places_test/expected.txt", "r");
  char id[20], what[8];
  unsigned look, frame, crc, seen = 0;
  std::vector<uint16_t> px(PLACE_CELLS);
  while (f && fscanf(f, "%19s %7s %u %u %x", id, what, &look, &frame, &crc) == 5) {
    if (!placeLoad(id)) { CHECK_MSG(false, id); break; }
    uint32_t got;
    if (!strcmp(what, "occ")) got = crcOf(placeMap->occ, PLACE_CELLS);
    else if (!strcmp(what, "flags")) got = crcOf(placeMap->flags, PLACE_CELLS);
    else if (!strcmp(what, "places")) got = crcOf(placeMap->stage, 13);
    else {
      placeBase(look, px.data());
      if (frame < PLACE_FRAMES) placeFrame(look, frame, px.data());
      got = crcOf(px.data(), PLACE_CELLS * 2);
    }
    CHECK_MSG(got == crc, std::string(id) + " " + what + " " + std::to_string(look) + " " + std::to_string(frame));
    seen++;
  }
  if (f) fclose(f);
  CHECK(seen > 200);
  placeUnload();
}
