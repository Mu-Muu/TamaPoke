// "见面" con dos placas: jugar, regalar, cambiar, carreras, gimnasios y lo guardado

static void am_dos(Placa &a, const std::function<void()> &fa, Placa &b, const std::function<void()> &fb, Fin *finB = nullptr) {
  for (int i = 0; i < 64; i++) apunta(i) = 0;
  enciendeDos(a, fa, b, fb, finB);
}
// las dos placas se esperan aqui
static void am_junto() {
  const uint32_t n = ++apunta(62 + turnoDe());
  CHECK(pasaHasta(120000, [=] { return apunta(63 - turnoDe()) >= n; }));
  pasa(100);
}

static void am_granja(std::initializer_list<int> dex) {
  for (int d : dex) {
    PetRec r;
    memset(&r, 0, sizeof(r));
    r.ver = PET_REC_VER;
    r.speciesId = d;
    r.bornEpoch = 1000 + d;
    r.farmEpoch = pet.lastSeenEpoch;
    r.geneAtk = r.geneDef = r.geneSpe = 100;
    CHECK(farmPut(pet, r));
  }
  pet.flushSave();
}
static bool am_tiene(int dex) {
  for (int i = 0; i < farmCount(); i++)
    if (farmAt(i).speciesId == dex) return true;
  return false;
}

// dos placas ya amigas (una vez para todas las pruebas): A con Pikachu, B con Charmander, cada una con su granja
struct AmPar { Placa a, b; };
static const AmPar &am_amigas() {
  static AmPar *p = nullptr;
  if (!p) {
    p = new AmPar;
    p->b.id = 2;
    auto vive = [] {
      conCompa(turnoDe() ? 4 : 25);
      if (turnoDe()) am_granja({ 39, 43, 52, 54, 58, 60, 63, 133 });
      else am_granja({ 1, 7, 10, 13, 16, 19, 21 });
      CHECK(seVen());
      am_junto();
      closeLink();
      pasa(300);
      pet.flushSave();
    };
    am_dos(p->a, vive, p->b, vive);
  }
  return *p;
}

// abrir "见面" y, ya a la vista el amigo, su pagina
static void am_pagina() {
  openLink();
  CHECK(pasaHasta(30000, [] { return linkFriendNearby(0) >= 0 && linkNearby(linkFriendNearby(0)).caps & CAP_TRADE; }));
  pasa(700);
  toca(233, LK_ROW_Y0 + 20);
  pasa(600);
  CHECK(friendScreenOpen());
}
static void am_reune() { am_pagina(); am_junto(); }
static void am_adios() { am_junto(); closeLink(); pasa(200); }

static void am_fila(int r) { toca(233, FPM_Y0 + r * FPM_STEP + 24); }
static void am_si() { toca(168, 278); }
static void am_no() { toca(300, 278); }
static void am_desliza() { desliza(120, 233, 400, 233); }
static void am_celda(int k) { toca(FPK_X0 + k % 3 * FPK_CELL + 44, FPK_Y0 + k / 3 * FPK_CELL + 44); }
static void am_va() { toca(CX - 80, FPT_BTN_Y + 26); }  // "交换"
static void am_nova() { toca(CX + 80, FPT_BTN_Y + 26); }
template <class F> static bool am_espera(uint32_t ms, F f) { return pasaHasta(ms, f); }

// ---------- jugar juntos ----------
TEST(amigos, juegan_chocan_y_el_premio_es_una_vez_al_dia) {
  Placa a = am_amigas().a, b = am_amigas().b;
  auto vive = [] {
    const bool yo = !turnoDe();
    am_reune();
    CHECK_EQ(photoCount(), 1);  // la del dia en que se conocieron
    pet.joy = 40;
    uint16_t vinculo = pet.bond;
    for (int vez = 0; vez < 2; vez++) {
      if (yo) am_fila(FPM_PLAY);
      CHECK(am_espera(5000, [] { return fpStage == FP_PLAY; }));
      am_junto();
      pasa(700);
      toca(140, PET_GROUND - 40);
      CHECK(am_espera(1500, [] { return fpFiveAt != 0; }));  // chocan las dos
      pasa(2500);
      toca(140, PET_GROUND - 40);
      pasa(300);
      CHECK(am_espera(20000, [] { return fpStage == FP_MENU; }));
      am_fila(FPM_GIFT);  // el toque que aun venia no abre nada
      CHECK_EQ((int)fpStage, (int)FP_MENU);
      am_junto();
      pasa(700);
      if (vez == 0) {
        CHECK(pet.bond >= vinculo + 3);
        vinculo = pet.bond;
      }
    }
    CHECK(pet.joy >= 54 && pet.joy <= 55);  // solo la primera del dia
    CHECK_EQ((int)pet.bond, vinculo);
    CHECK_EQ(photoCount(), 1);
    am_adios();
    // al dia siguiente, otra foto y otra vez premio
    horaSalta(86400);
    pasa(500);
    am_reune();
    CHECK(am_espera(5000, [] { return photoCount() == 2; }));
    am_fila(FPM_PHOTO);
    pasa(600);
    FriendPhoto f;
    CHECK(photoGet(0, f));
    CHECK_STREQ(f.name, linkFriendAt(0).name);
    CHECK_EQ((int)f.frSpecies, yo ? 4 : 25);
    for (int i = 0; i < 6; i++) CHECK(photoAdd(f));
    fpPhotoN = photoCount();
    desliza(400, 233, 60, 233);  // la segunda pagina
    pasa(200);
    CHECK_EQ((int)fpPhotoPage, 1);
    toca(233, 200);
    am_desliza();
    CHECK_EQ((int)fpPhotoPage, 0);
    am_desliza();
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    am_desliza();
    CHECK(!friendScreenOpen());
    am_adios();
  };
  am_dos(a, vive, b, vive);
}

TEST(amigos, a_quien_no_puede_jugar_no_se_le_quita_la_pantalla) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    am_junto();  // B: dormido y eligiendo regalo
    am_fila(FPM_PLAY);
    am_junto();
    CHECK_EQ((int)fpStage, (int)FP_PLAY);  // juega solo
    am_desliza();
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    pet.sleeping = true;
    am_fila(FPM_PLAY);
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    am_adios();
  }, b, [] {
    am_reune();
    am_fila(FPM_GIFT);
    pet.sleeping = true;
    am_junto();
    am_junto();
    pasa(500);
    CHECK_EQ((int)fpStage, (int)FP_GIFT);
    am_adios();
  });
}

