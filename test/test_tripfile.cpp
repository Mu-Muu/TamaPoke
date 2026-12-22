// Los ficheros de los viajes (tripfile.h): lo bueno pasa, y nada roto pasa ni se sale de la memoria
#include "framework.h"
#include "trip_fixture.h"
#include "../zhfont.h"
#include <SD_MMC.h>
#include <functional>
#include <memory>

// en un bufer justo: si se lee un byte de mas, ASan lo dice
static bool okTrips(const Raw &b) {
  std::unique_ptr<uint8_t[]> p(new uint8_t[b.size()]);
  memcpy(p.get(), b.data(), b.size());
  return tripsOk(p.get(), b.size());
}
static int check(TripKind k, const Raw &b) {
  mockSdPut("/mons/x.bin", b);
  File f = SD_MMC.open("/mons/x.bin");
  int r = tripFileCheck(k, f);
  f.close();
  return r;
}

TEST(tripfile, los_nombres_de_los_viajes) {
  CHECK_EQ((int)tripKind("/mons/trips.bin"), (int)TRIPK_TABLE);
  for (const char *p : { "/mons/trip01.bin", "/mons/trip06.bin", "/mons/trip10.bin" }) CHECK_EQ((int)tripKind(p), (int)TRIPK_PACK);
  for (const char *p : { "/mons/trip00.bin", "/mons/trip11.bin", "/mons/trip1.bin", "/mons/trip010.bin", "/mons/trip01.bin.new", "/trip01.bin",
                         "/mons/places.bin", "/voice/trips.bin", "/mons/TRIPS.BIN", "" })
    CHECK_EQ((int)tripKind(p), (int)TRIPK_NONE);
}

TEST(tripfile, el_crc_es_el_de_siempre) {
  CHECK_EQ(tripCrc(0, "123456789", 9), 0xCBF43926u);
  CHECK_EQ(tripCrc(tripCrc(0, "1234", 4), "56789", 5), 0xCBF43926u);
}

// ---------- tripNN.bin ----------
TEST(tripfile, un_paquete_bueno_pasa_leyendo_solo_cabecera_e_indice) {
  mockSdReset();
  CHECK_EQ(check(TRIPK_PACK, makeTripPack(1, 1)), (int)TRIPF_OK);
  CHECK_EQ(check(TRIPK_PACK, makeTripPack(1104, 3)), (int)TRIPF_OK);  // el tope
  CHECK_EQ(check(TRIPK_PACK, makeTripPack(1105, 3)), (int)TRIPF_BAD);
  CHECK_EQ(check(TRIPK_PACK, makeTripPack(0, 0)), (int)TRIPF_BAD);  // sin ningun mapa
  Raw b = makeTripPack(3, 5000);
  b[b.size() - 1] ^= 1;  // los datos se miran al cargar cada mapa, no aqui
  mockSdFaultAt(0, SDF_FAIL);
  mockPsFailAt(1);  // ni pide memoria
  CHECK_EQ(check(TRIPK_PACK, b), (int)TRIPF_OK);
  mockPsFailAt(0);
  CHECK_EQ(mockSdOps(), 1 + 1 + 3 + 1);  // abrir, la cabecera, tres del indice y cerrar
}

TEST(tripfile, un_paquete_cortado_o_con_un_bit_cambiado_no_pasa) {
  mockSdReset();
  const Raw b = makeTripPack(3, 50);
  for (size_t n = 0; n < b.size(); n++) CHECK_EQ(check(TRIPK_PACK, b.substr(0, n)), (int)TRIPF_BAD);
  CHECK_EQ(check(TRIPK_PACK, b + "x"), (int)TRIPF_BAD);  // justo el tamaño que dice
  for (size_t i = 0; i < (16 + 3 * 36) * 8; i++) {
    Raw m = b;
    m[i / 8] ^= 1 << i % 8;
    CHECK_EQ(check(TRIPK_PACK, m), (int)TRIPF_BAD);
  }
}

