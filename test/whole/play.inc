// Lo que se hace al jugar, y lo que tiene que cumplirse siempre

#include <set>
#include "textos.inc"

// tras cada vuelta: nada de lo que se ve o se guarda puede salirse de lo suyo
static void vigila() {
  static uint32_t malos = 0;
  auto mal = [&](const char *que, long v) {
    if (malos++ > 5) return;
    std::ostringstream o;
    o << que << " (" << v << "), en el ms " << millis();
    testFail("vigila", 0, o.str());
  };
  if (pet.points < 0) mal("puntos por debajo de cero", (long)pet.points);
  if (pet.fullness > 100 || pet.joy > 100 || pet.energy > 100 || pet.hygiene > 100) mal("una barra pasa de 100", pet.fullness);
  if (pet.speciesId < -1 || pet.speciesId > DEX_COUNT) mal("especie que no existe", pet.speciesId);
  if (mockSdOpen()) mal("ficheros de la tarjeta sin cerrar", mockSdOpen());
  if (mockSdMisuse()) mal("la tarjeta se usa mal", mockSdMisuse());
  static uint32_t volcados = 0;
  if (gPanel.volcados == volcados) return;
  volcados = gPanel.volcados;
  textosMira();
  // en el panel esta lo mismo que en el lienzo
  if (memcmp(gPanel.px, gfx->getFramebuffer(), sizeof(gPanel.px))) mal("el panel no es como el lienzo", volcados);
}
static struct PonVigila { PonVigila() { gVigila = vigila; } } ponVigila;

// partida nueva hasta tener compañero
static void empieza(int fila = 0) {
  pasa(1500);
  toca(233, STARTER_ROW_Y + 20 + fila * (STARTER_ROW_H + STARTER_ROW_GAP));
  pasa(1500);
  for (int i = 0; i < 60 && pet.isEgg(); i++) toca(233, 233);
  pasaHasta(20000, [] { return !hatchOn() && mainScreenFree(); });
}

// ya con compañero, sin pasar por el huevo
static void conCompa(int dex = 25, int nivel = 20) {
  pet.chooseStarter(STARTER_DEX[0]);
  for (int i = 0; i < 9 && pet.isEgg(); i++) pet.eggTap();
  consola("SPEC " + std::to_string(dex));
  consola("LVL " + std::to_string(nivel));
  pasaHasta(20000, [] { return !hatchOn() && mainScreenFree(); });
  pet.energy = pet.joy = pet.fullness = pet.hygiene = 90;
  pet.flushSave();
}

// la wifi de casa, guardada en la placa y a la vista
static void ponWifi(Placa &p) {
  const char *k[2][2] = { { "ssid", "casa" }, { "pass", "clave" } };
  for (auto &e : k) p.nvs["wifi"][e[0]].assign(e[1], e[1] + strlen(e[1]) + 1);
}
static void hayWifi() { gRed.cerca = { { "casa", -50 }, { "vecino", -80 } }; gRed.claves["casa"] = "clave"; }

// en las preguntas de si o no
static void contesta(bool si) { pasa(700); toca((si ? BK_YES_X : BK_NO_X) + BK_YN_W / 2, BK_BTN_Y + BK_BTN_H / 2); }

// "见面" en las dos placas y, si no lo son, hacerse amigas (la 0 pregunta y la 1 dice que si)
static bool seVen() {
  openLink();
  if (!pasaHasta(20000, [] { return linkNearbyCount() > 0; })) return false;
  pasa(500);
  if (linkNearby(0).fr < 0) {
    if (turnoDe() == 0) {
      toca(233, LK_ROW_Y0 + 20);
      contesta(true);
    } else {
      if (!pasaHasta(30000, [] { return linkPairing().st == LP_PROMPT; })) return false;
      contesta(true);
    }
  }
  return pasaHasta(40000, [] { return linkNearbyCount() && linkNearby(0).fr >= 0 && linkNearby(0).fstate == LFS_OK && linkPairing().st == LP_IDLE; });
}
