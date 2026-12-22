// tripsave: los sellos de 1104 sitios en dos bloques, sin perder ninguno (el libro de antes, el programa de antes,
// los cortes de luz y la NVS casi llena). La tabla de verdad tiene 76 sitios: aqui se compila travel.cpp con una de 1104.
#include "framework.h"
#include <math.h>
#include <random>
#include <set>
#include <string.h>
#include <time.h>
#include <vector>
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/nvs.h"
#include "../blobsafe.h"
#include "../holiday.h"
#include "../persona.h"
#include "../regions.h"
#include "../sport.h"
#include "../weather.h"

namespace grande {
#include "../travel.h"
#include "../places_data.h"
#define N_ANTES 76  // los que conoce el programa de antes
static struct Tabla {
  TravelPlace p[TRAVEL_MAX];
  Tabla() { for (int i = 0; i < TRAVEL_MAX; i++) p[i] = PLACES[i % PLACES_N]; }
} tabla;
#undef PLACES_N
#define PLACES_N TRAVEL_MAX
#define PLACES tabla.p
#include "../travel.cpp"
#include "../tripsave.cpp"
}  // namespace grande
using namespace grande;

typedef std::vector<uint8_t> Bytes;
static Bytes lee(const char *k) {
  Preferences p;
  p.begin("tamapoke", true);
  Bytes v(p.getBytesLength(k));
  if (!v.empty()) p.getBytes(k, v.data(), v.size());
  return v;
}
static void pon(const char *k, const void *d, size_t n) {
  Preferences p;
  p.begin("tamapoke");
  p.putBytes(k, d, n);
}
static void limpia() {  // NVS vacia y recien encendida
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockNvsFailOnce(nullptr);
  TravelState s;
  TravelBook b;
  tripFetch(s, b);
}
static void marca(uint8_t *bits, int i) { bits[i >> 3] |= 1 << (i & 7); }
static bool iguales(const TravelBook &a, const TravelBook &b) { return !memcmp(&a, &b, sizeof a); }
// esta todo lo de a en b?
static bool contiene(const uint8_t *b, const uint8_t *a) {
  for (int i = 0; i < TRAVEL_MAX; i++)
    if (travelBit(a, i) && !travelBit(b, i)) return false;
  return true;
}
static int cuenta(const uint8_t *bits) {
  int n = 0;
  for (int i = 0; i < TRAVEL_MAX; i++) n += travelBit(bits, i);
  return n;
}

// para test_tripui.cpp, que tiene la tabla corta: un arranque con esta. Modo, sitio y los que tienen sello
std::vector<int> arrancaConLaTablaLarga() {
  TravelState s;
  TravelBook b;
  tripFetch(s, b);
  std::vector<int> v = { s.mode, s.place };
  for (int i = 0; i < TRAVEL_MAX; i++)
    if (travelBit(b.stamp, i)) v.push_back(i);
  return v;
}

static bool conDibujo(int16_t) { return true; }
static const uint32_t DIA0 = 1799650800u, UN_DIA = 86400u;  // 11-1-2027 a las 7:00
static TravelEnv entorno(int dia) {
  TravelEnv e;
  e.local = DIA0 + dia * UN_DIA + 60;
  e.seed = 77;
  e.open = REGION_COUNT;
  e.art = conDibujo;
  return e;
}
static TravelState enSitio(int16_t place, uint8_t mode = TRIP_AWAY) {
  TravelState s;
  s.mode = mode, s.place = place, s.day = s.last = travelDayOf(DIA0);
  return s;
}

// el programa de antes, tal cual (76 sitios, solo "trip" y "tripbook")
struct Antes {
  struct Libro { uint8_t ver = 1, been[32] = {}, stamp[32] = {}, lap[32] = {}; } b;
  TravelState s;
  void carga() {
    Bytes rs = lee("trip"), rb = lee("tripbook");
    s = TravelState();
    b = Libro();
    if (rs.size() == sizeof s && rs[0]) memcpy((void *)&s, rs.data(), sizeof s);
    if (rb.size() == sizeof b && rb[0]) memcpy((void *)&b, rb.data(), sizeof b);
    s.ver = b.ver = 1;
    if (s.mode > TRIP_BACK || s.place < (s.mode == TRIP_HOME ? TRAVEL_HOME : 0) || s.place >= N_ANTES) s = TravelState();
    if (s.place >= 0) marca(b.been, s.place), marca(b.lap, s.place);
  }
  void guarda() {
    Preferences p;
    p.begin("tamapoke", false);
    blobPut(p, "trip", &s, sizeof(s));
    blobPut(p, "tripbook", &b, sizeof(b));
  }
};
static_assert(sizeof(Antes::Libro) == 97, "el libro de antes");

