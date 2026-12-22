// blobsafe: un corte de luz al guardar no borra la mochila, el nido, la pokedex... (criterios M)
#include "framework.h"
#include <filesystem>
#include <fstream>
#include <vector>
#include "shim/Arduino.h"
#include "../blobsafe.h"
#include "../mailbox.h"
#include "../pet.h"
#include "../dex.h"

static std::string leeBloque(const char *ns, const char *k) {
  Preferences p;
  p.begin(ns, true);
  char b[64];
  return std::string(b, p.getBytes(k, b, sizeof(b)));
}

TEST(blobsafe, un_corte_en_cualquier_escritura_deja_lo_viejo_o_lo_nuevo) {
  for (int seguro = 0; seguro < 2; seguro++) {
    int perdidos = 0, cortes = 0;
    for (int corte = 1; corte <= 4; corte++)
      for (int otro = 0; otro <= 3; otro++) {  // y otro corte mientras se recupera
        mockNvsReset();
        mockNvsCutAt(0);
        Preferences p;
        p.begin("tamapoke");
        p.putBytes("bag", "viejo", 5);
        mockNvsCutAt(corte);
        try {
          if (seguro) blobPut(p, "bag", "nuevo", 5);
          else p.putBytes("bag", "nuevo", 5);
          continue;  // no habia tantas escrituras
        } catch (MockCut &) { cortes++; }
        mockNvsCutAt(otro);
        try { blobRepair(); } catch (MockCut &) {}
        mockNvsCutAt(0);
        blobRepair();
        std::string hay = leeBloque("tamapoke", "bag");
        if (hay.empty()) perdidos++;
        else CHECK(hay == "viejo" || hay == "nuevo");
        CHECK_EQ(mockNvsKeyCount("tamapoke"), hay.empty() ? 0u : 1u);  // sin copias olvidadas
      }
    CHECK_EQ(cortes, seguro ? 16 : 4);
    if (seguro) CHECK_EQ(perdidos, 0);
    else CHECK(perdidos > 0);  // asi se perdia: si no, este test no prueba nada
  }
}

TEST(blobsafe, sin_cambios_no_escribe_y_no_deja_copia) {
  mockNvsReset();
  mockNvsCutAt(0);
  Preferences p;
  p.begin("mail");
  CHECK_EQ(blobPut(p, "in", "abc", 3), 3u);
  CHECK_EQ(mockNvsKeyCount("mail"), 1u);
  mockNvsCutAt(0);
  CHECK_EQ(blobPut(p, "in", "abc", 3), 3u);
  CHECK_EQ(mockNvsWrites(), 0);
}

// vuelta al programa de antes y otra vez a este: la copia que quedo no pisa lo que se guardo despues (M5)
TEST(blobsafe, una_copia_olvidada_no_pisa_lo_que_hay) {
  mockNvsReset();
  mockNvsCutAt(0);
  Preferences p;
  p.begin("tamapoke");
  p.putBytes("~bag", "del corte", 9);
  p.putBytes("bag", "de luego", 8);
  p.putBytes("~nest", "un huevo", 8);
  blobRepair();
  CHECK(leeBloque("tamapoke", "bag") == "de luego");
  CHECK(leeBloque("tamapoke", "nest") == "un huevo");  // sin la suya: vale la copia
  CHECK_EQ(mockNvsKeyCount("tamapoke"), 2u);
}

