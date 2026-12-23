// pruebas al azar: files (fuzz.h). farm.cpp, backup.cpp, memoir.cpp y photos.cpp de verdad, con la tarjeta y la NVS de
// mentira: cortes de luz, lecturas y escrituras que fallan (o que dicen que bien y no), y la tarjeta o la NVS llenas
#include "fuzz.h"
#include <map>
#include <memory>
#include <set>
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/FS.h"
#include "shim/SD_MMC.h"
#include "shim/nvs_flash.h"
#include "../backup.h"
#include "../blobsafe.h"
#include "../farm.h"
#include "../mailbox.h"
#include "../memoir.h"
#include "../pet.h"
#include "../photos.h"
#include "../sdmon.h"
#if defined(__linux__) && defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#else
static void __lsan_disable() {}
static void __lsan_enable() {}
#endif

namespace archivos {
static bool sdReady = true;
static int cerrojo = 0;  // el del correo
static void mailLock() { cerrojo++; }
static void mailUnlock() { cerrojo--; }

struct File : ::File {
  File() {}
  File(const ::File &f, const std::string &p = "") : ::File(f), ruta(p) {}
  std::string ruta;
  static std::string roto;  // unos datos que nunca se dejan leer (en otro sitio de la tarjeta, si)
  size_t read(uint8_t *d, size_t n) { return !roto.empty() && mockSdBytes(ruta) == roto ? 0 : ::File::read(d, n); }
};
std::string File::roto;
struct Tarjeta {
  bool mkdir(const char *p) { return ::SD_MMC.mkdir(p); }
  bool exists(const char *p) { return ::SD_MMC.exists(p); }
  bool remove(const char *p) { return ::SD_MMC.remove(p); }
  bool rename(const char *a, const char *b) { return ::SD_MMC.rename(a, b); }
  File open(const char *p, const char *modo = FILE_READ) { return File(::SD_MMC.open(p, modo), p); }
};
static Tarjeta SD_MMC;

// la NVS de mentira no guarda el tipo de cada clave: aqui sale de su nombre o de lo que mide
static nvs_type_t tipo(const std::string &k, size_t n) {
  static const std::set<std::string> NUM = { "init", "full", "pts", "dexn", "born", "elo", "dia", "pid", "cur", "inN", "gk" };
  if (k == "nick" || k == "box") return NVS_TYPE_STR;
  if (!NUM.count(k)) return NVS_TYPE_BLOB;
  return n == 1 ? NVS_TYPE_U8 : n == 2 ? NVS_TYPE_I16 : n == 4 ? NVS_TYPE_U32 : NVS_TYPE_U64;
}
static std::string crudo(const char *ns, const char *k) {
  Preferences p;
  p.begin(ns, true);
  std::string b(p.isKey(k) ? 2048 : 0, 0);
  b.resize(p.getBytes(k, &b[0], b.size()));
  return b;
}
static std::string noLee;  // esa clave no se deja leer, esas veces
static int noLeeN = 0;
static bool ilegible(const char *k) { return noLeeN && noLee == k && noLeeN--; }
static esp_err_t entrada(nvs_iterator_t it, nvs_entry_info_t *o) {
  nvs_entry_info(it, o);
  mockNvsFail(nullptr, 0);  // crudo no debe fallar (lo pedido, si era recorrerla, ya ha pasado)
  o->type = tipo(o->key, crudo(o->namespace_name, o->key).size());
  return ESP_OK;
}
static std::map<nvs_handle_t, std::string> abierto;
static esp_err_t abre(const char *ns, nvs_open_mode_t m, nvs_handle_t *h) {
  esp_err_t e = nvs_open(ns, m, h);
  if (e == ESP_OK) abierto[*h] = ns;
  return e;
}
#define LEE(n, T) \
  static inline esp_err_t nvs_get_##n(nvs_handle_t h, const char *k, T *o) { return ilegible(k) ? ESP_FAIL : ::nvs_get_##n(h, k, o); }
LEE(u8, uint8_t) LEE(i8, int8_t) LEE(u16, uint16_t) LEE(i16, int16_t)
LEE(u32, uint32_t) LEE(i32, int32_t) LEE(u64, uint64_t) LEE(i64, int64_t)
#undef LEE
static esp_err_t nvs_get_str(nvs_handle_t h, const char *k, char *o, size_t *n) { return ilegible(k) ? ESP_FAIL : ::nvs_get_str(h, k, o, n); }
static esp_err_t nvs_get_blob(nvs_handle_t h, const char *k, void *o, size_t *n) { return ilegible(k) ? ESP_FAIL : ::nvs_get_blob(h, k, o, n); }
// como la de verdad: borra una a una, y ahi tambien se puede ir la luz (backup.cpp ya no la usa; por si vuelve)
[[maybe_unused]] static esp_err_t nvs_erase_all(nvs_handle_t h) {
  std::vector<std::string> todas;
  nvs_iterator_t it = nullptr;
  for (esp_err_t e = nvs_entry_find("nvs", abierto[h].c_str(), NVS_TYPE_ANY, &it); e == ESP_OK; e = nvs_entry_next(&it)) {
    nvs_entry_info_t i;
    nvs_entry_info(it, &i);
    todas.push_back(i.key);
  }
  Preferences p;
  p.begin(abierto[h].c_str());
  for (auto &k : todas) p.remove(k.c_str());
  return ESP_OK;
}

#define nvs_entry_info entrada
#define nvs_open abre
namespace granja {
#include "../farm.cpp"
}
namespace copia {
#include "../backup.cpp"
}
namespace album {
#include "../memoir.cpp"
#include "../photos.cpp"
}
#undef nvs_entry_info
#undef nvs_open
}  // namespace archivos
using namespace archivos::granja;
using namespace archivos::copia;
using namespace archivos::album;
using archivos::noLee;
using archivos::noLeeN;

static const uint32_t HORA = 1767614400;

// hace algo; true si se fue la luz. Una excepcion no llega a los free(): en la placa se borra la RAM, no es una fuga
static void seApaga() { archivos::copia::quedan = archivos::copia::siguiendo = 0; }  // la RAM
static bool corta(const std::function<void()> &f) {
  bool luz = false;
  __lsan_disable();
  try { f(); } catch (const MockCut &) { luz = true; }
  if (luz) seApaga();
  __lsan_enable();
  return luz;
}
static void sinFallos() {
  mockSdPowerOn();
  mockSdRoom(SIZE_MAX);
  mockNvsCutAt(0);
  mockNvsCap(0);
  mockNvsFail(nullptr, 0);
  mockPsFailAt(0);
  noLeeN = archivos::cerrojo = 0;
  archivos::File::roto.clear();
}
static void limpia() {
  mockNvsReset();
  mockNvsFull(false);
  mockSdReset();
  sinFallos();
  seApaga();
  ::SD_MMC.mkdir("");  // la raiz: la de mentira no la trae, y sin ella ahi no se escribe nada
}