TEST(tripbook2, el_libro_de_antes_se_lee_entero_y_se_guarda_igual) {
  std::mt19937 g(4);
  for (int k = 0; k < 500; k++) {
    limpia();
    Antes v;
    for (int i = 0; i < 32; i++) v.b.been[i] = g(), v.b.stamp[i] = g() & v.b.been[i], v.b.lap[i] = g() & v.b.been[i];
    if (k % 3) v.s = enSitio(g() % N_ANTES, k % 3);
    if (v.s.place >= 0) marca(v.b.been, v.s.place), marca(v.b.lap, v.s.place);
    v.guarda();
    const Bytes trip = lee("trip"), libro = lee("tripbook");
    CHECK_EQ(libro.size(), (size_t)97);
    TravelState s;
    TravelBook b;
    tripFetch(s, b);
    CHECK(!memcmp(&s, &v.s, sizeof s));
    for (int i = 0; i < TRAVEL_MAX; i++) {
      CHECK(travelBit(b.been, i) == (i < 256 && travelBit(v.b.been, i)));
      CHECK(travelBit(b.stamp, i) == (i < 256 && travelBit(v.b.stamp, i)));
      CHECK(travelBit(b.lap, i) == (i < 256 && travelBit(v.b.lap, i)));
    }
    mockNvsCutAt(0);
    tripStore(s, b, true);
    CHECK_EQ(mockNvsWrites(), 0);
    CHECK(lee("trip") == trip && lee("tripbook") == libro);
    // y si algo cambia, sigue siendo lo que escribiria el de antes
    int16_t i = g() % 256;
    marca(b.been, i), marca(b.stamp, i), marca(v.b.been, i), marca(v.b.stamp, i);
    tripStore(s, b, true);
    CHECK(lee("tripbook") == Bytes((uint8_t *)&v.b, (uint8_t *)&v.b + 97));
    CHECK_EQ(mockNvsKeyCount("tamapoke"), (size_t)2);  // sin "tripbook2"
  }
}

TEST(tripbook2, el_bloque_nuevo_sale_con_el_primer_sitio_desde_el_256) {
  for (int16_t i : { 0, 75, 76, 255, 256, 257, 700, 1103 }) {
    limpia();
    TravelState s = enSitio(i);
    TravelBook b, c;
    marca(b.been, i), marca(b.stamp, i), marca(b.lap, i);
    tripStore(s, b, true);
    Bytes uno = lee("tripbook"), dos = lee("tripbook2");
    CHECK_EQ(uno.size(), (size_t)97);
    CHECK_EQ(dos.size(), (size_t)(i < 256 ? 0 : 319));
    const Bytes &x = i < 256 ? uno : dos;  // version y tres grupos seguidos: been, stamp y lap
    const int j = i < 256 ? i : i - 256, n = i < 256 ? 32 : 106;
    Bytes debe(x.size());
    debe[0] = TRAVEL_VER;
    for (int g = 0; g < 3; g++) debe[1 + g * n + j / 8] = 1 << (j & 7);
    CHECK(x == debe);
    tripFetch(s, c);
    CHECK(s.place == i && s.mode == TRIP_AWAY && iguales(b, c));
  }
}