// ---------- regalos: ni uno de mas ni uno de menos ----------
TEST(amigos, un_regalo_nunca_se_duplica_ni_se_pierde) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    for (int i = 0; i < 3; i++) pet.bag[i] = 5;
    am_reune();
    for (int ronda = 0; ronda < 6; ronda++) {
      apunta(0) = apunta(1) = apunta(2) = 0;
      am_junto();
      const uint16_t tenia = pet.bag[0];
      am_fila(FPM_GIFT);
      am_fila(FPM_GIFT);  // doble toque: no pregunta por el de debajo
      CHECK(fpGiftAsk < 0);
      pasa(600);
      am_celda(0);
      am_celda(0);
      toca(FP_GRID_X + 40, FP_GRID_Y + 40);
      CHECK(fpGiftAsk >= 0);
      fpGiftAsk = -1;
      pasa(600);
      toca(FP_GRID_X + 40, FP_GRID_Y + 40);
      pasa(430);
      am_si();  // medio segundo despues: aun sin haberla visto
      CHECK(!fpGift.on);
      pasa(200);
      am_si();
      CHECK(fpGift.on);
      CHECK_EQ(pet.bag[0], tenia);  // sigue en la mochila hasta el si
      toca(233, 233);
      am_desliza();
      CHECK(fpGift.on);
      CHECK(am_espera(40000, [] { return !fpGift.on; }));
      apunta(2) = millis();
      am_junto();
      CHECK_EQ(pet.bag[0] + apunta(0), 10u);  // entre las dos, los mismos
      CHECK_EQ(pet.bag[0], tenia - (ronda == 0 ? 1 : 0));
      if (ronda == 3) CHECK(apunta(1) && apunta(1) < apunta(2));  // la pregunta se va antes de que el otro lo deje
      am_desliza();
      pasa(600);
    }
    am_adios();
  }, b, [] {
    pet.bag[0] = 5;
    am_reune();
    for (int ronda = 0; ronda < 6; ronda++) {
      am_junto();
      CHECK(am_espera(20000, [] { return fpIn == FPI_GIFT; }));
      am_si();  // sale sola: el toque que ya venia no contesta
      CHECK_EQ((int)fpIn, (int)FPI_GIFT);
      pasa(700);
      if (ronda == 0) am_si();
      if (ronda == 1) am_no();
      if (ronda == 2) am_desliza();
      if (ronda == 4) { closeLink(); pasa(500); }
      if (ronda == 5) {  // tarjeta NVS sin leer al arrancar: no se acepta lo que no se podria guardar
        mockNvsFail("bag", 1000);
        pet.begin();
        mockNvsFail(nullptr, 0);
        CHECK(pet.sinBolsa());
        pet.bag[0] = 6;
        am_si();
      }
      CHECK(am_espera(40000, [] { return fpIn == FPI_NONE; }));
      apunta(1) = millis();
      apunta(0) = pet.bag[0];
      am_junto();
      if (ronda == 4) am_pagina();
    }
    am_adios();
  });
}

// la luz se va en cualquier escritura al coger un regalo: como mucho una copia, nunca se pierde
TEST(amigos, apagon_al_coger_un_regalo_no_lo_pierde) {
  for (int corte = 1; corte <= 3; corte++) {
    Placa a = am_amigas().a, b = am_amigas().b;
    Fin fin;
    am_dos(a, [] {
      pet.bag[0] = 5;
      am_reune();
      am_fila(FPM_GIFT);
      pasa(600);
      toca(FP_GRID_X + 40, FP_GRID_Y + 40);
      pasa(700);
      am_si();
      CHECK(am_espera(40000, [] { return !fpGift.on; }));
      pet.flushSave();
    }, b, [=] {
      pet.bag[0] = 0;
      pet.flushSave();
      am_reune();
      CHECK(am_espera(20000, [] { return fpIn == FPI_GIFT; }));
      pasa(700);
      mockNvsCutAt(corte);
      am_si();
      pasa(1000);
    }, &fin);
    CHECK_EQ((int)fin, (int)F_CORTE);
    uint32_t total = 0;
    a.enciende([] { apunta(5) = pet.bag[0]; });
    total = apunta(5);
    b.enciende([] { apunta(5) = pet.bag[0]; });
    CHECK(total + apunta(5) >= 5);
  }
}

// ---------- cambiar uno de la granja ----------
TEST(amigos, cambian_uno_por_otro_sin_toques_de_mas) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    am_fila(FPM_TRADE);
    toca(233, FPM_Y0 + 2 * FPM_STEP + 24);  // doble toque: no ofrece el de debajo
    CHECK(!fpTr.active());
    pasa(600);
    am_celda(0);  // Bulbasaur
    CHECK(fpTr.active());
    CHECK(am_espera(30000, [] { return fpStage == FP_TRADE && fpTr.st == TR_PAIR; }));
    am_va();  // "交换" sale solo: no vale sin mirarlo
    CHECK(!fpTr.iOk);
    pasa(700);
    am_va();
    CHECK(am_espera(30000, [] { return fpTrDoneAt != 0; }));
    friendLoop(fpTrDoneAt - 1);  // el "hecho" del otro llega con un reloj posterior al de la vuelta: la fiesta sigue
    CHECK_EQ((int)fpStage, (int)FP_TRADE);
    pasa(1500);
    CHECK_EQ((int)fpStage, (int)FP_TRADE);  // la fiesta se ve un rato
    am_va();
    am_desliza();
    CHECK(am_espera(3000, [] { return fpStage == FP_MENU; }));
    am_fila(FPM_GYM);  // el dedo que tocaba la fiesta no abre nada
    CHECK(!gymsOpen);
    am_adios();
    CHECK(am_tiene(63) && !am_tiene(1) && farmCount() == 7);
  }, b, [] {
    am_reune();
    CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
    am_si();  // la pregunta sale sola
    CHECK_EQ((int)fpIn, (int)FPI_TRADE);
    pasa(700);
    am_si();
    CHECK_EQ((int)fpStage, (int)FP_TRADE_PICK);
    pasa(410);  // medio segundo despues aun es pronto
    am_si();  // ahi queda una casilla: no se elige sin verla
    CHECK_EQ((int)fpTr.st, (int)TR_PICK);
    pasa(700);
    am_celda(6);  // abajo, justo donde sale "交换"
    am_va();
    CHECK(fpTr.st == TR_PAIR && !fpTr.iOk);
    pasa(700);
    am_va();
    CHECK(am_espera(30000, [] { return fpTrDoneAt != 0; }));
    CHECK(am_espera(8000, [] { return fpStage == FP_MENU; }));
    am_adios();
    CHECK(am_tiene(1) && !am_tiene(63) && farmCount() == 8);
  });
}