// un fallo de la tarjeta en alguna de sus proximas operaciones. false: ninguno
static bool falloSd(uint32_t x) {
  const int n = 1 + x / 16 % 40;
  switch (x % 16) {
    case 0: mockSdFaultAt(n, SDF_CUT_BEFORE); return true;
    case 1: mockSdFaultAt(n, SDF_CUT_AFTER); return true;
    case 2: mockSdFaultAt(n, SDF_FAIL); return true;
    case 3: mockSdFaultAt(n, SDF_FAIL, 2); return true;
    case 4: mockSdFaultAt(n, SDF_FAIL, 100000); return true;  // suelta: ya nada funciona
    case 5: mockSdFaultAt(n, SDF_FAIL_DONE); return true;
    default: return false;
  }
}

// ---------- la granja ----------
// se sigue a cada pokemon por su fecha de nacimiento: con lo que pase, tiene que seguir en algun sitio

static const int16_t ESPECIES[] = { 1, 4, 7, 25, 133, 1025 };

struct Granja {
  struct Ficha { int16_t dex; int min, max; };  // el entrenamiento, que sube con cada fruta: entre min y max
  std::unique_ptr<Pet> p;
  std::map<uint32_t, Ficha> deben;
  uint32_t serie = 0;
  bool limpio = true;  // aun no ha fallado nada: tampoco puede haber ninguno de mas

  PetRec nuevo(int16_t dex) {
    PetRec r;
    memset(&r, 0, sizeof(r));
    r.ver = PET_REC_VER;
    r.speciesId = dex;
    r.bornEpoch = HORA + ++serie;
    r.geneAtk = 90 + serie % 21, r.geneDef = 90 + serie / 21 % 21, r.geneSpe = 100;
    r.fullness = r.joy = r.energy = r.hygiene = 90;
    r.trDef = r.trSpe = serie % 50, r.bond = serie % 99, r.medals = serie & 1, r.nature = serie % NAT_COUNT, r.shiny = serie % 2;
    snprintf(r.nick, sizeof(r.nick), "n%u", (unsigned)serie);
    r.ageMinutes = 5000;
    r.farmEpoch = HORA;
    return r;
  }
  void apunta(const PetRec &r) { deben[r.bornEpoch] = { r.speciesId, r.trAtk, r.trAtk }; }
  void nose(uint32_t born) { if (deben.count(born)) deben[born].min = 0, deben[born].max = 255; }

  Granja() {
    limpia();
    mockSetMillis(0);
    randomSeed(7);
    p.reset(new Pet);
    p->begin();
    p->chooseStarter(4);
    p->setClock(HORA);
    PetRec r = nuevo(4);
    p->importRec(r);
    apunta(r);
    archivos::granja::farmLoad(*p);
  }

  // ---- como en los .ino ----
  bool otro(const PetRec &r) {  // farmOther
    PetRec f;
    return p->inFarm(r.speciesId) && !(archivos::granja::farmPeek(r.speciesId, f) && sameMon(f, r));
  }
  void cambia(int idx) {  // farmSwapIn (farm_ui.ino)
    int16_t dex = archivos::granja::farmAt(idx).speciesId;
    if (!archivos::granja::farmSettled(*p) || !p->canTakeFromFarm()) return;
    PetRec cur, sale;
    if (!archivos::granja::farmPeek(dex, sale)) return;
    if (p->vacant) {
      p->importRec(sale);
      if (p->guardado()) archivos::granja::farmTake(*p, dex, sale);
      return;
    }
    p->exportRec(cur);
    if (sameMon(cur, sale)) {
      nose(cur.bornEpoch);  // se queda el de fuera
      archivos::granja::farmTake(*p, dex, sale);
      return;
    }
    if (cur.speciesId != dex && otro(cur)) return;
    if (!archivos::granja::farmPut(*p, cur)) return;
    p->importRec(sale);
    if (p->guardado()) {
      if (cur.speciesId != dex) archivos::granja::farmTake(*p, dex, sale);
      else archivos::granja::farmSettled(*p);
    }
  }
  void recoge() {  // collectCurrent
    if (p->isEgg()) return;
    PetRec r;
    p->exportRec(r);
    if (otro(r) || !archivos::granja::farmPut(*p, r)) return;
    p->startCollect();
    mockAdvanceMillis(CEREMONY_MS + 10);
    p->update(millis());
  }
  void fruta(int idx) {  // feedFarmFruit
    PetRec r;
    if (!archivos::granja::farmPeek(archivos::granja::farmAt(idx).speciesId, r)) return;
    if (r.trAtk >= 200) return;
    r.trAtk++;
    if (!p->isEgg() && p->bornEpoch == r.bornEpoch) nose(r.bornEpoch);  // repetido por un corte: manda el compañero
    auto f = deben.find(r.bornEpoch);
    if (f != deben.end() && f->second.max < r.trAtk) f->second.max = r.trAtk;
    if (archivos::granja::farmPut(*p, r) && f != deben.end() && f->second.max == r.trAtk) f->second.min = r.trAtk;
  }
  void llega(int16_t dex) {  // intercambio: el del amigo (store, friend_play.ino)
    if (p->ownsSpecies(dex)) return;
    PetRec r = nuevo(dex);
    if (archivos::granja::farmPut(*p, r)) apunta(r);
  }
  void seVa(int idx) {  // intercambio: el mio (remove). Con un corte ya no se sabe
    PetRec r;
    int16_t dex = archivos::granja::farmAt(idx).speciesId;
    if (!archivos::granja::farmPeek(dex, r)) return;
    const auto antes = deben;
    deben.erase(r.bornEpoch);
    if (!archivos::granja::farmTake(*p, dex, r)) deben = antes;
  }
  void deLaCopia(int16_t dex) {  // el de una copia de antes: puede haber otro de su especie en la granja
    PetRec cur, r = nuevo(dex);
    p->exportRec(cur);
    PetRec f;
    if (!p->isEgg() && !(archivos::granja::farmPeek(cur.speciesId, f) && f.bornEpoch == cur.bornEpoch)) deben.erase(cur.bornEpoch);
    p->importRec(r);
    apunta(r);
  }

  void enciende() {
    mockSetMillis(0);
    blobRepair();
    p.reset(new Pet);
    p->begin();
    archivos::granja::farmLoad(*p);
  }

