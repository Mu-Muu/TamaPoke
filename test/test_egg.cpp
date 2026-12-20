// Nido: huevos que esperan sus dias, pocion de incubar, huevo de cada dia, abrirlos con
// compañero y crecer en la granja. Los criterios (A1..A13) son los de la primera actualizacion.
#include "framework.h"
#include "shim/Arduino.h"
#include "../pet.h"
#include "../farm.h"
#include "../dex.h"
#include "../regions.h"
#include "../fun.h"
#include "../persona.h"
#include "../travel.h"
#include "../weather.h"
#include <algorithm>
#include <fstream>
#include <map>
#include <math.h>
#include <set>
#include <sstream>

static const uint32_t DIA = 86400;
static const uint32_t LUNES = 1767614400;  // 2026-01-05 12:00, lunes

// ---------------------------------------------------------------- ayudas
static void marca(uint8_t *bits, int16_t d, bool on = true) {
  uint8_t m = (uint8_t)(1 << ((d - 1) & 7));
  if (on) bits[(d - 1) >> 3] |= m;
  else bits[(d - 1) >> 3] &= (uint8_t)~m;
}

// compañero recien nacido de la especie, NVS limpia y en hora
static void conCompa(Pet &p, int16_t dex, uint32_t hora = LUNES) {
  mockNvsReset();
  mockSetMillis(0);
  p.begin();
  p.chooseStarter(dex);
  p.eggTap(); p.eggTap(); p.eggTap();
  p.setClock(hora);
}

static void sinCompa(Pet &p, int16_t dex = 6) {
  conCompa(p, dex);
  p.startCollect();
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
}

// sin NVS (cerrada: guardar no hace nada), para los sorteos de muchas tiradas
static void ligera(Pet &p) {
  p.speciesId = 1;
  p.lastSeenEpoch = LUNES;
  marca(p.dexReg, 1);
}

static void cuidado(Pet &p, int puntos) {  // careBonus = puntos (0, 7 o 14)
  p.streak = puntos >= 10 ? 30 : puntos * 3;
  p.bond = puntos >= 10 ? (puntos - 10) * 25 : 0;
}

// la tarjeta: las fichas de la granja
static std::map<int16_t, PetRec> sd;
static bool granjaPon(Pet &p, const PetRec &r) {
  sd[r.speciesId] = r;
  marca(p.farmReg, r.speciesId);
  return true;
}
static bool granjaMira(int16_t dex, PetRec &r) {
  if (!sd.count(dex)) return false;
  r = sd[dex];
  return true;
}

// la pantalla, en el orden que manda pet.h (hatchNest). corte: se va la luz tras escribir la granja
static uint8_t abrir(Pet &p, int i, bool corte = false, PetRec *b = nullptr, PetRec *a = nullptr) {
  PetRec bebe, antes, f;
  uint8_t r = p.hatchNest(i, bebe, antes);
  if (r != NEST_OK) return r;
  if (b) *b = bebe;
  if (a) *a = antes;
  bool cambia = true;
  if (antes.speciesId >= 1) {
    if (p.inFarm(antes.speciesId)) cambia = granjaMira(antes.speciesId, f) && sameMon(f, antes);
    if (!granjaPon(p, cambia ? antes : bebe)) return NEST_BUSY;
  }
  if (!corte) p.commitHatch(i, bebe, cambia);
  return NEST_OK;
}

static int puestos(const Pet &p) {
  int n = 0;
  for (const NestEgg &e : p.nest) n += e.ready != 0;
  return n;
}

static bool mismaFicha(const PetRec &a, const PetRec &b) { return !memcmp(&a, &b, sizeof(a)); }

// la NVS en crudo: las claves que escribe save(), en su orden (leido del propio pet.cpp)
static std::string fuente() {
  std::string d = __FILE__;
  size_t s = d.find_last_of('/');
  std::ifstream f((s == std::string::npos ? std::string() : d.substr(0, s + 1)) + "../pet.cpp");
  std::stringstream ss;
  ss << f.rdbuf();
  return ss.str();
}
static std::string cuerpo(const std::string &firma) {
  std::string t = fuente();
  size_t i = t.find(firma);
  return i == std::string::npos ? "" : t.substr(i, t.find("\n}\n", i) - i);
}
static std::vector<std::string> claves() {
  std::vector<std::string> out;
  std::stringstream ss(cuerpo("void Pet::save() {"));
  for (std::string l; std::getline(ss, l);) {
    size_t i = std::min(l.find("prefs.put"), l.find("blobPut(prefs")), q = i == std::string::npos ? i : l.find("\"", i) - 1;
    if (q != std::string::npos) out.push_back(l.substr(q + 2, l.find('"', q + 2) - q - 2));
    else if (l.find("saveNest()") != std::string::npos) out.push_back("nest");
  }
  return out;
}
typedef std::map<std::string, std::vector<uint8_t>> Nvs;
static Nvs lee() {
  Nvs n;
  Preferences pr;
  pr.begin("tamapoke", false);
  static uint8_t buf[1024];
  for (const std::string &k : claves())
    if (pr.isKey(k.c_str())) {
      size_t l = pr.getBytes(k.c_str(), buf, sizeof(buf));
      n[k] = std::vector<uint8_t>(buf, buf + l);
    }
  return n;
}
static void pon(const Nvs &n) {
  mockNvsReset();
  Preferences pr;
  pr.begin("tamapoke", false);
  for (auto &k : n) pr.putBytes(k.first.c_str(), k.second.data(), k.second.size());
}
// la partida guardada como la dejaba el firmware de antes: sin nada de lo nuevo
static void comoAntes() {
  Preferences pr;
  pr.begin("tamapoke", false);
  for (const char *k : { "nest", "potx", "updat", "eggday", "eggtop" }) pr.remove(k);
  gUpdateAt = 0;
}

static bool cerca(double medido, double esperado, double margen = 0.6) { return fabs(medido - esperado) <= margen; }

// ---------------------------------------------------------------- A1: probabilidades
TEST(nest, precios_dias_y_tabla) {
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_COMMON], (uint16_t)10);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_RARE], (uint16_t)50);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_LEGEND], (uint16_t)300);
  CHECK_EQ(ITEM_PRICE[ITEM_POTION_HATCH], (uint16_t)20);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_WATER], (uint16_t)0);
  CHECK_EQ(ITEM_PRICE[ITEM_EGG_FOSSIL], (uint16_t)0);
  static const uint8_t DIAS[] = { 1, 3, 7, 3, 3, 7 };  // comun, raro, legendario, agua, fosil, region
  for (int k = 0; k <= EGG_REGION; k++) CHECK_EQ(EGG_DAYS[k], DIAS[k]);
}

TEST(nest, a1_cada_huevo_con_su_rareza_60000_tiradas) {
  static const double T[][3] = { { 85, 14, 1 }, { 0, 95, 5 }, { 0, 0, 100 }, { 0, 95, 5 } };
  const int N = 60000;
  for (uint8_t k = 0; k <= EGG_WATER; k++)
    for (int c : { 0, 7, 14 }) {
      Pet p;
      ligera(p);
      cuidado(p, c);
      CHECK_EQ(p.careBonus(), c);
      randomSeed(1000 * k + c + 1);
      int n[R_NONE] = { 0 };
      for (int i = 0; i < N; i++) {
        p.nest[0] = NestEgg();
        p.bag[eggItem(k)] = 1;
        if (p.layEgg(k) != NEST_OK) { CHECK_MSG(false, "no se pudo poner"); return; }
        n[p.nest[0].tier]++;
      }
      double pasa = k == EGG_COMMON ? c / 2.0 : 0;  // la mitad del cuidado, de comun a raro
      char m[120];
      snprintf(m, sizeof(m), "huevo %d cuidado %d: %.2f/%.2f/%.2f", k, c, 100.0 * n[R_COMUN] / N, 100.0 * n[R_RARO] / N,
               100.0 * n[R_LEGENDARIO] / N);
      CHECK_MSG(cerca(100.0 * n[R_COMUN] / N, T[k][0] - pasa), m);
      CHECK_MSG(cerca(100.0 * n[R_RARO] / N, T[k][1] + pasa), m);
      CHECK_MSG(cerca(100.0 * n[R_LEGENDARIO] / N, T[k][2]), m);
    }
}

// la rareza sorteada es la de quien sale; el de agua, siempre de agua; el fosil, siempre un fosil
TEST(nest, a1_lo_que_sale_es_de_la_rareza_sorteada) {
  static const std::set<int> FOSILES = { 138, 140, 142, 345, 347, 408, 410, 566, 696, 698, 880, 881, 882, 883 };
  for (uint8_t k = 0; k < EGG_KINDS; k++) {
    Pet p;
    ligera(p);
    memset(p.dexReg, 0xFF, sizeof(p.dexReg));  // todas las regiones abiertas...
    for (int d = 1; d <= DEX_COUNT; d++)       // ...y sin registrar las legendarias y la mitad del resto
      if (DEX_TBL[d].rarity == R_LEGENDARIO || d % 2) marca(p.dexReg, d, false);
    p.easyRegions = true;
    CHECK_EQ(p.unlockedRegions(), (uint8_t)REGION_COUNT);
    for (int i = 0; i < 3000; i++) {
      p.lastSeenEpoch = LUNES;
      p.bag[eggItem(k)] = 1;
      CHECK_EQ((int)p.layEgg(k), (int)NEST_OK);
      p.lastSeenEpoch += 7 * DIA;
      PetRec b, o;
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
      if (k == EGG_FOSSIL) CHECK_MSG(FOSILES.count(b.speciesId), DEX_TBL[b.speciesId].name);
      else CHECK_EQ(DEX_TBL[b.speciesId].rarity, p.nest[0].tier);
      if (k == EGG_WATER) CHECK_EQ((int)typeOf(b.speciesId), (int)TY_WATER);
      p.nest[0] = NestEgg();
    }
  }
}