// el juego entero: un sitio y un sello al dia, apagando cada noche, hasta conocer los 1104
TEST(tripbook2, los_1104_sitios_con_su_sello) {
  limpia();
  TravelState s;
  TravelBook b;
  std::set<int> vistos;
  for (int d = 0; d < TRAVEL_MAX; d++) {
    TravelEnv e = entorno(d);
    CHECK(d ? travelTick(s, b, e) == TV_PLACE : travelDepart(s, b, e));
    tripStore(s, b, true);
    CHECK(vistos.insert(s.place).second && travelAt(s, e) == s.place);
    CHECK(travelStamp(s, b, e) && !travelStamp(s, b, e));
    tripStore(s, b, true);
    TravelBook antes = b;
    TravelState s0 = s;
    s = TravelState(), b = TravelBook();
    tripFetch(s, b);
    CHECK(!memcmp(&s, &s0, sizeof s) && iguales(b, antes));
  }
  CHECK_EQ((int)vistos.size(), TRAVEL_MAX);
  CHECK(*vistos.begin() == 0 && *vistos.rbegin() == TRAVEL_MAX - 1);
  CHECK_EQ(cuenta(b.stamp), TRAVEL_MAX);
  // y otra vuelta: solo se vacia lap, de los dos lados
  CHECK_EQ(travelTick(s, b, entorno(TRAVEL_MAX)), (uint8_t)TV_PLACE);
  CHECK_EQ(cuenta(b.lap), 2);
  CHECK(cuenta(b.stamp) == TRAVEL_MAX && cuenta(b.been) == TRAVEL_MAX);
}

TEST(tripbook2, vuelta_al_programa_de_antes_y_otra_vez_a_este) {
  std::mt19937 g(8);
  for (int k = 0; k < 300; k++) {
    limpia();
    TravelBook b;
    for (int n = 0; n < 200; n++) {
      int i = g() % TRAVEL_MAX;
      marca(b.been, i), marca(b.lap, i);
      if (n % 2) marca(b.stamp, i);
    }
    const int16_t sitio = k % 3 == 0 ? g() % N_ANTES : k % 3 == 1 ? N_ANTES + g() % (256 - N_ANTES) : 256 + g() % (TRAVEL_MAX - 256);
    marca(b.been, sitio), marca(b.lap, sitio), marca(b.stamp, sitio);
    tripStore(enSitio(sitio), b, true);
    const Bytes dos = lee("tripbook2");
    CHECK_EQ(dos.size(), (size_t)319);
    // el de antes: arranca, sale o se mueve, pone un sello y guarda
    Antes v;
    v.carga();
    CHECK_EQ(v.s.mode, (uint8_t)(sitio < N_ANTES ? TRIP_AWAY : TRIP_HOME));
    const int nuevo = g() % N_ANTES;
    v.s = enSitio(nuevo);
    marca(v.b.been, nuevo), marca(v.b.lap, nuevo), marca(v.b.stamp, nuevo);
    v.guarda();
    CHECK(lee("tripbook2") == dos);
    v.carga();
    v.guarda();
    // y este otra vez
    TravelState s;
    TravelBook c;
    tripFetch(s, c);
    CHECK(s.place == nuevo && s.mode == TRIP_AWAY);
    marca(b.been, nuevo), marca(b.lap, nuevo), marca(b.stamp, nuevo);
    CHECK(iguales(b, c));
  }
}

// un corte en cada escritura (y otro mientras se recupera): nunca falta un sello ni un sitio de los que ya habia
TEST(tripbook2, un_corte_en_cualquier_escritura_no_pierde_ningun_sello) {
  // 0: el bloque nuevo aun no existe y se estrena; 1: ya existe; 2: y ademas empieza otra vuelta
  for (int caso = 0; caso < 3; caso++) {
    int cortes = 0;
    bool cortado = true;
    for (int corte = 1; cortado; corte++)
      for (int otro = 0; otro <= 4; otro++) {
        limpia();
        TravelBook b;
        for (int i = 0; i < (caso ? TRAVEL_MAX : 256); i += 3) marca(b.been, i), marca(b.lap, i), marca(b.stamp, i);
        TravelState s = enSitio(caso ? 300 : 9);
        apunta(b, s.place);
        tripStore(s, b, true);
        const TravelBook habia = b;
        const TravelState estaba = s;
        // se mueve al 601 (y guarda), pone el sello (y guarda), y va al 40
        cortado = false;
        TravelBook listo = b;  // lo que ya estaba guardado del todo al cortarse
        mockNvsCutAt(corte);
        try {
          if (caso == 2) memset(b.lap, 0, sizeof b.lap);
          llega(s, b, 601, travelDayOf(DIA0) + 1, true);
          tripStore(s, b, true);
          listo = b;
          CHECK(travelStamp(s, b, entorno(1)));
          s.inked = 1;
          tripStore(s, b, true);
          listo = b;
          llega(s, b, 40, travelDayOf(DIA0) + 2, true);
          tripStore(s, b, true);
          listo = b;
        } catch (MockCut &) { cortado = true; }
        cortes += cortado;
        mockNvsCutAt(cortado ? otro : 0);
        try { blobRepair(); } catch (MockCut &) {}
        mockNvsCutAt(0);
        blobRepair();
        TravelState s2;
        TravelBook c;
        tripFetch(s2, c);
        CHECK(contiene(c.stamp, habia.stamp) && contiene(c.been, habia.been));
        CHECK(contiene(c.stamp, listo.stamp) && contiene(c.been, listo.been));
        CHECK(contiene(b.stamp, c.stamp) && contiene(b.been, c.been));  // ni sale de la nada
        CHECK(s2.mode == TRIP_AWAY && (s2.place == estaba.place || s2.place == 601 || s2.place == 40));
        CHECK(travelBit(c.been, s2.place) && travelBit(c.lap, s2.place));
        for (const char *k : { "~trip", "~tripbook", "~tripbook2" }) CHECK(lee(k).empty());
        CHECK_EQ(lee("tripbook").size(), (size_t)97);
        if (!cortado) CHECK(iguales(b, c));
      }
    CHECK(cortes >= (caso == 0 ? 20 : 24) * 5);  // cambiar un bloque son 4 escrituras
  }
}