  // ---- lo que se tiene que cumplir ----
  static bool lee(const std::string &ruta, PetRec &r) {
    std::string b = mockSdBytes(ruta);
    if (b.size() != sizeof(r)) return false;
    memcpy((void *)&r, b.data(), sizeof(r));
    return true;
  }
  static std::string ruta(int16_t dex) {
    char s[24];
    snprintf(s, sizeof(s), "/farm/f%04d.bin", dex);
    return s;
  }
  std::string enAlgunSitio() {  // ahora mismo: de compañero o entero en la tarjeta
    std::set<uint32_t> hay;
    PetRec r;
    if (!p->isEgg()) hay.insert(p->bornEpoch);
    for (int16_t d : ESPECIES)
      if (lee(ruta(d), r)) hay.insert(r.bornEpoch);
    for (const char *s : { "/farm.tmp", "/farm.old" })
      if (lee(s, r)) hay.insert(r.bornEpoch);
    for (auto &d : deben)
      if (!hay.count(d.first)) return "no queda el " + std::to_string(d.first - HORA);
    return "";
  }
  std::string aLaVista() {  // recien encendida, sin fallos: el niño los ve a todos
    std::map<uint32_t, int> hay;
    std::map<uint32_t, std::set<int>> entrenado;  // con un corte al guardar al compañero, puede haber otro con su fecha
    if (!p->isEgg()) hay[p->bornEpoch]++;
    for (int i = 0; i < archivos::granja::farmCount(); i++) {
      const FarmEntry e = archivos::granja::farmAt(i);
      PetRec r;
      if (!p->inFarm(e.speciesId) || !archivos::granja::farmPeek(e.speciesId, r)) return "en la lista y no en la tarjeta";
      if (r.bornEpoch != e.bornEpoch) return "en la lista, otro";
      hay[r.bornEpoch]++;
      entrenado[r.bornEpoch].insert(r.trAtk);
    }
    for (auto &e : entrenado) {
      auto f = deben.find(e.first);
      if (f == deben.end()) continue;
      const auto cual = e.second.lower_bound(f->second.min);
      if (cual == e.second.end() || *cual > f->second.max) return "perdio su entrenamiento";
      if (e.second.size() == 1) f->second.min = f->second.max = *cual;
    }
    if (!p->isEgg()) nose(p->bornEpoch);  // si tambien esta en la granja, manda el compañero
    for (auto &d : deben)
      if (!hay[d.first]) return "ha desaparecido el " + std::to_string(d.first - HORA);
    if (limpio)
      for (auto &h : hay)
        if (h.second != (int)deben.count(h.first)) return "sobra el " + std::to_string(h.first - HORA);
    return "";
  }

  std::string paso(uint32_t x) {
    const int que = x % 11, n = archivos::granja::farmCount(), idx = n ? x / 11 % n : -1;
    const int16_t dex = ESPECIES[x / 11 % 6];
    x /= 11 * 60;
    bool fallo = que < 10 && falloSd(x);
    if (!fallo && que < 10 && x % 16 == 6) mockNvsCutAt(1 + x / 16 % 60), fallo = true;
    if (!fallo && que < 10 && x % 16 == 7) {
      size_t usado = 0;
      for (int16_t d : ESPECIES) usado += mockSdBytes(ruta(d)).size();
      mockSdRoom(usado + x / 16 % (2 * sizeof(PetRec) + 1)), fallo = true;
    }
    if (fallo) limpio = false;
    const uint32_t antes = p->isEgg() ? 0 : p->bornEpoch;
    const uint32_t elegido = idx >= 0 ? archivos::granja::farmAt(idx).bornEpoch : 0;
    const bool luz = corta([&] {
      switch (que) {
        case 0: case 1: case 2: if (idx >= 0) cambia(idx); break;
        case 3: case 4: llega(dex); break;
        case 5: if (idx >= 0) seVa(idx); break;
        case 6: recoge(); break;
        case 7: if (idx >= 0) fruta(idx); break;
        case 8: case 9: enciende(); break;  // con un fallo al arrancar se sigue jugando
        default: deLaCopia(dex);
      }
    });
    if (luz && que < 7) nose(antes), nose(elegido);  // el compañero, a medio guardar: eso es de Pet::save
    const bool seVe = luz || (que == 8 && !fallo);
    sinFallos();
    if (luz || (fallo && x % 16 == 4)) enciende();  // una tarjeta suelta no vuelve hasta encender otra vez
    std::string mal = seVe ? aLaVista() : "";
    return mal.empty() ? enAlgunSitio() : mal;
  }
};

static std::string juegaGranja(const FuzzSteps &pasos) {
  Granja g;
  int k = 0;
  for (uint32_t x : pasos) {
    std::string mal = g.paso(x);
    k++;
    if (!mal.empty()) return "paso " + std::to_string(k) + ": " + mal;
  }
  g.enciende();
  return g.aLaVista();
}

TEST(fuzz_files, en_la_granja_no_desaparece_nadie) { fuzz("granja", 1500, 14, juegaGranja); }

// lo que encontro, paso a paso
static const MockSdFault FALLOS[] = { SDF_CUT_BEFORE, SDF_CUT_AFTER, SDF_CUT_SHARED, SDF_FAIL, SDF_FAIL_DONE };

// en cada operacion de la tarjeta, cada fallo: prepara, y luego hace lo que se prueba
static void enCadaOperacion(const std::function<void(Granja &)> &prepara, const std::function<void(Granja &)> &hace) {
  for (MockSdFault f : FALLOS) {
    int n = 1;
    for (bool mas = true; mas; n++) {
      Granja g;
      prepara(g);
      g.limpio = false;
      mockSdFaultAt(n, f);
      corta([&] { hace(g); });
      mas = mockSdOps() >= n;
      sinFallos();
      std::string mal = g.enAlgunSitio();
      g.enciende();
      if (mal.empty()) mal = g.aLaVista();
      CHECK_MSG(mal.empty(), "operacion " + std::to_string(n) + ", fallo " + std::to_string(f) + ": " + mal);
      if (!mal.empty()) break;
    }
    CHECK_MSG(n > 3, "no se ha probado nada");
  }
}

// la tarjeta dice que bien y al cerrar no lo guarda: se borraba la ficha vieja, y el que entraba no estaba
TEST(fuzz_files, granja_lo_que_dice_guardado_se_puede_leer) {
  enCadaOperacion([](Granja &) {}, [](Granja &g) { g.llega(25); });
  enCadaOperacion([](Granja &g) { g.llega(25); }, [](Granja &g) { g.fruta(0); });
  enCadaOperacion([](Granja &g) { g.llega(25); }, [](Granja &g) { g.cambia(0); });
}