TEST(tripfile, un_paquete_con_cuentas_absurdas_y_buena_firma_no_pasa) {
  mockSdReset();
  const Raw b = makeTripPack(3, 50);
  const size_t e = 16 + 36;  // la segunda del indice
  auto bad = [&](std::function<void(Raw &)> f) {
    Raw m = b;
    f(m);
    return check(TRIPK_PACK, packSign(m)) == TRIPF_BAD;
  };
  CHECK(!bad([](Raw &) {}));
  CHECK(bad([](Raw &m) { m[0] = 't'; }));
  CHECK(bad([](Raw &m) { m[4] = 2; }));  // de otra version
  CHECK(bad([](Raw &m) { m[4] = 0; }));
  CHECK(bad([&](Raw &m) { set32(m, 8, b.size() - 1); }));
  CHECK(bad([](Raw &m) { set32(m, 8, 0xFFFFFFFF); }));
  CHECK(bad([&](Raw &m) { m[e] = 0; }));       // sin id
  CHECK(bad([&](Raw &m) { m[e + 19] = 'a'; }));  // sin su 0
  for (uint32_t off : { 0u, 16u + 36 * 3 - 1, (uint32_t)b.size() - 49, (uint32_t)b.size() + 1, 0xFFFFFFF0u })
    CHECK(bad([&](Raw &m) { set32(m, e + 20, off); }));
  for (uint32_t z : { 0u, 101u, 1000001u, 0xFFFFFFF0u }) CHECK(bad([&](Raw &m) { set32(m, e + 24, z); }));
  for (uint32_t s : { 0u, 166467u, 1000001u, 0xFFFFFFFFu }) CHECK(bad([&](Raw &m) { set32(m, e + 28, s); }));
  CHECK(!bad([&](Raw &m) { set32(m, e + 28, 1000000); }));
  Raw big = makeTripPack(1, 1000000);
  CHECK_EQ(check(TRIPK_PACK, big), (int)TRIPF_OK);
  CHECK_EQ(check(TRIPK_PACK, makeTripPack(1, 1000001)), (int)TRIPF_BAD);
}

TEST(tripfile, no_poder_leer_no_es_un_fichero_malo) {
  mockSdReset();
  for (int i = 0; i < 2; i++) {
    TripKind k = i ? TRIPK_TABLE : TRIPK_PACK;
    mockSdPut("/mons/x.bin", i ? makeTrips() : makeTripPack(3, 50));
    for (int n = 1; n <= (i ? 1 : 4); n++) {
      File f = SD_MMC.open("/mons/x.bin");
      mockSdFaultAt(n, SDF_FAIL);
      CHECK_EQ((int)tripFileCheck(k, f), (int)TRIPF_READ);
      mockSdFaultAt(0, SDF_FAIL);
    }
  }
  mockPsFailAt(1);
  CHECK_EQ(check(TRIPK_TABLE, makeTrips()), (int)TRIPF_MEM);
  CHECK_EQ(check(TRIPK_TABLE, makeTrips()), (int)TRIPF_OK);
}

// ---------- trips.bin ----------
TEST(tripfile, un_trips_bueno_pasa) {
  mockSdReset();
  CHECK_EQ(check(TRIPK_TABLE, makeTrips()), (int)TRIPF_OK);  // y con el, el CRC de los 76 id de places_data.h
  TripsSpec t;
  t.places = 201;
  CHECK(okTrips(makeTrips(t)));
  t.places = 1104;
  t.zones = 10;
  CHECK(okTrips(makeTrips(t)));
  t.places = 1105;
  CHECK(!okTrips(makeTrips(t)));
}