// lo que no cuadra: el que ya se tiene, el mismo, el de la busqueda, decir que no y echarse atras
TEST(amigos, cambios_que_no_pueden_ser_no_tocan_nada) {
  Placa a = am_amigas().a, b = am_amigas().b;
  a.enciende([] { am_granja({ 39, 4, 23 }); });  // A: 1 4 7 10 13 16 19 21 23 39
  b.enciende([] { am_granja({ 7 }); });      // B: 7 39 43 52 54 58 60 63 133
  am_dos(a, [] {
    am_reune();
    am_junto();
    // ofrece uno que el otro ya tiene (7): el otro ni se entera
    am_fila(FPM_TRADE);
    pasa(600);
    am_celda(2);
    CHECK(am_espera(10000, [] { return fpStage == FP_MENU; }));
    CHECK(!fpTr.active());
    am_junto();
    // ofrece el 1; el otro coge primero uno que yo tengo, y el mismo, y luego vale; yo digo que no
    am_junto();
    pasa(700);
    am_fila(FPM_TRADE);
    pasa(600);
    am_celda(0);
    CHECK(am_espera(30000, [] { return fpTr.st == TR_PAIR; }));
    pasa(700);
    am_nova();
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    am_fila(FPM_GYM);  // el dedo sigue ahi: no abre el gimnasio
    CHECK(!gymsOpen);
    am_junto();
    // me echo atras antes de que elija
    pasa(700);
    am_fila(FPM_TRADE);
    pasa(600);
    am_celda(0);
    pasa(300);
    am_junto();
    am_desliza();
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    am_junto();
    // uno que esta de busqueda no se va
    pet.questDex = 1;
    pet.questEnd = pet.lastSeenEpoch + 3600;
    CHECK(!fpIO.remove(1));  // ni un cambio que venga de antes se lo lleva
    CHECK(am_tiene(1));
    pasa(4000);  // el aviso de antes tapa la rejilla
    am_fila(FPM_TRADE);
    pasa(600);
    CHECK_EQ((int)gPanel.px[FPK_Y0 + 44][FPK_X0 + 8], (int)UI_TRACK);  // en gris
    CHECK_EQ((int)gPanel.px[FPK_Y0 + 44][FPK_X0 + 96], (int)UI_WHITE);
    am_celda(0);
    CHECK(!fpTr.active());
    CHECK_EQ((int)fpStage, (int)FP_TRADE_PICK);
    pet.questEnd = 0;
    desliza(400, 233, 60, 233);  // mas de la granja
    CHECK_EQ((int)fpTrPage, 1);
    am_desliza();
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    am_adios();
    CHECK_EQ(farmCount(), 10);
  }, b, [] {
    am_reune();
    pasa(700);
    am_fila(FPM_RACE);  // mirando las carreras
    CHECK(chOpen);
    am_junto();
    am_junto();
    CHECK(chOpen);  // para decir "ya lo tengo" no hace falta sacarle de ahi
    am_desliza();
    CHECK(fpIn == FPI_NONE && fpStage == FP_MENU && !chOpen);
    am_junto();
    CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
    pasa(700);
    am_si();
    pasa(700);
    am_celda(0);  // el 7: A ya lo tiene
    CHECK(am_espera(10000, [] { return fpTr.st == TR_PICK && fpTr.blocked[0] == 7; }));
    am_celda(1);  // sin mirar, no
    CHECK_EQ((int)fpTr.st, (int)TR_PICK);
    pasa(700);
    am_celda(0);  // otra vez el 7: ni se manda
    CHECK_EQ((int)fpTr.st, (int)TR_PICK);
    am_celda(1);  // el 39: tambien
    CHECK(am_espera(10000, [] { return fpTr.st == TR_PICK && fpTr.blocked[1] == 39; }));
    pasa(700);
    am_celda(2);  // el 43 vale
    CHECK(am_espera(10000, [] { return fpStage == FP_MENU; }));  // y A dice que no
    am_celda(4);  // vuelve el menu bajo el dedo
    CHECK(fpStage == FP_MENU && !gymsOpen && !chOpen);
    am_junto();
    // A se echa atras con la rejilla delante
    CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
    pasa(700);
    am_si();
    am_junto();
    CHECK(am_espera(10000, [] { return fpStage == FP_MENU; }));
    am_celda(4);
    CHECK(fpStage == FP_MENU && !gymsOpen && !chOpen);
    am_junto();
    am_adios();
    CHECK_EQ(farmCount(), 9);
  });
}

TEST(amigos, el_que_contesta_tambien_puede_decir_que_no) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    for (int k = 0; k < 3; k++) {
      am_junto();
      am_fila(FPM_TRADE);
      pasa(600);
      am_celda(0);
      CHECK(am_espera(20000, [] { return !fpTr.active(); }));
      am_junto();
      CHECK_EQ((int)fpStage, (int)FP_MENU);
      pasa(700);
    }
    am_adios();
    CHECK_EQ(farmCount(), 7);
  }, b, [] {
    am_reune();
    for (int k = 0; k < 3; k++) {
      am_junto();
      CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
      pasa(700);
      if (k == 0) am_no();
      if (k == 1) am_desliza();
      if (k == 2) {  // si, y en la rejilla lo dejo
        am_si();
        pasa(700);
        am_desliza();
      }
      CHECK(!fpTr.active() && fpStage == FP_MENU);
      am_junto();
      pasa(700);
    }
    am_adios();
    CHECK_EQ(farmCount(), 8);
  });
}