// el compañero y el de la granja, de la misma especie (vuelve una copia de antes): el que sale solo estaba en su ficha,
// y ahi se escribe el que entra
static void dosIguales(Granja &g) { g.llega(25); g.deLaCopia(25); }
TEST(fuzz_files, granja_cambiar_dos_de_la_misma_especie_no_pierde_al_que_sale) {
  enCadaOperacion(dosIguales, [](Granja &g) { g.cambia(0); });
}
TEST(fuzz_files, granja_un_corte_al_guardar_al_que_sale_tampoco_lo_pierde) {
  int cortes = 0;
  for (int n = 1; n; n++) {
    Granja g;
    dosIguales(g);
    mockNvsCutAt(n);
    const bool luz = corta([&] { g.cambia(0); });
    sinFallos();
    g.enciende();
    g.limpio = true;  // ni falta ni sobra
    CHECK_EQ(g.aLaVista(), std::string());
    PetRec c, f;  // y los dos enteros: ninguno es mezcla
    g.p->exportRec(c);
    CHECK(archivos::granja::farmPeek(25, f));
    for (const PetRec &r : { c, f }) {
      const unsigned s = r.bornEpoch - HORA;
      char nombre[12];
      snprintf(nombre, sizeof(nombre), "n%u", s);
      CHECK(r.geneAtk == 90 + s % 21 && r.trDef == s % 50 && r.trSpe == s % 50 && r.bond == s % 99 && r.nature == s % NAT_COUNT && r.shiny == s % 2);
      CHECK_EQ(std::string(r.nick), std::string(nombre));
    }
    if (!luz) break;
    cortes++;
  }
  CHECK(cortes > 1);
}

// el corte, justo con el hueco: el de antes en la granja y el que entra solo en /farm.old
static std::unique_ptr<Granja> aMediasDeCambiar(bool hueco) {  // o aun sin el hueco
  for (int n = 1;; n++) {
    std::unique_ptr<Granja> g(new Granja);
    dosIguales(*g);
    g->p->setClock(HORA + 10 * 86400);
    mockNvsCutAt(n);
    if (!corta([&] { g->cambia(0); })) return nullptr;
    if (!hueco) return g;  // la primera escritura es la del hueco
    sinFallos();
    Preferences q;
    q.begin("tamapoke", true);
    if (q.getUChar("vac", 0)) return g;
  }
}
TEST(fuzz_files, granja_un_cambio_a_medias_espera_si_no_se_sabe_quien_es_el_companero) {
  static const char *const K[] = { "tamapoke", "dexn", "born", "vac", "gatk", "nick" };
  for (int x = 0; x < 12; x++) {
    const char *k = K[x / 2];
    const std::unique_ptr<Granja> hecha = aMediasDeCambiar(x % 2);
    CHECK(hecha != nullptr);
    if (!hecha) return;
    Granja &g = *hecha;
    PetRec o;
    CHECK(Granja::lee("/farm.old", o));
    mockNvsFail(k, 100000);
    g.enciende();
    sinFallos();
    g.enciende();
    g.limpio = true;
    CHECK_EQ(g.aLaVista(), std::string());
    CHECK(!g.p->isEgg() && (g.p->bornEpoch == o.bornEpoch) == x % 2);
    CHECK(x % 2 == 0 || g.p->ageMinutes > 5000);  // y con lo que crecio alli
  }
}
// si no se pudo guardar al que entra, /farm.old es lo unico que queda de el
TEST(fuzz_files, granja_sin_guardar_al_que_entra_no_se_borra_lo_unico_que_queda) {
  Granja g;
  dosIguales(g);
  mockNvsFail("+gatk", 100000);
  g.cambia(0);
  CHECK(!g.p->guardado());
  PetRec o, x;
  g.p->exportRec(x);
  archivos::granja::farmTake(*g.p, 1, o);
  archivos::granja::farmPut(*g.p, g.nuevo(1));
  CHECK(Granja::lee("/farm.old", o) && o.bornEpoch == x.bornEpoch);
}
// y si luego se va, no parece un cambio a medias
TEST(fuzz_files, granja_el_que_entro_y_se_solto_no_vuelve) {
  Granja g;
  dosIguales(g);
  g.cambia(0);
  const uint32_t quien = g.p->bornEpoch;
  g.p->release();
  mockAdvanceMillis(CEREMONY_MS + 10);
  g.p->update(millis());
  CHECK(g.p->vacant);
  g.enciende();
  CHECK(g.p->bornEpoch != quien || g.p->isEgg());
  CHECK_EQ(archivos::granja::farmCount(), 1);
}

// tras ese cambio no queda nada suelto que reviva a nadie
TEST(fuzz_files, granja_el_que_se_va_despues_de_un_cambio_no_vuelve) {
  Granja g;
  dosIguales(g);
  g.cambia(0);
  g.seVa(0);
  g.recoge();
  g.seVa(0);
  g.enciende();
  CHECK_EQ(g.aLaVista(), std::string());
  CHECK_EQ(archivos::granja::farmCount(), 0);
}

// si el que entra no se llega a guardar, su ficha no se toca: al apagar no lo perderia nadie
TEST(fuzz_files, granja_sin_poder_guardar_al_que_entra_no_se_borra_su_ficha) {
  for (int solo = 0; solo < 2; solo++) {
    Granja g;
    g.llega(25);
    if (solo) g.p->vacant = true;
    const uint32_t quien = archivos::granja::farmAt(0).bornEpoch;
    mockNvsFail("+dexn", 100000);
    g.cambia(0);
    sinFallos();
    mockNvsFail("", 0);
    CHECK(!g.p->guardado());
    g.enciende();
    PetRec r;
    CHECK(archivos::granja::farmPeek(25, r) && r.bornEpoch == quien);
  }
}

static std::string ficha(const PetRec &r) { return std::string((const char *)&r, sizeof(r)); }

// lo unico que queda de uno es /farm.tmp (un corte), y al encender no se deja leer: se borraba
TEST(fuzz_files, granja_el_temporal_que_no_se_lee_no_se_borra) {
  for (int veces : { 1, 2, 3, 8, 100000 })
    for (int n = 1; n <= 12; n++)
      for (int luego = 0; luego < 2; luego++) {  // y, sin apagar, llega otro: tampoco se pisa
        Granja g;
        PetRec r = g.nuevo(25);
        mockSdPut("/farm.tmp", ficha(r));
        g.apunta(r);
        g.limpio = false;
        mockSdFaultAt(n, SDF_FAIL, veces);
        g.enciende();
        sinFallos();
        if (luego) g.llega(7);
        std::string mal = g.enAlgunSitio();
        g.enciende();
        if (mal.empty()) mal = g.aLaVista();
        CHECK_MSG(mal.empty(), std::to_string(n) + " x" + std::to_string(veces) + ": " + mal);
      }
}