TEST(tripfile, lo_que_se_añada_mas_adelante_no_molesta) {
  TripsSpec t;
  t.plcRec = 48;  // campos nuevos al final de cada sitio y de cada zona
  t.zoneRec = 140;
  t.extraSection = true;  // y una parte que no se conoce
  std::vector<Raw> ja(76);
  ja[3] = "ほたるの村";
  t.names[7] = nameBlock(ja);
  t.names[4] = nameBlock(std::vector<Raw>(76, Raw(48, 'x')));  // el nombre mas largo
  CHECK(okTrips(makeTrips(t)));
  t.names[4] = nameBlock(std::vector<Raw>(76, Raw(49, 'x')));
  CHECK(!okTrips(makeTrips(t)));
}

TEST(tripfile, las_fuentes_de_verdad_pasan) {
  TripsSpec t;
  t.font16 = Raw((const char *)u8g2_font_tp_zh16, sizeof(u8g2_font_tp_zh16));
  t.font12 = Raw((const char *)u8g2_font_tp_zh12, sizeof(u8g2_font_tp_zh12));
  CHECK(okTrips(makeTrips(t)));
  t.font12 = miniFont(0);  // sin ninguna letra de 256 para arriba
  CHECK(okTrips(makeTrips(t)));
  t.font12 = miniFont(64);  // un grupo justo
  CHECK(okTrips(makeTrips(t)));
}

TEST(tripfile, un_trips_cortado_o_con_un_bit_cambiado_no_pasa) {
  const Raw b = makeTrips();
  for (size_t n = 0; n < b.size(); n += n < 400 ? 1 : 13) CHECK(!okTrips(b.substr(0, n)));
  CHECK(!okTrips(b + "xxxx"));
  for (size_t i = 0; i < b.size(); i++) {
    Raw m = b;
    m[i] ^= 1 << i % 8;
    CHECK_MSG(!okTrips(m), std::to_string(i));
  }
}