// los dos ofrecen a la vez: sigue uno solo, y nadie se queda en una pantalla sin salida
TEST(amigos, los_dos_ofrecen_a_la_vez) {
  for (int vez = 0; vez < 4; vez++) {  // la primera, buenos; las demas, repetidos y con otra suerte en cada placa
    const bool tiene = vez > 0;
    Placa a = am_amigas().a, b = am_amigas().b;
    a.semilla += vez;
    if (tiene) {  // cada uno ofrece uno que el otro ya tiene
      a.enciende([] { am_granja({ 39 }); });
      b.enciende([] { am_granja({ 1 }); });
    }
    auto vive = [=] {
      am_reune();
      am_fila(FPM_TRADE);
      pasa(600);
      am_junto();
      am_celda(tiene ? (turnoDe() ? 0 : 0) : 1);
      pasa(2000);
      if (tiene) {
        CHECK(!fpTr.active());
        CHECK_EQ((int)fpStage, (int)FP_MENU);  // nadie se queda en una pantalla sin salida
      } else {
        CHECK(fpTr.st == TR_PICK || fpTr.st == TR_ASKED);
        am_junto();
        const bool elige = fpTr.st == TR_PICK;
        if (elige) {
          CHECK_EQ((int)fpIn, (int)FPI_TRADE);
          am_si();
          pasa(700);
          am_celda(2);
        }
        CHECK(am_espera(20000, [] { return fpTr.st == TR_PAIR && fpStage == FP_TRADE; }));
      }
      am_adios();
    };
    am_dos(a, vive, b, vive);
  }
}

// sin contestar: el plazo lo cierra en las dos
TEST(amigos, un_cambio_sin_contestar_se_cierra_solo) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    am_fila(FPM_TRADE);
    pasa(600);
    am_celda(0);
    CHECK(am_espera(70000, [] { return !fpTr.active() && fpStage == FP_MENU; }));
    am_adios();
    CHECK_EQ(farmCount(), 7);
  }, b, [] {
    am_reune();
    CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
    CHECK(am_espera(70000, [] { return fpIn == FPI_NONE && !fpTr.active(); }));
    am_adios();
    CHECK_EQ(farmCount(), 8);
  });
}

// uno que se va a la busqueda o una placa en pruebas (NESTTEST) a mitad de cambio: nadie pierde ninguno
TEST(amigos, un_cambio_que_ya_no_puede_guardarse_no_quita_nada) {
  for (int k = 0; k < 4; k++) {
    Placa a = am_amigas().a, b = am_amigas().b;
    auto vive = [=] {
      const bool yo = !turnoDe();
      am_reune();
      if (yo) {
        am_fila(FPM_TRADE);
        pasa(600);
        am_celda(0);
      } else {
        CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
        pasa(700);
        am_si();
        pasa(700);
        am_celda(0);
      }
      CHECK(am_espera(30000, [] { return fpTr.st == TR_PAIR && fpStage == FP_TRADE; }));
      am_junto();
      if (k == 0 && !yo) pet.frozen = true;
      if (k == 1 && yo) {  // el mio, de busqueda justo ahora
        pet.questDex = 1;
        pet.questEnd = pet.lastSeenEpoch + 3600;
      }
      if (k == 2 && !yo) CHECK(farmPut(pet, fpRecOf(fpTr.theirRec, fpTr.theirLen)));  // ya me llego otro igual
      if (k == 3 && !yo) mockSdFaultAt(1, SDF_FAIL, 1000);
      pasa(700);
      am_va();
      pasa(6000);
      mockSdFaultAt(0, SDF_FAIL);
      pet.frozen = false;
      am_adios();
    };
    am_dos(a, vive, b, vive);
    for (int d : { 1, 39 }) {  // los dos siguen en alguna parte
      a.enciende([=] { apunta(5) = am_tiene(d); });
      const uint32_t n = apunta(5);
      b.enciende([=] { apunta(5) = am_tiene(d); });
      CHECK(n + apunta(5) >= 1);
    }
  }
}

// cambios con paquetes perdidos, cortes de luz y uno que se va: ninguno se pierde
TEST(amigos, ningun_cambio_pierde_uno) {
  Dado d(7);
  for (int i = 0; i < 4; i++) {
    Placa a = am_amigas().a, b = am_amigas().b;
    const uint32_t quien = d(2), como = i % 3, n = 1 + d(como == 1 ? 40 : 6), mal = d(35), t = d(2500);
    auto vive = [=] {
      const bool yo = !turnoDe();
      am_reune();
      perdidas(mal);
      if (yo) {
        am_fila(FPM_TRADE);
        pasa(600);
        am_celda(0);
      } else if (am_espera(20000, [] { return fpIn == FPI_TRADE; })) {
        pasa(700);
        am_si();
        pasa(700);
        am_celda(0);
      }
      if (!am_espera(15000, [] { return fpTr.st == TR_PAIR && fpStage == FP_TRADE; })) return;
      pasa(700);
      if ((uint32_t)turnoDe() == quien) {
        if (como == 0) mockNvsCutAt(n);
        if (como == 1) mockSdFaultAt(n, SDF_CUT_AFTER);
      }
      am_va();
      if ((uint32_t)turnoDe() == quien && como == 2) {
        pasa(t);
        closeLink();
      }
      pasa(4000);
      perdidas(0);
      pasa(2000);
    };
    am_dos(a, vive, b, vive);
    for (int dex : { 1, 39 }) {
      a.enciende([=] { apunta(5) = am_tiene(dex); });
      const uint32_t k = apunta(5);
      b.enciende([=] { apunta(5) = am_tiene(dex); });
      if (!(k + apunta(5) >= 1)) testFail("amigos", 0, "se pierde el " + std::to_string(dex) + " en la vuelta " + std::to_string(i));
    }
  }
}

// uno que esta en la tarjeta aunque no se vea en la granja no se pisa con otro que llega
TEST(amigos, lo_que_hay_en_la_tarjeta_no_se_pisa) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    am_fila(FPM_TRADE);
    pasa(600);
    am_celda(0);
    CHECK(am_espera(10000, [] { return !fpTr.active(); }));
    am_adios();
  }, b, [] {
    mockSdPut("/farm/f0001.bin", "ilegible");
    am_reune();
    pasa(3000);
    CHECK(fpIn == FPI_NONE && !fpTr.active());
    am_adios();
  });
}