// un temporal que no se leera nunca no deja la granja sin poder guardar
TEST(fuzz_files, granja_un_temporal_roto_no_la_bloquea) {
  Granja g;
  mockSdPut("/farm.tmp", archivos::File::roto = ficha(g.nuevo(25)));
  int van = 0;
  while (!g.p->inFarm(7) && ++van < 20) g.llega(7);
  CHECK(van < 6);
  mockSdPut("/farm.tmp", "a medias");  // cortado al escribirlo: ese sobra a la primera
  g.llega(133);
  CHECK(g.p->inFarm(133));
}

// una ficha que al encender no se deja leer: ese dia no se le ve, y el siguiente de su especie la pisaba
TEST(fuzz_files, granja_al_que_no_se_vio_al_encender_no_se_le_pisa) {
  for (int veces : { 1, 2, 8 })
    for (int n = 1; n <= 40; n++) {
      Granja g;
      for (int16_t d : { 1, 7, 25 }) g.llega(d);
      g.limpio = false;
      mockSdFaultAt(n, SDF_FAIL, veces);
      g.enciende();
      sinFallos();
      if (veces == 1) CHECK_MSG(archivos::granja::farmCount() >= 2, "un fallo esconde a mas de uno");
      for (int16_t d : { 1, 7, 25 }) g.llega(d);
      std::string mal = g.enAlgunSitio();
      g.enciende();
      if (mal.empty()) mal = g.aLaVista();
      CHECK_MSG(mal.empty(), std::to_string(n) + " x" + std::to_string(veces) + ": " + mal);
    }
}

// ---------- la copia ----------

typedef std::map<std::string, std::string> Nvs;  // "espacio/clave": lo que hay
static const char *const ESPACIOS[] = { "tamapoke", "chess", "fest", "link", "mail" };
struct Clave { const char *ns, *k; size_t n; };
static const Clave CLAVES[] = {
  { "tamapoke", "init", 1 }, { "tamapoke", "full", 1 }, { "tamapoke", "pts", 4 }, { "tamapoke", "dexn", 2 },
  { "tamapoke", "bag", 60 }, { "tamapoke", "born", 4 }, { "tamapoke", "nick", 8 }, { "tamapoke", "dexreg", 129 },
  { "tamapoke", "nest", 60 }, { "chess", "elo", 4 }, { "fest", "dia", 2 }, { "link", "pid", 8 }, { "link", "f0", 40 },
  { "link", "f1", 40 }, { "mail", "box", 23 }, { "mail", "cur", 4 }, { "mail", "seen", 132 }, { "mail", "in", 320 },
  { "mail", "inN", 1 }, { "mail", "out", 512 }, { "mail", "gk", 1 }, { "mail", "gst", 200 }, { "mail", "b0123", 150 },
};
static const std::set<std::string> SE_QUEDAN = { "mail/cur", "mail/seen", "mail/in", "mail/inN", "mail/out", "mail/gk", "mail/gst" };

static void pon(const Clave &c, uint8_t v) {
  Preferences p;
  p.begin(c.ns);
  std::string s(c.n, (char)(1 + v % 255));
  if (archivos::tipo(c.k, c.n) == NVS_TYPE_STR) s.back() = 0;
  p.putBytes(c.k, s.data(), s.size());
}
static Nvs foto() {
  Nvs m;
  nvs_iterator_t it = nullptr;
  for (esp_err_t e = nvs_entry_find("nvs", nullptr, NVS_TYPE_ANY, &it); e == ESP_OK; e = nvs_entry_next(&it)) {
    nvs_entry_info_t i;
    nvs_entry_info(it, &i);
    m[std::string(i.namespace_name) + "/" + i.key] = archivos::crudo(i.namespace_name, i.key);
  }
  return m;
}
// lo que hay en un fichero de copia. false: no esta entero
static bool abreCopia(const std::string &ruta, Nvs &m) {
  const std::string b = mockSdBytes(ruta);
  m.clear();
  if (b.size() < 11 || b.compare(0, 5, "TPBK\1")) return false;
  size_t i = 11, n = (uint8_t)b[9] | (uint8_t)b[10] << 8;
  if (!n) return false;
  while (n--) {
    if (i + 3 > b.size() || (uint8_t)b[i] > 4) return false;
    const size_t kl = (uint8_t)b[i + 2];
    if (i + 5 + kl > b.size()) return false;
    const size_t len = (uint8_t)b[i + 3 + kl] | (uint8_t)b[i + 4 + kl] << 8;
    if (i + 5 + kl + len > b.size()) return false;
    m[std::string(ESPACIOS[(uint8_t)b[i]]) + "/" + b.substr(i + 3, kl)] = b.substr(i + 5 + kl, len);
    i += 5 + kl + len;
  }
  return i == b.size();
}
static bool laCopia(Nvs &m) { return abreCopia(mockSdHas("/backup.bin") ? "/backup.bin" : "/backup.tmp", m); }

static std::string distinta(const Nvs &a, const Nvs &b) {  // la primera clave que no es igual
  for (const Nvs *m : { &a, &b })
    for (auto &k : *m)
      if (!a.count(k.first) || !b.count(k.first) || a.at(k.first) != b.at(k.first)) return k.first;
  return "";
}

struct Copia {
  uint8_t v = 0;
  bool hay = false;
  Nvs copia;  // la que hay

  Copia() {
    limpia();
    for (auto &c : CLAVES) pon(c, ++v);
    Preferences w;  // lo de otros espacios no se toca
    w.begin("wifi");
    w.putString("ssid", "casa");
  }

  std::string guarda(uint32_t x) {
    const Nvs ahora = foto(), vieja = copia;
    const Clave &c = CLAVES[x / 16 % 23];
    bool sd = falloSd(x), terco = false;
    std::string cual;
    switch (sd ? 0 : x % 16) {
      case 6: case 7: noLee = c.k, noLeeN = 1 + x / 512 % 2, cual = c.k; break;           // un momento
      case 8: case 9: noLee = c.k, noLeeN = 1000000, cual = c.k, terco = true; break;     // nunca
      case 10: mockNvsFail("nvs_entry_find", 1); break;
      case 11: mockNvsFail("nvs_entry_next", 1); break;
      case 12: mockNvsFail(c.ns, 1); break;
      default: break;
    }
    bool ok = false;
    const bool luz = corta([&] { ok = archivos::copia::backupSave(HORA + v); });
    if (!luz && archivos::cerrojo) return "el cerrojo del correo se queda cogido";
    sinFallos();
    if (terco && !ok) return "no se puede guardar por una clave que no se lee";
    Nvs m;
    const bool entera = laCopia(m);
    if (!entera) return ok ? "dice que la copia esta guardada, y no" : hay ? "no queda ninguna copia entera" : "";
    if (hay && !ok && m == vieja) return "";
    for (auto &k : ahora) {
      if (k.first.compare(0, 5, "wifi/") == 0) continue;
      if (m.count(k.first) && m[k.first] == k.second) continue;
      if (k.first != std::string(c.ns) + "/" + cual) return "a la copia le falta " + k.first;
      auto a = vieja.find(k.first);
      if (a != vieja.end() ? !m.count(k.first) || m[k.first] != a->second : m.count(k.first) > 0) return "la copia pierde " + k.first;
    }
    for (auto &k : m)
      if (!ahora.count(k.first)) return "a la copia le sobra " + k.first;
    copia = m;
    hay = true;
    return "";
  }