TEST(nest, a1_region_siempre_legendario_shiny_de_su_region) {
  for (int r = 0; r < REGION_COUNT; r++)
    for (int i = 0; i < 60; i++) {
      Pet p;
      ligera(p);
      p.regionEggs = (uint16_t)(1 << r);
      p.bag[ITEM_SHINY_CHARM] = 1;
      CHECK_EQ((int)p.layRegionEgg(), (int)NEST_OK);
      CHECK_EQ(p.regionEggs, (uint16_t)0);
      CHECK_EQ(p.bag[ITEM_SHINY_CHARM], (uint16_t)1);  // ya sale shiny
      CHECK_EQ((int)p.eggDaysLeft(0), 7);
      p.lastSeenEpoch += 7 * DIA;
      PetRec b, o;
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
      CHECK(b.shiny);
      CHECK_EQ(DEX_TBL[b.speciesId].rarity, (uint8_t)R_LEGENDARIO);
      CHECK(b.speciesId >= REGIONS[r].first && b.speciesId <= REGIONS[r].last);
    }
}

static double raros(uint8_t como, int c, int cual) {  // % de raros del huevo comun numero `cual` tras un final
  const int N = 60000;
  int n = 0;
  randomSeed(77 + cual);
  for (int i = 0; i < N; i++) {
    Pet p;
    ligera(p);
    cuidado(p, c);
    p.lastEnd = como;
    p.bag[ITEM_EGG_RARE] = 1;
    p.layEgg(EGG_RARE);  // uno raro por medio no gasta la bendicion
    p.bag[ITEM_EGG_COMMON] = 2;
    p.layEgg(EGG_COMMON);
    p.layEgg(EGG_COMMON);
    n += p.nest[cual].tier == R_RARO;
  }
  return 100.0 * n / N;
}

TEST(nest, a1_despedida_y_escapada_solo_en_el_siguiente_comun) {
  CHECK(cerca(raros(CER_FAREWELL, 0, 1), 24));
  CHECK_MSG(cerca(raros(CER_FAREWELL, 0, 2), 14), "la bendicion se usa una vez");
  CHECK(cerca(raros(CER_FAREWELL, 14, 1), 31));
  CHECK_MSG(cerca(raros(CER_RUNAWAY, 14, 1), 14), "tras una escapada, sin el cuidado");
  CHECK_MSG(cerca(raros(CER_RUNAWAY, 14, 2), 21), "y solo el siguiente");
}

// ---------------------------------------------------------------- A2: tres a la vez, y quien sale
TEST(nest, a2_como_mucho_tres) {
  Pet p;
  conCompa(p, 4);
  p.bag[ITEM_EGG_COMMON] = 5;
  for (int i = 0; i < NEST_MAX; i++) CHECK_EQ((int)p.layEgg(EGG_COMMON), (int)NEST_OK);
  CHECK_EQ(NEST_MAX, 3);
  CHECK_EQ((int)p.layEgg(EGG_COMMON), (int)NEST_FULL);
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)2);
  p.regionEggs = 1;
  CHECK_EQ((int)p.layRegionEgg(), (int)NEST_FULL);
  CHECK_EQ(p.regionEggs, (uint16_t)1);
  p.bag[ITEM_EGG_COMMON] = 0;
  CHECK_EQ((int)p.layEgg(EGG_COMMON), (int)NEST_NO_ITEM);
  CHECK_EQ((int)p.layEgg(EGG_KINDS), (int)NEST_NO_ITEM);
  CHECK_EQ((int)p.layEgg(255), (int)NEST_NO_ITEM);
}

TEST(nest, a2_rareza_y_shiny_al_ponerlo_especie_al_abrirlo) {
  Pet p;
  conCompa(p, 4);
  p.bag[ITEM_EGG_RARE] = 1;
  p.layEgg(EGG_RARE);
  NestEgg e = p.nest[0];
  p.lastSeenEpoch += 3 * DIA;
  std::set<int> salen;
  for (int i = 0; i < 200; i++) {
    PetRec b, o;
    CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
    salen.insert(b.speciesId);
    CHECK_EQ(DEX_TBL[b.speciesId].rarity, e.tier);
    CHECK_EQ(b.shiny, e.shiny);
  }
  CHECK_MSG(salen.size() > 3, "la especie se sortea al abrirlo");
  CHECK_MSG(!memcmp(&e, &p.nest[0], sizeof(e)), "mirar no cambia el huevo");
}

TEST(nest, a2_primero_las_que_faltan_y_nunca_una_que_ya_tiene) {
  int vistos = 0;
  for (int i = 0; i < 300; i++) {
    Pet p;
    ligera(p);
    randomSeed(i + 1);
    for (int d = 1; d <= 151; d++)  // Kanto con un tercio registrado, y de eso la mitad en la granja
      if (random(3) == 0) {
        marca(p.dexReg, d);
        if (random(2)) marca(p.farmReg, d);
      }
    p.speciesId = 19;  // el compañero: comun de Kanto (aun sin registrar, para ponerlo dificil)
    marca(p.dexReg, 19, false);
    for (uint8_t k : { EGG_COMMON, EGG_RARE, EGG_LEGEND }) {
      p.nest[0] = NestEgg();
      p.lastSeenEpoch = LUNES;
      p.bag[eggItem(k)] = 1;
      if (p.layEgg(k) != NEST_OK) continue;  // legendario sin ninguno por registrar
      vistos++;
      p.lastSeenEpoch += 7 * DIA;
      PetRec b, o;
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
      CHECK_MSG(!p.inFarm(b.speciesId), "ya esta en la granja");
      CHECK_MSG(b.speciesId != 19, "es el compañero");
      uint8_t t = p.nest[0].tier;
      bool falta = false;
      for (int d = 1; d <= 151; d++) falta |= DEX_TBL[d].rarity == t && !p.isRegistered(d) && !p.inFarm(d) && d != 19;
      if (falta) CHECK_MSG(!p.isRegistered(b.speciesId), "faltaba alguna de su rareza");
      if (k == EGG_LEGEND) CHECK_EQ(DEX_TBL[b.speciesId].rarity, (uint8_t)R_LEGENDARIO);
    }
  }
  CHECK(vistos > 880);
}

// con todas las suyas en la granja, el de agua y el fosil esperan en la mochila (o en el nido): no
// traen otra cosa ni una repetida, que pisaria a la de la granja
TEST(nest, a2_sin_nadie_nuevo_no_se_pone_ni_sale_repetida) {
  for (uint8_t k : { EGG_WATER, EGG_FOSSIL }) {
    Pet p;
    ligera(p);
    p.bag[eggItem(k)] = 2;
    CHECK_EQ((int)p.layEgg(k), (int)NEST_OK);
    for (int d = 1; d <= 151; d++)
      if (DEX_TBL[d].rarity != R_EVO && (k == EGG_WATER ? typeOf(d) == TY_WATER : d == 138 || d == 140 || d == 142))
        marca(p.farmReg, d);
    CHECK(p.eggLocked(k));
    CHECK_EQ((int)p.layEgg(k), (int)NEST_LOCKED);
    CHECK_EQ(p.bag[eggItem(k)], (uint16_t)1);
    p.lastSeenEpoch += 3 * DIA;
    PetRec b, o;
    CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_LOCKED);
    CHECK_MSG(p.nest[0].ready, "el huevo sigue ahi");
    int16_t libre = k == EGG_WATER ? 131 : 140;
    marca(p.farmReg, libre, false);  // evoluciono o se fue: ya puede salir
    CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
    CHECK_EQ(b.speciesId, libre);
  }
}

// la tabla promete 0 % de comunes en el raro y el de agua: sin raras nuevas no se venden ni se ponen,
// como el legendario, hasta abrir otra region
static void rarasA(Pet &p, int16_t menos, bool agua = false) {  // las raras de Kanto, en la granja (menos una)
  for (int d = 1; d <= 151; d++)
    if (DEX_TBL[d].rarity == R_RARO && (!agua || typeOf(d) == TY_WATER)) {
      marca(p.dexReg, d);
      marca(p.farmReg, d, d != menos);
    }
}

TEST(nest, a2_sin_raras_nuevas_el_raro_espera) {
  Pet p;
  ligera(p);
  p.points = 100;
  p.bag[ITEM_EGG_RARE] = 2;
  rarasA(p, 131);  // solo falta la 131
  CHECK(!p.eggLocked(EGG_RARE));
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
  CHECK_MSG(p.layEgg(EGG_RARE) == NEST_LOCKED, "otro se quedaria sin ninguna");
  marca(p.farmReg, 131);
  p.nest[0] = NestEgg();
  CHECK(p.eggLocked(EGG_RARE));
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_LOCKED);
  CHECK_EQ(p.bag[ITEM_EGG_RARE], (uint16_t)1);
  CHECK(!p.buy(ITEM_EGG_RARE));
  CHECK_EQ(p.points, (int32_t)100);
  CHECK(!p.eggLocked(EGG_COMMON));
  for (int d = 1; d <= 151; d++)  // se abre Johto
    if (DEX_TBL[d].rarity == R_COMUN || DEX_TBL[d].rarity == R_RARO) marca(p.dexReg, d);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);
  CHECK(!p.eggLocked(EGG_RARE));
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
}

