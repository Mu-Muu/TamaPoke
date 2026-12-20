// blobsafe: un corte de luz al guardar no borra la mochila, el nido, la pokedex... (criterios M)
#include "framework.h"
#include <filesystem>
#include <fstream>
#include "shim/Arduino.h"
#include "../blobsafe.h"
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
