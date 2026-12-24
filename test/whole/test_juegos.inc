// Juegos: torneo, gimnasios, ocio, tienda, costumbres, y lo que llega por la red (portal Wi-Fi,
// ajedrez, movil, Stack-chan)

#include "../../wifipick.h"


// ---------- ayudas ----------

// de la principal a actividades y a una de sus filas
static void jActividad(int fila) {
  if (!hubOpen) {
    CHECK(pasaHasta(10000, mainScreenFree));
    desliza(400, 233, 60, 233);
  }
  pasa(700);
  toca(233, HUB6_Y0 + fila * HUB6_STEP + 20);
  pasa(700);
}
// uno de la granja, copia del compañero con otra especie
static void jGranja(int dex) {
  PetRec r;
  pet.exportRec(r);
  r.speciesId = dex;
  r.geneAtk = r.geneDef = r.geneSpe = 20;
  r.trAtk = r.trDef = r.trSpe = 60;
  CHECK(farmPut(pet, r));
}
// la prueba en marcha hasta el resultado, a saltos (dibujando cada tramo)
static void jCorre() {
  CHECK(pasaHasta(5000, [] { return chStage == CH_PLAY; }));
  for (int i = 0; i < 40 && chStage == CH_PLAY; i++) {
    pasa(200);
    if (chStage == CH_PLAY) chT0 -= 2500;
  }
  CHECK_EQ((int)chStage, (int)CH_DONE);
}
// decide de antemano quien gana la ronda que va a empezar
static void jDecide(bool gana) {
  const bool menos = eventLowerWins(chEv);
  marks[0] = gana == menos ? 5.0f : 9.0f;
  marks[1] = gana == menos ? 9.0f : 5.0f;
}
static void jCasillaPrueba(int i) {
  toca(i == EV_COUNT - 1 ? 233 : (i % 2 ? CX + 80 : CX - 80), MENU_Y0 + (i / 2) * MENU_H + 20);
}
static int jObjetos() {
  int n = 0;
  for (int i = 0; i < ITEM_COUNT; i++) n += pet.bag[i];
  return n;
}
static uint32_t jTinta(int x0, int y0, int w, int h, uint16_t tinta, bool esTinta) {
  uint32_t s = 2166136261u;
  for (int y = y0; y < y0 + h; y++)
    for (int x = x0; x < x0 + w; x++) s = (s ^ ((gPanel.px[y][x] == tinta) == esTinta)) * 16777619u;
  return s;
}

// ---------- torneo ----------

TEST(juegos, torneo_las_once_pruebas_por_el_menu) {
  Placa p;
  p.enciende([] {
    conCompa(150, 90);
    pet.trAtk = pet.trDef = pet.trSpe = 100;
    jActividad(HUB_SPORTS);
    CHECK(chOpen && chStage == CH_MENU);
    pet.bag[ITEM_MEGA_STONE] = 0;
    int oros = 0;
    for (int i = 0; i < EV_COUNT; i++) {
      pet.energy = 90;
      pet.joy = 40;
      jCasillaPrueba(i);
      CHECK_EQ((int)chEv, i);
      CHECK_EQ((int)chStage, (int)CH_READY);
      pasa(300);
      toca(233, 233);
      CHECK_EQ((int)chStage, (int)CH_COUNT);
      desliza(60, 233, 400, 233);  // mientras se juega no se sale
      CHECK(chOpen && chStage != CH_MENU);
      jCorre();
      const bool menos = eventLowerWins(i);
      int mejores = 0;
      for (int k = 1; k < 3; k++) mejores += menos ? marks[k] < marks[0] : marks[k] > marks[0];
      CHECK_EQ((int)chPlace, 1 + mejores);  // los empates son para el jugador
      CHECK(pet.energy == 84 || pet.energy == 83);  // cuesta 6; el tiempo puede quitar 1 mas
      const int animo = mejores ? 45 : 52;
      CHECK(pet.joy == animo || pet.joy == animo - 1);
      oros += !mejores;
      CHECK_EQ((int)pet.bag[ITEM_MEGA_STONE], oros > 0);  // una piedra al dia como mucho
      pasa(200);
      toca(CX - 80, MENU_Y0 + 20);  // aun no: el resultado acaba de salir
      CHECK_EQ((int)chStage, (int)CH_DONE);
      pasa(1500);
      toca(CX - 80, MENU_Y0 + 20);
      toca(CX - 80, MENU_Y0 + 20);  // doble toque: no empieza otra prueba
      CHECK_EQ((int)chStage, (int)CH_MENU);
      pasa(700);
    }
    CHECK(oros > 0);
    horaSalta(86400);
    pasa(31000);
    for (int v = 0; v < 8 && pet.bag[ITEM_MEGA_STONE] < 2; v++) {  // otro dia, otra piedra
      pet.energy = 90;
      jCasillaPrueba(0);
      toca(233, 233);
      jCorre();
      pasa(1600);
      desliza(60, 233, 400, 233);  // del resultado al menu
      CHECK_EQ((int)chStage, (int)CH_MENU);
      pasa(700);
    }
    CHECK_EQ((int)pet.bag[ITEM_MEGA_STONE], 2);
    jCasillaPrueba(3);  // ficha: a la derecha, al menu; y del menu, a actividades
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)chStage, (int)CH_MENU);
    desliza(60, 233, 400, 233);
    CHECK(!chOpen && hubOpen);
  });
}

TEST(juegos, podio_los_empates_comparten_puesto) {
  Placa p;
  p.enciende([] {
    conCompa(7);
    sportsPractice(EV_SPRINT);
    auto podio = [](float a, float b, float c, uint32_t cajon[3], uint32_t linea[2]) {
      marks[0] = a, marks[1] = b, marks[2] = c;
      athName[1] = athName[0];
      chPlace = 1;
      chStage = CH_DONE;
      pasa(300);
      static const int PX[3] = { CX, CX - 100, CX + 100 }, PH[3] = { 70, 48, 32 };
      for (int k = 0; k < 3; k++) cajon[k] = jTinta(PX[k] - 8, 300 - PH[k] + 6, 16, 20, UI_INK, true);
      for (int k = 0; k < 2; k++) linea[k] = jTinta(100, 318 + k * 22, 266, 18, UI_BG_DAY, false);
    };
    uint32_t c[3], l[2];
    podio(5, 5, 7, c, l);
    CHECK(c[0] == c[1] && c[1] != c[2]);  // 1, 1, 3
    CHECK(l[0] == l[1]);
    podio(5, 6, 7, c, l);
    CHECK(c[0] != c[1]);
    CHECK(l[0] != l[1]);
  });
}

// ---------- con un amigo ----------