// el de agua (de la pesca) no espera: sin raras de agua nuevas trae una comun de agua nueva
TEST(nest, a2_el_de_agua_sin_raras_trae_una_comun_de_agua) {
  for (int i = 0; i < 300; i++) {
    randomSeed(i + 1);
    Pet p;
    ligera(p);
    PetRec b, o;
    p.bag[ITEM_EGG_WATER] = 1;
    marca(p.farmReg, 131);  // la unica rara de agua de Kanto
    CHECK(!p.eggLocked(EGG_WATER));
    CHECK_EQ((int)p.layEgg(EGG_WATER), (int)NEST_OK);
    p.nest[0].tier = R_RARO;
    p.lastSeenEpoch += 3 * DIA;
    CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
    CHECK(b.speciesId != 131);
    CHECK_EQ((int)typeOf(b.speciesId), (int)TY_WATER);
    CHECK(!p.inFarm(b.speciesId));
  }
}

// puesto a tiempo, pero otro huevo trajo antes la ultima rara: un legendario (el que falte), o espera
TEST(nest, a2_el_raro_nunca_trae_una_comun) {
  for (uint8_t t : { R_RARO, R_LEGENDARIO })
    for (int i = 0; i < 300; i++) {
      randomSeed(i + 1);
      Pet p;
      ligera(p);
      PetRec b, o;
      p.bag[ITEM_EGG_RARE] = 1;
      CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
      p.nest[0].tier = t;
      p.lastSeenEpoch += 3 * DIA;
      for (int d : { 144, 145, 146, 150 }) marca(p.dexReg, d);
      rarasA(p, 0);
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
      CHECK_EQ(b.speciesId, (int16_t)151);
      for (int d : { 144, 145, 146, 150, 151 }) marca(p.farmReg, d);
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_LOCKED);
      CHECK(p.nest[0].ready);
      marca(p.farmReg, 115, false);
      CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
      CHECK_EQ(b.speciesId, (int16_t)115);
    }
}

// ---------------------------------------------------------------- A3: shiny
static double shinies(uint8_t k, int c, int amuletos, uint8_t pociones = 0) {
  const int N = 60000;
  int n = 0;
  Pet p;
  ligera(p);
  cuidado(p, c);
  randomSeed(500 + k * 10 + c + amuletos);
  for (int i = 0; i < N; i++) {
    p.lastSeenEpoch = LUNES;
    p.nest[0] = NestEgg();
    p.bag[eggItem(k)] = 1;
    p.bag[ITEM_SHINY_CHARM] = (uint16_t)amuletos;
    p.layEgg(k);
    CHECK_EQ(p.bag[ITEM_SHINY_CHARM], (uint16_t)(amuletos ? amuletos - 1 : 0));
    for (p.bag[ITEM_POTION_HATCH] = pociones; p.bag[ITEM_POTION_HATCH]; p.lastSeenEpoch += DIA)
      if (p.useHatchPotion(0) != NEST_OK) break;
    n += p.nest[0].shiny;
  }
  return 100.0 * n / N;
}
static double teoria(int dias, double base, double amuleto = 0) {
  double no = 1;
  for (int i = 0; i < dias; i++) no *= 1 - 1 / (amuleto && !i ? amuleto : base);
  return 100 * (1 - no);
}

TEST(nest, a3_un_sorteo_de_shiny_por_dia_de_espera) {
  CHECK(cerca(shinies(EGG_COMMON, 0, 0), teoria(1, 48)));
  CHECK(cerca(shinies(EGG_RARE, 0, 0), teoria(3, 48)));
  CHECK(cerca(shinies(EGG_LEGEND, 0, 0), teoria(7, 48)));
  CHECK(cerca(shinies(EGG_FOSSIL, 14, 0), teoria(3, 34)));
  CHECK_MSG(cerca(shinies(EGG_LEGEND, 0, 0, 4), teoria(7, 48)), "las pociones no quitan sorteos");
  // el amuleto divide entre 4 uno solo de los sorteos, y solo se gasta uno
  CHECK(cerca(shinies(EGG_COMMON, 0, 2), teoria(1, 48, 12)));
  CHECK(cerca(shinies(EGG_LEGEND, 14, 2), teoria(7, 34, 8)));
}

// ---------------------------------------------------------------- A4: dias y relojes
static Pet *conTres(Pet &p) {  // uno comun, uno raro y uno legendario
  conCompa(p, 4);
  p.bag[ITEM_EGG_COMMON] = p.bag[ITEM_EGG_RARE] = p.bag[ITEM_EGG_LEGEND] = 1;
  for (uint8_t k : { EGG_COMMON, EGG_RARE, EGG_LEGEND }) CHECK_EQ((int)p.layEgg(k), (int)NEST_OK);
  return &p;
}

TEST(nest, a4_apagada_unos_dias_estan_listos_y_nadie_los_abre) {
  Pet p;
  conTres(p);
  CHECK_EQ((int)p.eggDaysLeft(0), 1);
  CHECK_EQ((int)p.eggDaysLeft(1), 3);
  CHECK_EQ((int)p.eggDaysLeft(2), 7);
  uint16_t nacidos = p.raisedCount;
  NestEgg antes[NEST_MAX];
  memcpy(antes, p.nest, sizeof(antes));
  Pet q;
  q.begin();
  q.syncClock(LUNES + 8 * DIA);
  CHECK_MSG(!memcmp(antes, q.nest, sizeof(antes)), "el nido se guarda tal cual");
  for (int i = 0; i < NEST_MAX; i++) CHECK(q.eggReady(i));
  for (int i = 0; i < 2000; i++) { mockAdvanceMillis(PET_TICK_MS); q.update(millis()); }
  CHECK_EQ(puestos(q), 3);
  CHECK_EQ(q.speciesId, (int16_t)4);
  CHECK_EQ(q.raisedCount, nacidos);
}

TEST(nest, a4_el_dia_cambia_a_las_siete) {
  Pet p;
  conTres(p);
  uint32_t siete = LUNES - 5 * 3600;  // el lunes a las 7
  p.lastSeenEpoch = siete + DIA - 1;
  CHECK(!p.eggReady(0));
  p.lastSeenEpoch++;
  CHECK(p.eggReady(0));
  CHECK_EQ((int)p.eggDaysLeft(1), 2);
  // de madrugada cuenta como de la vispera: el comun, a las 7 de esa misma mañana
  p.nest[0] = NestEgg();
  p.lastSeenEpoch = siete + DIA - 5 * 3600;  // el martes a las 2
  p.bag[ITEM_EGG_COMMON] = 1;
  p.layEgg(EGG_COMMON);
  CHECK_EQ((int)p.eggDaysLeft(0), 1);
  p.lastSeenEpoch = siete + DIA - 1;
  CHECK(!p.eggReady(0));
  p.lastSeenEpoch++;
  CHECK(p.eggReady(0));
  CHECK_EQ((int)travelDay(0), 0);
  CHECK_EQ((int)travelDay(7 * 3600 - 1), 0);
}

TEST(nest, a4_el_reloj_un_ano_atras_o_adelante) {
  Pet p;
  conTres(p);
  p.setClock(LUNES + 365 * DIA);
  for (int i = 0; i < NEST_MAX; i++) CHECK(p.eggReady(i));
  CHECK_EQ(puestos(p), 3);
  p.setClock(LUNES - 365 * DIA);
  CHECK_EQ(puestos(p), 3);
  CHECK_EQ((int)p.eggDaysLeft(0), 1);
  CHECK_EQ((int)p.eggDaysLeft(1), 3);
  CHECK_EQ((int)p.eggDaysLeft(2), 7);
  p.openDay(true);  // y desde ahi siguen contando: no esperan un año
  for (int d = 1; d <= 7; d++) {
    p.lastSeenEpoch += DIA;
    p.openDay(true);
    CHECK_EQ(p.eggReady(0), d >= 1);
    CHECK_EQ(p.eggReady(1), d >= 3);
    CHECK_EQ(p.eggReady(2), d >= 7);
  }
  CHECK_EQ(puestos(p), 3);
}

TEST(nest, a4_sin_hora_no_se_pone) {
  Pet p;
  conCompa(p, 4);
  p.lastSeenEpoch = 0;
  p.bag[ITEM_EGG_COMMON] = 1;
  p.regionEggs = 1;
  CHECK_EQ((int)p.layEgg(EGG_COMMON), (int)NEST_NO_CLOCK);
  CHECK_EQ((int)p.layRegionEgg(), (int)NEST_NO_CLOCK);
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)1);
  CHECK_EQ(p.regionEggs, (uint16_t)1);
}

// ---------------------------------------------------------------- A5: pocion de incubar
static int pocionesHastaListo(uint8_t k, int &dias) {  // una cada mañana desde que se pone
  Pet p;
  conCompa(p, 4);
  p.bag[eggItem(k)] = 1;
  p.bag[ITEM_POTION_HATCH] = 20;
  p.layEgg(k);
  for (dias = 0; dias < 10; dias++, p.lastSeenEpoch = LUNES - 5 * 3600 + dias * DIA) {  // los demas dias, a las 7
    if (p.eggReady(0)) break;
    CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_OK);
    if (p.eggReady(0)) break;
    CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_TODAY);
  }
  return 20 - p.bag[ITEM_POTION_HATCH];
}

TEST(nest, a5_cuantas_pociones_y_que_dia) {
  int d;
  CHECK_EQ(pocionesHastaListo(EGG_COMMON, d), 1);
  CHECK_EQ(d, 0);  // en el acto
  CHECK_EQ(pocionesHastaListo(EGG_RARE, d), 2);
  CHECK_EQ(d, 1);  // puesto el lunes, el martes por la mañana
  CHECK_EQ(pocionesHastaListo(EGG_LEGEND, d), 4);
  CHECK_EQ(d, 3);  // el jueves por la mañana
}