// la NVS como en el peor caso del plan: 430 entradas de lo demas, y el viaje. Por encima de 470 hay lios
TEST(tripbook2, con_la_nvs_casi_llena_cien_veces) {
  limpia();
  const Bytes resto(428 * 32, 0xA5);
  pon("resto", resto.data(), resto.size());
  CHECK_EQ(mockNvsUsed(), 430);
  mockNvsCap(469);
  std::mt19937 g(3);
  TravelBook b, c;
  TravelState s;
  for (int k = 0; k < 100; k++) {
    int16_t i = k < 10 ? k : g() % TRAVEL_MAX;  // los diez primeros, sin el bloque nuevo
    if (k == 10) CHECK_EQ(mockNvsUsed(), 439);
    if (k == 10) i = 256;
    llega(s, b, i, travelDayOf(DIA0) + k, true);
    marca(b.stamp, i);
    tripStore(s, b, true);
    TravelState s2;
    tripFetch(s2, c);
    CHECK(!memcmp(&s, &s2, sizeof s) && iguales(b, c));
    CHECK_EQ(mockNvsUsed(), k < 10 ? 439 : 451);
  }
  CHECK_EQ(mockNvsRefused(), 0);
  CHECK_EQ(mockNvsPeak(), 463);
  // y el contador cuenta: con diez entradas mas ya no cabria la copia
  const Bytes mas(8 * 32, 1);
  pon("mas", mas.data(), mas.size());
  llega(s, b, 1100, travelDayOf(DIA0) + 200, true);
  marca(b.stamp, 1100);
  const Bytes dos = lee("tripbook2");
  tripStore(s, b, true);
  CHECK(mockNvsRefused() > 0);
  CHECK(lee("tripbook2") == dos);  // y se queda lo que habia
  limpia();
}

// ---------- el orden, la version y cuando sale el bloque nuevo ----------
TEST(tripbook2, se_escribe_el_estado_luego_el_libro_de_antes_y_luego_el_nuevo) {
  static const char *const K[] = { "trip", "tripbook", "tripbook2" };
  for (int habia = 0; habia < 2; habia++) {  // al estrenarlos es una escritura por bloque; al cambiarlos, 4
    const int cada = habia ? 4 : 1;
    for (int van = 0; van <= 3; van++) {  // se corta al empezar el bloque numero van
      limpia();
      TravelState s = enSitio(9);
      TravelBook b;
      apunta(b, 9), apunta(b, 700);
      if (habia) tripStore(s, b, true);
      Bytes antes[3];
      for (int i = 0; i < 3; i++) antes[i] = lee(K[i]);
      s.inked = 1;
      marca(b.stamp, 9), marca(b.stamp, 700);
      mockNvsCutAt(van * cada + 1);
      bool cortado = false;
      try { tripStore(s, b, true); } catch (MockCut &) { cortado = true; }
      CHECK(cortado == (van < 3));
      for (int i = 0; i < 3; i++) CHECK((lee(K[i]) != antes[i]) == (i < van));
    }
  }
  limpia();
}