TEST(juegos, con_un_amigo_carrera_y_gimnasio) {
  Placa a, b;
  b.id = 2;
  auto vive = [] {
    conCompa(turnoDe() ? 4 : 25, 30);
    jGranja(turnoDe() ? 143 : 130);
    CHECK(seVen());
    const int fi = linkNearby(0).fr;
    // los dos en el menu de carreras con el otro: uno elige y al otro le sale la pregunta
    sportsWithFriend(fi);
    if (turnoDe() == 0) {
      pasa(3000);
      jCasillaPrueba(1);
      CHECK_EQ((int)chStage, (int)CH_WAIT);
    } else {
      CHECK(pasaHasta(30000, [] { return fpIn == FPI_RACE; }));
      contesta(true);
    }
    jCorre();
    apunta(turnoDe()) = chPlace;
    pasa(1700);
    toca(233, 233);
    pasa(1000);
    CHECK(turnoDe() ? !chOpen : chOpen && chStage == CH_MENU);
    closeSports();
    // gimnasio: el 0 reta, el 1 ayuda
    pasa(3000);
    if (turnoDe() == 0) {
      gymsWithFriend(fi);
      pasa(300);
      toca(CX - 90, GL_Y0 + 20);
      pasa(700);
      toca(233, 320);
      CHECK_EQ((int)gyStage, (int)GY_WAIT);
      CHECK(pasaHasta(30000, [] { return gyStage == GY_TEAM; }));
      pasa(300);
      toca(233, 361);  // sin elegir: no pasa
      CHECK_EQ((int)gyStage, (int)GY_TEAM);
      toca(FT_X0 + 40, FT_Y0 + 40);
      toca(FT_X0 + 40, FT_Y0 + 40);  // otra vez: se quita
      CHECK_EQ(farmPick[0], -1);
      toca(FT_X0 + 40, FT_Y0 + 40);
      toca(233, 361);
      CHECK_EQ((int)gyStage, (int)GY_ORDER);
      pasa(700);
      toca(233, OR_Y0 + 3 * OR_H + 25);
      for (int r = 0; r < 3 && gyStage != GY_END; r++) {
        CHECK(pasaHasta(5000, [] { return chStage == CH_COUNT; }));
        jDecide(true);
        jCorre();
        pasa(1700);
        toca(233, 233);
      }
      CHECK_EQ((int)gyStage, (int)GY_END);
      CHECK(pet.hasBadge(0, 0));
      pasa(500);
    } else {
      CHECK(pasaHasta(60000, [] { return fpIn == FPI_GYM; }));
      contesta(true);
      CHECK(pasaHasta(120000, [] { return chOpen; }));
      for (int r = 0; r < 3 && !pet.hasBadge(0, 0); r++) {
        jCorre();
        pasa(1700);
        toca(233, 233);
        pasaHasta(30000, [] { return (chOpen && chStage != CH_DONE) || pet.hasBadge(0, 0); });
      }
      CHECK(pet.hasBadge(0, 0));  // la medalla y el regalo de equipo, tambien para quien ayuda
      pasa(3000);
      CHECK(!gymsOpen);
    }
    CHECK(pet.bag[ITEM_EGG_RARE] >= 1);
    CHECK(pet.bag[ITEM_FRUIT_GOLD] >= 1);
    // otro reto: el amigo dice que si y el que reta se echa atras desde el equipo; al otro se le suelta enseguida
    for (int k = 0; k < 2; k++) {  // fuera la ultima prueba y la tarjeta de la victoria (con ella, "ocupado")
      pasa(3000);
      toca(233, 233);
    }
    pasa(3000);
    if (turnoDe() == 0) {
      pasa(1000);  // el otro ya esta en su lista
      gymsWithFriend(fi);
      pasa(700);
      toca(CX + 90, GL_Y0 + 20);
      pasa(700);
      toca(233, 320);
      CHECK(pasaHasta(30000, [] { return gyStage == GY_TEAM; }));
      pasa(1000);
      desliza(60, 233, 400, 233);
      CHECK_EQ((int)gyStage, (int)GY_DETAIL);
      pasa(20000);
    } else {
      gymsWithFriend(fi);  // tambien en su lista de gimnasios: la deja para contestar
      CHECK(pasaHasta(60000, [] { return fpIn == FPI_GYM; }));
      CHECK(!gymsOpen);
      contesta(true);
      CHECK(fpWaitHost >= 0);
      CHECK(pasaHasta(15000, [] { return fpWaitHost < 0; }));
    }
  };
  enciendeDos(a, vive, b, vive);
}

TEST(juegos, esperando_al_amigo_no_contesta_o_no_viene) {
  Placa p;
  p.enciende([] {
    conCompa();
    jGranja(143);
    // el menu o la ficha vuelven bajo el dedo: el toque siguiente no hace nada
    auto nada = [](int x, int y) {
      gMockSfx = -1;
      toca(x, y);
      CHECK_EQ(gMockSfx, -1);
      pasa(700);
    };
    sportsWithFriend(0);
    pasa(200);
    chStage = CH_WAIT, chT0 = millis();
    pasa(300);
    chT0 -= 36000;  // se acaba el plazo
    pasa(200);
    CHECK_EQ((int)chStage, (int)CH_MENU);
    nada(CX - 80, MENU_Y0 + 20);
    chStage = CH_WAIT, chT0 = millis();
    FInviteAns no = {};
    no.kind = FK_RACE;
    no.answer = FW_NO;
    sportsFriendAnswer(0, no);
    CHECK_EQ((int)chStage, (int)CH_MENU);
    nada(CX - 80, MENU_Y0 + 20);
    chStage = CH_WAIT, chT0 = millis();
    sportsFriendGone(0);
    CHECK_EQ((int)chStage, (int)CH_MENU);
    nada(CX - 80, MENU_Y0 + 20);
    chStage = CH_WAIT, chT0 = millis();
    desliza(60, 233, 400, 233);  // ya no se le espera
    CHECK_EQ((int)chStage, (int)CH_MENU);
    closeSports();

    gymsWithFriend(0);
    auto espera = [] { gySel = 0, gyLeague = false, gyStage = GY_WAIT, gyWaitAt = millis(); };
    espera();
    pasa(300);
    gyWaitAt -= 36000;
    pasa(200);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    nada(233, 320);
    espera();
    no.kind = FK_GYM;
    no.answer = FW_BUSY;
    gymsFriendAnswer(0, no);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    nada(233, 320);
    espera();
    gymsFriendGone(0);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    nada(233, 320);
    espera();
    pasa(100);
    desliza(400, 233, 60, 233);  // a la izquierda no
    CHECK_EQ((int)gyStage, (int)GY_WAIT);
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    // ya habia dicho que si y se vuelve atras desde el equipo
    FInviteAns si = {};
    si.kind = FK_GYM;
    si.answer = FW_OK;
    si.ath.dex = 4;
    gyStage = GY_WAIT;
    gymsFriendAnswer(0, si);
    CHECK_EQ((int)gyStage, (int)GY_TEAM);
    pasa(700);
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
  });
}

// ---------- gimnasios ----------

// de la lista al orden de salida contra el gimnasio k (8 = liga)
static void jAlOrden(int k) {
  toca(k == 8 ? 233 : (k % 2 ? CX + 90 : CX - 90), k == 8 ? GL_Y0 + 4 * GL_H + 25 : GL_Y0 + (k / 2) * GL_H + 20);
  CHECK_EQ((int)gyStage, (int)GY_DETAIL);
  pasa(700);
  toca(233, 320);
  CHECK_EQ((int)gyStage, (int)GY_TEAM);
  pasa(300);
  toca(FT_X0 + 40, FT_Y0 + 40);
  toca(FT_X0 + FT_CELL + 40, FT_Y0 + 40);
  toca(233, 361);
  toca(233, OR_Y0 + 3 * OR_H + 25);  // doble toque: aun no empieza
  CHECK_EQ((int)gyStage, (int)GY_ORDER);
  CHECK(!chOpen);
  pasa(700);
}
// la serie: gana dice quien se lleva cada ronda
static void jSerie(std::function<bool(int)> gana) {
  for (int r = 0; r < 20 && chOpen; r++) {
    CHECK_EQ((int)chStage, (int)CH_READY);
    desliza(60, 233, 400, 233);  // a medias no se sale
    CHECK(chOpen);
    pasa(200);
    toca(233, 233);
    jDecide(gana(r));
    jCorre();
    pasa(1700);
    toca(233, 233);
    pasa(200);
    if (gyStage == GY_ORDER && !chOpen) {  // la liga: el siguiente
      pasa(700);
      toca(233, OR_Y0 + 3 * OR_H + 25);
      pasa(100);
    }
  }
}