// con el CRC bien puesto: aqui solo protegen las comprobaciones una a una
TEST(tripfile, un_trips_con_un_campo_malo_y_buena_firma_no_pasa) {
  TripsAt at;
  TripsSpec t;
  t.names[4] = nameBlock(std::vector<Raw>(76, "Dorf"));
  const Raw b = makeTrips(t, &at);
  auto bad = [&](std::function<void(Raw &)> f) {
    Raw m = b;
    f(m);
    return !okTrips(tripsSign(m));
  };
  auto b8 = [&](size_t p, int v) { return bad([&](Raw &m) { m[p] = v; }); };
  auto b16 = [&](size_t p, uint32_t v) { return bad([&](Raw &m) { set16(m, p, v); }); };
  auto b32 = [&](size_t p, uint32_t v) { return bad([&](Raw &m) { set32(m, p, v); }); };
  CHECK(!bad([](Raw &) {}));
  // cabecera
  CHECK(b8(0, 'x') && b16(4, 2) && b16(4, 0) && b32(8, b.size() + 4));
  CHECK(b16(6, 3) && b16(6, 17) && b16(6, 65535));
  CHECK(b16(16, 75) && b16(16, 77) && b8(18, 5) && b8(18, 0) && b8(18, 11) && b8(19, 10));
  CHECK(!b32(20, 99) && !b32(24, 99) && !b32(28, 99));  // la actualizacion y lo reservado no se miran
  // el indice de las partes
  for (int s = 0; s < 4; s++) {
    size_t d = 32 + 12 * s;
    CHECK(b8(d, 'x'));  // falta una
    CHECK(b32(d + 4, 0) && b32(d + 4, 32) && b32(d + 4, get32(b, d + 4) + 2) && b32(d + 4, b.size()) && b32(d + 4, 0xFFFFFFFC));
    CHECK(b32(d + 8, 0) && b32(d + 8, 3) && b32(d + 8, b.size()) && b32(d + 8, 0xFFFFFFFF));
  }
  CHECK(bad([](Raw &m) { m.replace(32 + 12, 4, "PLAC"); }));  // repetida
  // ZONE
  const size_t z = at.zone;
  CHECK(b16(z, 128) && b16(z, 134) && b16(z, 136) && b16(z, 65532) && b16(z + 2, 5) && b16(z + 2, 7) && b16(z + 2, 0));
  CHECK(b8(z + 4, 0) && b8(z + 4, 2) && b8(z + 4, 11) && b8(z + 4 + 5 * 132, 5));  // en orden y sin repetir
  CHECK(b8(z + 4 + 5 * 132, 7));  // region que no es la suya, y nadie en la 6
  CHECK(b8(z + 5, 1) && b16(z + 6, 13) && b16(z + 6, 11) && b16(z + 8, 466) && b16(z + 4 + 5 * 132 + 130, 466));
  CHECK(!b16(z + 8, 465));
  // PLAC: el sitio 40
  const size_t p = at.plac, e = p + 4 + 40 * 44;
  CHECK(b16(p, 40) && b16(p, 46) && b16(p, 48) && b16(p, 0) && b16(p + 2, 75) && b16(p + 2, 65535));
  CHECK(b8(e, 0) && b8(e + 19, 'a') && b16(e + 20, 466) && b16(e + 22, 466) && b16(e + 22, 65535));
  CHECK(b8(e + 24, 0) && b8(e + 24, 7) && b8(e + 24, 11) && b8(e + 24, 255) && b8(e + 24, 5) && b8(e + 25, 4));
  const int LIMIT[5] = { 2, 15, 9, 8, 1 };
  for (int k = 0; k < 5; k++) {
    CHECK(!b8(e + 26 + k, LIMIT[k]));
    CHECK(b8(e + 26 + k, LIMIT[k] + 1) && b8(e + 26 + k, 255));
  }
  CHECK(b8(e + 31, 18) && b8(e + 31, 255) && b8(e + 32, 18) && b8(e + 33, 254));
  CHECK(!b8(e + 31, 17) && !b8(e + 32, 255) && !b8(e + 33, 255));
  for (int k = 0; k < 4; k++) CHECK(!b8(e + 34 + k, 232) && b8(e + 34 + k, 233));
  CHECK(!b32(e + 40, 0) && !b16(e + 38, 1));
  // los numeros de los 76 primeros no cambian: ni una letra, ni dos cambiados de sitio
  CHECK(b8(p + 4 + 7 * 44 + 2, 'z') && b8(e + 3, 'z'));
  CHECK(bad([&](Raw &m) {  // los dos son de la zona 1
    Raw a = m.substr(p + 4, 20);
    m.replace(p + 4, 20, m, p + 4 + 44, 20);
    m.replace(p + 4 + 44, 20, a);
  }));
  // NAME: ingles, chino y aleman; los demas no estan
  const size_t n = at.name, en = n + get32(b, n + 4), de = n + get32(b, n + 4 + 12 * 4);
  CHECK(b8(n, 10) && b8(n, 1) && b8(n, 12) && b8(n, 255));
  for (int l : { 0, 1, 4 }) {
    size_t d = n + 4 + 12 * l;
    CHECK(b32(d, 4) && b32(d, get32(b, d) + 2) && b32(d, 0xFFFFFFFC));
    CHECK(b32(d + 4, 0) && b32(d + 4, 152) && b32(d + 4, 65536) && b32(d + 4, 0xFFFFFFFF) && b32(d + 4, get32(b, d + 4) - 1));
  }
  CHECK(b32(n + 4, 0));               // sin ingles, no
  CHECK(!b32(n + 4 + 12 * 4, 0));     // sin aleman, si
  CHECK(b8(n + 12, 1) && b8(n + 13, 1));
  CHECK(b16(en + 2 * 9, 0));          // un sitio sin nombre en ingles
  CHECK(!b16(de + 2 * 9, 0));
  CHECK(b16(de + 2 * 9, 151) && b16(de + 2 * 9, get32(b, n + 4 + 12 * 4 + 4)) && b16(de + 2 * 9, 65535));
  CHECK(b16(de + 2 * 9, get32(b, n + 4 + 12 * 4 + 4) - 1));  // vacio
  // GLYF
  const size_t g = at.glyf;
  CHECK(b8(g, 1) && b8(g, 3) && b8(g, 0) && b8(g + 12, 12) && b8(g + 24, 16));
  for (int s = 0; s < 2; s++) {
    size_t d = g + 4 + 12 * s;
    CHECK(b32(d, 0) && b32(d, 24) && b32(d, get32(b, d) + 2) && b32(d, 0xFFFFFFFC));
    CHECK(b32(d + 4, 0) && b32(d + 4, 30) && b32(d + 4, get32(b, d + 4) - 1) && b32(d + 4, get32(b, d + 4) + 1) && b32(d + 4, 0xFFFFFFFF));
  }
}