  std::string restaura(uint32_t x) {
    const Nvs antes = foto();
    const Clave &c = CLAVES[x / 16 % 23];
    if (!falloSd(x)) switch (x % 16) {
      case 6: case 7: case 8: mockNvsCutAt(1 + x / 16 % 40); break;
      case 9: case 10: mockNvsCap(mockNvsUsed() + 6 + x / 16 % 16); break;  // casi llena
      case 11: noLee = c.k, noLeeN = 1 + x / 512 % 2; break;
      case 12: mockNvsFail(c.ns, 1); break;
      case 13: mockPsFailAt(1 + x / 16 % 5); break;
      case 14: mockNvsFail("nvs_entry_find", 1); break;
      default: break;
    }
    bool ok = false;
    const bool luz = corta([&] { ok = archivos::copia::backupRestore(); });
    if (!luz && archivos::cerrojo) return "el cerrojo del correo se queda cogido";
    sinFallos();
    bool sigue = false;
    if (luz) {  // al arrancar, lo que quedo a medias se acaba
      blobRepair();
      sigue = archivos::copia::backupResume();
    }
    Nvs meta = copia, m = foto();
    const bool mismo = antes.count("mail/box") && copia.count("mail/box") && antes.at("mail/box") == copia["mail/box"];
    if (mismo) {
      for (auto &k : SE_QUEDAN) {
        meta.erase(k);
        if (antes.count(k)) meta[k] = antes.at(k);
      }
    }
    meta["wifi/ssid"] = antes.at("wifi/ssid");
    if (ok && !hay) return "restaura sin copia";
    if (ok) return m == meta ? "" : "restaurada, pero no es lo de la copia: " + distinta(m, meta);
    if (!luz) return m == antes ? "" : "no se pudo restaurar, y ha cambiado " + distinta(m, antes);
    if (sigue) return m == meta ? "" : "acabada al arrancar, pero no es lo de la copia: " + distinta(m, meta);
    // el corte fue antes de empezar, o ya con todo puesto
    return m == antes || m == meta ? "" : "un corte al restaurar deja una mezcla: " + distinta(m, antes);
  }

  std::string paso(uint32_t x) {
    const uint32_t y = x / 8;
    switch (x % 8) {
      case 0: case 1: case 2:  // se juega
        for (int i = 0; i < 23; i++)
          if (y >> i & 1 && strcmp(CLAVES[i].k, "box")) pon(CLAVES[i], ++v);
        return "";
      case 3: {  // un amigo menos, o cambia el buzon
        const Clave &c = CLAVES[y % 4 == 0 ? 13 : y % 4 == 1 ? 22 : 14];
        Preferences p;
        p.begin(c.ns);
        if (y % 4 < 2) p.remove(c.k);
        else if (y % 4 == 2) pon(c, ++v);
        return "";
      }
      case 4: case 5: return guarda(y);
      default: return restaura(y);
    }
  }
};

static std::string juegaCopia(const FuzzSteps &pasos) {
  Copia c;
  int k = 0;
  for (uint32_t x : pasos) {
    std::string mal = c.paso(x);
    k++;
    if (!mal.empty()) return "paso " + std::to_string(k) + ": " + mal;
  }
  Nvs m;
  uint32_t hora;
  if (c.hay && (!archivos::copia::backupInfo(hora) || !abreCopia("/backup.bin", m) || m != c.copia)) return "la copia no se deja abrir";
  return "";
}

TEST(fuzz_files, la_copia_entera_y_restaurar_sin_perder_nada) { fuzz("copia", 1500, 12, juegaCopia); }

// lo que encontro, paso a paso
static void juega(Copia &c) {
  for (auto &k : CLAVES)
    if (strcmp(k.k, "box")) pon(k, ++c.v);
}
static bool estaEn(Nvs &m, const Clave &k, const std::string &v) {
  const std::string q = std::string(k.ns) + "/" + k.k;
  return m.count(q) && m[q] == v;
}

// antes: la copia salia sin ella, y era la unica
TEST(fuzz_files, copia_lo_que_no_se_lee_no_falta) {
  for (auto &k : CLAVES) {
    Copia c;
    Nvs m;
    CHECK(archivos::copia::backupSave(HORA));
    juega(c);
    const std::string buena = archivos::crudo(k.ns, k.k);
    noLee = k.k, noLeeN = 1;  // un momento: sale la de ahora
    CHECK(archivos::copia::backupSave(HORA + 1));
    CHECK_MSG(laCopia(m) && estaEn(m, k, buena), k.k);
    juega(c);
    noLee = k.k, noLeeN = 1000000;  // nunca: lo demas se guarda, y de ella queda la de la copia anterior
    CHECK(archivos::copia::backupSave(HORA + 2));
    CHECK_MSG(laCopia(m) && estaEn(m, k, buena), k.k);
    noLeeN = 0;
    for (auto &o : CLAVES)
      if (o.k != k.k) CHECK_MSG(estaEn(m, o, archivos::crudo(o.ns, o.k)), o.k);
  }
}

// sin memoria para abrir o recorrer un espacio: la copia salia sin el, y era la unica
TEST(fuzz_files, copia_un_espacio_que_no_se_abre_no_falta) {
  for (const char *que : { "tamapoke", "chess", "fest", "link", "mail", "nvs_entry_find", "nvs_entry_next" }) {
    Copia c;
    CHECK(archivos::copia::backupSave(HORA));
    mockNvsFail(que, 1);
    archivos::copia::backupSave(HORA + 1);
    CHECK_MSG(!archivos::cerrojo, que);
    sinFallos();
    Nvs m;
    CHECK_MSG(laCopia(m), que);
    CHECK_EQ(distinta(m, foto()), std::string("wifi/ssid"));
  }
}