TEST(juegos, gimnasio_perder_ganar_y_liga) {
  Placa p;
  p.enciende([] {
    conCompa(25, 40);
    jActividad(HUB_GYMS);
    CHECK(gymsOpen && gyStage == GY_LIST);
    toca(CX - 90, GL_Y0 + 20);
    pasa(700);
    toca(233, 320);  // sin dos en la granja
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    desliza(60, 233, 400, 233);
    jGranja(143);
    jGranja(130);
    jGranja(149);
    jGranja(131);
    jGranja(59);
    jGranja(65);
    jGranja(94);
    toca(CX - 90, GL_Y0 + 20);
    toca(233, 320);  // el segundo de un doble toque en la lista no retaba a nadie
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    desliza(60, 233, 400, 233);
    pasa(700);
    toca(CX + 90, GL_Y0 + 20);  // el segundo: cerrado sin la primera medalla
    pasa(700);
    toca(233, 320);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    toca(233, 100);  // fuera del boton: a la lista
    CHECK_EQ((int)gyStage, (int)GY_LIST);
    pasa(700);

    // perder: gasta el intento de hoy y no da nada
    int antes = jObjetos();
    jAlOrden(0);
    const uint8_t perm0[3] = { gyPerm[0], gyPerm[1], gyPerm[2] };
    toca(CX - 120, OR_Y0 + 30);  // cambiar quien hace la primera
    CHECK(gyPerm[0] == perm0[1] && gyPerm[1] == perm0[0] && gyPerm[2] == perm0[2]);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    CHECK(pet.gymTriedToday(0, 0));
    jSerie([](int) { return false; });
    CHECK_EQ((int)gyStage, (int)GY_END);
    CHECK(!pet.hasBadge(0, 0));
    CHECK_EQ(jObjetos(), antes);
    toca(233, 233);
    CHECK_EQ((int)gyStage, (int)GY_END);  // no con un toque que aun llega
    pasa(1600);
    toca(233, 233);
    CHECK_EQ((int)gyStage, (int)GY_LIST);
    pasa(700);
    toca(CX - 90, GL_Y0 + 20);
    pasa(700);
    toca(233, 320);  // hoy ya no
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    desliza(60, 233, 400, 233);
    pasa(700);

    // ganar las ocho (una ronda perdida en cada una) y la liga
    int legend = pet.bag[ITEM_EGG_LEGEND];
    for (int k = 0; k <= 8; k++) {
      if (k > 0 && k < 7) {  // las de en medio, ganadas sin jugarlas
        uint8_t premio = 0;
        pet.winGym(0, k, premio);
        continue;
      }
      horaSalta(86400);
      pet.energy = 100;
      pet.fullness = pet.joy = pet.hygiene = 90;
      pet.sick = false;
      pet.sleeping = false;
      mockAdvanceMillis(31000);
      pasa(500);
      CHECK(gymsOpen);
      pet.energy = 100;
      if (k == 8) {  // lo mismo al entrar en la liga
        toca(233, GL_Y0 + 4 * GL_H + 25);
        toca(233, 320);
        CHECK_EQ((int)gyStage, (int)GY_DETAIL);
        desliza(60, 233, 400, 233);
        pasa(700);
      }
      jAlOrden(k);
      if (k == 0) {
        desliza(60, 233, 400, 233);  // del orden al equipo
        CHECK_EQ((int)gyStage, (int)GY_TEAM);
        desliza(400, 233, 60, 233);  // hay 7: segunda pagina
        CHECK_EQ((int)gyPage, 1);
        desliza(400, 233, 60, 233);
        toca(FT_X0 + 2 * FT_CELL + 40, FT_Y0 + FT_CELL + 40);  // un tercero: cambia el segundo
        toca(233, 361);
        pasa(700);
      }
      toca(233, OR_Y0 + 3 * OR_H + 25);
      jSerie([](int r) { return r % 3 != 0; });
      CHECK_EQ((int)gyStage, (int)GY_END);
      if (k < 8) CHECK(pet.hasBadge(0, k));
      else CHECK(pet.leagueChampion(0));
      pasa(1600);
      toca(233, 233);
      pasa(700);
    }
    CHECK_EQ((int)pet.badgeCount(0), 8);
    CHECK_EQ((int)pet.bag[ITEM_EGG_LEGEND], legend + 2);  // la octava medalla y la liga
    CHECK_EQ((int)pet.bag[ITEM_SHINY_CHARM], 1);
    toca(233, GL_Y0 + 4 * GL_H + 25);  // repetir la liga ya ganada no vuelve a pagar
    CHECK(!pet.winLeague(0));
    desliza(60, 233, 400, 233);
    desliza(400, 233, 60, 233);  // la region siguiente, cerrada
    CHECK_EQ((int)gyRegion, 1);
    toca(CX - 90, GL_Y0 + 20);
    pasa(700);
    toca(233, 320);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    desliza(60, 233, 400, 233);
    desliza(60, 233, 400, 233);
    desliza(60, 233, 400, 233);  // de la primera, a la derecha, se sale
    CHECK(!gymsOpen);
  });
}

TEST(juegos, gimnasio_apagado_a_medias) {
  Placa p;
  p.enciende([] {
    conCompa(25, 40);
    jGranja(143);
    jGranja(130);
    pet.flushSave();
    openGyms();
    jAlOrden(0);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    pasa(700);
    toca(233, 233);
    jDecide(true);
    jCorre();
  });  // se va la luz tras la primera ronda
  p.enciende([] {
    CHECK(!gymsOpen && !chOpen);
    CHECK(!pet.hasBadge(0, 0));  // a medias no se gana nada
    CHECK_EQ((int)pet.bag[ITEM_EGG_RARE], 0);
    CHECK_EQ((int)farmCount(), 2);
  });
}

// ---------- ocio ----------