TEST(tripfile, una_fuente_que_haria_perderse_a_la_libreria_no_pasa) {
  const Raw f = miniFont(70);
  auto bad = [&](std::function<void(Raw &)> g) {
    TripsSpec t;
    g(t.font16);
    return !okTrips(makeTrips(t));
  };
  auto b8 = [&](size_t p, int v) { return bad([&](Raw &m) { m[p] = v; }); };
  auto be = [&](size_t p, uint32_t v) { return bad([&](Raw &m) { m.replace(p, 2, wbe(v)); }); };
  const size_t table = 23 + (uint8_t)f[21] * 256 + (uint8_t)f[22], first = table + 12;
  CHECK(!bad([](Raw &) {}));
  for (int p : { 2, 3 }) CHECK(b8(p, 0) && b8(p, 1) && b8(p, 9) && b8(p, 255));  // bits de cada tramo
  for (int p = 4; p <= 8; p++) CHECK(b8(p, 0) && b8(p, 9) && b8(p, 255));
  for (int p : { 17, 19 }) CHECK(be(p, 1) && be(p, 65535));
  CHECK(be(21, 0) && be(21, table - 23 + 1) && be(21, table - 23 - 2) && be(21, 65535));
  for (int p : { 24, 24 + 5 }) CHECK(b8(p, 0) && b8(p, 1) && b8(p, 2) && b8(p, 255));  // largos
  CHECK(be(table, 11) && be(table, 13) && be(table, 65535) && be(table + 4, 1) && be(table + 8, 1));
  CHECK(be(table + 10, 0xFFFE));  // la tabla no acaba
  for (int v : { 0, 1, 3, 6, 8, 255 }) CHECK(b8(first + 2, v));
  CHECK(be(first, 0) && be(first, 255) && be(first, 0x4E07));  // fin antes de tiempo, pequeño y repetido
  CHECK(bad([](Raw &m) { m += w8(0); }) && bad([](Raw &m) { m.pop_back(); }));
  CHECK(b8(first + 3, 0x7F));  // mas alto que su dibujo: se saldria de el
}

TEST(tripfile, golpes_al_azar_con_buena_firma) {
  TripsAt at;
  const Raw b = makeTrips(TripsSpec(), &at), pack = makeTripPack(5, 40);
  srand(21);
  int passed = 0;
  for (int i = 0; i < 20000; i++) {
    Raw m = b;
    const size_t from[4] = { 16, at.zone, at.name, at.glyf }, len[4] = { 64, 140, 400, 1200 };
    for (int k = 0; k <= rand() % 2; k++) {
      size_t p = i % 5 == 4 ? 16 + rand() % (m.size() - 16) : from[i % 5] + rand() % len[i % 5];
      m[p] = (char)(rand() % 3 ? rand() : rand() % 2 ? 0 : 255);
    }
    passed += okTrips(tripsSign(m));
  }
  CHECK_RANGE(passed, 1, 15000);  // hay campos que no se miran
  mockSdReset();
  for (int i = 0; i < 5000; i++) {
    Raw m = pack;
    m[rand() % (16 + 5 * 36)] = rand();
    if (get16(m, 6) <= 5) m = packSign(m);
    check(TRIPK_PACK, m);
  }
}