// ---------- FRIENDTEST: se prueba sin tocar la partida ----------
TEST(amigos, friendtest_no_cambia_nada) {
  Placa a = am_amigas().a, b = am_amigas().b;
  auto vive = [] {
    const bool yo = !turnoDe();
    consola("FRIENDTEST 1");
    horaSalta(86400);
    pet.bag[0] = 3;
    pet.joy = 40;
    am_reune();
    if (yo) am_fila(FPM_PLAY);
    CHECK(am_espera(5000, [] { return fpStage == FP_PLAY; }));
    CHECK(am_espera(25000, [] { return fpStage == FP_MENU; }));
    am_junto();
    pasa(700);
    if (yo) {
      am_fila(FPM_GIFT);
      pasa(600);
      toca(FP_GRID_X + 40, FP_GRID_Y + 40);
      pasa(700);
      am_si();
      CHECK(am_espera(40000, [] { return !fpGift.on; }));
    } else {
      CHECK(am_espera(20000, [] { return fpIn == FPI_GIFT; }));
      pasa(700);
      am_si();
    }
    am_junto();
    CHECK_EQ((int)pet.bag[0], 3);
    if (!yo) am_junto();
    else {
      am_desliza();
      pasa(700);
      am_fila(FPM_TRADE);
      pasa(600);
      am_celda(0);
      am_junto();
    }
    if (!yo) {
      CHECK(am_espera(20000, [] { return fpIn == FPI_TRADE; }));
      pasa(700);
      am_si();
      pasa(700);
      am_celda(0);
    }
    CHECK(am_espera(30000, [] { return fpTr.st == TR_PAIR && fpStage == FP_TRADE; }));
    pasa(700);
    am_va();
    CHECK(am_espera(30000, [] { return fpTrDoneAt != 0; }));
    CHECK(am_tiene(yo ? 1 : 39) && !am_tiene(yo ? 39 : 1));
    CHECK(pet.joy <= 40);
    CHECK_EQ(photoCount(), 1);
    am_adios();
  };
  am_dos(a, vive, b, vive);
}

// ---------- carreras y gimnasios con el amigo ----------
static void am_carrera() {  // la prueba 0 del menu
  toca(CX - 80, MENU_Y0 + MENU_H / 2);
}

TEST(amigos, corren_juntos_o_dicen_que_no) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    for (int k = 0; k < 5; k++) {
      am_junto();
      am_fila(FPM_RACE);
      CHECK(chOpen);
      pasa(600);
      am_carrera();
      CHECK(am_espera(45000, [] { return chStage != CH_WAIT; }));
      if (k == 4) {
        CHECK(am_espera(60000, [] { return chStage == CH_DONE; }));
        for (int i = 0; i < 3; i++) apunta(i) = (uint32_t)(marks[i] * 100);
      } else CHECK_EQ((int)chStage, (int)CH_MENU);
      am_junto();
      am_junto();
      closeSports();
      am_desliza();
      pasa(700);
      if (!friendScreenOpen()) { toca(233, LK_ROW_Y0 + 20); pasa(700); }
    }
    am_adios();
  }, b, [] {
    am_reune();
    for (int k = 0; k < 5; k++) {
      pet.sleeping = k == 3;
      am_junto();
      if (k != 3) {
        CHECK(am_espera(20000, [] { return fpIn == FPI_RACE; }));
        am_si();  // sale sola
        CHECK_EQ((int)fpIn, (int)FPI_RACE);
        pasa(700);
        if (k == 0) am_no();
        if (k == 1) am_desliza();
        if (k == 2) CHECK(am_espera(40000, [] { return fpIn == FPI_NONE; }));  // nadie contesta
        if (k == 2) { am_si(); CHECK(fpWaitHost < 0 && !chOpen); }
        if (k == 4) {
          am_si();
          CHECK(am_espera(60000, [] { return chStage == CH_DONE; }));
        }
      }
      pet.sleeping = false;
      am_junto();
      if (k == 4) {  // la misma carrera en las dos, cada uno en su carril
        CHECK_EQ((uint32_t)(marks[0] * 100), apunta(1));
        CHECK_EQ((uint32_t)(marks[1] * 100), apunta(0));
        CHECK_EQ((uint32_t)(marks[2] * 100), apunta(2));
      }
      am_junto();
      pasa(700);
    }
    am_adios();
  });
}

TEST(amigos, la_invitacion_que_se_va_no_deja_un_si_debajo) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    am_fila(FPM_RACE);
    pasa(600);
    am_carrera();
    am_junto();
    pasa(1500);  // la pregunta ya lleva un rato delante
    am_desliza();  // ya no espero
    am_junto();
    am_adios();
  }, b, [] {
    am_reune();
    am_junto();
    CHECK(am_espera(10000, [] { return fpIn == FPI_RACE; }));
    CHECK(am_espera(10000, [] { return fpIn == FPI_NONE; }));
    am_si();
    CHECK(fpWaitHost < 0 && !chOpen && fpStage == FP_MENU);
    am_junto();
    am_adios();
  });
}

// cada uno en su menu de carreras: el que recibe la invitacion la ve, no "ocupado"
TEST(amigos, los_dos_en_el_menu_de_carreras_o_invitando_a_la_vez) {
  Placa a = am_amigas().a, b = am_amigas().b;
  auto vive = [] {
    const bool yo = !turnoDe();
    am_reune();
    for (int fila : { FPM_RACE, FPM_GYM }) {
      am_fila(fila);
      pasa(700);
      am_junto();
      if (fila == FPM_RACE) am_carrera();
      else {
        toca(CX - 80, GL_Y0 + GL_H / 2);
        pasa(700);
        am_junto();
        toca(233, 323);
      }
      // uno cede y ve la pregunta del otro
      CHECK(am_espera(5000, [] { return fpIn != FPI_NONE || apunta(7); }));
      pasa(700);
      if (fpIn != FPI_NONE) {
        apunta(7) = 1;
        am_no();
      }
      CHECK(am_espera(10000, [] { return chStage != CH_WAIT && gyStage != GY_WAIT; }));
      am_junto();
      apunta(7) = 0;
      closeSports();
      closeGyms();
      pasa(100);
      am_junto();
      if (!friendScreenOpen()) { toca(233, LK_ROW_Y0 + 20); pasa(700); }
    }
    am_adios();
  };
  am_dos(a, vive, b, vive);
}