// no cabe: se dice, sigue lo que habia y no queda media copia
TEST(blobsafe, si_no_cabe_sigue_lo_que_habia) {
  mockNvsReset();
  mockNvsCutAt(0);
  Preferences p;
  p.begin("mail");
  p.putBytes("out", "viejo", 5);
  mockNvsFull(true);
  size_t r = blobPut(p, "out", "nuevo", 5), corto = blobPut(p, "out", "nue", 3);
  mockNvsFull(false);
  CHECK_EQ(r + corto, 0u);
  CHECK(leeBloque("mail", "out") == "viejo");
  CHECK_EQ(mockNvsKeyCount("mail"), 1u);
  // y uno mas corto tambien pasa por la copia
  for (int corte = 1; corte <= 4; corte++) {
    mockNvsReset();
    mockNvsCutAt(0);
    p.putBytes("out", "viejo", 5);
    mockNvsCutAt(corte);
    try { blobPut(p, "out", "nue", 3); } catch (MockCut &) {}
    mockNvsCutAt(0);
    blobRepair();
    std::string hay = leeBloque("mail", "out");
    CHECK(hay == "viejo" || hay == "nue");
  }
}

// los ficheros que el PC no compila tambien: nadie guarda un bloque a pelo (M6)
TEST(blobsafe, ningun_bloque_se_guarda_sin_proteger) {
  int mirados = 0, buenos = 0;
  for (auto &e : std::filesystem::directory_iterator("..")) {
    std::string n = e.path().filename().string(), x = e.path().extension().string();
    if ((x != ".cpp" && x != ".ino") || n == "blobsafe.cpp") continue;
    mirados++;
    std::ifstream f(e.path());
    for (std::string l; std::getline(f, l);) {
      buenos += l.find("blobPut(") != std::string::npos;
      bool crudo = l.find("putBytes(") != std::string::npos || l.find("putFloat(") != std::string::npos || l.find("putDouble(") != std::string::npos;
      if (l.find("nvs_set_blob(") != std::string::npos && n != "backup.cpp") crudo = true;  // restaurar: sobre la NVS recien borrada
      if (n == "rtcbat.cpp" && l.find("\"boots\"") != std::string::npos) crudo = false;  // diagnostico: si se pierde, da igual
      CHECK_MSG(!crudo, n + ": " + l);
    }
  }
  CHECK(mirados > 30);
  CHECK(buenos >= 23);
}

// todo lo que guarda Pet::save, con un corte en cada una de sus escrituras: ningun bloque desaparece
TEST(blobsafe, guardar_la_partida_con_cortes_no_pierde_ningun_bloque) {
  int corte = 0;
  for (bool cortado = true; cortado;) {
    mockNvsReset();
    mockNvsCutAt(0);
    mockSetMillis(0);
    randomSeed(5);
    Pet a;
    a.begin();
    a.chooseStarter(4);
    a.eggTap(); a.eggTap(); a.eggTap();
    a.setClock(1767614400);
    for (int i = 0; i < ITEM_COUNT; i++) a.bag[i] = 5;
    a.registerSpecies(7, true);
    a.plotAt[0] = 1767614400;
    a.earn(3, PT_CHESS);
    CHECK_EQ(a.layEgg(EGG_COMMON), NEST_OK);
    a.flushSave();
    // y ahora cambia todo a la vez, y se va la luz
    for (int i = 0; i < ITEM_COUNT; i++) a.bag[i] += 2;
    a.registerSpecies(25, true);
    a.plotAt[0] += 60;
    a.earn(5, PT_CHESS);
    mockNvsCutAt(++corte);
    cortado = false;
    try {
      a.layEgg(EGG_COMMON);
      a.earn(1, PT_CHESS);
      a.flushSave();
    } catch (MockCut &) { cortado = true; }
    mockNvsCutAt(0);
    blobRepair();
    Pet b;
    b.begin();
    for (int i = 0; i < ITEM_COUNT; i++) CHECK_RANGE(b.bag[i], 4, 7);  // 4: poner un huevo gasta huevo y amuleto
    CHECK(b.isRegistered(4) && b.isRegistered(7));
    CHECK(b.plotAt[0] >= 1767614400);
    CHECK(b.nest[0].ready > 0);
    CHECK(b.ptNow.cat[PT_CHESS] >= 3);
    Preferences p;  // y sin copias olvidadas
    p.begin("tamapoke", true);
    for (const char *k : { "~bag", "~nest", "~dexreg", "~dexsh", "~plot", "~ptwk" }) CHECK(!p.isKey(k));
  }
  CHECK(corte > 20);
}