TEST(juegos, ocio_preguntar_antes_de_gastar) {
  Placa p;
  p.enciende([] {
    conCompa(1, 20);  // planta: el huerto
    pet.points = 100;
    jActividad(HUB_FUN);
    CHECK(funOpen && fnStage == FN_LIST);
    auto entra = [](int act, int dex) {
      consola("SPEC " + std::to_string(dex));
      pasaHasta(20000, [] { return !hatchOn(); });
      pet.energy = 90;
      countWho();
      pasa(700);
      toca(act % 2 ? CX + 88 : CX - 88, FL_Y0 + 62 + (act / 2) * (FL_H + 8));
      CHECK(fnStage == FN_PLAY && fnAct == act);
      pasa(700);
    };
    // en cada una: boton, doble toque encima del SI (no vale), fuera, deslizar y NO no gastan
    auto pregunta = [](int bx, int by) {
      const int puntos = pet.points;
      toca(bx, by);
      CHECK(fnAsk);
      toca(BK_YES_X + 50, BK_BTN_Y + 25);  // el segundo de un doble toque
      CHECK(fnAsk);
      CHECK_EQ((int)pet.points, puntos);
      contesta(false);
      CHECK(!fnAsk);
      auto abre = [bx, by] {  // tras cerrar la pregunta, el toque seguido no cuenta: se espera
        pasa(700);
        toca(bx, by);
        CHECK(fnAsk);
      };
      abre();
      pasa(700);
      toca(233, 80);
      CHECK(!fnAsk);
      abre();
      pasa(100);
      desliza(60, 200, 400, 200);
      CHECK(!fnAsk && funOpen && fnStage == FN_PLAY);
      CHECK_EQ((int)pet.points, puntos);
      abre();
      contesta(true);
    };
    // huerto
    entra(FUN_GARDEN, 1);
    pregunta(CX - 100, GD_Y + 20);
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_GARDEN]);
    CHECK(pet.plotAt[0]);
    toca(CX - 100, GD_Y + 20);  // regar
    CHECK(pet.plotWet & 1);
    toca(CX - 100, GD_Y + 20);
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_GARDEN]);
    pet.plotAt[0] -= 3 * 86400;
    pasa(200);
    int antes = jObjetos();
    toca(CX - 100, GD_Y + 20);  // cosechar
    CHECK_EQ((int)fnStage, (int)FN_LOOT);
    CHECK(fnLoot.total() > 0);
    CHECK(jObjetos() + pet.bag[ITEM_MEGA_STONE] * (SHARDS_PER_STONE - 1) >= antes + fnLoot.total());
    CHECK(!pet.plotAt[0]);
    toca(233, 233);  // no con un toque que aun llega
    CHECK_EQ((int)fnStage, (int)FN_LOOT);
    pasa(1100);
    toca(233, 233);
    CHECK_EQ((int)fnStage, (int)FN_PLAY);
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)fnStage, (int)FN_LIST);
    // pesca
    entra(FUN_FISH, 7);
    int puntos = pet.points;
    pregunta(233, FS_BTN + 20);
    toca(233, FS_BTN + 20);  // doble "si": no recoge antes de que pique
    CHECK_EQ((int)fsStage, (int)FS_WAIT);
    CHECK_EQ((int)pet.points, puntos - FUN_COST[FUN_FISH]);
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)fnStage, (int)FN_PLAY);  // pescando no se sale
    CHECK(pasaHasta(8000, [] { return fsStage == FS_BITE; }));
    antes = jObjetos();
    toca(233, FS_BTN + 20);
    CHECK_EQ((int)fnLootTitle, (int)S_GREAT_CATCH);
    CHECK(jObjetos() > antes);
    pasa(1100);
    toca(233, 233);
    pasa(700);
    toca(233, FS_BTN + 20);
    contesta(true);
    pasa(800);
    toca(233, FS_BTN + 20);  // antes de tiempo: se asusta
    CHECK_EQ((int)fnLootTitle, (int)S_SMALL_CATCH);
    pasa(1100);
    toca(233, 233);
    pasa(700);
    toca(233, FS_BTN + 20);
    contesta(true);
    CHECK(pasaHasta(12000, [] { return fnStage == FN_LOOT; }));  // sin tocar: uno pequeño
    CHECK_EQ((int)fnLootTitle, (int)S_SMALL_CATCH);
    pasa(1100);
    toca(233, 233);
    pasa(700);
    // millis() da la vuelta con el sedal echado: pica igual
    fsStage = FS_WAIT;
    fsBite = millis() + 0xF0000000u;
    pasa(300);
    CHECK_EQ((int)fsStage, (int)FS_BITE);
    fsStage = FS_IDLE;
    desliza(60, 233, 400, 233);
    // mina
    entra(FUN_MINE, 74);
    puntos = pet.points;
    pregunta(233, 380);
    CHECK_EQ((int)pet.points, puntos - FUN_COST[FUN_MINE]);
    CHECK(mnRock);
    antes = jObjetos();
    toca(60, 120);  // fuera de la piedra
    CHECK_EQ((int)mnHits, 0);
    for (int i = 0; i < MN_HITS; i++) toca(MN_X, MN_Y);
    CHECK_EQ((int)fnStage, (int)FN_LOOT);
    CHECK(jObjetos() != antes);
    pasa(1100);
    toca(233, 233);
    desliza(60, 233, 400, 233);
    // sin puntos no pregunta
    entra(FUN_MINE, 74);
    pet.points = 2;
    toca(233, 380);
    CHECK(!fnAsk);
    CHECK_EQ((int)pet.points, 2);
    pet.points = 100;
    desliza(60, 233, 400, 233);
    // una pregunta que se quedo puesta no vuelve al reabrir ni al cambiar de actividad
    entra(FUN_MINE, 74);
    toca(233, 380);
    CHECK(fnAsk);
    closeFun();
    openFun();
    CHECK(!fnAsk);
    fnAsk = ASK_DIG;
    startAct(true, -1);
    CHECK(!fnAsk);
    desliza(60, 233, 400, 233);
    // expedicion: se va el compañero
    int q = 0;
    for (int d = 1; d < 151 && !q; d++)
      if (funOf(typeOf(d)) == FUN_QUEST) q = d;
    entra(FUN_QUEST, q);
    puntos = pet.points;
    pregunta(233, 380);
    CHECK_EQ((int)pet.points, puntos - FUN_COST[FUN_QUEST]);
    CHECK(pet.questAway());
    CHECK(!funOpen && !hubOpen);
    pasa(3000);
    jActividad(HUB_FUN);
    toca(CX + 88, FL_Y0 + 62 + FL_H + 8);  // esta fuera: no hay quien vaya, se mira el mapa o nada
    pasa(700);
    closeFun();
    openFun();
    fnAct = FUN_QUEST;
    startAct(true, -1);
    pasa(300);
    toca(233, 380);  // aun no ha vuelto
    CHECK_EQ((int)fnStage, (int)FN_PLAY);
    pet.questEnd = pet.lastSeenEpoch - 1;
    pet.accOwned = 0;
    pasa(300);
    antes = jObjetos();
    for (int v = 0; v < 1; v++) toca(233, 380);
    CHECK_EQ((int)fnStage, (int)FN_LOOT);
    CHECK(jObjetos() > antes);
    CHECK(!pet.questEnd);
    pasa(300);
  });
}

TEST(juegos, ocio_va_uno_de_la_granja) {
  Placa p;
  p.enciende([] {
    conCompa(25);
    pet.points = 100;
    jActividad(HUB_FUN);
    toca(CX + 88, FL_Y0 + 62);  // nadie pesca: se dice y ya
    CHECK_EQ((int)fnStage, (int)FN_LIST);
    static const int16_t AGUA[7] = { 7, 54, 60, 72, 98, 116, 118 };
    for (int16_t d : AGUA) jGranja(d);
    countWho();
    pasa(200);
    toca(CX + 88, FL_Y0 + 62);
    CHECK_EQ((int)fnStage, (int)FN_PICK);
    pasa(700);
    desliza(400, 233, 60, 233);
    CHECK_EQ((int)fnPage, 1);
    desliza(400, 233, 60, 233);
    CHECK_EQ((int)fnPage, 0);
    toca(FP_X0 + 40, FP_Y0 + 40);
    CHECK(fnStage == FN_PLAY && !fnMine);
    pasa(700);
    desliza(60, 233, 400, 233);
    CHECK_EQ((int)fnStage, (int)FN_LIST);
    desliza(60, 233, 400, 233);
    CHECK(!funOpen);
    // las practicas de la consola: gratis, sin premio y con el reloj corriendo
    const int puntos = pet.points, cosas = jObjetos();
    for (int a = 0; a < FUN_COUNT; a++) {
      consola("FUN " + std::to_string(a));
      pasa(700);
      CHECK(fnPractice && fnStage == FN_PLAY);
      const int bx = a == FUN_GARDEN ? CX - 100 : 233, by = a == FUN_GARDEN ? GD_Y + 20 : a == FUN_FISH ? FS_BTN + 20 : 380;
      toca(bx, by);
      contesta(true);
      pasa(9000);
      if (a == FUN_GARDEN) {
        mockAdvanceMillis(plotGrowSecs(false) / 600 * 1000 + 2000);  // madura
        pasa(1000);
        toca(233, 80);                                  // la pantalla se habia atenuado: despertarla
        pasa(700);
      }
      if (a == FUN_MINE)
        for (int i = 0; i < MN_HITS; i++) toca(MN_X, MN_Y);
      else if (a != FUN_FISH) toca(bx, by);
      pasa(1200);
      CHECK_EQ((int)fnStage, (int)FN_LOOT);
      toca(233, 233);
      consola("FUN -1");
      CHECK(!funOpen);
    }
    CHECK_EQ((int)pet.points, puntos);
    CHECK_EQ(jObjetos(), cosas);
  });
}

// ---------- tienda ----------

static void jCasilla(int i) { toca(SHOP_X0 + 88 + (i % 2) * SHOP_W, SHOP_Y0 + 25 + (i / 2) * SHOP_H); }