TEST(nest, a5_si_no_sirve_no_se_gasta) {
  Pet p;
  conTres(p);
  CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_NO_ITEM);
  p.bag[ITEM_POTION_HATCH] = 5;
  CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_OK);
  CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_READY);
  CHECK_EQ((int)p.useHatchPotion(1), (int)NEST_OK);  // a cada huevo la suya
  CHECK_EQ((int)p.useHatchPotion(1), (int)NEST_TODAY);
  CHECK_EQ(p.bag[ITEM_POTION_HATCH], (uint16_t)3);
  Pet q;  // apagar y encender no da otra
  q.begin();
  q.syncClock(LUNES + 3600);
  CHECK_EQ((int)q.useHatchPotion(1), (int)NEST_TODAY);
  CHECK_EQ((int)q.eggDaysLeft(1), 2);
  q.setClock(LUNES - DIA);  // ni atrasar el reloj
  CHECK_EQ((int)q.useHatchPotion(1), (int)NEST_TODAY);
  q.setClock(0);
  CHECK_EQ((int)q.useHatchPotion(1), (int)NEST_NO_CLOCK);
  q.nest[1] = NestEgg();
  CHECK_EQ((int)q.useHatchPotion(1), (int)NEST_NO_ITEM);
  CHECK_EQ((int)q.useHatchPotion(-1), (int)NEST_NO_ITEM);
  CHECK_EQ((int)q.useHatchPotion(NEST_MAX), (int)NEST_NO_ITEM);
  CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)3);
}

// con el reloj un año atras una pocion sigue quitando un dia de los que se ven
TEST(nest, a5_con_el_reloj_atras_tambien_quita_un_dia) {
  Pet p;
  conCompa(p, 4);
  p.bag[ITEM_EGG_LEGEND] = p.bag[ITEM_POTION_HATCH] = 1;
  p.layEgg(EGG_LEGEND);
  p.setClock(LUNES - 365 * DIA);
  CHECK_EQ((int)p.useHatchPotion(0), (int)NEST_OK);
  CHECK_EQ((int)p.eggDaysLeft(0), 6);
}

// ---------------------------------------------------------------- A6: de pocion de evolucion a pocion de incubar
TEST(nest, a6_una_de_evolucion_son_cinco_una_sola_vez) {
  for (int n : { 0, 1, 3, 250 }) {
    Pet p;
    conCompa(p, 4);
    p.bag[ITEM_POTION_HATCH] = (uint16_t)n;
    p.bag[ITEM_CANDY] = 7;
    p.setClock(LUNES);
    comoAntes();
    uint16_t van = n * 5 > 999 ? 999 : n * 5;
    for (int i = 0; i < 3; i++) {
      Pet q;
      q.begin();
      CHECK_EQ(q.bag[ITEM_POTION_HATCH], van);
      CHECK_EQ(q.bag[ITEM_CANDY], (uint16_t)7);
      if (i) q.setClock(LUNES + i);  // (la primera vez se apaga sin guardar nada mas)
    }
  }
  CHECK_EQ((int)ITEM_POTION_HATCH, 8);  // el mismo hueco
}

// la luz se va en cualquier punto del cambio: ni se pierden ni se multiplican
TEST(nest, a6_con_un_corte_a_medias_tambien_son_cinco) {
  Pet p;
  conCompa(p, 4);
  p.bag[ITEM_POTION_HATCH] = 2;
  p.setClock(LUNES);
  comoAntes();
  Nvs antes = lee();
  { Pet q; q.begin(); }
  Nvs despues = lee();
  Preferences pr;
  pr.begin("tamapoke", false);
  CHECK_EQ(pr.getUShort("potx", 0), (uint16_t)1);  // acabado ya en el arranque
  CHECK(antes["bag"] != despues["bag"]);
  pon(antes);
  pr.putUShort("potx", 2 + 2);  // apuntadas las que habia; la mochila, aun la de antes
  { Pet q; q.begin(); CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)10); }
  pon(despues);
  pr.putUShort("potx", 2 + 2);  // la mochila ya cambiada, sin apuntar que se acabo
  { Pet q; q.begin(); CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)10); }
  { Pet q; q.begin(); CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)10); }
}

TEST(nest, a6_en_una_partida_nueva_no_se_multiplican) {
  Pet p;
  conCompa(p, 4);
  p.points = 100;
  CHECK(p.buy(ITEM_POTION_HATCH));
  for (int i = 0; i < 2; i++) {
    Pet q;
    q.begin();
    CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)1);
  }
}

TEST(nest, a6_la_que_ya_se_bebio_sigue_valiendo) {
  Pet p;
  conCompa(p, 4);
  p.evoBoost = true;
  p.setClock(LUNES);
  comoAntes();
  Pet q;
  q.begin();
  q.fullness = q.joy = q.energy = q.hygiene = 100;
  CHECK(q.evoBoost);
  CHECK(q.canEvolveNow());
  q.evolve();
  CHECK_EQ(q.speciesId, (int16_t)5);
  CHECK(!q.evoBoost);
}

TEST(nest, a6_el_premio_del_mes_trae_cinco) {
  bool visto = false;
  for (int i = 0; i < 40; i++) {
    Pet p;
    conCompa(p, 4);
    randomSeed(i + 1);
    GrassPrize g;
    CHECK_EQ((int)p.collectGrass(g), (int)GRASS_MONTH);
    if (g.item == ITEM_POTION_HATCH) visto = true;
    CHECK_EQ((int)g.qty, g.item == ITEM_POTION_HATCH ? 5 : 1);
    CHECK_EQ(p.bag[g.item], (uint16_t)g.qty);
  }
  CHECK(visto);
}

// ---------------------------------------------------------------- A7: el huevo de cada dia y el regalo
TEST(nest, a7_un_huevo_cada_dia_que_se_enciende) {
  Pet p;
  conCompa(p, 4);  // partida nueva: sin regalo
  CHECK_EQ((int)p.openDay(false), 0);
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)0);
  CHECK_EQ((int)p.openDay(true), (int)DAY_FOUND);
  CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)1);
  CHECK_EQ((int)p.openDay(true), 0);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 3600);
  CHECK_EQ((int)q.openDay(true), 0);  // ni reiniciando
  q.lastSeenEpoch = LUNES - 5 * 3600 + DIA - 1;
  CHECK_EQ((int)q.openDay(true), 0);
  q.lastSeenEpoch++;  // las 7 del martes
  CHECK_EQ((int)q.openDay(true), (int)DAY_FOUND);
  q.lastSeenEpoch += 10 * DIA;  // diez dias sin abrirla: uno, no diez
  CHECK_EQ((int)q.openDay(true), (int)DAY_FOUND);
  CHECK_EQ((int)q.openDay(true), 0);
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)3);
  uint32_t hoy = q.lastSeenEpoch;
  for (int d = 400; d >= 0; d--) {  // atrasar el reloj los dias que sean y volver: nada
    q.lastSeenEpoch = hoy - d * DIA;
    CHECK_EQ((int)q.openDay(true), 0);
    q.lastSeenEpoch = hoy;
    CHECK_EQ((int)q.openDay(true), 0);
  }
  q.lastSeenEpoch = hoy - 5 * DIA;
  CHECK_EQ((int)q.openDay(true), 0);
  Pet r;
  r.begin();
  r.syncClock(hoy);
  CHECK_MSG(!r.openDay(true), "ni apagandola con el reloj atrasado");
  CHECK_EQ(r.bag[ITEM_EGG_COMMON], (uint16_t)3);
  q.lastSeenEpoch = 0;
  CHECK_EQ((int)q.openDay(true), 0);
}

// el reloj se adelanto una vez y se corrigio: solo se quedan sin huevo el dia de corregirlo y la fecha
// adelantada, que ya dio el suyo
TEST(nest, a7_un_reloj_adelantado_y_corregido_no_deja_sin_huevos) {
  for (int salto : { 3, 30, 365 }) {
    Pet p;
    conCompa(p, 4);
    CHECK_EQ((int)p.openDay(true), (int)DAY_FOUND);
    p.lastSeenEpoch = LUNES + salto * DIA;
    CHECK_EQ((int)p.openDay(true), (int)DAY_FOUND);
    for (int d = 1; d <= 400; d++) {
      p.lastSeenEpoch = LUNES + d * DIA;
      CHECK_EQ((int)p.openDay(true), d == 1 || d == salto ? 0 : (int)DAY_FOUND);
    }
  }
}

TEST(nest, a7_tres_de_regalo_el_dia_de_la_actualizacion) {
  Pet p;
  conCompa(p, 4);
  comoAntes();
  Pet q;
  q.begin();
  q.syncClock(LUNES);
  CHECK_EQ((int)q.openDay(false), 0);  // sin hora de fiar, espera
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)0);
  CHECK_EQ(gUpdateAt, (uint32_t)0);
  { Pet r; r.begin(); CHECK_EQ(gUpdateAt, (uint32_t)0); }
  q.lastSeenEpoch = LUNES + 2 * DIA;
  CHECK_EQ((int)q.openDay(true), DAY_FOUND | DAY_UPDATE);
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)4);  // el de hoy y los 3
  CHECK_EQ(gUpdateAt, LUNES + 2 * DIA);
  gUpdateAt = 0;
  Pet r;
  r.begin();
  CHECK_EQ(gUpdateAt, LUNES + 2 * DIA);
  r.syncClock(LUNES + 3 * DIA);
  CHECK_EQ((int)r.openDay(true), (int)DAY_FOUND);
  CHECK_EQ(r.bag[ITEM_EGG_COMMON], (uint16_t)5);
  CHECK(q.giftNew && r.giftNew);  // la tarjeta del regalo espera, tambien tras reiniciar, hasta que la toquen
  r.giftSeen();
  Pet s;
  s.begin();
  CHECK(!s.giftNew);
}