// la tarjeta dice que bien y al cerrar no lo guarda, o falla cualquier otra cosa: siempre queda una entera
TEST(fuzz_files, copia_solo_una_entera_quita_la_de_antes) {
  for (MockSdFault f : { SDF_CUT_BEFORE, SDF_CUT_AFTER, SDF_FAIL, SDF_FAIL_DONE }) {
    int n = 1;
    for (bool mas = true; mas; n++) {
      Copia c;
      CHECK(archivos::copia::backupSave(HORA));
      juega(c);
      bool ok = false;
      mockSdFaultAt(n, f);
      corta([&] { ok = archivos::copia::backupSave(HORA + 1); });
      mas = mockSdOps() >= n;
      sinFallos();
      Nvs m;
      uint32_t hora = 0;
      const bool bien = laCopia(m) && (!ok || distinta(m, foto()) == "wifi/ssid") && archivos::copia::backupInfo(hora);
      CHECK_MSG(bien, "operacion " + std::to_string(n) + ", fallo " + std::to_string(f));
      if (!bien) break;
    }
    CHECK_MSG(n > 50, "no se ha probado nada");
  }
}

// un corte la dejo solo en /backup.tmp y ahora no se puede leer o cambiar de nombre: se borraba para escribir la siguiente
TEST(fuzz_files, copia_la_que_solo_esta_en_el_temporal_no_se_borra) {
  for (int veces : { 1, 2, 3, 100000 })
    for (int n = 1; n <= 12; n++) {
      Copia c;
      CHECK(archivos::copia::backupSave(HORA));
      mockSdPut("/backup.tmp", mockSdBytes("/backup.bin"));
      SD_MMC.remove("/backup.bin");
      mockSdRoom(mockSdBytes("/backup.tmp").size() - 50);  // la siguiente no cabe
      mockSdFaultAt(n, SDF_FAIL, veces);
      archivos::copia::backupSave(HORA + 1);
      sinFallos();
      uint32_t hora = 0;
      CHECK_MSG(archivos::copia::backupInfo(hora), std::to_string(n) + " x" + std::to_string(veces));
    }
}
// y si no se leera nunca, no deja sin copias
TEST(fuzz_files, copia_un_temporal_roto_no_la_bloquea) {
  Copia c;
  mockSdPut("/backup.tmp", "TPBK");  // a medias: ese sobra a la primera
  CHECK(archivos::copia::backupSave(HORA));
  mockSdPut("/backup.tmp", archivos::File::roto = mockSdBytes("/backup.bin"));
  SD_MMC.remove("/backup.bin");
  int van = 0;
  while (!archivos::copia::backupSave(HORA + 1) && ++van < 20) {}
  CHECK(van < 6);
}

// un corte al restaurar, en cada escritura: cada cosa, la de antes o la de la copia, y el correo de ahora entero
TEST(fuzz_files, restaurar_con_un_corte_no_deja_nada_vacio) {
  int cortes = 0;
  for (int n = 1; n; n++) {
    Copia c;
    CHECK(archivos::copia::backupSave(HORA));
    juega(c);
    const Nvs antes = foto();
    Nvs copia;
    laCopia(copia);
    mockNvsCutAt(n);
    const bool luz = corta([] { CHECK(archivos::copia::backupRestore()); });
    sinFallos();
    blobRepair();
    Nvs m = foto();
    std::string mal;
    for (auto &k : antes) {
      const bool igual = m.count(k.first) && m[k.first] == k.second;
      const bool nueva = !SE_QUEDAN.count(k.first) && m.count(k.first) && m[k.first] == copia[k.first];
      if (!igual && !nueva) mal += k.first + " ";
    }
    CHECK_MSG(mal.empty(), "corte " + std::to_string(n) + ": " + mal);
    if (!luz || !mal.empty()) break;
    cortes++;
  }
  CHECK(cortes > 15);
}

// y al volver la luz se acaba sola: nunca se queda jugando con una mezcla (la copia del dia la guardaba encima de la buena)
TEST(fuzz_files, restaurar_con_un_corte_se_acaba_al_arrancar) {
  Nvs entera;
  int seguidas = 0, sinEmpezar = 0;
  for (int n = 0; n < 200; n++) {  // 0: sin corte, para saber como tiene que quedar
    Copia c;
    CHECK(archivos::copia::backupSave(HORA));
    juega(c);
    const Nvs antes = foto();
    mockNvsCutAt(n);
    const bool luz = corta([] { CHECK(archivos::copia::backupRestore()); });
    sinFallos();
    if (!n) entera = foto();
    if (!luz) {
      if (n && !distinta(entera, foto()).empty()) break;
      CHECK(!archivos::copia::backupResume() && !archivos::copia::backupPending());  // entera: no hay nada pendiente
      if (n) break;
      continue;
    }
    // arranca, y se va otra vez a mitad de la segunda
    blobRepair();
    mockNvsCutAt(1 + n % 7);
    corta([] { archivos::copia::backupResume(); });
    sinFallos();
    blobRepair();
    const bool sigue = archivos::copia::backupResume();
    if (sigue) seguidas++;
    else sinEmpezar++;
    const Nvs m = foto();
    CHECK_MSG(distinta(sigue ? entera : m, m).empty() && (sigue || distinta(entera, m).empty() || distinta(antes, m).empty()),
              "corte " + std::to_string(n) + ": " + distinta(entera, m));
    CHECK(!archivos::copia::backupResume() && !archivos::copia::backupPending());
  }
  CHECK(seguidas > 15 && sinEmpezar < 10);
}

static bool aMediasRestaurando(Copia &c) {  // un corte a mitad de restaurar, y vuelve la luz
  CHECK(archivos::copia::backupSave(HORA));
  juega(c);
  mockNvsCutAt(12);
  const bool luz = corta([] { archivos::copia::backupRestore(); });
  sinFallos();
  blobRepair();
  return luz;
}

// al arrancar no se pudo acabar (la tarjeta no iba) y se siguio jugando: lo jugado no se borra dias despues, y la
// copia buena sigue ahi hasta que se guarde a mano
TEST(fuzz_files, restaurar_a_medias_no_borra_lo_que_se_jugo_despues) {
  for (int fallo = 0; fallo < 3; fallo++) {
    Copia c;
    CHECK(aMediasRestaurando(c));
    const std::string buena = mockSdBytes("/backup.bin");
    if (fallo == 0) archivos::sdReady = false;
    if (fallo == 1) noLee = "box", noLeeN = 1000000;
    if (fallo == 2) mockPsFailAt(1);
    CHECK_MSG(!archivos::copia::backupResume(), std::to_string(fallo));
    archivos::sdReady = true;
    sinFallos();
    CHECK(archivos::copia::backupPending());
    juega(c);
    const Nvs jugado = foto();
    for (int i = 0; i < 4; i++) {
      CHECK(!archivos::copia::backupResume() && archivos::copia::backupPending());
      CHECK_MSG(foto() == jugado, distinta(foto(), jugado));
    }
    CHECK(mockSdBytes("/backup.bin") == buena);
    CHECK(archivos::copia::backupSave(HORA + 1));  // a mano: vale lo de ahora, y la buena se aparta
    CHECK(mockSdBytes("/backup.old") == buena && mockSdBytes("/backup.bin") != buena);
    CHECK(!archivos::copia::backupPending() && !archivos::copia::backupResume());
  }
}