TEST(amigos, gimnasio_en_pareja_los_dos_ganan_o_pierden) {
  for (int fuerte = 0; fuerte < 2; fuerte++) {
    Placa a = am_amigas().a, b = am_amigas().b;
    am_dos(a, [=] {
      if (fuerte) { consola("SPEC 150"); consola("LVL 100"); pet.trAtk = pet.trDef = pet.trSpe = 100; }
      else consola("LVL 1");
      pasaHasta(20000, [] { return !hatchOn() && mainScreenFree(); });
      pet.energy = pet.joy = pet.fullness = 90;
      am_reune();
      am_fila(FPM_GYM);
      CHECK(gymsOpen);
      pasa(700);
      toca(CX - 80, GL_Y0 + GL_H / 2);
      pasa(700);
      toca(233, 323);  // retar: a esperar al amigo
      CHECK(am_espera(20000, [] { return gyStage == GY_TEAM; }));
      pasa(700);
      toca(FT_X0 + 40, FT_Y0 + 40);
      pasa(200);
      toca(233, 360);
      pasa(700);
      toca(233, OR_Y0 + 3 * OR_H + 25);
      for (int i = 0; i < 200 && gyStage != GY_END; i++) {
        pasa(1700);
        if (gyStage != GY_END) toca(233, 233);
      }
      CHECK_EQ((int)gyStage, (int)GY_END);
      apunta(0) = 1 + pet.hasBadge(0, 0);
      am_junto();
      am_adios();
    }, b, [=] {
      am_reune();
      CHECK(am_espera(20000, [] { return fpIn == FPI_GYM; }));
      pasa(700);
      am_si();
      CHECK(am_espera(300000, [] { return timeLeft(fpMsgUntil) != 0; }));
      // la ultima ronda aun se ve: el aviso espera a que se cierre
      for (int i = 0; i < 30 && chOpen; i++) {
        pasa(1700);
        if (chOpen) toca(233, 233);
      }
      CHECK(!chOpen && timeLeft(fpMsgUntil) != 0);
      am_junto();
      pasa(700);
      CHECK_EQ(1u + pet.hasBadge(0, 0), apunta(0));
      CHECK_EQ((int)fpGymWon, (int)(apunta(0) == 2));
      if (fpGymWon) {
        toca(233, 372);  // tan pronto no se quita
        CHECK(timeLeft(fpMsgUntil) != 0);
        am_desliza();
        CHECK(timeLeft(fpMsgUntil) != 0);
        pasa(1600);
        toca(233, 372);
      } else {
        CHECK(timeLeft(fpMsgUntil) != 0);
        am_desliza();
      }
      CHECK_EQ((int)timeLeft(fpMsgUntil), 0);
      am_adios();
    });
  }
}

// el que ayuda lo deja, o el que invita se va: el otro no se queda esperando
TEST(amigos, nadie_se_queda_esperando) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_reune();
    for (int k = 0; k < 2; k++) {
      am_junto();
      am_fila(FPM_GYM);
      pasa(700);
      toca(CX - 80, GL_Y0 + GL_H / 2);
      pasa(700);
      toca(233, 323);
      CHECK(am_espera(20000, [] { return gyStage == GY_TEAM; }));
      if (k == 0) am_desliza();  // dejo el equipo: se lo dice
      am_junto();
      closeGyms();
      pasa(700);
      if (!friendScreenOpen()) { toca(233, LK_ROW_Y0 + 20); pasa(700); }
    }
    am_adios();
  }, b, [] {
    am_reune();
    for (int k = 0; k < 2; k++) {
      am_junto();
      CHECK(am_espera(20000, [] { return fpIn == FPI_GYM; }));
      pasa(700);
      am_si();
      toca(233, 233);
      if (k == 0) CHECK(am_espera(10000, [] { return fpWaitHost < 0; }));
      else {
        pasa(1000);
        CHECK(fpWaitHost >= 0);
        am_desliza();  // me canso de esperar
        CHECK(fpWaitHost < 0);
      }
      am_junto();
    }
    am_adios();
  });
}

// ---------- hacerse amigas, volver a conectar y los que no pueden ----------
static void am_toca_placa() { toca(233, LK_ROW_Y0 + 20); }
// dos placas sin conocerse, con "见面" abierto y la otra a la vista
static void am_vistas() {
  openLink();
  CHECK(pasaHasta(20000, [] { return linkNearbyCount() > 0; }));
  pasa(500);
  am_junto();
}
static void am_nuevas(Placa &a, const std::function<void()> &fa, Placa &b, const std::function<void()> &fb) {
  b.id = 2;
  am_dos(a, [&] { conCompa(25); am_vistas(); fa(); }, b, [&] { conCompa(4); am_vistas(); fb(); });
}
static bool am_estado(uint8_t st, uint32_t ms = 20000) { return pasaHasta(ms, [=] { return linkPairing().st == st; }); }
static uint32_t am_caja() {  // lo que se ve en la caja del medio
  uint32_t h = 2166136261u;
  for (int y = 170; y < 310; y++)
    for (int x = 70; x < 396; x++) h = (h ^ gPanel.px[y][x]) * 16777619u;
  return h;
}

TEST(amigos, la_pregunta_no_vale_sin_verla_y_un_no_no_se_come_la_siguiente) {
  Placa a, b;
  am_nuevas(a, [] {
    am_toca_placa();
    am_si();  // sale bajo el dedo
    CHECK_EQ((int)linkPairing().st, (int)LP_IDLE);
    pasa(700);
    am_si();
    CHECK(am_estado(LP_DECLINED));
    am_junto();
    CHECK(am_estado(LP_PROMPT));  // ahora pregunta la otra, con mi "dijo que no" aun a la vista
    pasa(700);
    am_si();
    CHECK(am_estado(LP_DONE));
    pasa(1200);
    CHECK_EQ((int)linkPairing().st, (int)LP_DONE);  // el codigo se ve su rato
    am_junto();
    CHECK_EQ((int)linkFriendCount(), 1);
  }, b, [] {
    CHECK(am_estado(LP_PROMPT));
    am_desliza();
    am_junto();
    pasa(300);
    am_toca_placa();
    pasa(700);
    am_si();
    CHECK(am_estado(LP_DONE));
    am_junto();
    CHECK_EQ((int)linkFriendCount(), 1);
  });
}