TEST(juegos, tienda_lo_gastado_es_lo_comprado) {
  Placa p;
  p.enciende([] {
    conCompa(25);
    pet.points = 3000;
    memset(pet.bag, 0, sizeof(pet.bag));
    pet.accOwned = 0;
    pet.accWorn = 0;
    // el segundo de un doble toque encima del "si" no compra (ni un objeto ni un complemento)
    for (int pag : { 0, 3 }) {
      openShop(pag);
      pasa(700);
      jCasilla(0);
      toca(BK_YES_X + 50, BK_BTN_Y + 25);
      CHECK_EQ((int)pet.points, 3000);
      contesta(false);
      pasa(700);
      closeShop();
      pasa(100);
    }
    openShop(0);
    pasa(300);
    jCasilla(0);
    contesta(true);
    jCasilla(0);
    pasa(700);
    toca(BK_YES_X + 50, BK_BTN_Y + 25);
    toca(BK_YES_X + 50, BK_BTN_Y + 25);  // doble "si": una sola compra
    CHECK_EQ((int)pet.bag[SHOP_LIST[0]], 2);
    pasa(700);
    Dado d(20);
    for (int n = 0; n < 250; n++) {
      if (!shopOpen) openShop(d(4) ? 0 : 3);
      if (d(10) == 0) {
        desliza(d(2) ? 400 : 60, 200, d(2) ? 60 : 400, 200);
        if (shopOpen && shopPage != 3 && d(2)) openShop(d(2) ? 0 : 3);
        continue;
      }
      if (shopPage != 0 && shopPage != 3) openShop(d(2) ? 0 : 3);
      const int puntos = pet.points, cosas = jObjetos(), acc = pet.accOwned, hab = shopAsk;
      const bool complemento = shopAskAcc;
      const int casilla = d(shopPage == 3 ? ACC_COUNT + 1 : SHOP_COUNT);
      if (shopAsk >= 0 && d(3)) toca(BK_YES_X + 50, BK_BTN_Y + 25);
      else jCasilla(casilla);
      pasa(d(2) ? 0 : 700);
      CHECK(pet.points >= 0);
      const int gasto = puntos - pet.points;
      if (!gasto) {
        CHECK_EQ(jObjetos(), cosas);
        CHECK_EQ((int)pet.accOwned, acc);
      } else if (complemento) {
        CHECK(hab >= 0);
        CHECK_EQ(gasto, (int)ACC_PRICE[hab]);
        CHECK_EQ((int)pet.accOwned, acc | 1 << hab);
      } else {
        CHECK(hab >= 0);
        CHECK_EQ(gasto, (int)ITEM_PRICE[hab]);
        CHECK_EQ(jObjetos(), cosas + 1);
      }
      if (d(30) == 0) pet.points = d(3) ? 600 : 3;
    }
  });
}

TEST(juegos, tienda_sin_companero_y_megapiedra) {
  Placa p;
  p.enciende([] {
    conCompa(6);
    jGranja(143);
    pet.points = 50;
    memset(pet.bag, 0, sizeof(pet.bag));
    pet.bag[ITEM_MEGA_STONE] = 1;
    openShop(1);
    pasa(700);
    jCasilla(9);  // la piedra: la decima casilla de la mochila
    pasa(700);
    CHECK_EQ((int)pet.bag[ITEM_MEGA_STONE], 0);  // megaevoluciona y gasta una
    closeShop();
    pet.regionEggs = 1;
    openShop(2);  // los huevos de region, detras de la cosecha
    pasa(300);
    closeShop();
    // sin compañero: los huevos de la mochila, la tienda y la granja
    pet.vacant = true;
    pasa(1000);
    int8_t filas[10];
    const int n = vacRows(filas);
    auto fila = [&](int i, int x) {
      toca(x, vacY0(n) + i * vacStep(n) + vacStep(n) / 2);
      pasa(700);
    };
    CHECK(n >= 3 && filas[n - 1] == VAC_SHOP);
    toastMsg = nullptr;
    toca(CX, vacY0(n) + 10);  // sin ese huevo: se dice
    CHECK(toastMsg && !strcmp(toastMsg, T(S_NONE_LEFT)));
    pasa(700);
    fila(n - 1, CX - 60);
    CHECK(shopOpen);
    closeShop();
    pasa(700);
    fila(n - 1, CX + 60);
    CHECK(farmOpen);
    CHECK_EQ((int)pet.points, 50);  // nada de esto cuesta
  });
}

TEST(juegos, tienda_usar_la_mochila_y_el_libro) {
  Placa p;
  p.enciende([] {
    conCompa(25);
    pet.points = 100;
    openShop(0);
    toca(400, 50);  // el libro de puntos
    CHECK_EQ((int)shopPage, 4);
    pasa(200);
    toca(233, 200);
    CHECK_EQ((int)shopPage, 4);
    desliza(400, 200, 60, 200);
    CHECK_EQ((int)shopPage, 4);
    desliza(60, 200, 400, 200);
    CHECK_EQ((int)shopPage, 3);
    toca(100, 40);
    CHECK(!shopOpen);
    // cada objeto de la mochila y de la cosecha, tres veces: nunca se gasta mas de uno por toque
    for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = 2;
    pet.sick = true;
    for (int vuelta = 0; vuelta < 3; vuelta++)
      for (int pag = 1; pag <= 2; pag++)
        for (int i = 0; i < (pag == 1 ? SHOP_COUNT : FUN_ITEMS); i++) {
          openShop(pag);
          pasa(100);
          const int item = pag == 1 ? SHOP_LIST[i] : FUN_ITEM0 + i;
          const int antes = pet.bag[item], puntos = pet.points;
          pet.energy = 90;
          jCasilla(i);
          pasa(700);
          if (item != ITEM_MEGA_SHARD && item != ITEM_MEGA_STONE && !eggsAsking())
            CHECK(antes - pet.bag[item] >= 0 && antes - pet.bag[item] <= 1);
          CHECK(pet.points >= puntos);
          if (eggsAsking()) toca(20, 233);
          closeShop();
          pasa(100);
          if (vuelta == 1) pet.trAtk = pet.trDef = pet.trSpe = 100;
          if (vuelta == 2) pet.sleeping = true, pet.shiny = true;
        }
    pet.sleeping = false;
    memset(pet.bag, 0, sizeof(pet.bag));
    openShop(1);
    pasa(100);
    jCasilla(0);  // no queda
    CHECK_EQ(jObjetos(), 0);
    closeShop();
    pet.questEnd = pet.lastSeenEpoch + 999;
    pet.questDex = pet.speciesId;
    pet.bag[ITEM_CANDY] = 1;
    openShop(1);
    jCasilla(0);  // de expedicion no se usa
    CHECK_EQ((int)pet.bag[ITEM_CANDY], 1);
  });
}

// ---------- costumbres ----------

TEST(juegos, costumbres_una_por_una) {
  Placa p;
  p.enciende([] {
    conCompa(25);
    jGranja(143);
    pet.points = 7;
    yardView = true;  // las costumbres son cosa del patio
    pasa(3000);
    CHECK(yardOn());
    auto todas = [] {
      for (int n = 0; n < HB_COUNT; n++) {
        pet.energy = pet.joy = pet.fullness = pet.hygiene = 90;
        lastInteract = millis();  // que no se atenue (atenuada no hace nada)
        consola("HABIT " + std::to_string(n));
        apunta(2) = n;  // si iba andando, primero llega
        CHECK(pasaHasta(40000, [] { return beh.activity == ACT_HABIT && (int)hab.id == (int)apunta(2); }));
        mockAdvanceMillis(2000);
        for (int k = 0; k < (int)apunta(1); k++) pasa(700);
      }
    };
    apunta(1) = 8;
    todas();
    CHECK_EQ((int)pet.points, 7);  // las costumbres no dan ni quitan puntos
    consola("SEASON 3");
    consola("PHASE 3");
    apunta(1) = 2;  // de noche en otoño, solo un vistazo a cada una
    todas();
    CHECK_EQ((int)pet.points, 7);
    CHECK(mainScreenFree());
  });
}

// ---------- el portal Wi-Fi ----------

static std::string jWifi(const char *k) {
  Preferences p;
  p.begin("wifi", true);
  String s = p.getString(k, "");
  p.end();
  return s.c_str();
}