// ---------- la copia es lo unico que queda ----------
typedef std::vector<uint8_t> Bytes;
static Bytes crudo(const char *ns, const char *k) {
  Preferences p;
  p.begin(ns, true);
  Bytes v(p.getBytesLength(k));
  if (!v.empty()) p.getBytes(k, v.data(), v.size());
  return v;
}
static void limpia() {
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockNvsFailOnce(nullptr);
}
static void soloCopia(const char *ns, const char *k, const Bytes &v) {  // el corte llego con la vieja ya quitada
  Preferences p;
  p.begin(ns);
  p.remove(k);
  p.putBytes((std::string("~") + k).c_str(), v.data(), v.size());
}
static bool dijoRecuperado() { return strstr(mockSerialLast(), "recuperado") != nullptr; }

TEST(blobsafe, si_la_clave_no_se_puede_poner_la_copia_sigue) {
  const Bytes libro(319, 0x5A);
  for (int mal = 0; mal < 2; mal++) {  // 0: no se deja escribir; 1: se escribe, pero no se lee lo mismo
    limpia();
    soloCopia("tamapoke", "tripbook2", libro);
    if (mal) mockNvsFail("tripbook2", 1000);
    else mockNvsFull(true);
    for (int k = 0; k < 2; k++) {
      blobRepair();
      CHECK(!dijoRecuperado());
      CHECK(crudo("tamapoke", "~tripbook2") == libro);
      CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);  // ni una clave mal escrita, que al arrancar pasaria por buena
    }
    mockNvsFull(false);
    mockNvsFailOnce(nullptr);
    blobRepair();
    CHECK(dijoRecuperado());
    CHECK(crudo("tamapoke", "tripbook2") == libro);
    CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  }
  limpia();
}

TEST(blobsafe, si_las_dos_no_caben_se_pone_la_clave_o_vuelve_la_copia) {
  const Bytes libro(319, 0x5A);
  for (int lee = 0; lee < 3; lee++) {  // 0: a la primera; 1: lo escrito no se lee bien una vez; 2: nunca
    limpia();
    soloCopia("tamapoke", "tripbook2", libro);
    mockNvsCap(mockNvsUsed() + 5);
    if (lee) mockNvsFail("tripbook2", lee == 1 ? 1 : 1000);
    blobRepair();
    CHECK(mockNvsRefused() >= 3);  // antes de quitar la copia se intenta con ella puesta
    CHECK(dijoRecuperado() == (lee < 2));
    CHECK(crudo("tamapoke", "~tripbook2") == (lee < 2 ? Bytes() : libro));
    mockNvsFailOnce(nullptr);
    CHECK(crudo("tamapoke", "tripbook2") == (lee < 2 ? libro : Bytes()));
    blobRepair();
    CHECK(crudo("tamapoke", "tripbook2") == libro);
    CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  }
  limpia();
}

TEST(blobsafe, un_fallo_de_una_vez_al_arrancar_no_deja_nada_a_medias) {
  const Bytes viejo(20, 1), nuevo(20, 2);
  for (int mal = 0; mal < 3; mal++) {  // la copia no se lee; ni dice cuanto ocupa; no se abre
    limpia();
    soloCopia("tamapoke", "bag", nuevo);
    mockNvsFail(mal == 2 ? "tamapoke" : "~bag", 3, mal == 1);
    blobRepair();
    CHECK_EQ(mockNvsFails(), 3);
    CHECK(crudo("tamapoke", "bag") == nuevo && dijoRecuperado());
    CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  }
  // la clave esta y al preguntar falla: una copia olvidada no la pisa
  limpia();
  Preferences p;
  p.begin("tamapoke");
  p.putBytes("~bag", viejo.data(), viejo.size());
  p.putBytes("bag", nuevo.data(), nuevo.size());
  mockNvsFail("bag", 3, true);
  blobRepair();
  CHECK(crudo("tamapoke", "bag") == nuevo);
  CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  limpia();
}