// los dos tocan al otro: se contesta a la que se ve, y la propia no vuelve a salir encima
TEST(amigos, los_dos_preguntan_y_se_contesta_la_que_se_ve) {
  Placa a, b;
  am_nuevas(a, [] {
    for (int k = 0; k < 2; k++) {
      am_toca_placa();
      am_junto();
      CHECK(am_estado(LP_PROMPT));
      pasa(700);
      if (k == 0) am_desliza();
      else am_si();
      CHECK_EQ((uint32_t)lkAskPid, 0u);
      if (k == 0) {
        CHECK_EQ((int)linkPairing().st, (int)LP_IDLE);
        am_junto();
        am_junto();
        pasa(300);
      }
    }
    CHECK(am_estado(LP_DONE));
    am_junto();
  }, b, [] {
    for (int k = 0; k < 2; k++) {
      am_toca_placa();
      am_junto();
      pasa(700);
      am_si();
      if (k == 0) {
        CHECK(am_estado(LP_DECLINED));
        am_junto();
        toca(233, 100);  // quitar el "no"
        pasa(300);
        am_junto();
      }
    }
    CHECK(am_estado(LP_DONE));
    am_junto();
  });
}

// quien pregunta cierra la pagina: la pregunta se va; si el aviso se pierde y vuelve a preguntar, mismo codigo
TEST(amigos, cerrar_a_medias_no_deja_una_pregunta_muerta_ni_dos_codigos) {
  Placa a, b;
  am_nuevas(a, [] {
    for (int k = 0; k < 2; k++) {
      am_toca_placa();
      pasa(700);
      am_si();
      am_junto();  // alli ya se ve la pregunta
      if (k == 1) perdidas(100);  // el adios no llega
      closeLink();
      perdidas(0);
      am_junto();
      openLink();
      CHECK(pasaHasta(20000, [] { return linkNearbyCount() > 0; }));
      pasa(500);
    }
    am_toca_placa();
    pasa(700);
    am_si();
    am_junto();
    CHECK(am_estado(LP_DONE));
    apunta(0) = linkPairing().code();
    am_junto();
  }, b, [] {
    for (int k = 0; k < 2; k++) {
      CHECK(am_estado(LP_PROMPT));
      am_junto();
      if (k == 0) CHECK(am_estado(LP_IDLE, 1500));
      am_junto();
    }
    am_junto();
    pasa(300);
    am_si();
    CHECK(am_estado(LP_DONE));
    const uint32_t mio = linkPairing().code();
    am_junto();
    CHECK_EQ(mio, apunta(0));
  });
}

// decir que si y que el otro cierre enseguida: fallo a la vista, no una espera; y con paquetes perdidos
// los dos acaban amigos y con el buzon del otro
TEST(amigos, emparejar_a_medias_o_con_paquetes_perdidos) {
  Placa a, b;
  am_nuevas(a, [] {
    am_toca_placa();
    pasa(700);
    am_si();
    CHECK(am_estado(LP_KEYING));
    closeLink();
    am_junto();
  }, b, [] {
    CHECK(am_estado(LP_PROMPT));
    pasa(700);
    am_si();
    CHECK(am_estado(LP_FAILED, 1500));
    am_junto();
  });
  int acaban = 0, cajas = 0;
  for (int v = 0; v < 3; v++) {
    Placa c, d;
    auto vive = [=] {
      perdidas(25 + v * 5);
      if (!turnoDe()) {
        am_toca_placa();
        pasa(700);
        am_si();
      } else if (am_estado(LP_PROMPT)) {
        pasa(700);
        am_si();
      }
      pasa(9000);
      perdidas(0);
      pasa(3000);
      apunta(turnoDe()) = linkFriendCount();
      am_junto();
      closeLink();
      pasa(100);
    };
    am_nuevas(c, vive, d, vive);
    if (!apunta(0) || !apunta(1)) continue;
    acaban++;
    for (Placa *p : { &c, &d })  // el buzon del otro ("b" y 12 cifras)
      for (auto &kv : p->nvs["mail"]) cajas += kv.first.size() == 13 && kv.first[0] == 'b';
  }
  CHECK(acaban >= 2);
  CHECK(cajas >= 2 * acaban - 1);  // con paquetes perdidos, alguno puede quedar para la proxima vez
}

// lista llena y "ocupado": no es lo mismo que "dijo que no"
TEST(amigos, lista_llena_u_ocupado_no_es_un_no) {
  Placa a, b;
  b.id = 2;
  b.enciende([] {
    Preferences p;
    p.begin("link", false);
    for (int i = 0; i < LINK_FRIENDS; i++) {
      LinkFriend f;
      memset(&f, 0, sizeof(f));
      f.ver = 2;
      f.pid = 1000 + i;
      f.mac[5] = i + 1;
      snprintf(f.name, sizeof(f.name), "F%d", i);
      char k[4];
      snprintf(k, sizeof(k), "f%d", i);
      p.putBytes(k, &f, sizeof(f));
    }
    p.end();
  });
  am_nuevas(a, [] {
    for (int k = 0; k < 3; k++) {
      am_junto();
      am_toca_placa();
      pasa(700);
      am_si();
      CHECK(pasaHasta(20000, [] { return linkPairing().st == LP_DECLINED || linkPairing().st == LP_FAILED; }));
      pasa(300);
      apunta(k) = am_caja();
      CHECK_EQ((int)linkPairing().st, (int)(k == 2 ? LP_FAILED : LP_DECLINED));
      CHECK_EQ((int)linkPairing().noFull, (int)(k == 1));
      toca(233, 100);
      pasa(300);
      am_junto();
    }
    CHECK(apunta(0) != apunta(1) && apunta(1) != apunta(2));  // cada caso dice lo suyo
    CHECK_EQ((int)linkFriendCount(), 0);
  }, b, [] {
    for (int k = 0; k < 3; k++) {
      am_junto();
      CHECK(am_estado(LP_PROMPT));
      pasa(700);
      if (k == 0) am_no();
      if (k == 1) {
        am_si();
        CHECK(toastMsg == T(S_LINK_FULL));
      }
      if (k == 2) {  // contesta "ocupado" (como si estuviera con una tercera placa)
        LinkHdr h;
        h.type = LT_PAIR_NO;
        h.seq = 999;
        h.from = linkSelfId();
        h.len = 1;
        const uint8_t why = LNAK_BUSY;
        uint8_t out[64];
        esp_now_send(linkNearby(0).mac, out, linkEncode(out, sizeof(out), h, &why));
      }
      am_junto();
      if (k == 2) am_desliza();
      CHECK_EQ((int)linkFriendCount(), LINK_FRIENDS);
    }
  });
}