TEST(nest, a7_una_partida_nueva_no_lleva_regalo) {
  mockNvsReset();
  Pet p;
  p.begin();
  p.setClock(LUNES);
  CHECK_EQ((int)p.openDay(true), 0);  // eligiendo inicial: aun no
  p.chooseStarter(7);
  { Pet q; q.begin(); }               // reiniciada sin haber tenido hora
  Pet q;
  q.begin();
  q.syncClock(LUNES);
  CHECK_EQ((int)q.openDay(true), (int)DAY_FOUND);
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)1);
  CHECK_EQ(gUpdateAt, LUNES);
}

// ---------------------------------------------------------------- A8: sin legendarios que falten
TEST(nest, a8_con_todos_los_legendarios_registrados_no_se_vende_ni_se_pone) {
  Pet p;
  conCompa(p, 4);
  for (int d : { 144, 145, 146, 150 }) marca(p.dexReg, d);
  p.points = 1000;
  CHECK(!p.eggLocked(EGG_LEGEND));
  CHECK(p.buy(ITEM_EGG_LEGEND));
  marca(p.dexReg, 151);
  CHECK(p.eggLocked(EGG_LEGEND));
  CHECK(!p.buy(ITEM_EGG_LEGEND));
  CHECK_EQ(p.points, (int32_t)700);
  CHECK_EQ((int)p.layEgg(EGG_LEGEND), (int)NEST_LOCKED);
  CHECK_EQ(p.bag[ITEM_EGG_LEGEND], (uint16_t)1);
  CHECK_EQ(puestos(p), 0);
  CHECK(p.buy(ITEM_EGG_RARE));  // los demas, como siempre
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
  p.regionEggs = 1;  // el de region no es de la tienda
  CHECK_EQ((int)p.layRegionEgg(), (int)NEST_OK);
  for (int d = 1; d <= 151; d++)  // se abre Johto
    if (DEX_TBL[d].rarity == R_COMUN || DEX_TBL[d].rarity == R_RARO) marca(p.dexReg, d);
  CHECK_EQ(p.unlockedRegions(), (uint8_t)2);
  CHECK(!p.eggLocked(EGG_LEGEND));
  CHECK(p.buy(ITEM_EGG_LEGEND));
  CHECK_EQ((int)p.layEgg(EGG_LEGEND), (int)NEST_OK);
}

// queda uno por registrar y ya hay un huevo legendario puesto: otro se quedaria sin nadie
TEST(nest, a8_no_se_ponen_mas_legendarios_de_los_que_faltan) {
  Pet p;
  conCompa(p, 4);
  for (int d : { 144, 145, 146, 150 }) marca(p.dexReg, d);
  p.bag[ITEM_EGG_LEGEND] = 2;
  CHECK_EQ((int)p.layEgg(EGG_LEGEND), (int)NEST_OK);
  CHECK_EQ((int)p.layEgg(EGG_LEGEND), (int)NEST_LOCKED);
  CHECK_EQ(p.bag[ITEM_EGG_LEGEND], (uint16_t)1);
  p.lastSeenEpoch += 7 * DIA;
  PetRec b, o;
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
  CHECK_EQ(b.speciesId, (int16_t)151);
}

// ---------------------------------------------------------------- A9: abrirlo con compañero
static void listoParaAbrir(Pet &p, int16_t dex) {
  sd.clear();
  conCompa(p, dex);
  p.rename("NIEVE");
  p.bond = 63; p.trAtk = 21; p.trDef = 8; p.trSpe = 44; p.careMistakes = 2; p.weight = 12;
  p.ageMinutes = 5000; p.evoBoost = true; p.sick = true; p.sickMinutes = 9; p.poops = 1;
  p.bag[ITEM_EGG_RARE] = 1;
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
  p.setClock(LUNES + 3 * DIA);
}

TEST(nest, a9_el_bebe_entra_y_el_companero_va_entero_a_la_granja) {
  Pet p;
  listoParaAbrir(p, 4);
  PetRec antes, b, o, luego;
  p.exportRec(antes);
  uint16_t nacidos = p.raisedCount;
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
  p.exportRec(luego);
  CHECK_MSG(mismaFicha(antes, luego), "hatchNest no toca al compañero");
  CHECK_MSG(mismaFicha(antes, o), "y da su ficha entera");
  CHECK_EQ(puestos(p), 1);
  CHECK_EQ(p.raisedCount, nacidos);
  CHECK(!p.isRegistered(b.speciesId));

  NestEgg e = p.nest[0];
  CHECK_EQ((int)abrir(p, 0, false, &b, &o), (int)NEST_OK);
  CHECK_EQ(p.speciesId, b.speciesId);
  CHECK(mismaFicha(sd[4], antes));
  CHECK_EQ(puestos(p), 0);
  CHECK_EQ(p.raisedCount, (uint16_t)(nacidos + 1));
  CHECK(p.isRegistered(b.speciesId));
  CHECK_EQ(p.shiny, (bool)e.shiny);
  CHECK_EQ(p.ageMinutes, (uint32_t)0);
  CHECK_EQ(p.level(), (uint16_t)1);
  CHECK_EQ(p.bornEpoch, LUNES + 3 * DIA);
  CHECK_EQ((int)p.bond, 0);
  CHECK_EQ((int)p.evoCount, 0);
  CHECK(!p.evoBoost);
  CHECK(!p.fromFarm);
  CHECK(!p.sick);
  CHECK_STREQ(p.nick, "");
  CHECK_EQ((int)p.fullness, 80);
  CHECK_EQ((int)p.hygiene, 100);
  CHECK_RANGE(p.geneAtk, (uint8_t)90, (uint8_t)110);
  CHECK_RANGE(p.geneDef, (uint8_t)90, (uint8_t)110);
  CHECK_RANGE(p.geneSpe, (uint8_t)90, (uint8_t)110);
  CHECK(p.nature < NAT_COUNT);
  Pet q;
  q.begin();
  CHECK_EQ(q.speciesId, b.speciesId);
  CHECK_EQ(puestos(q), 0);
  q.importRec(sd[4]);  // y vuelve con su nombre, vinculo y edad
  CHECK_STREQ(q.nick, "NIEVE");
  CHECK_EQ((int)q.bond, 63);
  CHECK_EQ(q.ageMinutes, (uint32_t)5000);
}

TEST(nest, a9_con_otro_de_su_especie_en_la_granja_va_el_bebe) {
  Pet p;
  listoParaAbrir(p, 4);
  PetRec otro, antes, b, luego;
  p.exportRec(otro);
  otro.geneAtk = 91 + (otro.geneAtk == 91);  // otro Charmander, de antes
  otro.bornEpoch = LUNES - 40 * DIA;
  strcpy(otro.nick, "VIEJO");
  granjaPon(p, otro);
  p.exportRec(antes);
  CHECK_EQ((int)abrir(p, 0, false, &b), (int)NEST_OK);
  p.exportRec(luego);
  CHECK_MSG(mismaFicha(antes, luego), "el compañero sigue igual");
  CHECK(mismaFicha(sd[4], otro));
  CHECK(sd.count(b.speciesId));
  CHECK(mismaFicha(sd[b.speciesId], b));
  CHECK(p.isRegistered(b.speciesId));
  CHECK_EQ(puestos(p), 0);
  Pet q;
  q.begin();
  CHECK_EQ(q.speciesId, (int16_t)4);
  CHECK_EQ(puestos(q), 0);
  CHECK(q.isRegistered(b.speciesId));
}

// la luz se va tras cada una de las escrituras de la NVS (despues de la granja): nadie falta
static void cortes(bool otroIgual) {
  Pet p;
  listoParaAbrir(p, 4);
  PetRec antes, b;
  if (otroIgual) {
    PetRec otro;
    p.exportRec(otro);
    otro.bornEpoch = 1;
    granjaPon(p, otro);
  }
  p.exportRec(antes);
  Nvs n0 = lee();
  std::vector<std::string> orden = claves();
  CHECK_MSG(orden.size() > 90, "no se leyo save()");
  CHECK_EQ(mockNvsKeyCount("tamapoke"), orden.size());
  CHECK_EQ(orden.back(), std::string("nest"));  // el huevo se borra lo ultimo
  CHECK_EQ((int)abrir(p, 0, false, &b), (int)NEST_OK);
  Nvs n1 = lee(), n = n0;
  for (size_t k = 0; k <= orden.size(); k++) {
    if (k) n[orden[k - 1]] = n1[orden[k - 1]];
    pon(n);
    Pet q;
    q.begin();
    for (auto &s : sd) marca(q.farmReg, s.first);
    bool huevo = q.nest[0].ready != 0;
    CHECK_MSG(huevo || q.speciesId == b.speciesId || sd.count(b.speciesId), "se perdio el bebe en " + orden[k ? k - 1 : 0]);
    if (otroIgual) {
      PetRec c;
      q.exportRec(c);
      CHECK_MSG(sameMon(c, antes), "el compañero cambio");
    } else {
      CHECK_MSG(mismaFicha(sd[4], antes), "falta el compañero de antes");
    }
    CHECK_MSG(k == orden.size() ? !huevo : huevo, "el huevo sigue hasta la ultima escritura");
  }
}
TEST(nest, a9_un_corte_en_cualquier_escritura_no_pierde_a_nadie) {
  cortes(false);
  cortes(true);
}

// el corte fue entre la granja y la partida: el compañero esta en los dos sitios. Al abrir otra vez se
// sabe que es el mismo: vuelve a la granja (lo de ahora) y entra el bebe
TEST(nest, a9_tras_un_corte_se_abre_otra_vez) {
  Pet p;
  listoParaAbrir(p, 4);
  CHECK_EQ((int)abrir(p, 0, true), (int)NEST_OK);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 3 * DIA + 600);
  for (auto &s : sd) marca(q.farmReg, s.first);
  CHECK_EQ(q.speciesId, (int16_t)4);
  CHECK(q.eggReady(0));
  q.bond = 70;
  PetRec b;
  CHECK_EQ((int)abrir(q, 0, false, &b), (int)NEST_OK);
  CHECK_EQ(q.speciesId, b.speciesId);
  CHECK(b.speciesId != 4);
  CHECK_EQ((int)sd[4].bond, 70);
  CHECK_EQ(sd.size(), (size_t)1);
  CHECK_EQ(puestos(q), 0);
}