// la copia no se pudo poner al arrancar: el juego empieza sin ese bloque y guarda lo suyo, vacio. Al encender otra vez
// tiene que estar lo de antes
TEST(blobsafe, lo_que_no_se_pudo_poner_no_se_estrena_vacio) {
  static const char *const K[] = { "bag", "nest", "gymb", "gymt", "leagt", "plot", "ptwk", "ptwl", "dexsh", "dexfr", "fav", "dexreg",
                                   "in", "out", "seen" };
  for (int i = 0; i < 15; i++)
    for (int mal = 0; mal < 4; mal++) {  // la copia no se lee; ni dice cuanto ocupa; no se abre; no se deja escribir
      const char *k = K[i], *ns = i < 12 ? "tamapoke" : "mail";
      const std::string copia = std::string("~") + k;
      limpia();
      blobRepair();
      mockAdvanceMillis(20000);  // si el correo no pudo guardar, espera 10 s
      mailBegin();
      Pet a;
      a.begin();
      a.chooseStarter(4);
      a.eggTap(); a.eggTap(); a.eggTap();
      a.setClock(1767614400);
      a.registerSpecies(7, true);
      a.earn(1, PT_CHESS);  // con algo pendiente: si no, flushSave no guarda
      a.flushSave();
      Bytes era = crudo(ns, k);
      if (era.empty()) era.resize(8);  // "seen" no sale hasta que llega algo
      era.back() ^= 0x40;              // que no sea lo mismo que guarda una partida nueva
      soloCopia(ns, k, era);
      if (mal == 3) mockNvsFull(true);
      else if (mal == 2) mockNvsFail(ns, 5);
      else mockNvsFail(copia.c_str(), 1000, mal);
      blobRepair();
      mockNvsFull(false);
      Pet b;
      b.begin();
      b.registerSpecies(25, true);
      b.bag[0]++;
      b.plotAt[0]++;
      b.earn(2, PT_CHESS);
      b.flushSave();
      mailBegin();
      mailSend(5, MailMsg());
      CHECK_MSG(crudo(ns, k).empty(), k);
      mockNvsFailOnce(nullptr);
      CHECK_MSG(crudo(ns, copia.c_str()) == era, k);
      blobRepair();
      CHECK_MSG(crudo(ns, k) == era, k);
      CHECK_MSG(crudo(ns, copia.c_str()).empty(), k);
      Preferences p;  // y ya se guarda como siempre
      p.begin(ns);
      era[0] ^= 1;
      CHECK(blobPut(p, k, era.data(), era.size()) == era.size() && crudo(ns, k) == era);
    }
  limpia();
}

// falla en plena partida: 0, pero lo nuevo esta en la copia. Lo siguiente se guarda, tambien con cortes
TEST(blobsafe, si_se_queda_en_la_copia_el_siguiente_guardado_vale) {
  bool cortado = true;
  int corte = 0;
  while (cortado) {
    limpia();
    blobRepair();
    Preferences p;
    p.begin("mail");
    p.putBytes("in", "viejo", 5);
    mockNvsFail("in", 1000);
    CHECK_EQ(blobPut(p, "in", "nuevo", 5), 0u);
    CHECK(leeBloque("mail", "~in") == "nuevo");
    mockNvsFailOnce(nullptr);
    mockNvsCutAt(++corte);
    cortado = false;
    try { CHECK_EQ(blobPut(p, "in", "otro!", 5), 5u); } catch (MockCut &) { cortado = true; }
    mockNvsCutAt(0);
    if (cortado) blobRepair();
    const std::string hay = leeBloque("mail", "in");
    CHECK(hay == "otro!" || (cortado && hay == "nuevo"));
    CHECK_EQ(mockNvsKeyCount("mail"), 1u);
  }
  CHECK_EQ(corte, 3);
  limpia();
}