// una que perdio la amistad (LINK FORGET): la otra ve que no contesta y se vuelven a conectar
TEST(amigos, volver_a_conectar) {
  for (int quien = 0; quien < 2; quien++) {  // pregunta la que aun la tenia, o la que la olvido
    Placa a = am_amigas().a, b = am_amigas().b;
    b.enciende([] { linkFriendsLoad(); linkForget(0); });
    am_dos(a, [=] {
      am_vistas();
      CHECK(pasaHasta(30000, [] { return linkNearby(0).fstate == LFS_LOST; }));
      pasa(300);
      am_junto();
      if (quien == 0) {
        am_toca_placa();
        am_si();  // sale bajo el dedo
        CHECK_EQ((int)linkPairing().st, (int)LP_IDLE);
        pasa(700);
        am_si();
      } else {
        CHECK(am_estado(LP_PROMPT));
        pasa(700);
        am_si();
      }
      CHECK(am_estado(LP_DONE));
      CHECK(pasaHasta(30000, [] { return linkNearby(0).fstate == LFS_OK; }));
      CHECK_EQ((int)linkFriendCount(), 1);
      am_junto();
    }, b, [=] {
      am_vistas();
      am_junto();
      if (quien == 0) {
        CHECK(am_estado(LP_PROMPT));
        pasa(700);
        am_si();
      } else {
        am_toca_placa();
        pasa(700);
        am_si();
      }
      CHECK(am_estado(LP_DONE));
      CHECK_EQ((int)linkFriendCount(), 1);
      am_junto();
    });
  }
}

// otra version del juego: no se empareja ni se abre su pagina; sin una capacidad, esa fila avisa
TEST(amigos, la_placa_con_otro_juego) {
  Placa a = am_amigas().a, b = am_amigas().b;
  am_dos(a, [] {
    am_pagina();
    am_junto();  // B calla
    const_cast<LinkPeer &>(linkNearby(0)).caps = CAP_LINK;
    for (int r = 0; r < FPM_PHOTO; r++) {
      toastMsg = nullptr;
      am_fila(r);
      CHECK(toastMsg == T(S_FR_OLD));
      CHECK_EQ((int)fpStage, (int)FP_MENU);
      CHECK(!chOpen && !gymsOpen);
    }
    CHECK(pasaHasta(10000, [] { return linkFriendNearby(0) < 0; }));  // se fue
    am_fila(FPM_PLAY);
    CHECK(toastMsg == T(S_FR_GONE));
    am_junto();
    am_desliza();
    am_junto();  // B vuelve con otra version
    CHECK(pasaHasta(20000, [] { return linkNearbyCount() && !linkPeerSameMajor(linkNearby(0)); }));
    pasa(700);
    am_toca_placa();
    CHECK(toastMsg == T(S_LINK_UPDATE));
    CHECK(!friendScreenOpen() && !lkAskPid);
    am_junto();
  }, b, [] {
    am_reune();
    perdidas(100);
    am_junto();
    am_junto();
    perdidas(0);
    linkSetVersion(LINK_VER_MAJOR + 1, 0);
    am_junto();
  });
}

// ---------- lo guardado que no se deja leer un momento (o nunca) no se reemplaza ----------
TEST(amigos, lo_guardado_que_no_se_lee_no_se_reemplaza) {
  Placa a = am_amigas().a;
  for (int i = 0; i < 64; i++) apunta(i) = 0;
  a.enciende([] {
    openLink();
    apunta(0) = (uint32_t)linkSelfId();
    closeLink();
  });
  const uint32_t yo = apunta(0);
  for (const char *que : { "link", "pid", "f0" }) {  // fallos de una vez
    Placa p = a;
    p.enciende([=] {
      mockNvsFail(que, 1);
      for (int i = 0; i < 50; i++) esp_random();  // el azar de la placa de verdad no se repite en cada arranque
      openLink();
      CHECK_EQ((uint32_t)linkSelfId(), yo);
      closeLink();
      mockNvsFail(nullptr, 0);
      openLink();
      CHECK_EQ((int)linkFriendCount(), 1);
    });
  }
  for (const char *que : { "link", "pid" }) {  // todo el rato: no se inventa otro numero
    Placa p = a;
    p.enciende([=] {
      mockNvsFail(que, 1000);
      openLink();
      CHECK(!linkActive() || (uint32_t)linkSelfId() == yo);
      closeLink();
      mockNvsFail(nullptr, 0);
      openLink();
      CHECK_EQ((uint32_t)linkSelfId(), yo);
      CHECK_EQ((int)linkFriendCount(), 1);
    });
  }
  // ya leido una vez: aunque luego no se deje leer, se puede volver a abrir
  for (const char *que : { "link", "pid" }) {
    Placa q = a;
    q.enciende([=] {
      openLink();
      closeLink();
      mockNvsFail(que, 1000);
      openLink();
      CHECK(linkActive());
      CHECK_EQ((uint32_t)linkSelfId(), yo);
    });
  }
  // el hueco del amigo que no se lee no lo pisa uno nuevo
  Placa c;
  c.id = 3;
  Placa p = a;
  am_dos(p, [] {
    mockNvsFail("f0", 1000);
    am_vistas();
    CHECK(linkFriendsLost());
    CHECK(am_estado(LP_PROMPT));
    pasa(700);
    am_si();
    CHECK(am_estado(LP_DONE));
    am_junto();
    closeLink();
    pasa(200);
  }, c, [] {
    conCompa(7);
    am_vistas();
    am_toca_placa();
    pasa(700);
    am_si();
    CHECK(am_estado(LP_DONE));
    am_junto();
  });
  p.enciende([] {
    linkFriendsLoad();
    CHECK_EQ((int)linkFriendCount(), 2);
  });
}

// una foto a medias (tarjeta llena, apagon) no estropea las siguientes
TEST(amigos, una_foto_a_medias_no_estropea_las_demas) {
  Placa p;
  p.enciende([] {
    mockSdPut("/friends.bin", "a medias");
    FriendPhoto f = {};
    f.ver = PHOTO_VER;
    f.frSpecies = 4;
    strcpy(f.name, "Ami");
    CHECK(photoAdd(f));
    f.frSpecies = 7;
    CHECK(photoAdd(f));
    FriendPhoto g;
    CHECK(photoGet(0, g) && g.frSpecies == 7);
    CHECK(photoGet(1, g) && g.frSpecies == 4);
  });
}