// un corte tras otro: tres intentos, y deja de probar (y de reiniciar)
TEST(fuzz_files, restaurar_a_medias_no_se_intenta_sin_fin) {
  Copia c;
  CHECK(aMediasRestaurando(c));
  for (int i = 0; i < 3; i++) {
    mockNvsCutAt(6);
    CHECK(corta([] { archivos::copia::backupResume(); }));
    sinFallos();
    blobRepair();
  }
  const int antes = mockNvsWrites();
  CHECK(!archivos::copia::backupResume() && archivos::copia::backupPending());
  CHECK_EQ(mockNvsWrites(), antes);
  CHECK(archivos::copia::backupRestore());  // a mano, si
  CHECK(!archivos::copia::backupPending());
}

// no cabe lo de la copia: lo de ahora sigue igual, tambien los amigos, el ajedrez y el correo
TEST(fuzz_files, restaurar_sin_sitio_no_cambia_nada) {
  int fallidas = 0;
  for (int libres = 0; libres < 60; libres++) {
    Copia c;
    CHECK(archivos::copia::backupSave(HORA));
    juega(c);
    Preferences p;  // lo que pide sitio
    p.begin("link");
    p.remove("f0"), p.remove("f1");
    p.begin("mail");
    p.remove("b0123");
    const Nvs antes = foto();
    mockNvsCap(mockNvsUsed() + libres);
    const bool ok = archivos::copia::backupRestore();
    sinFallos();
    fallidas += !ok;
    if (!ok) CHECK_MSG(foto() == antes, std::to_string(libres) + " libres: " + distinta(antes, foto()));
  }
  CHECK(fallidas > 3 && fallidas < 60);
}

// si el nombre del buzon no se lee, no se sabe si es el mismo: volvian las cartas ya abiertas (y sus regalos)
TEST(fuzz_files, restaurar_sin_leer_el_buzon_no_trae_el_correo_de_antes) {
  for (int veces : { 1, 1000000 }) {
    Copia c;
    CHECK(archivos::copia::backupSave(HORA));
    juega(c);
    const Nvs antes = foto();
    noLee = "box", noLeeN = veces;
    const bool ok = archivos::copia::backupRestore();
    sinFallos();
    CHECK(ok == (veces == 1));
    Nvs m = foto();
    if (!ok) CHECK_EQ(distinta(antes, m), std::string());
    for (auto &k : SE_QUEDAN) CHECK_MSG(m[k] == antes.at(k), k);
  }
}

// ---------- el album y las fotos ----------

static std::string juegaAlbum(const FuzzSteps &pasos) {
  limpia();
  std::vector<uint32_t> paginas, fotos;  // las que ya se vieron guardadas
  uint32_t serie = 0;
  for (uint32_t x : pasos) {
    falloSd(x / 2);
    if (x / 2 % 16 == 6) mockSdRoom((paginas.size() * sizeof(MemRec) + fotos.size() * sizeof(FriendPhoto)) + x / 32 % 60);
    MemRec r = {};
    r.ver = MEM_REC_VER, r.endType = CER_COLLECT, r.speciesId = 25, r.bornEpoch = HORA + ++serie;
    FriendPhoto f = {};
    f.ver = PHOTO_VER, f.epoch = HORA + serie;
    const char *const ruta = x % 2 ? "/memoir.bin" : "/friends.bin";
    const std::string antes = mockSdBytes(ruta);
    corta([&] { x % 2 ? (void)archivos::album::memoirAdd(r) : (void)archivos::album::photoAdd(f); });
    sinFallos();
    if (mockSdBytes(ruta).size() < antes.size()) mockSdPut(ruta, antes);  // la de mentira pierde tambien lo de antes; la FAT no
    std::vector<uint32_t> p, q;
    for (int i = archivos::album::memoirCount(); i--;)
      if (archivos::album::memoirGet(i, r)) p.push_back(r.bornEpoch);
    for (int i = archivos::album::photoCount(); i--;)
      if (archivos::album::photoGet(i, f)) q.push_back(f.epoch);
    for (auto *a : { &paginas, &fotos }) {
      const std::vector<uint32_t> &b = a == &paginas ? p : q;
      const std::set<uint32_t> hay(b.begin(), b.end());
      for (uint32_t s : *a)
        if (!hay.count(s)) return "se ha perdido la " + std::to_string(s - HORA);
    }
    // la de ahora, sin fallos, se tiene que ver
    if (x / 2 % 16 > 6 && !std::set<uint32_t>(x % 2 ? p.begin() : q.begin(), x % 2 ? p.end() : q.end()).count(HORA + serie))
      return "no se ve la nueva, " + std::to_string(serie);
    auto &a = x % 2 ? paginas : fotos;
    for (uint32_t s : x % 2 ? p : q)
      if (s == HORA + serie) a.push_back(s);
  }
  return "";
}

TEST(fuzz_files, el_album_y_las_fotos_no_se_estropean) { fuzz("album", 1500, 12, juegaAlbum); }

// una pagina a medias (tarjeta llena) corria las siguientes, y ya no se veia ninguna
template <class T, class A, class C, class L> static void aMedias(const char *ruta, T r, size_t clave, A pon, C cuantas, L lee) {
  auto sello = [&](T &x) -> uint32_t & { return *(uint32_t *)((char *)&x + clave); };
  for (size_t sobran = 0; sobran < sizeof(T); sobran++) {
    limpia();
    T q;
    sello(r) = 1;
    const std::string una((const char *)&r, sizeof(r));
    mockSdPut(ruta, una + una.substr(0, sobran));
    for (uint32_t k : { 2, 3 }) {
      sello(r) = k;
      CHECK(pon(r));
      CHECK_MSG(lee(0, q) && sello(q) == k, std::to_string(sobran));
    }
    CHECK_EQ(cuantas(), sobran ? 4 : 3);
    CHECK(lee(cuantas() - 1, q) && sello(q) == 1);
    CHECK_MSG(lee(cuantas() - 2, q), "un hueco en la lista corta la pagina: " + std::to_string(sobran));
  }
}
TEST(fuzz_files, album_una_pagina_a_medias_no_estropea_las_de_despues) {
  MemRec m = {};
  m.ver = MEM_REC_VER, m.speciesId = 25;
  aMedias("/memoir.bin", m, offsetof(MemRec, bornEpoch), archivos::album::memoirAdd, archivos::album::memoirCount, archivos::album::memoirGet);
  FriendPhoto f = {};
  f.ver = PHOTO_VER;
  aMedias("/friends.bin", f, offsetof(FriendPhoto, epoch), archivos::album::photoAdd, archivos::album::photoCount, archivos::album::photoGet);
}