// el primero trae medalla y se abre otro con su aviso aun puesto: el aviso se va con el compañero (sin
// medalla que nombrar, la pantalla leia un puntero nulo)
TEST(nest, a9_abrir_otro_quita_la_medalla_del_anterior) {
  int sinMedalla = 0;
  for (int i = 0; i < 20; i++) {
    Pet p;
    randomSeed(i + 1);
    listoParaAbrir(p, 4);
    p.nest[1] = p.nest[0];
    p.nest[0].shiny = true;
    p.nest[1].shiny = false;
    CHECK_EQ((int)abrir(p, 0), (int)NEST_OK);
    CHECK(p.showMedal() && (p.newMedal & MED_SHINY));
    p.delayBanners(3600);
    CHECK_EQ((int)abrir(p, 1), (int)NEST_OK);
    CHECK_MSG(p.newMedal || !p.showMedal(), "un aviso de medalla sin medalla");
    sinMedalla += !p.newMedal;
  }
  CHECK(sinMedalla > 0);
}

// poner un huevo o darle la pocion: el nido se escribe antes que la mochila
TEST(nest, a9_un_corte_al_ponerlo_no_pierde_el_huevo) {
  for (const char *f : { "uint8_t Pet::putNest(", "uint8_t Pet::useHatchPotion(" }) {
    std::string c = cuerpo(f);
    size_t nido = c.find("saveNest();"), todo = c.find(" save();");
    CHECK_MSG(nido != std::string::npos && todo != std::string::npos && nido < todo, f);
  }
}

TEST(nest, a9_si_no_puede_ser_ahora_el_huevo_espera) {
  Pet p;
  listoParaAbrir(p, 4);
  PetRec b, o;
  CHECK_EQ((int)p.hatchNest(1, b, o), (int)NEST_NO_ITEM);
  CHECK_EQ((int)p.hatchNest(-1, b, o), (int)NEST_NO_ITEM);
  CHECK_EQ((int)p.hatchNest(NEST_MAX, b, o), (int)NEST_NO_ITEM);
  p.lastSeenEpoch = LUNES;
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_WAIT);
  p.lastSeenEpoch = LUNES + 3 * DIA;
  p.questEnd = p.lastSeenEpoch + 3600;
  p.questDex = p.speciesId;
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_BUSY);
  p.questEnd = 0;
  p.startCollect();
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_BUSY);
  mockAdvanceMillis(CEREMONY_MS + 1);
  p.update(millis());
  p.newEgg();  // el de tres toques en pantalla
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_BUSY);
  CHECK_EQ(puestos(p), 1);
}

// ---------------------------------------------------------------- A10: sin compañero
TEST(nest, a10_sin_companero_ni_granja_tres_toques) {
  for (bool region : { false, true }) {
    Pet p;
    sinCompa(p);
    CHECK(p.vacant);
    CHECK(p.eggAtOnce());
    p.bag[ITEM_EGG_COMMON] = 1;
    p.regionEggs = 1;
    CHECK_EQ((int)(region ? p.layRegionEgg() : p.layEgg(EGG_COMMON)), (int)NEST_TAPS);
    CHECK_EQ(puestos(p), 0);
    CHECK(p.isEgg() && !p.vacant);
    CHECK_EQ(p.bag[ITEM_EGG_COMMON], (uint16_t)(region ? 1 : 0));
    CHECK_EQ(p.regionEggs, (uint16_t)(region ? 0 : 1));
    p.eggTap(); p.eggTap();
    CHECK(p.isEgg());
    p.eggTap();
    CHECK(!p.isEgg());
    if (region) CHECK(p.shiny && DEX_TBL[p.speciesId].rarity == R_LEGENDARIO);
  }
}

TEST(nest, a10_sin_companero_pero_con_granja_espera_y_entra_directo) {
  Pet p;
  sinCompa(p);
  marca(p.farmReg, 25);
  CHECK(!p.eggAtOnce());
  p.bag[ITEM_EGG_COMMON] = 1;
  CHECK_MSG(!p.hatchEgg(EGG_COMMON), "con alguien en la granja ya no sale al momento");
  CHECK_EQ((int)p.layEgg(EGG_COMMON), (int)NEST_OK);
  CHECK(p.vacant);
  PetRec b, o;
  CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_WAIT);
  p.setClock(LUNES + DIA);
  sd.clear();
  CHECK_EQ((int)abrir(p, 0, false, &b, &o), (int)NEST_OK);
  CHECK(o.speciesId < 1);
  CHECK(!p.vacant);
  CHECK_EQ(p.speciesId, b.speciesId);
  CHECK_MSG(sd.empty(), "nadie va a la granja");
}

// el legendario se vende a 300: tambien con los tres toques sale siempre uno
TEST(nest, a10_el_legendario_de_tres_toques_tambien_es_legendario) {
  for (int i = 0; i < 50; i++) {
    Pet p;
    sinCompa(p);
    randomSeed(i + 1);
    p.bag[ITEM_EGG_LEGEND] = 1;
    CHECK(p.hatchEgg(EGG_LEGEND));
    CHECK_EQ(p.eggRarity(), (uint8_t)R_LEGENDARIO);
  }
}

// ---------------------------------------------------------------- A11: crecer en la granja
static uint32_t deAntes(uint32_t edad, uint32_t entro, uint32_t ahora) {  // la formula de antes
  return edad + (ahora > entro ? (ahora - entro) / 60 / 10 : 0);
}
static int diasHasta(uint32_t meta, int16_t dex, uint8_t evo, uint32_t edad) {  // dias de granja hasta esa edad
  for (int d = 0; d < 400; d++)
    if (farmAge(dex, evo, edad, LUNES, LUNES + d * DIA) >= meta) return d;
  return -1;
}

TEST(nest, a11_el_dia_de_la_actualizacion_nadie_salta_de_edad) {
  randomSeed(5);
  for (int i = 0; i < 4000; i++) {
    int16_t dex = (int16_t)(1 + random(DEX_COUNT));
    uint8_t evo = (uint8_t)random(4);
    uint32_t edad = (uint32_t)random(20000), entro = LUNES - (uint32_t)random(60 * DIA);
    uint32_t t = entro + (uint32_t)random(LUNES - entro + 1);
    gUpdateAt = 0;  // sin actualizar (o sin hora): como siempre
    CHECK_EQ(farmAge(dex, evo, edad, entro, t), deAntes(edad, entro, t));
    gUpdateAt = 1;
    CHECK_EQ(farmAge(dex, evo, edad, entro, LUNES), deAntes(edad, entro, LUNES));
    gUpdateAt = LUNES;
    CHECK_EQ(farmAge(dex, evo, edad, entro, t), deAntes(edad, entro, t));
    CHECK_EQ(farmAge(dex, evo, edad, entro, LUNES), deAntes(edad, entro, LUNES));
    // y despues nunca baja, ni sube mas de un minuto cada tres
    uint32_t a = farmAge(dex, evo, edad, entro, LUNES);
    bool puede = DEX_TBL[dex].evolvesTo;
    uint32_t meta = evo == 0 ? EVO1_AGE_MIN : evo == 1 ? EVO2_AGE_MIN : EVO3_AGE_MIN;
    for (uint32_t h = 1; h <= 60; h++) {
      uint32_t ahora = LUNES + h * 7 * 3600, b = farmAge(dex, evo, edad, entro, ahora);
      CHECK(b >= a);
      CHECK(b - a <= 7 * 60 / 3 + 1);
      if (!puede || a >= meta) CHECK(b - a <= 7 * 60 / 10 + 1);
      if (!puede) CHECK_EQ(b, deAntes(edad, entro, ahora));
      if (puede && b < meta) CHECK(b - a >= 7 * 60 / 3);
      a = b;
    }
  }
  gUpdateAt = 0;
}

// la fecha de la actualizacion no se queda en el futuro: alli nadie crecia deprisa hasta entonces
TEST(nest, a11_actualizada_con_el_reloj_adelantado) {
  Pet p;
  conCompa(p, 4);
  comoAntes();
  Pet q;
  q.begin();
  q.syncClock(LUNES + 366 * DIA);
  CHECK(q.openDay(true) & DAY_UPDATE);
  q.setClock(LUNES + DIA);
  CHECK(!(q.openDay(true) & DAY_UPDATE));
  CHECK_EQ(gUpdateAt, LUNES + DIA);
  CHECK_EQ(farmAge(4, 0, 1440, LUNES + DIA, LUNES + 7 * DIA), (uint32_t)EVO1_AGE_MIN);
  gUpdateAt = 0;
  Pet r;
  r.begin();
  CHECK_EQ(gUpdateAt, LUNES + DIA);
  r.setClock(LUNES + DIA - 18 * 3600);  // otra ciudad: la fecha no se mueve
  r.openDay(true);
  CHECK_EQ(gUpdateAt, LUNES + DIA);
  gUpdateAt = 0;
}