TEST(juegos, portal_guardar_borrar_y_tres_redes) {
  Placa p;
  p.enciende([] {
    conCompa();
    gRed.cerca = { { "casa <b>\"1\"", -60 }, { "我家", -40 }, { "我家", -70 }, { "", -30 }, { "vecino", -80 } };
    consola("LANG " + std::to_string((int)LANG_ZH));
    auto abre = [] {
      wifiPortalStart(pet.easyRegions);
      CHECK(wifiPortalActive());
      pasa(300);
    };
    abre();
    Respuesta r = redPide("GET", "/");
    CHECK_EQ(r.code, 200);
    CHECK(r.body.find("casa &lt;b&gt;&quot;1&quot;") != std::string::npos);  // escapada
    CHECK(r.body.find("casa <b>") == std::string::npos);
    CHECK(r.body.find("我家") != std::string::npos && r.body.find("我家") < r.body.find("vecino"));
    CHECK(r.body.find("我家", r.body.find("我家") + 1) == std::string::npos);
    CHECK(r.body.find("（已保存）") == std::string::npos);
    auto mal = [](std::map<std::string, std::string> a) {
      CHECK_EQ(redPide("POST", "/save", a).code, 400);
      CHECK(wifiPortalActive());
    };
    mal({});  // sin ninguna red
    mal({ { "ssid", "-" } });
    mal({ { "ssid", std::string(33, 'a') } });
    mal({ { "ssid", "x" }, { "pass", std::string(65, 'a') } });
    mal({ { "ssid", "x" }, { "mcp", "http://mal" } });
    mal({ { "ssid", "x" }, { "chess", "no vale!" } });
    mal({ { "ssid", "x" }, { "city", std::string(181, 'a') } });
    CHECK_STREQ(jWifi("ssid").c_str(), "");
    CHECK_EQ(redPide("POST", "/save", { { "ssid", " 我家 " }, { "pass", "p1" }, { "ssid2", "cole" }, { "pass2", "p2" },
                                       { "ssid3", "movil" }, { "pass3", "p3" }, { "mcp", "wss://x/y?t=1" },
                                       { "chess", " Ash_K " }, { "city", "里昂，法国" }, { "easy", "1" },
                                       { "ptz", "Asia/Tokyo" } }).code, 200);
    CHECK(pasaHasta(10000, [] { return !wifiPortalActive(); }));  // se cierra solo
    CHECK_STREQ(jWifi("ssid").c_str(), "我家");
    CHECK_STREQ(jWifi("pass2").c_str(), "p2");
    CHECK_STREQ(jWifi("ssid3").c_str(), "movil");
    CHECK(pet.easyRegions);
    char u[CHESS_USER_MAX + 1];
    CHECK(chessAccount(u, sizeof(u)));
    CHECK_STREQ(u, "ash_k");
    {
      Preferences q;
      q.begin("place", true);
      CHECK_STREQ(q.getString("q", "").c_str(), "里昂,法国");
      q.end();
    }
    pasa(3000);
    // vacio deja lo que habia; "-" borra
    abre();
    r = redPide("GET", "/");
    CHECK(r.body.find("（已保存）") != std::string::npos);
    CHECK(r.body.find("里昂,法国") != std::string::npos);
    CHECK(r.body.find(" checked") != std::string::npos);
    CHECK_EQ(redPide("POST", "/save", { { "ssid2", "-" }, { "mcp", "-" }, { "chess", "-" }, { "city", "-" } }).code, 200);
    CHECK(pasaHasta(10000, [] { return !wifiPortalActive(); }));
    CHECK_STREQ(jWifi("ssid").c_str(), "我家");
    CHECK_STREQ(jWifi("pass").c_str(), "p1");
    CHECK_STREQ(jWifi("ssid2").c_str(), "");
    CHECK_STREQ(jWifi("pass2").c_str(), "");
    CHECK_STREQ(jWifi("ssid3").c_str(), "movil");
    CHECK(!mcpConfigured());
    CHECK(!pet.easyRegions);
    pasa(3000);
    consola("LANG 0");
    abre();
    CHECK(redPide("GET", "/nada").body.find(" - saved") != std::string::npos);
    toca(233, 233);  // tocar cierra
    CHECK(!wifiPortalActive());
    pasa(3000);
    abre();
    pasa(5 * 60000 + 1000);  // y solo, a los 5 minutos
    CHECK(!wifiPortalActive());
  });
}

// ---------- ajedrez ----------

static std::string jPartida(uint32_t fin, const char *resultado, const char *tc = "600") {
  return "{\"end_time\":" + std::to_string(fin) + ",\"time_control\":\"" + tc +
         "\",\"white\":{\"username\":\"yo_mismo\",\"result\":\"" + resultado +
         "\"},\"black\":{\"username\":\"otro\",\"result\":\"x\"}}";
}
// un chess.com de mentira: las partidas por mes ("/2026/12")
static std::map<std::string, std::string> jMeses;
static int jRapid = 800;
static void jChess(Placa &p) {
  ponWifi(p);
  const char *u = "yo_mismo";
  p.nvs["chess"]["user"].assign(u, u + strlen(u) + 1);
}
static void jSirve() {
  hayWifi();
  gRed.servidor = [](const std::string &, const std::string &url, const std::string &) -> Respuesta {
    if (url.find("api.chess.com") == std::string::npos) return { -1, "" };
    if (url.find("/stats") != std::string::npos)
      return { 200, "{\"chess_rapid\":{\"best\":{\"rating\":" + std::to_string(jRapid) + "}}}" };
    const size_t k = url.find("/games/");
    return { 200, "{\"games\":[" + jMeses[url.substr(k + 7)] + "]}" };
  };
}
static uint32_t jHoy() { return (uint32_t)time(nullptr); }
static void jSync() {
  const uint32_t n = gRed.pedidas.size();
  consola("SYNC");
  pasaHasta(60000, [n] { return gRed.pedidas.size() > n; });
  pasa(6000);
}

TEST(juegos, ajedrez_partidas_records_y_fallos) {
  Placa p;
  jChess(p);
  p.enciende([] {
    jSirve();
    conCompa();
    CHECK(pasaHasta(60000, [] { return chessSyncDay() != 0; }));
    pet.points = 0;
    jMeses["2026/12"] = jPartida(jHoy() - 100, "win") + "," + jPartida(jHoy() - 90, "stalemate") + "," +
                        jPartida(jHoy() - 80, "resigned", "1/86400") + "," + jPartida(jHoy() - 70, "win", "180") + "," +
                        jPartida(jHoy() - 60, "win", "-");
    jRapid = 905;
    jSync();
    CHECK_EQ((int)pet.points, 10 + 7 + 5 + PTS_BEST_RATING + PTS_HUNDRED);
    const int puntos = pet.points;
    jSync();  // lo mismo otra vez no paga
    CHECK_EQ((int)pet.points, puntos);
    ChessState antes, st;
    chessLoad(antes);
    jMeses["2026/12"] += "," + jPartida(jHoy() - 10, "win");
    // sin internet, JSON roto, respuesta cortada, respuesta vacia y 404: nada cambia
    auto nada = [&](int code, const std::string &body, bool cortada) {
      auto bueno = gRed.servidor;
      gRed.servidor = [=](const std::string &, const std::string &url, const std::string &) -> Respuesta {
        if (url.find("api.chess.com") == std::string::npos) return { -1, "" };
        Respuesta r{ code, body };
        r.cortada = cortada;
        return r;
      };
      toastMsg = nullptr;
      jSync();
      CHECK_EQ((int)pet.points, puntos);
      chessLoad(st);
      CHECK_EQ(st.watermark, antes.watermark);
      CHECK(toastMsg && !strcmp(toastMsg, T(S_SYNC_FAIL)));
      gRed.servidor = bueno;
    };
    nada(200, "{\"games\": [", false);
    nada(200, "{\"chess_rapid\":{\"best\":{\"rating\":1500}}}", true);
    nada(200, "{", true);  // dice que manda algo y cierra sin dar nada
    nada(200, "", false);
    nada(404, "", false);
    gRed.internet = false;
    nada(200, "{}", false);
    gRed.internet = true;
    jSync();
    CHECK_EQ((int)pet.points, puntos + 10);
    CHECK_EQ(netStackFree(), 4096u);
    CHECK(consola("HEALTH").find("net=4096") != std::string::npos);
  });
}