// se guarda bien pero la copia no se quita; luego se borra a proposito y se estrena: no es lo de otro arranque
TEST(blobsafe, una_copia_que_no_se_pudo_quitar_no_impide_estrenar_la_clave) {
  limpia();
  blobRepair();
  Preferences p;
  p.begin("link");
  p.putBytes("f0", "A1", 2);
  mockNvsFailOnce("-~f0");
  CHECK_EQ(blobPut(p, "f0", "A2", 2), 2u);
  CHECK_EQ(mockNvsFails(), 1);
  CHECK(leeBloque("link", "~f0") == "A2");
  mockNvsFailOnce(nullptr);
  p.remove("f0");
  CHECK_EQ(blobPut(p, "f0", "N1", 2), 2u);
  blobRepair();
  CHECK(leeBloque("link", "f0") == "N1");
  CHECK_EQ(mockNvsKeyCount("link"), 1u);
  limpia();
}

// ---------- dos tareas a la vez ----------
static int conCerrojo = 0, sinCerrojo = 0;
static void miraCerrojo() { (gMockTaken ? conCerrojo : sinCerrojo)++; }

TEST(blobsafe, escribe_con_el_cerrojo_y_siempre_lo_suelta) {
  limpia();
  blobRepair();
  Preferences p;
  p.begin("mail");
  conCerrojo = sinCerrojo = 0;
  mockNvsOther(miraCerrojo);
  blobPut(p, "in", "uno", 3);  // nuevo
  CHECK_EQ(gMockTaken, 0);
  blobPut(p, "in", "dos", 3);  // cambia
  CHECK_EQ(gMockTaken, 0);
  blobPut(p, "in", "dos", 3);  // igual
  CHECK_EQ(gMockTaken, 0);
  mockNvsFull(true);
  CHECK_EQ(blobPut(p, "in", "res", 3), 0u);  // no cabe
  CHECK_EQ(gMockTaken, 0);
  mockNvsFull(false);
  mockNvsOther(nullptr);
  CHECK(conCerrojo >= 6);
  CHECK_EQ(sinCerrojo, 0);
  mailBegin();
  mailLock();  // como el viaje y el correo: primero el suyo y dentro este (al reves, o dos veces, el de mentira aborta)
  blobPut(p, "in", "sei", 3);
  CHECK_EQ(gMockTaken, 1);
  mailUnlock();
  mockNvsReset();
  soloCopia("mail", "in", Bytes(3, 7));
  mockNvsFail("~in", 1000);
  blobRepair();
  CHECK_EQ(blobPut(p, "in", "och", 3), 0u);  // no se pisa
  CHECK_EQ(gMockTaken, 0);
  limpia();
}

// la partida (bucle) y el correo (tarea de red) guardan a la vez con la NVS del peor caso, 451 entradas: por encima de
// 470 se repetian regalos. Las dos copias juntas: 451 + 7 + 18 = 476
static int correos = 0;
static void otraTarea() {  // la de red; con un cerrojo cogido, espera
  if (gMockTaken) return;
  static uint32_t id = 0;
  correos += mailOutHas(id) ? mailOutCancel(id) : mailSend(5, MailMsg(), &id);  // los que se guardan
}