TEST(nest, a11_seis_dias_de_granja_hasta_cada_evolucion) {
  gUpdateAt = LUNES;
  CHECK_EQ(diasHasta(EVO1_AGE_MIN, 4, 0, 1440), 6);   // un dia de compañero y 6 de granja
  CHECK_EQ(diasHasta(EVO2_AGE_MIN, 5, 1, EVO1_AGE_MIN), 6);
  CHECK_EQ(diasHasta(EVO1_AGE_MIN, 4, 0, 0), 9);      // un bebe que nunca lo fue
  CHECK_EQ(diasHasta(EVO1_AGE_MIN + 1440, 4, 0, EVO1_AGE_MIN), 10);  // ya tiene la edad: despacio
  CHECK_EQ(diasHasta(1440, 6, 2, 0), 10);             // forma final
  CHECK_EQ(farmAge(4, 0, 600, 0, 2000000), (uint32_t)600);  // sin fecha de entrada: no crece
  CHECK_EQ(farmAge(4, 0, 600, LUNES, LUNES - 5), (uint32_t)600);
  CHECK_EQ(farmAge(-1, 0, 600, LUNES, LUNES + 6000), (uint32_t)610);  // ficha rara de un amigo: no se sale
  CHECK_EQ(farmAge(30000, 0, 600, LUNES, LUNES + 6000), (uint32_t)610);
  gUpdateAt = 0;
}

TEST(nest, a11_la_misma_cuenta_al_sacarlo_y_en_el_nivel_de_la_granja) {
  Pet p;
  conCompa(p, 4);
  comoAntes();
  Pet q;
  q.begin();
  q.syncClock(LUNES);
  q.openDay(true);
  PetRec r;
  q.ageMinutes = 1440;
  q.exportRec(r);
  FarmEntry e = {};
  e.speciesId = r.speciesId; e.ageMinutes = r.ageMinutes; e.farmEpoch = r.farmEpoch; e.evoCount = r.evoCount;
  for (int d = 0; d < 30; d++) {
    q.lastSeenEpoch = LUNES + d * DIA;
    q.importRec(r);
    CHECK_EQ(q.ageMinutes, farmAge(4, 0, 1440, LUNES, q.lastSeenEpoch));
    CHECK_EQ(q.level(), farmLevel(e, q.lastSeenEpoch));
  }
  CHECK_EQ(q.ageMinutes, (uint32_t)(EVO1_AGE_MIN + 23 * 144));
}

// ---------------------------------------------------------------- A12: partidas de antes
static void guardaVieja(Pet &p) {
  p.bag[ITEM_EGG_COMMON] = 3; p.bag[ITEM_EGG_RARE] = 2; p.bag[ITEM_EGG_LEGEND] = 1;
  p.bag[ITEM_EGG_WATER] = 4; p.bag[ITEM_EGG_FOSSIL] = 5; p.bag[ITEM_POTION_HATCH] = 1;
  p.points = 137;
  p.setClock(LUNES);
  comoAntes();
}
static void mochilaIntacta(const Pet &q) {
  CHECK_EQ(q.points, (int32_t)137);
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)3);
  CHECK_EQ(q.bag[ITEM_EGG_RARE], (uint16_t)2);
  CHECK_EQ(q.bag[ITEM_EGG_LEGEND], (uint16_t)1);
  CHECK_EQ(q.bag[ITEM_EGG_WATER], (uint16_t)4);
  CHECK_EQ(q.bag[ITEM_EGG_FOSSIL], (uint16_t)5);
  CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)5);
  CHECK_EQ(puestos(q), 0);
}

TEST(nest, a12_con_companero_y_huevos) {
  Pet p;
  conCompa(p, 4);
  guardaVieja(p);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 60);
  mochilaIntacta(q);
  CHECK_EQ(q.speciesId, (int16_t)4);
  CHECK_EQ((int)q.openDay(true), DAY_FOUND | DAY_UPDATE);
  CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)7);
  CHECK_EQ((int)q.layEgg(EGG_WATER), (int)NEST_OK);
}

TEST(nest, a12_con_un_huevo_a_medias_en_pantalla) {
  Pet p;
  sinCompa(p);
  p.bag[ITEM_EGG_RARE] = 1;
  CHECK(p.hatchEgg(EGG_RARE));
  uint8_t rar = p.eggRarity();
  p.eggTap();
  guardaVieja(p);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 60);
  mochilaIntacta(q);
  CHECK(q.isEgg() && !q.vacant);
  CHECK_EQ((int)q.eggCracks(), 1);
  q.openDay(true);
  q.eggTap();
  CHECK(q.isEgg());
  q.eggTap();  // tres en total
  CHECK(!q.isEgg());
  CHECK_EQ(DEX_TBL[q.speciesId].rarity, rar);
}

TEST(nest, a12_hueco_con_y_sin_granja) {
  for (bool granja : { true, false }) {
    Pet p;
    sinCompa(p);
    guardaVieja(p);
    Pet q;
    q.begin();
    if (granja) marca(q.farmReg, 25);
    q.syncClock(LUNES + 60);
    mochilaIntacta(q);
    CHECK(q.vacant);
    CHECK_EQ((int)q.layEgg(EGG_COMMON), (int)(granja ? NEST_OK : NEST_TAPS));
    CHECK_EQ(q.bag[ITEM_EGG_COMMON], (uint16_t)2);
  }
}

TEST(nest, a12_con_huevos_de_region) {
  Pet p;
  conCompa(p, 4);
  p.regionEggs = 0x5;
  guardaVieja(p);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 60);
  mochilaIntacta(q);
  CHECK_EQ(q.regionEggs, (uint16_t)0x5);
  CHECK_EQ((int)q.layRegionEgg(), (int)NEST_OK);
  CHECK_EQ((int)q.nest[0].region, 0);
  CHECK_EQ((int)q.layRegionEgg(), (int)NEST_OK);
  CHECK_EQ((int)q.nest[1].region, 2);
  CHECK_EQ((int)q.layRegionEgg(), (int)NEST_NO_ITEM);
  CHECK_EQ((int)q.eggDaysLeft(1), 7);
}

TEST(nest, a12_con_una_mochila_mas_corta) {
  for (int largo : { 8, 10, 19, 21 }) {  // sin la pocion, sin el ocio, sin la menta...
    Pet p;
    conCompa(p, 4);
    uint16_t bag[ITEM_COUNT];
    for (int i = 0; i < ITEM_COUNT; i++) bag[i] = (uint16_t)(i + 1);
    p.points = 137;
    p.setClock(LUNES);
    comoAntes();
    Preferences pr;
    pr.begin("tamapoke", false);
    pr.putBytes("bag", bag, largo * sizeof(bag[0]));
    Pet q;
    q.begin();
    CHECK_EQ(q.points, (int32_t)137);
    for (int i = 0; i < ITEM_COUNT; i++)
      CHECK_EQ(q.bag[i], (uint16_t)(i >= largo ? 0 : i == ITEM_POTION_HATCH ? 5 * (i + 1) : i + 1));
    Pet r;
    r.begin();
    CHECK(!memcmp(q.bag, r.bag, sizeof(q.bag)));
  }
}

// ---------------------------------------------------------------- A13: lo que ocupa y la copia
TEST(nest, a13_pocas_claves_nuevas_y_van_en_la_copia) {
  const size_t DE_ANTES = 93;  // claves de save() en la version anterior
  Pet p;
  conTres(p);
  p.bag[ITEM_POTION_HATCH] = 3;
  p.useHatchPotion(2);
  p.openDay(true);
  p.setClock(LUNES + 60);
  CHECK_EQ(sizeof(NestEgg), (size_t)16);
  CHECK(mockNvsKeyCount("tamapoke") - DE_ANTES - 1 <= 6);  // -1: el bloque del nido
  Nvs copia = lee();
  CHECK_EQ(copia.size(), mockNvsKeyCount("tamapoke"));
  CHECK_EQ(copia["nest"].size(), (size_t)(1 + NEST_MAX * 16));
  uint32_t act = gUpdateAt;
  for (auto &k : copia) CHECK(k.second.size() <= 1024 && k.first.size() < 16);  // lo que admite backup.cpp
  Pet otra;
  conCompa(otra, 25);  // otra partida encima
  pon(copia);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 120);
  CHECK(!memcmp(p.nest, q.nest, sizeof(p.nest)));
  CHECK_EQ(gUpdateAt, act);
  CHECK_EQ((int)q.openDay(true), 0);  // el de hoy ya se cogio
  CHECK_EQ((int)q.useHatchPotion(2), (int)NEST_TODAY);
  CHECK_EQ(q.bag[ITEM_POTION_HATCH], (uint16_t)2);
}

// un bloque roto o de otra version no se lee: ni se cuelga ni inventa huevos
TEST(nest, a13_un_nido_guardado_raro_no_se_lee) {
  Pet p;
  conTres(p);
  Nvs n = lee();
  for (int caso = 0; caso < 4; caso++) {
    Nvs m = n;
    if (caso == 0) m["nest"].resize(20);
    if (caso == 1) m["nest"][0] = 99;
    if (caso == 2) m["nest"][1] = 200;      // tipo que no existe
    if (caso == 3) m["nest"][1 + 3] = 200;  // region que no existe
    pon(m);
    Pet q;
    q.begin();
    CHECK_EQ(puestos(q), caso < 2 ? 0 : 2);
    CHECK_EQ((int)q.eggDaysLeft(0), 0);
  }
}

// ---------------------------------------------------------------- K11: cuenta donde, con que tiempo y a que hora se puso
static int16_t sitio(const char *id) {
  for (int16_t i = 0; i < travelPlaces(); i++)
    if (!strcmp(travelPlace(i)->id, id)) return i;
  return -1;
}

TEST(nest, k11_recuerda_donde_que_tiempo_y_a_que_hora) {
  Pet p;
  conCompa(p, 4);
  p.bag[ITEM_EGG_RARE] = 2;
  CHECK_EQ((int)p.layEgg(EGG_RARE, { 17, WX_FOG, TM_NIGHT }), (int)NEST_OK);
  CHECK_EQ((int)p.layEgg(EGG_RARE), (int)NEST_OK);
  Pet q;
  q.begin();
  CHECK(q.nest[0].at.place == 17 && q.nest[0].at.wx == WX_FOG && q.nest[0].at.hour == TM_NIGHT);
  CHECK(q.nest[1].at.place == TRAVEL_HOME && q.nest[1].at.wx == WX_UNKNOWN && q.nest[1].at.hour >= TM_COUNT);
}