TEST(juegos, ajedrez_el_registro_no_lleva_el_usuario) {
  Placa p;
  jChess(p);
  p.enciende([] {
    jSirve();
    conCompa();
    CHECK(pasaHasta(60000, [] { return chessSyncDay() != 0; }));
    ChessReport rep;
    mockSerialCapture(true);
    CHECK(chessSync(pet, rep));
    const std::string log = mockSerialOutput();
    mockSerialCapture(false);
    CHECK(log.find("api.chess.com") != std::string::npos);
    CHECK(log.find("yo_mismo") == std::string::npos);
  });
}

TEST(juegos, ajedrez_meses_sin_jugar) {
  Placa p;
  jChess(p);
  p.enciende([] {
    jSirve();
    conCompa();
    CHECK(pasaHasta(60000, [] { return chessSyncDay() != 0; }));
    pet.points = 0;
    ChessState st;
    chessLoad(st);
    st.watermark = jHoy() - 200 * 86400;  // lleva medio año sin jugar
    chessSave(st);
    jMeses["2026/12"] = jPartida(jHoy() - 100, "win");
    for (int i = 0; i < 4 && !pet.points; i++) jSync();
    CHECK_EQ((int)pet.points, 10);
  });
}

TEST(juegos, ajedrez_corte_de_luz_sin_perder_puntos) {
  Placa base;
  jChess(base);
  base.enciende([] {
    jSirve();
    conCompa();
    CHECK(pasaHasta(60000, [] { return chessSyncDay() != 0; }));
    pet.chessMedals(20, true);  // las medallas de ajedrez ya puestas (ganar una guardaria de paso)
    pet.points = 0;
    pet.flushSave();
  });
  for (int corte = 1; corte < 60; corte++) {
    Placa p = base;
    apunta(0) = 0;
    const Fin f = p.enciendeYMira([corte] {
      jSirve();
      ChessState antes;
      chessLoad(antes);
      apunta(1) = antes.watermark + 5;  // a que hora acabo la partida (antes del NTP aqui no hay hora)
      jMeses["2026/12"] = jPartida(apunta(1), "win");
      mockNvsCutAt(corte);
      apunta(3) = pet.points;
      ChessReport rep;
      chessSync(pet, rep);
      mockNvsCutAt(0);
      apunta(0) = 1;
    });
    const bool entera = apunta(0);  // ya no quedaban escrituras que cortar: se apaga justo despues
    CHECK(entera || f == F_CORTE);
    p.enciende([] {
      jSirve();
      ChessState st;
      chessLoad(st);
      if (pet.points < apunta(3) + 10) CHECK(st.watermark < (uint32_t)apunta(1));  // no contada aun: se contara
    });    if (entera) break;
  }
}

// ---------- el movil ----------

TEST(juegos, movil_hockey_premio_y_pasos) {
  Placa p;
  ponWifi(p);
  p.enciende([] {
    hayWifi();
    conCompa();
    CHECK(pasaHasta(60000, [] { return redPide("GET", "/").code == 200; }));
    const std::string k = std::to_string(phoneStepsCode());
    CHECK(phoneStepsCode() >= 1000 && phoneStepsCode() <= 9999);
    auto pide = [&](const char *ruta, const char *n, const std::string &v) {
      const int c = redPide("GET", ruta, { { "k", k }, { n, v } }).code;
      pasa(200);
      return c;
    };
    pet.points = 0;
    CHECK_EQ(redPide("GET", "/hockey", { { "k", "1" }, { "min", "30" } }).code, 403);
    CHECK_EQ(redPide("GET", "/reward", { { "k", "1" }, { "pts", "5" } }).code, 403);
    CHECK_EQ(pide("/hockey", "min", "0"), 400);
    CHECK_EQ(pide("/hockey", "min", "181"), 400);
    CHECK_EQ(pide("/reward", "pts", "-1"), 400);
    CHECK_EQ(pide("/reward", "pts", std::to_string(REWARD_PTS_REQ + 1)), 400);
    CHECK_EQ(pide("/steps", "n", "-3"), 400);
    CHECK_EQ(pide("/steps", "n", "200001"), 400);
    CHECK_EQ((int)pet.points, 0);
    CHECK_EQ(pide("/hockey", "min", "12"), 200);
    CHECK_EQ((int)pet.points, 12 / HOCKEY_MIN_PER_PT);
    CHECK_EQ(pide("/hockey", "min", "180"), 200);
    CHECK_EQ((int)pet.points, HOCKEY_PTS_MAX);
    CHECK_EQ(pide("/hockey", "min", "30"), 200);  // el tope del dia
    CHECK_EQ((int)pet.points, HOCKEY_PTS_MAX);
    CHECK_EQ(pide("/reward", "pts", "0"), 200);
    CHECK_EQ(pide("/reward", "pts", "40"), 200);
    CHECK_EQ((int)pet.points, HOCKEY_PTS_MAX + 40);
    CHECK_EQ(pide("/steps", "n", "500"), 200);
    CHECK_EQ(pide("/steps", "n", "400"), 200);  // menos que antes: no resta
    CHECK_EQ(pet.stepsToday, 500u);
    CHECK_EQ(redPide("GET", "/").body, std::string("TamaPoke"));
  });
  p.enciende([] { CHECK_EQ((int)pet.points, HOCKEY_PTS_MAX + 40); });  // ya estaba guardado
}

// ---------- Stack-chan ----------

static std::string jMcp(const std::string &json) {
  const size_t n = gRed.aStack.size();
  redStack(json);
  if (!pasaHasta(8000, [n] { return gRed.aStack.size() > n; })) return "";
  return gRed.aStack.back();
}
static std::string jUsa(const char *tool, const std::string &args = "{}") {
  static int id = 10;
  return jMcp("{\"jsonrpc\":\"2.0\",\"id\":" + std::to_string(++id) + ",\"method\":\"tools/call\",\"params\":{\"name\":\"" +
              tool + "\",\"arguments\":" + args + "}}");
}
static bool jTiene(const std::string &s, const std::string &t) { return s.find(t) != std::string::npos; }
static bool jUtf8(const std::string &s) {
  for (size_t i = 0; i < s.size();) {
    const uint8_t c = s[i];
    const int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
    if (!n || i + n > s.size()) return false;
    for (int k = 1; k < n; k++)
      if (((uint8_t)s[i + k] & 0xC0) != 0x80) return false;
    i += n;
  }
  return true;
}