TEST(blobsafe, la_partida_y_el_correo_a_la_vez_no_pasan_de_470) {
  limpia();
  blobRepair();
  mockSetMillis(100000);
  mailBegin();
  otraTarea();
  Pet a;
  a.begin();
  a.chooseStarter(4);
  a.eggTap(); a.eggTap(); a.eggTap();
  a.setClock(1767614400);
  a.registerSpecies(4, true);
  a.earn(1, PT_CHESS);
  a.flushSave();
  CHECK_EQ(crudo("tamapoke", "dexreg").size(), (size_t)129);  // 7 entradas
  CHECK_EQ(crudo("mail", "out").size(), (size_t)512);         // 18
  const Bytes resto((451 - 2 - mockNvsUsed()) * 32, 0xA5);
  Preferences p;
  p.begin("tamapoke");
  p.putBytes("resto", resto.data(), resto.size());
  CHECK_EQ(mockNvsUsed(), 451);
  mockNvsCap(1000);  // solo contar
  correos = 0;
  mockNvsOther(otraTarea);
  for (int k = 0; k < 100; k++) {
    a.registerSpecies(200 + k, true);
    a.bag[k % ITEM_COUNT]++;
    a.plotAt[0]++;
    a.earn(1, PT_CHESS);
    a.flushSave();
    CHECK_EQ(gMockTaken, 0);
    CHECK_EQ(mockNvsUsed(), 451);
  }
  mockNvsOther(nullptr);
  CHECK(correos >= 100);
  CHECK_EQ(mockNvsPeak(), 451 + 18);  // la copia del correo y ninguna mas
  Pet b;
  b.begin();
  for (int k = 0; k < 100; k++) CHECK(b.isRegistered(200 + k));
  limpia();
}

// ---------- copias que al arrancar no se vieron ----------
// no se pudo recorrer la NVS, o habia mas copias de las que caben en la lista: quien guarda no las ha leido
TEST(blobsafe, una_copia_que_no_se_vio_al_arrancar_no_se_pisa) {
  static const char *const MAL[] = { "nvs_entry_find", "nvs_entry_next", "" };
  for (const char *mal : MAL)
    for (int largo = 0; largo < 2; largo++) {  // y despues, ni siquiera se sabe cuanto ocupa
      limpia();
      const int n = 11;
      for (int i = 0; i < n; i++) soloCopia("tamapoke", ("k" + std::to_string(i)).c_str(), Bytes(20, i + 1));
      mockNvsFail(mal, 1000);
      blobRepair();
      mockNvsFailOnce(nullptr);
      Preferences p;
      p.begin("tamapoke");
      const Bytes vacio(20, 0);
      int sinVer = 0;
      for (int i = 0; i < n; i++) {
        const std::string k = "k" + std::to_string(i), copia = "~" + k;
        if (!crudo("tamapoke", k.c_str()).empty()) continue;
        sinVer++;
        if (largo) mockNvsFail(copia.c_str(), 1000, true);
        CHECK_EQ(blobPut(p, k.c_str(), vacio.data(), vacio.size()), 0u);
        mockNvsFailOnce(nullptr);
        CHECK_MSG(crudo("tamapoke", k.c_str()).empty(), k);
      }
      CHECK_EQ(sinVer, *mal ? n : n - 8);
      for (int k = 0; k < 2; k++) blobRepair();  // de 8 en 8
      for (int i = 0; i < n; i++) CHECK(crudo("tamapoke", ("k" + std::to_string(i)).c_str()) == Bytes(20, i + 1));
      CHECK_EQ(mockNvsKeyCount("tamapoke"), (size_t)n);
    }
  limpia();
}

TEST(blobsafe, si_falla_al_buscar_las_copias_se_vuelve_a_buscar) {
  static const char *const MAL[] = { "nvs_entry_find", "nvs_entry_next" };
  for (const char *mal : MAL) {
    limpia();
    soloCopia("tamapoke", "bag", Bytes(20, 1));
    soloCopia("tamapoke", "nest", Bytes(20, 2));
    mockNvsFail(mal, 3);
    blobRepair();
    CHECK_EQ(mockNvsFails(), 3);
    CHECK(crudo("tamapoke", "bag") == Bytes(20, 1) && crudo("tamapoke", "nest") == Bytes(20, 2));
    CHECK_EQ(mockNvsKeyCount("tamapoke"), 2u);
  }
  limpia();
  mockNvsFail("nvs_entry_find", 0);  // una placa nueva: no hay ninguna, y lo primero se guarda
  blobRepair();
  Preferences p;
  p.begin("tamapoke");
  CHECK_EQ(blobPut(p, "bag", "nuevo", 5), 5u);
}