// el nido que guardaba la version anterior: tres huevos de 12 bytes, sin sitio, ni tiempo, ni hora
TEST(nest, k11_un_nido_de_antes_se_lee_entero) {
  Pet p;
  conTres(p);
  Nvs n = lee();
  std::vector<uint8_t> viejo(1, n["nest"][0]);
  for (int i = 0; i < NEST_MAX; i++) viejo.insert(viejo.end(), (uint8_t *)&p.nest[i], (uint8_t *)&p.nest[i] + 12);
  n["nest"] = viejo;
  pon(n);
  Pet q;
  q.begin();
  q.syncClock(LUNES + 7 * DIA);
  for (int i = 0; i < NEST_MAX; i++) {
    CHECK_MSG(!memcmp(&p.nest[i], &q.nest[i], 12), "lo de antes, igual");
    CHECK(q.nest[i].at.place == TRAVEL_HOME && q.nest[i].at.wx == WX_UNKNOWN && q.nest[i].at.hour >= TM_COUNT);
    PetRec b, o;
    CHECK_EQ((int)q.hatchNest(i, b, o), (int)NEST_OK);
  }
  q.setClock(LUNES + 7 * DIA + 60);
  CHECK_EQ(lee()["nest"].size(), (size_t)(1 + NEST_MAX * 16));  // y al guardar, ya el nuevo
}

// cuantas veces sale cada una de un huevo ya puesto, en N aperturas
static std::map<int16_t, int> salidas(Pet &p, uint8_t k, uint8_t tier, EggAt at, int n) {
  std::map<int16_t, int> m;
  p.nest[0] = NestEgg();
  p.lastSeenEpoch = LUNES;
  p.bag[eggItem(k)] = 1;
  CHECK_EQ((int)p.layEgg(k, at), (int)NEST_OK);
  p.nest[0].tier = tier;
  p.lastSeenEpoch += 7 * DIA;
  for (int i = 0; i < n; i++) {
    PetRec b, o;
    CHECK_EQ((int)p.hatchNest(0, b, o), (int)NEST_OK);
    m[b.speciesId]++;
  }
  p.nest[0] = NestEgg();
  return m;
}

TEST(nest, k11_la_mitad_de_los_tipos_del_sitio_y_tres_decimas_de_su_region) {
  const int N = 60000;
  Pet p;
  ligera(p);
  memset(p.dexReg, 0xFF, sizeof(p.dexReg));  // cuatro regiones abiertas y todas las comunes por registrar
  p.easyRegions = true;
  for (int d = 1; d <= DEX_COUNT; d++)
    if (DEX_TBL[d].rarity == R_COMUN || d > REGIONS[3].first) marca(p.dexReg, d, false);
  randomSeed(9);
  for (const char *id : { "yawn_woods", "sesame_desert" }) {
    int16_t i = sitio(id);
    const TravelPlace &s = *travelPlace(i);
    if (s.region >= p.unlockedRegions()) continue;
    EggAt at = { i, WX_RAIN, TM_DUSK };
    EggAsk q = { R_COMUN, at.place, at.wx, at.hour, p.unlockedRegions(), [](int16_t d, void *ctx) {
                  const Pet &p = *(Pet *)ctx;
                  return d != p.speciesId && !p.isRegistered(d);
                }, &p };
    EggRings r = travelEggRings(q);
    CHECK(r.pct[0] == 50 && r.pct[1] == 30 && r.pct[2] == 20);
    double peor = 0;
    std::map<int16_t, int> m = salidas(p, EGG_COMMON, R_COMUN, at, N);
    for (int16_t d = 1; d <= DEX_COUNT; d++) peor = std::max(peor, fabs(100.0 * m[d] / N - 100 * travelEggOdds(q, r, d)));
    CHECK_MSG(peor < 0.6, "sale lo que dice travel.h: " + std::to_string(peor));
  }
}

TEST(nest, k11_en_casa_solo_cuentan_el_tiempo_y_la_hora) {
  const int N = 60000;
  Pet p;
  ligera(p);
  randomSeed(10);
  auto media = [&](EggAt at) {  // veces que sale, de media, cada una de las que les va 0, 1 o 2 cosas
    std::map<int16_t, int> m = salidas(p, EGG_COMMON, R_COMUN, at, N);
    std::vector<double> v(3);
    int n[3] = { 0 };
    for (int16_t d = 2; d <= 151; d++) {
      if (DEX_TBL[d].rarity != R_COMUN) continue;
      int k = (personaOf(d).wx + 1 == WX_SNOW) + (personaOf(d).hour == TM_NIGHT);
      v[k] += m[d];
      n[k]++;
    }
    for (int k = 0; k < 3; k++) v[k] /= n[k] ? n[k] : 1;
    return v;
  };
  std::vector<double> v = media({ TRAVEL_HOME, WX_SNOW, TM_NIGHT });
  CHECK(fabs(v[1] / v[0] - 2) < 0.1);
  if (v[2]) CHECK(fabs(v[2] / v[0] - 4) < 0.3);
  v = media(EggAt());  // sin saber nada, todas igual
  CHECK(fabs(v[1] / v[0] - 1) < 0.05);
}

// las que faltan van delante del sitio: con todas las de alli ya registradas, sale una de las otras
TEST(nest, k11_sin_registrar_gana_al_sitio) {
  Pet p;
  ligera(p);
  int16_t i = sitio("sail_village");  // agua, volador, normal
  const TravelPlace &s = *travelPlace(i);
  auto vive = [&](int d) { return typeOf(d) == s.types[0] || typeOf(d) == s.types[1] || typeOf(d) == s.types[2]; };
  std::set<int> otras;
  for (int d = 1; d <= 151; d++)
    if (DEX_TBL[d].rarity == R_COMUN && d != p.speciesId) {
      if (vive(d)) marca(p.dexReg, d);
      else if (!p.isRegistered(d)) otras.insert(d);
    }
  CHECK(otras.size() > 5);
  for (auto &m : salidas(p, EGG_COMMON, R_COMUN, { i, WX_CLEAR, TM_NOON }, 5000)) CHECK(otras.count(m.first));
  int16_t una = *otras.begin();  // queda una sola sin registrar: esa, aunque alli no viva
  for (int d : otras) marca(p.dexReg, d, d != una);
  std::map<int16_t, int> m = salidas(p, EGG_COMMON, R_COMUN, { i, WX_CLEAR, TM_NOON }, 500);
  CHECK(m.size() == 1 && m.begin()->first == una);
}

TEST(nest, k11_la_rareza_no_depende_del_sitio) {
  const int N = 60000;
  Pet p;
  ligera(p);
  randomSeed(12);
  int n[R_NONE] = { 0 };
  for (int k = 0; k < N; k++) {
    p.nest[0] = NestEgg();
    p.bag[ITEM_EGG_COMMON] = 1;
    CHECK_EQ((int)p.layEgg(EGG_COMMON, { (int16_t)(k % travelPlaces()), (uint8_t)(k % 7), (uint8_t)(k % 4) }), (int)NEST_OK);
    n[p.nest[0].tier]++;
  }
  CHECK(cerca(100.0 * n[R_COMUN] / N, 85));
  CHECK(cerca(100.0 * n[R_RARO] / N, 14));
  CHECK(cerca(100.0 * n[R_LEGENDARIO] / N, 1));
}

// los retratos de la pregunta: de verdad pueden salir de ese huevo, distintos y sin los que ya tiene
TEST(nest, k11_los_retratos_pueden_salir) {
  for (int caso = 0; caso < 400; caso++) {
    Pet p;
    ligera(p);
    randomSeed(caso + 1);
    for (int d = 1; d <= 151; d++)
      if (random(4) < caso % 5) {
        marca(p.dexReg, d);
        if (random(2)) marca(p.farmReg, d);
      }
    p.regionEggs = 1 << random(p.unlockedRegions());
    uint8_t k = caso % (EGG_KINDS + 1);
    EggAt at = { (int16_t)(random(travelPlaces() + 1) - 1), (uint8_t)random(7), (uint8_t)random(4) };
    int16_t ve[3] = { 0, 0, 0 }, otra[3];
    int n = p.eggPreview(k, at, ve);
    if (k < EGG_KINDS && p.eggLocked(k)) { CHECK_EQ(n, 0); continue; }
    CHECK(n >= 1 && n <= 3);
    CHECK_EQ(p.eggPreview(k, at, otra), n);
    CHECK_MSG(!memcmp(ve, otra, n * sizeof(ve[0])), "la misma pregunta enseña lo mismo");
    if (k < EGG_KINDS) p.bag[eggItem(k)] = 1;
    CHECK_EQ((int)(k < EGG_KINDS ? p.layEgg(k, at) : p.layRegionEgg()), (int)NEST_OK);
    p.nest[0].tier = k == EGG_COMMON ? R_COMUN : k == EGG_LEGEND || k == EGG_REGION ? R_LEGENDARIO : R_RARO;  // la mas normal
    p.lastSeenEpoch += 7 * DIA;
    std::set<int> sale;
    for (int i = 0; i < 4000; i++) {
      PetRec b, o;
      if (p.hatchNest(0, b, o) == NEST_OK) sale.insert(b.speciesId);
    }
    for (int i = 0; i < n; i++) {
      CHECK_MSG(sale.count(ve[i]), DEX_TBL[ve[i]].name);
      CHECK(!p.inFarm(ve[i]) && ve[i] != p.speciesId);
      for (int j = 0; j < i; j++) CHECK(ve[i] != ve[j]);
    }
    CHECK(n == 3 || (int)sale.size() == n);
  }
}