TEST(tripbook2, si_uno_no_cabe_lo_dice_y_lo_demas_se_guarda) {
  limpia();
  TravelState s = enSitio(9);
  TravelBook b;
  apunta(b, 9), apunta(b, 700);
  CHECK(tripStore(s, b, true));
  const Bytes trip = lee("trip"), uno = lee("tripbook"), dos = lee("tripbook2");
  s.inked = 1;
  marca(b.stamp, 9), marca(b.stamp, 700);
  mockNvsCap(mockNvsUsed() + 3);  // la copia del estado y nada mas
  CHECK(!tripStore(s, b, true));
  CHECK(lee("trip") != trip && lee("tripbook") == uno && lee("tripbook2") == dos);
  mockNvsCap(mockNvsUsed() + 6);
  CHECK(!tripStore(s, b, true));  // y ahora el libro de antes
  CHECK(lee("tripbook") != uno && lee("tripbook2") == dos);
  mockNvsCap(0);
  CHECK(tripStore(s, b, true) && lee("tripbook2") != dos);
  limpia();
}

TEST(tripbook2, con_la_version_a_cero_es_como_si_no_estuviera) {
  limpia();
  TravelBook b;
  for (int i = 0; i < TRAVEL_MAX; i += 5) marca(b.been, i), marca(b.stamp, i), marca(b.lap, i);
  tripStore(enSitio(10), b, true);
  Bytes dos = lee("tripbook2");
  CHECK(dos.size() == 319 && dos[0] == TRAVEL_VER);
  dos[0] = 0;
  pon("tripbook2", dos.data(), dos.size());
  TravelState s;
  TravelBook c;
  tripFetch(s, c);
  for (int i = 0; i < TRAVEL_MAX; i++) {
    const bool debe = i < 256 && i % 5 == 0;
    CHECK(travelBit(c.been, i) == debe && travelBit(c.stamp, i) == debe && travelBit(c.lap, i) == debe);
  }
  apunta(c, 700);  // y se puede volver a empezar
  CHECK(tripStore(s, c, true) && lee("tripbook2")[0] == TRAVEL_VER);
}

TEST(tripbook2, el_bloque_nuevo_solo_se_escribe_si_hay_algo_desde_el_256) {
  limpia();
  TravelBook b;
  for (int i = 0; i < 256; i++) marca(b.been, i), marca(b.stamp, i), marca(b.lap, i);
  CHECK(tripStore(enSitio(255), b, true));
  CHECK(lee("tripbook").size() == 97 && lee("tripbook2").empty());
  CHECK_EQ(mockNvsKeyCount("tamapoke"), (size_t)2);
  // con uno conocido basta, aunque ni tenga sello ni sea de esta vuelta
  marca(b.been, 1103);
  CHECK(tripStore(enSitio(255), b, true));
  CHECK_EQ(lee("tripbook2").size(), (size_t)319);
  // y al vaciarse la vuelta se guarda vacia
  marca(b.lap, 1103);
  tripStore(enSitio(255), b, true);
  memset(b.lap, 0, sizeof b.lap);
  apunta(b, 255);
  tripStore(enSitio(255), b, true);
  TravelState s;
  TravelBook c;
  tripFetch(s, c);
  CHECK(iguales(b, c));
}

// ---------- un fallo al leer no es "no hay" ----------
TEST(tripbook2, un_bloque_que_esta_y_no_se_lee_no_se_escribe) {
  static const char *const K[] = { "trip", "tripbook", "tripbook2" };
  // 0: falla una vez; 1: es mas largo de lo que cabe (de un programa mas nuevo); 2: mas corto; 3: falla al preguntar cuanto ocupa
  for (int mal = 0; mal < 4; mal++)
    for (int malo = 0; malo <= 3; malo++) {  // 3: no se abre
      const bool largo = mal == 1 || mal == 2;
      if (mal && malo == 3) continue;
      limpia();
      TravelState s = enSitio(9);
      TravelBook b;
      for (int i = 0; i < TRAVEL_MAX; i += 7) marca(b.been, i), marca(b.stamp, i), marca(b.lap, i);
      apunta(b, 9);
      CHECK(tripStore(s, b, true));
      if (largo) {
        Bytes x = lee(K[malo]);
        x.resize(mal == 1 ? x.size() + 8 : x.size() - 1, 0x5A);
        pon(K[malo], x.data(), x.size());
      } else mockNvsFail(malo == 3 ? "tamapoke" : K[malo], 1, mal == 3);
      Bytes antes[3];
      for (int i = 0; i < 3 && largo; i++) antes[i] = lee(K[i]);
      TravelBook c;
      tripFetch(s, c);
      for (int i = 0; i < 3 && !largo; i++) antes[i] = lee(K[i]);
      s = enSitio(701);
      apunta(c, 8), apunta(c, 701);
      marca(c.stamp, 8), marca(c.stamp, 701);
      for (int k = 0; k < 2; k++) CHECK(tripStore(s, c, true));  // lo demas, guardado; ese no cuenta como pendiente
      for (int i = 0; i < 3; i++) CHECK((lee(K[i]) == antes[i]) == (malo == 3 || malo == i));
      if (largo) continue;
      tripFetch(s, c);  // otro arranque, y ya se lee: ni un sello menos
      CHECK(contiene(c.stamp, b.stamp) && tripStore(s, c, true));
    }
  limpia();
}