// quien si ha leido la copia puede ponerla en su clave (tripsave.cpp): lo mismo que hay en ella, y nada mas
TEST(blobsafe, lo_leido_de_la_copia_se_puede_poner_en_su_clave) {
  limpia();
  const Bytes libro(97, 0x5A), otro(97, 0);
  soloCopia("tamapoke", "tripbook", libro);
  mockNvsFail("nvs_entry_find", 5);  // no se vio al arrancar
  blobRepair();
  Preferences p;
  p.begin("tamapoke");
  CHECK_EQ(blobPut(p, "tripbook", otro.data(), otro.size()), 0u);
  CHECK_EQ(blobPut(p, "tripbook", libro.data(), libro.size()), libro.size());
  CHECK(crudo("tamapoke", "tripbook") == libro);
  CHECK_EQ(blobPut(p, "tripbook", otro.data(), otro.size()), otro.size());  // y ya se guarda como siempre
  CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  limpia();
}

// ---------- la clave esta, pero no se deja leer ----------
TEST(blobsafe, una_clave_que_no_se_lee_no_borra_su_copia) {
  const Bytes buena(20, 1), rota(20, 2);
  for (int lleno = 0; lleno < 2; lleno++) {  // 1: no cabe una tercera
    limpia();
    Preferences p;
    p.begin("tamapoke");
    p.putBytes("~bag", buena.data(), buena.size());
    p.putBytes("bag", rota.data(), rota.size());
    if (lleno) mockNvsCap(mockNvsUsed());
    mockNvsFail("bag", 5);  // los intentos de blobRepair; lo que se escriba luego si se lee
    blobRepair();
    CHECK_EQ(mockNvsFails(), 5);
    CHECK(dijoRecuperado());
    CHECK(crudo("tamapoke", "bag") == buena);
    CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
  }
  // ni la clave ni la copia se dejan leer: no se quita ninguna
  limpia();
  Preferences p;
  p.begin("tamapoke");
  p.putBytes("~bag", buena.data(), buena.size());
  p.putBytes("bag", rota.data(), rota.size());
  mockNvsFail("?bag", 1000);
  blobRepair();
  CHECK_EQ(mockNvsFails(), 10);
  CHECK(!dijoRecuperado());
  mockNvsFailOnce(nullptr);
  CHECK(crudo("tamapoke", "bag") == rota && crudo("tamapoke", "~bag") == buena);
  limpia();
}

// con otro corte en cada escritura al poner la copia en lugar de la clave rota, tambien sin sitio para otra
TEST(blobsafe, cambiar_la_clave_rota_por_su_copia_aguanta_otro_corte) {
  const Bytes buena(20, 1), rota(20, 2);
  for (int lleno = 0; lleno < 2; lleno++) {
    int corte = 0;
    for (bool cortado = true; cortado;) {
      limpia();
      Preferences p;
      p.begin("tamapoke");
      p.putBytes("~bag", buena.data(), buena.size());
      p.putBytes("bag", rota.data(), rota.size());
      if (lleno) mockNvsCap(mockNvsUsed());
      mockNvsFail("bag", 5);
      mockNvsCutAt(++corte);
      cortado = false;
      try { blobRepair(); } catch (MockCut &) { cortado = true; }
      mockNvsCutAt(0);
      if (crudo("tamapoke", "bag") == rota) mockNvsFail("bag", 5);  // sigue rota
      blobRepair();
      CHECK(crudo("tamapoke", "bag") == buena);
      CHECK_EQ(mockNvsKeyCount("tamapoke"), 1u);
    }
    CHECK(corte > 3);
  }
  limpia();
}