TEST(juegos, stackchan_cada_orden) {
  Placa p;
  ponWifi(p);
  const char *u = "ws://xiaozhi:81/mcp/?token=1";
  p.nvs["wifi"]["mcp"].assign(u, u + strlen(u) + 1);
  p.enciende([] {
    hayWifi();
    conCompa(25);
    jGranja(143);
    CHECK(pasaHasta(60000, redStackUp));
    CHECK(jTiene(jMcp("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{}}"), "TamaPoke"));
    CHECK(jTiene(jMcp("{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"ping\"}"), "result"));
    const std::string lista = jMcp("{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/list\"}");
    for (const char *t : { "tamapoke_status", "tamapoke_care", "tamapoke_info", "tamapoke_buy" }) CHECK(jTiene(lista, t));
    CHECK(jTiene(jMcp("{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"nada\"}"), "-32601"));
    CHECK(jTiene(jUsa("tamapoke_nada"), "-32602"));
    CHECK(jTiene(jUsa("tamapoke_care", "{\"action\":\"volar\"}"), "-32602"));
    const size_t n = gRed.aStack.size();
    redStack("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}");
    redStack("no es json");
    pasa(2000);
    CHECK_EQ(gRed.aStack.size(), n);
    auto cuida = [](const char *a) { return jUsa("tamapoke_care", std::string("{\"action\":\"") + a + "\"}"); };
    pet.points = 100;
    CHECK(jTiene(jUsa("tamapoke_status"), "积分 100"));
    pet.fullness = 40;
    CHECK(jTiene(cuida("feed"), "喂了一颗树果"));
    CHECK(pet.fullness > 40);
    pet.joy = 40;
    cuida("play");
    CHECK(pet.joy > 40);
    pet.hygiene = 30;
    cuida("bath");
    CHECK(pasaHasta(20000, [] { return pet.hygiene > 30; }));
    cuida("pet");
    cuida("sleep");
    CHECK(pet.sleeping);
    CHECK(jTiene(cuida("feed"), "睡觉"));
    cuida("wake");
    CHECK(!pet.sleeping);
    memset(pet.bag, 0, sizeof(pet.bag));
    cuida("candy");
    cuida("medicine");
    CHECK_EQ(jObjetos(), 0);
    pet.bag[ITEM_CANDY] = 2;
    cuida("candy");
    CHECK_EQ((int)pet.bag[ITEM_CANDY], 1);
    pet.sick = true;
    pet.bag[ITEM_MEDICINE] = 1;
    cuida("medicine");
    CHECK(!pet.sick);
    CHECK_EQ((int)pet.bag[ITEM_MEDICINE], 0);
    // comprar: lo gastado es lo que llega
    static const char *const COSA[4] = { "candy", "medicine", "strength_potion", "speed_potion" };
    static const int ITEM[4] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD };
    for (int i = 0; i < 4; i++) {
      pet.points = 100;
      const int antes = pet.bag[ITEM[i]];
      CHECK(jTiene(jUsa("tamapoke_buy", std::string("{\"item\":\"") + COSA[i] + "\",\"count\":99}"), "买了"));
      CHECK_EQ((int)pet.bag[ITEM[i]], antes + MCP_BUY_MAX);
      CHECK_EQ((int)pet.points, 100 - MCP_BUY_MAX * ITEM_PRICE[ITEM[i]]);
    }
    pet.points = 1;
    CHECK(jTiene(jUsa("tamapoke_buy", "{\"item\":\"candy\"}"), "积分不够"));
    CHECK_EQ((int)pet.points, 1);
    CHECK(jTiene(jUsa("tamapoke_buy", "{\"item\":\"shiny_charm\"}"), "语音只能买"));
    CHECK(jTiene(jUsa("tamapoke_info", "{\"kind\":\"chess\"}"), "还没有同步过"));
    ChessReport rep;
    rep.games = 3, rep.wins = 2, rep.gamePts = 25;
    chessSaveReport(rep, pet.lastSeenEpoch / 86400);
    CHECK(jTiene(jUsa("tamapoke_info", "{\"kind\":\"chess\"}"), "25"));
    CHECK(jUsa("tamapoke_info", "{\"kind\":\"pokedex\"}").size() > 20);
    CHECK(jTiene(jUsa("tamapoke_info", "{\"kind\":\"farm\"}"), "Lv."));
    // la mochila a tope: el estado llega entero y en UTF-8
    for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = 999;
    pet.points = 100000;
    const std::string st = jUsa("tamapoke_status");
    CHECK(jTiene(st, "步。"));
    CHECK(jUtf8(st));
    // y si no cupiera, se corta por un caracter entero
    for (size_t cap = 20; cap < 90; cap++) {
      char out[100];
      StackchanCtx ctx;
      ctx.name = "皮卡丘";
      stackchanTool(pet, MCP_STATUS, 0, 0, ctx, out, cap);
      CHECK(jUtf8(out));
    }
    // apagada la pantalla, una orden la enciende
    botonPwr();
    CHECK(screenOff);
    cuida("pet");
    CHECK(!screenOff);
    // el bucle parado: se dice que esta ocupado
    CHECK(!netSleepTake());  // con la radio puesta no se duerme
  });
}

// ---------- tiempo, lugar y redes ----------

TEST(juegos, lugar_zona_y_redes) {
  Place pl;
  auto lee = [&](const char *j, bool ip) {
    JsonDocument d;
    deserializeJson(d, j);
    return ip ? placeFromIp(d.as<JsonVariantConst>(), pl) : placeParse(d.as<JsonVariantConst>(), pl);
  };
  CHECK(lee("{\"results\":[{\"name\":\"Lyon\",\"admin1\":\"ARA\",\"country\":\"France\",\"latitude\":45.75,"
            "\"longitude\":4.85,\"timezone\":\"Europe/Paris\"}]}", false));
  CHECK(!lee("{\"results\":[]}", false));
  CHECK(!lee("{}", false));
  CHECK(lee("{\"city\":\"Kyoto\",\"region\":\"26\",\"country_name\":\"Japan\",\"latitude\":35.0,\"longitude\":135.8,"
            "\"timezone\":\"Asia/Tokyo\"}", true));
  CHECK(!lee("{\"error\":true}", true));
  CHECK(zoneOk("Asia/Tokyo"));
  CHECK(!zoneOk("UTC"));
  CHECK(!zoneOk("Etc/GMT+4"));
  char z[24];
  zoneCity("America/Argentina/Buenos_Aires", z, sizeof(z));
  CHECK_STREQ(z, "Buenos Aires");
  char u[10];
  urlEncode("a b里", u, sizeof(u));
  const size_t n = strlen(u);
  CHECK(n < sizeof(u));
  CHECK(!(n && u[n - 1] == '%') && !(n > 1 && u[n - 2] == '%'));  // ni medio %XX
  // el orden de las redes: las que se ven por señal; si ninguna, la ultima buena o la primera
  const char *saved[3] = { "a", "", "c" };
  const char *vistas[2] = { "c", "a" };
  const int16_t rssi[2] = { -40, -70 };
  uint8_t o[3];
  CHECK_EQ((int)wifiOrder(saved, vistas, rssi, 2, -1, o), 2);
  CHECK(o[0] == 2 && o[1] == 0);
  CHECK_EQ((int)wifiOrder(saved, vistas, rssi, 0, 2, o), 1);
  CHECK_EQ((int)o[0], 2);
  CHECK_EQ((int)wifiOrder(saved, vistas, rssi, 0, 1, o), 1);
  CHECK_EQ((int)o[0], 0);
}

TEST(juegos, ciudad_del_portal_y_tres_redes) {
  Placa p;
  const char *k[][2] = { { "ssid", "lejos" }, { "pass", "x" }, { "ssid2", "casa" }, { "pass2", "clave" } };
  for (auto &e : k) p.nvs["wifi"][e[0]].assign(e[1], e[1] + strlen(e[1]) + 1);
  const char *q = "Lyon, France";
  p.nvs["place"]["q"].assign(q, q + strlen(q) + 1);
  p.enciende([] {
    hayWifi();
    gRed.servidor = [](const std::string &, const std::string &url, const std::string &) -> Respuesta {
      if (url.find("geocoding-api") != std::string::npos)
        return { 200, "{\"results\":[{\"name\":\"Lyon\",\"country\":\"France\",\"latitude\":45.75,\"longitude\":4.85,"
                      "\"timezone\":\"Europe/Paris\"}]}" };
      return { -1, "" };
    };
    conCompa();
    CHECK(pasaHasta(60000, [] { return weatherNow().valid; }));
    Preferences pr;
    pr.begin("place", true);
    CHECK(pr.getString("name", "").startsWith("Lyon"));
    CHECK_STREQ(pr.getString("q", "").c_str(), "");
    pr.end();
    for (auto &url : gRed.pedidas)
      if (url.find("api.open-meteo.com/v1/forecast") != std::string::npos) CHECK(url.find("45.75") != std::string::npos);
  });
}