// un corte dejo solo la copia ("~tripbook"), y blobRepair no la leyo. Estrenar la clave seria perderla: al arrancar se
// quita la copia si la clave esta
TEST(tripbook2, si_solo_queda_la_copia_de_un_corte_no_se_estrena_la_clave) {
  static const char *const K[] = { "trip", "tripbook", "tripbook2" };
  for (int k = 0; k < 3; k++)
    for (int mal = 0; mal < 3; mal++)  // la copia se lee; falla; falla al preguntar cuanto ocupa
      for (int corte = 0; corte <= 3; corte++) {
        const std::string copia = std::string("~") + K[k];
        limpia();
        TravelState s = enSitio(9);
        TravelBook b;
        for (int i = 0; i < TRAVEL_MAX; i += 7) marca(b.been, i), marca(b.stamp, i), marca(b.lap, i);
        apunta(b, 9);
        CHECK(tripStore(s, b, true));
        const Bytes era = lee(K[k]);
        pon(copia.c_str(), era.data(), era.size());
        Preferences p;
        p.begin("tamapoke");
        p.remove(K[k]);
        if (mal) mockNvsFail(copia.c_str(), 1000, mal == 2);
        TravelState s2;
        TravelBook c;
        tripFetch(s2, c);
        apunta(c, 8), apunta(c, 701);
        marca(c.stamp, 8), marca(c.stamp, 701);
        tripStore(s2, c, true);
        if (mal) CHECK_EQ(tripReread(s2, c), 1 << k);
        mockNvsFailOnce(nullptr);
        CHECK(lee(K[k]).empty() && lee(copia.c_str()) == era);
        mockNvsFull(true);  // no cabe la clave: la copia sigue
        CHECK_EQ(tripReread(s2, c), 1 << k);
        mockNvsFull(false);
        CHECK(lee(K[k]).empty() && lee(copia.c_str()) == era);
        mockNvsCutAt(corte);  // al ponerla, son dos escrituras
        bool cortado = false;
        try {
          CHECK_EQ(tripReread(s2, c), 0);
          CHECK(lee(K[k]) == era && lee(copia.c_str()).empty());
          CHECK(s2.place == 9 && contiene(c.stamp, b.stamp) && travelBit(c.stamp, 8) && travelBit(c.stamp, 701));
          CHECK(contiene(c.been, b.been) && contiene(c.lap, b.lap));
        } catch (MockCut &) { cortado = true; }
        CHECK(cortado == (corte == 1 || corte == 2));
        mockNvsCutAt(0);
        if (!cortado) CHECK(tripStore(s2, c, true));
        blobRepair();
        tripFetch(s2, c);
        CHECK(s2.mode == TRIP_AWAY && s2.place == 9 && contiene(c.stamp, b.stamp) && contiene(c.been, b.been));
        CHECK(cortado || (travelBit(c.stamp, 8) && travelBit(c.stamp, 701)));
      }
  limpia();
}

// el limite de travelLoad se dice siempre: sin decirlo valia el de la tabla, y el arranque usa TRAVEL_MAX
template <class S> static auto sinLimite(S &s, TravelBook &b, int) -> decltype(travelLoad(s, b, nullptr, 0, nullptr, 0), true) { return true; }
template <class S> static bool sinLimite(S &, TravelBook &, long) { return false; }
TEST(tripbook2, travelLoad_pide_siempre_el_limite) {
  TravelState s;
  TravelBook b;
  CHECK(!sinLimite(s, b, 0));
}
