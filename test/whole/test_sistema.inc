// Ajustes, copia de seguridad, pantalla y boton de encender, toques dobles, hora y consola

static void sisTras(int x, int y) { toca(x, y); pasa(700); }  // tocar y dejar pasar la proteccion
// la tarjeta del huevo del dia sale sola un rato despues de encender: fuera
static void sisDespeja() {
  if (pasaHasta(6000, [] { return eggsAsking(); })) eggsCancel();
  pasa(700);
}
static void sisAjustes() {
  sisDespeja();
  if (!clockOpen) desliza(233, 130, 233, 340), pasa(700);
  CHECK(clockOpen);
}
static void sisPildora(int x) { sisTras(x, TEMP_PILL_Y + TEMP_PILL_H / 2); }
static void sisBoton(int col, int fila) { sisTras((col ? SET_BTN_X1 : SET_BTN_X0) + SET_BTN_W / 2, (fila ? SET_BTN_Y1 : SET_BTN_Y0) + SET_BTN_H / 2); }
static void sisAbajo(int x) { sisTras(x, STATS_BTN_Y + STATS_BTN_H / 2); }
static void sisMenuCopia(int cual) { sisTras((cual ? BK_MENU_X1 : BK_MENU_X0) + BK_MENU_W / 2, BK_BTN_Y + BK_BTN_H / 2); }
static std::string sisCopia() { return mockSdBytes("/backup.bin"); }
static void sisGuardaCopia() {
  sisAjustes();
  sisBoton(1, 1);
  sisMenuCopia(0);
  contesta(true);
  pasa(700);
  desliza(233, 340, 233, 130);  // cierra los ajustes
}
// compañero que ya consta guardado
static void sisCompa(int dex, int nivel = 20) { conCompa(dex, nivel); pet.markDirty(); pet.flushSave(); }

// todo lo que sale bajo el dedo: los toques de un doble toque no lo eligen
static void sisDobles(const std::vector<std::pair<int, int>> &donde) {
  const uint64_t capas = tapLayers();
  const int esp = pet.speciesId;
  const bool espera = pet.awaitingStarter(), preg = starterAskRestore;
  const uint8_t copia = backupAsk;
  const Lang l = gLang;
  const uint32_t t0 = millis();
  for (size_t i = 0; millis() - t0 < 350; i++) toca(donde[i % donde.size()].first, donde[i % donde.size()].second);
  CHECK_EQ(tapLayers(), capas);
  CHECK_EQ((int)pet.speciesId, esp);
  CHECK(pet.awaitingStarter() == espera && starterAskRestore == preg && backupAsk == copia && gLang == l && !pet.ceremony);
}

TEST(sistema, cada_boton_de_ajustes_cambia_lo_suyo_y_se_recuerda) {
  Placa p;
  p.enciende([] {
    conCompa();
    sisAjustes();
    const bool f = tempF, h = clock12, y = yardView, b = batAlways;
    sisPildora(TEMP_PILL_X + 40);
    sisPildora(H12_PILL_X + 40);
    sisPildora(VIEW_PILL_X + 56);
    sisPildora(BAT_PILL_X + 35);
    CHECK(tempF != f && clock12 != h && yardView != y && batAlways != b);
    // el brillo da la vuelta: tres niveles distintos
    int brillos[3];
    for (int i = 0; i < 3; i++) sisAbajo(BRI_BTN_X + 35), brillos[i] = gPanel.brillo;
    CHECK(brillos[0] != brillos[1] && brillos[1] != brillos[2] && brillos[0] != brillos[2]);
    sisAbajo(BRI_BTN_X + 35);
    // sonido: cuatro toques y vuelta a empezar, pasando por apagado
    const int vol = audioEnabled() ? audioVolume() : -1;
    bool callado = false;
    for (int i = 0; i < 4; i++) sisBoton(0, 0), callado |= !audioEnabled();
    CHECK(callado);
    CHECK_EQ(audioEnabled() ? (int)audioVolume() : -1, vol);
    sisBoton(0, 0);
    const Lang l = gLang;
    sisBoton(0, 1);
    CHECK(gLang != l);
    sisAbajo(SET_BTN_X0 + 40);  // estadisticas
    CHECK(statsOpen);
    sisTras(233, 424);
    CHECK(!statsOpen && clockOpen);
    sisAbajo(STATS_BTN_X1 + 50);  // sincronizar sin wifi: nada
    CHECK(clockOpen);
    apunta(0) = tempF | clock12 << 1 | yardView << 2 | batAlways << 3 | userDim << 4 | gLang << 8;
  });
  p.enciende([] {
    pasa(1000);
    CHECK_EQ((uint32_t)(tempF | clock12 << 1 | yardView << 2 | batAlways << 3 | userDim << 4 | gLang << 8), apunta(0));
    // deslizar cierra los ajustes
    sisAjustes();
    desliza(233, 340, 233, 130);
    CHECK(!clockOpen);
  });
  ponWifi(p);
  p.enciende([] {
    hayWifi();
    pasa(2000);
    sisAjustes();
    toastUntil = 0;
    sisAbajo(STATS_BTN_X1 + 50);  // sin cuenta de ajedrez: dice donde se pone
    CHECK(!clockOpen && toastMsg == T(S_NEED_CHESS) && timeLeft(toastUntil));
    sisAjustes();
    sisBoton(1, 0);  // portal de la wifi
    CHECK(wifiPortalActive() && !clockOpen);
    sisTras(233, 233);
    CHECK(!wifiPortalActive());
  });
}

TEST(sistema, guardar_y_restaurar_a_mano_sin_perder_a_nadie) {
  Placa p;
  p.enciende([] {
    sisCompa(25);
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);  // restaurar sin copia: nada
    CHECK(!mockSdHas("/backup.bin") && !backupAsk);
    sisBoton(1, 1);
    sisMenuCopia(0);
    contesta(false);
    CHECK(!mockSdHas("/backup.bin"));
    sisBoton(1, 1);
    sisTras(233, 120);  // fuera de los botones: se cierra
    CHECK(!backupAsk && clockOpen && !mockSdHas("/backup.bin"));
    desliza(233, 340, 233, 130);
    sisGuardaCopia();
    CHECK(mockSdHas("/backup.bin"));
    sisCompa(4, 30);
  });
  // una copia estropeada no se lleva nada por delante
  Placa rota = p;
  rota.enciende([] {
    std::string b = sisCopia();
    b.resize(b.size() / 2);  // a medias
    mockSdPut("/backup.bin", b);
    pasa(1000);
    const int granja = farmCount();
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);
    contesta(true);
    CHECK_EQ((int)pet.speciesId, 4);
    CHECK_EQ(farmCount(), granja);
    CHECK(toastMsg == T(S_NO_BACKUP));
  });
  rota.enciende([] {
    pasa(1000);
    CHECK_EQ((int)pet.speciesId, 4);
    CHECK_EQ(farmCount(), 0);
  });
  CHECK_EQ((int)p.enciendeYMira([] {
    pasa(1000);
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);
    contesta(false);
    pasa(700);
    CHECK_EQ((int)pet.speciesId, 4);
    sisBoton(1, 1);
    sisMenuCopia(1);
    contesta(true);
  }), (int)F_REINICIO);
  p.enciende([] {
    pasa(1000);
    CHECK_EQ((int)pet.speciesId, 25);
    CHECK(pet.inFarm(4));
  });
}

TEST(sistema, una_placa_nueva_recupera_la_copia_y_no_la_pisa) {
  Placa a;
  a.enciende([] {
    sisCompa(25);
    sisGuardaCopia();
    apunta(0) = rtcEpoch();
  });
  Placa n;
  n.sd = a.sd;
  n.hora = 946684800;  // reloj sin poner
  Placa jugada = n;
  jugada.hora = a.hora + 3 * 86400;
  jugada.enciende([] {
    const std::string antes = sisCopia();
    CHECK(!antes.empty());
    empieza();
    botonPwr();
    pasa(150000);
    CHECK(sisCopia() == antes);
  });
  CHECK_EQ((int)n.enciendeYMira([] {
    pasa(1500);
    CHECK(pet.awaitingStarter());
    const Lang l = gLang;
    sisTras(233, STARTER_LANG_Y + STARTER_LANG_H / 2);
    CHECK(gLang != l && pet.awaitingStarter());
    sisTras(233, STARTER_BK_Y + STARTER_BK_H / 2);
    CHECK(starterAskRestore);
    contesta(false);
    CHECK(!starterAskRestore && pet.awaitingStarter());
    pasa(700);
    toca(233, STARTER_BK_Y + STARTER_BK_H / 2);
    sisDobles({ { BK_YES_X + 50, BK_BTN_Y + 26 }, { 233, STARTER_BK_Y + 20 } });
    contesta(true);
    pasa(2000);
  }), (int)F_REINICIO);
  n.enciende([] {
    pasa(1000);
    CHECK_EQ((int)pet.speciesId, 25);
    CHECK(rtcEpoch() + 60 >= apunta(0));  // la hora de la copia
  });
}

// al restaurar o al guardar se va la luz: despues sigue habiendo partida y copia
TEST(sistema, cortes_al_restaurar_y_al_guardar_la_copia) {
  Placa base;
  base.enciende([] {
    sisCompa(25);
    sisGuardaCopia();
    sisCompa(4);
  });
  int cortes = 0;
  for (int n = 1; n < 400; n += n < 12 ? 1 : 9) {
    Placa p = base;
    Fin f = p.enciendeYMira([n] {
      pasa(1000);
      sisAjustes();
      sisBoton(1, 1);
      sisMenuCopia(1);
      mockNvsCutAt(n);
      contesta(true);
    });
    const bool corto = f == F_CORTE;
    cortes += corto;
    for (int i = 0; i < 3 && f != F_BIEN; i++)
      f = p.enciendeYMira([] {
        pasa(1000);
        CHECK(!pet.awaitingStarter());
        CHECK(pet.speciesId == 25 || (pet.speciesId == 4));
        CHECK(pet.speciesId == 4 || pet.inFarm(4));
      });
    CHECK_EQ((int)f, (int)F_BIEN);
    if (!corto) break;
  }
  CHECK(cortes > 5);
  for (int que = 0; que < SDF_COUNT; que++)
    for (int n = 1; n < 32; n += n < 8 ? 1 : 6) {
      Placa p = base;
      const Fin fin = p.enciendeYMira([n, que] {
        pasa(1000);
        mockSdFaultAt(n, (MockSdFault)que);
        consola("BACKUP");
      });
      CHECK(fin == F_BIEN || fin == F_CORTE);
      p.enciende([n, que] {
        PetRec r;
        uint32_t h;
        CHECK_MSG(backupInfo(h) && backupPetRec(r, pet.lastSeenEpoch) && (r.speciesId == 25 || r.speciesId == 4),
                  "sin copia tras fallo " + std::to_string(que) + " en " + std::to_string(n));
      });
    }
}

TEST(sistema, el_teclado_pone_el_nombre_y_se_guarda) {
  Placa p;
  p.enciende([] {
    conCompa();
    auto tecla = [](int i) { toca(KB_X + (i % KB_COLS) * KB_W + 20, KB_Y + (i / KB_COLS) * KB_H + 20); pasa(100); };
    auto abre = [] {
      pasa(700);
      desliza(233, 340, 233, 130);
      pasa(700);
      CHECK(cardOpen);
      sisTras(233, 60);
      CHECK(kbOpen);
    };
    abre();
    tecla(0), tecla(1), tecla(2), tecla(28), tecla(3);  // A B C borrar D
    sisTras(10, 10);                                    // fuera de las teclas: nada
    sisTras(460, 450);
    CHECK(kbOpen);
    tecla(29);
    CHECK_STREQ(pet.nick, "ABD");
    consola("SWIPE -1");
    cardOpen = false;
    abre();
    for (int i = 0; i < 20; i++) tecla(25);  // no cabe entero
    tecla(29);
    CHECK_EQ((int)strlen(pet.nick), (int)sizeof(pet.nick) - 1);
    CHECK(!strncmp(pet.nick, "ABDZ", 4));
    apunta(0) = strlen(pet.nick);
  });
  p.enciende([] {
    pasa(1000);
    CHECK_EQ((uint32_t)strlen(pet.nick), apunta(0));
    CHECK(!strncmp(pet.nick, "ABDZ", 4));
  });
}

TEST(sistema, atenuada_o_apagada_un_toque_no_hace_nada) {
  Placa p;
  p.enciende([] {
    conCompa();
    const uint8_t alto = gPanel.brillo;
    pasa(100000);
    CHECK(gPanel.brillo < alto);
    sisTras(buttons[0].cx, buttons[0].cy);  // solo despierta
    CHECK(!feedMenuUntil);
    CHECK_EQ((int)gPanel.brillo, (int)alto);
    // un doble toque sobre la pantalla atenuada tampoco llega a lo de debajo
    pasa(100000);
    toca(buttons[0].cx, buttons[0].cy);
    toca(buttons[0].cx, buttons[0].cy);
    CHECK(!feedMenuUntil);
    pasa(1000);
    botonPwr();
    CHECK(screenOff && !gPanel.brillo);
    for (int i = 0; i < 3; i++) {
      sisTras(buttons[0].cx, buttons[0].cy);
      CHECK(screenOff && !gPanel.brillo && !feedMenuUntil);
    }
    // ni dejar el dedo apoyado sobre el compañero (en el bolsillo)
    const int hx = beh.x, hy = beh.y - 30;
    for (int i = 0; i < 300; i++) dedo(hx, hy), vuelta();
    levanta();
    vuelta();
    CHECK(screenOff && !actionUntil);
    botonPwr();
    CHECK(!screenOff && gPanel.brillo);
    // un toque anotado segundos despues de leer el reloj (el bucle se paro guardando) es de ahora
    CHECK_EQ(idleSince(millis(), millis() + 5000), 0u);
  });
}

TEST(sistema, boca_abajo_se_apaga_y_boca_arriba_vuelve) {
  Placa p;
  p.enciende([] {
    conCompa();
    auto pon = [](float cara) { gravedad(0, 0, cara * FACE_UP_SIGN); };
    pon(-1);
    pasa(3000);
    CHECK(screenOff);
    pon(1);
    pasa(1500);
    CHECK(!screenOff);
    // tocada estando boca abajo se queda encendida un rato, y despues sigue funcionando igual
    pon(-1);
    pasa(400);
    sisTras(233, 30);
    pasa(10000);
    CHECK(!screenOff);
    pasa(40000);
    CHECK(screenOff);
    pon(1);
    pasa(1500);
    CHECK(!screenOff);
    // encendida con el boton estando boca abajo: igual, 30 s
    pon(-1);
    pasa(3000);
    CHECK(screenOff);
    botonPwr();
    pasa(10000);
    CHECK(!screenOff);
    // apagada con el boton, darle la vuelta no la enciende
    pon(1);
    pasa(1500);
    botonPwr();
    pon(-1);
    pasa(3000);
    pon(1);
    pasa(3000);
    CHECK(screenOff);
  });
}

TEST(sistema, con_bateria_se_apaga_sola_y_sin_bateria_guarda_antes) {
  Placa p;
  CHECK_EQ((int)p.enciendeYMira([] {
    conCompa();
    pasa(5 * 60000 + 30000);
    CHECK(!screenOff);  // enchufada no
    gPmu.usb = false;
    sisTras(233, 30);
    pasa(5 * 60000 + 30000);
    CHECK(screenOff && !gPanel.brillo);
    // ni dejar el dedo apoyado sobre el compañero (en el bolsillo)
    const int hx = beh.x, hy = beh.y - 30;
    for (int i = 0; i < 300; i++) dedo(hx, hy), vuelta();
    levanta();
    vuelta();
    CHECK(screenOff && !actionUntil);
    botonPwr();
    CHECK(!screenOff && gPanel.brillo);
    pet.addPoints(37);  // sin guardar todavia
    apunta(0) = pet.points;
    gPmu.mv = 3000;
    pasa(10 * 60000);
  }), (int)F_APAGADA);
  CHECK(!p.nvs.empty());
  p.enciende([] {
    pasa(500);
    CHECK_EQ((uint32_t)pet.points, apunta(0));
  });
}

TEST(sistema, un_doble_toque_no_elige_lo_que_acaba_de_salir) {
  const std::vector<std::pair<int, int>> si = { { BK_YES_X + 50, BK_BTN_Y + 26 } };
  const std::vector<std::pair<int, int>> menu = { { BK_MENU_X0 + 70, BK_BTN_Y + 26 }, { BK_MENU_X1 + 70, BK_BTN_Y + 26 } };
  const std::vector<std::pair<int, int>> fila = { { 233, STARTER_ROW_Y + 20 }, { 233, STARTER_LANG_Y + 10 } };
  Placa p;
  p.enciende([&] {
    sisCompa(25);
    sisDespeja();
    // menu de la copia y sus dos preguntas
    sisAjustes();
    toca(SET_BTN_X1 + 70, SET_BTN_Y1 + 30);
    CHECK_EQ((int)backupAsk, (int)BK_MENU);
    sisDobles(menu);
    pasa(700);
    toca(BK_MENU_X0 + 70, BK_BTN_Y + 26);
    CHECK_EQ((int)backupAsk, (int)BK_ASK_SAVE);
    sisDobles(si);
    CHECK(!mockSdHas("/backup.bin"));
    contesta(true);
    pasa(700);
    sisBoton(1, 1);
    pasa(100);
    toca(BK_MENU_X1 + 70, BK_BTN_Y + 26);
    CHECK_EQ((int)backupAsk, (int)BK_ASK_RESTORE);
    sisDobles(si);
    contesta(false);
    pasa(700);
    // portal cerrado de un toque: debajo sale la principal
    sisBoton(1, 0);
    toca(233, 233);
    CHECK(!wifiPortalActive());
    sisDobles({ { buttons[0].cx, buttons[0].cy }, { buttons[1].cx, buttons[1].cy }, { buttons[2].cx, buttons[2].cy } });
    CHECK(!feedMenuUntil && !pet.sleeping);
    // RECOGER / SOLTAR tras mantener pulsado
    pasa(3000);
    const int hx = beh.x, hy = beh.y - 30;  // el dedo quieto donde esta
    for (const uint32_t h0 = millis(); millis() - h0 < 8000 && !actionUntil;) dedo(hx, hy), vuelta();
    levanta();
    vuelta();
    CHECK(actionUntil);
    const int granja = farmCount();
    sisDobles({ { 168, 278 }, { 298, 278 } });
    CHECK_EQ(farmCount(), granja);
    CHECK(!confirmUntil);
    pasa(15000);
    // la pregunta de evolucionar desde la ficha
    pasa(700);
    consola("SPEC 4");
    consola("LVL 90");
    consola("HEAL");
    pasaHasta(5000, [] { return mainScreenFree(); });
    cardOpen = true;
    cardPage = CARD_PAGES - 1;
    pasa(700);
    CHECK(pet.canEvolveNow());
   
    toca(233, CEVO_BTN_Y + 20);
    CHECK_EQ((int)choiceKind, 1);
    sisDobles({ { 233, 232 }, { 233, 294 } });
    pasa(13000);
    // y la despedida: al acabar salen los huevos bajo el dedo
    consola("RUN");
    CHECK(pet.ceremony != CER_NONE);
    CHECK(pasaHasta(60000, [] { return !pet.ceremony; }));
    vuelta();
    CHECK(pet.vacant);
    int8_t filas[10];
    const int n = vacRows(filas), paso = vacStep(n);
    CHECK(n > 0);
    std::vector<std::pair<int, int>> huevos;
    for (int i = n - 1; i >= 0; i--) huevos.push_back({ CX - 60, vacY0(n) + i * paso + paso / 2 });
    sisDobles(huevos);
    CHECK(!eggsAsking() && !shopOpen && !farmOpen);
  });
  Placa n;
  n.sd = p.sd;
  n.enciende([&] {
    pasa(100000);  // atenuada: el primer toque solo despierta
    CHECK(pet.awaitingStarter());
    toca(233, 20);
    sisDobles(fila);
  });
}

TEST(sistema, sin_hora_se_siembra_la_ultima_vista_y_la_red_la_confirma) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(!clockUnsure);
    pet.markDirty();
    pet.flushSave();
    apunta(0) = rtcEpoch();
  });
  p.hora = 946684800;
  Placa otra = p;
  for (int i = 0; i < 2; i++)  // tambien tras reiniciar, con el reloj ya sembrado
    p.enciende([] {
      pasa(1000);
      CHECK(clockUnsure);
      CHECK(rtcEpoch() + 3600 > apunta(0) && rtcEpoch() < apunta(0) + 3600);
    });
  p.enciende([] {
    pasa(1000);
    consola("TIME " + std::to_string(apunta(0) + 500));
    CHECK(!clockUnsure);
    CHECK_EQ(rtcEpoch() / 1000, (apunta(0) + 500) / 1000);
  });
  p.enciende([] { CHECK(!clockUnsure); });
  ponWifi(otra);
  otra.enciende([] {
    hayWifi();
    CHECK(clockUnsure);
    CHECK(pasaHasta(90000, [] { return !clockUnsure; }));
  });
}

TEST(sistema, lo_que_manda_el_movil_se_guarda_al_momento) {
  Placa p;
  ponWifi(p);
  p.enciende([] {
    hayWifi();
    conCompa();
    CHECK(pasaHasta(60000, [] { return phoneStepsOn(); }));
    const std::string k = std::to_string(phoneStepsCode());
    CHECK_EQ(redPide("GET", "/hockey", { { "k", k }, { "min", "60" } }).code, 200);
    pasa(300);
    CHECK_EQ((int)pet.hockeyMin, 60);
    CHECK(pet.hockeyPts > 0);
    apunta(0) = pet.points;
    apunta(2) = pet.hockeyMin;
  });  // se va la luz justo despues
  p.enciende([] {
    pasa(500);
    CHECK_EQ((uint32_t)pet.points, apunta(0));
    CHECK_EQ((uint32_t)pet.hockeyMin, apunta(2));
    hayWifi();
    CHECK(pasaHasta(60000, [] { return phoneStepsOn(); }));
    const std::string k = std::to_string(phoneStepsCode());
    CHECK_EQ(redPide("GET", "/reward", { { "k", k }, { "pts", "5" } }).code, 200);
    pasa(300);
    CHECK(pet.rewardPts > 0);
    apunta(0) = pet.points;
    apunta(1) = pet.rewardPts;
    apunta(2) = pet.hockeyMin;
  });  // se va la luz justo despues
  p.enciende([] {
    pasa(500);
    CHECK_EQ((uint32_t)pet.points, apunta(0));
    CHECK_EQ((uint32_t)pet.rewardPts, apunta(1));
    CHECK_EQ((uint32_t)pet.hockeyMin, apunta(2));
  });
}

TEST(sistema, de_visita_no_hay_evolucion_ni_aviso) {
  Placa p;
  p.enciende([] {
    sisCompa(4, 90);
    consola("HEAL");
    sisDespeja();
    cardOpen = true;
    cardPage = CARD_PAGES - 1;
    pasa(1000);
    const uint16_t rojo = gPanel.px[CEVO_BTN_Y + 6][CEVO_BTN_X + 30];
    gst.abroad.on = 1;
    gst.abroad.dex = pet.speciesId;
    gst.abroad.fromFarm = 0;
    gst.abroad.arrived = 1;
    gst.abroad.start = rtcEpoch();
    gst.abroad.end = guestHour(rtcEpoch()) + 100;
    cardOpen = false;
    pasa(300);
    cardOpen = true;
    pasa(1000);
    CHECK(gPanel.px[CEVO_BTN_Y + 6][CEVO_BTN_X + 30] != rojo);
    sisTras(233, CEVO_BTN_Y + 20);
    CHECK(!choiceKind);
    CHECK_EQ((int)pet.speciesId, 4);
    cardOpen = false;
    pet.ageMinutes += 1;
    gMockSfx = -1;
    pasa(2000);
    CHECK(gMockSfx != SFX_MEDAL);
    gst.abroad.on = 0;
    pasa(2000);
    CHECK_EQ(gMockSfx, (int)SFX_MEDAL);  // suena al volver
  });
}

TEST(sistema, la_consola_contesta_y_no_estropea_la_partida) {
  Placa p;
  p.enciende([] {
    conCompa();
    const char *ordenes[] = { "TIME", "SYNC", "ACCTEST 3", "WX", "WXSET 1", "REGTEST 2", "SHOT", "SHOT START", "SHOT START ASK",
      "MCPURL -", "BACKUP", "BKINFO", "LUCK 3", "BKFARM", "BKFARM 1", "HKCLEAR", "FARMUNDO", "SHOTNAME hola", "FRIENDTEST 0",
      "EGGS", "NESTTEST 0", "CLOCKAT 23 30", "CLOCKAT 99", "DEXALL", "DEXALL", "IMULOG", "IMULOG", "TOUCHLOG", "TOUCHLOG",
      "NICK PEPE", "BEEP", "VOICE 1 0", "HEALTH", "STATS", "POWER", "LINK ON", "LINK INFO", "LINK PAIRTEST", "LINK VER 1.2",
      "LINK VER", "LINK FORGET 0", "LINK FORGET ALL", "LINK PING 2 30", "LINK PAGE", "LINK PAGE", "LINK OFF", "LINK ?",
      "MAIL INFO", "MAIL SYNC", "TAP 233 20", "SWIPE 1", "SWIPE -1", "RTCSET 1797757300", "MAIL FAKE g", "MAIL FAKE v", "MAIL SEND g -1 -3", "MAIL ?", "GUEST INFO", "GUEST TIME 2", "GUEST TIME 0" };
    for (const char *o : ordenes) {
      const std::string s = consola(o);
      pasa(100);
      CHECK_MSG(!s.empty(), o);
    }
    // la foto de la eleccion de inicial no toca la partida
    CHECK(consola("SHOT START ASK").find("SHOT 466 466") != std::string::npos);
    CHECK(!starterAskRestore && !pet.awaitingStarter());
    CHECK_EQ((int)pet.speciesId, 25);
    CHECK_STREQ(pet.nick, "PEPE");
  });
  CHECK_EQ((int)p.enciendeYMira([] {
    pasa(500);
    CHECK_EQ((int)pet.speciesId, 25);
    // el informe de energia sale tambien sin chip, y los arranques sin hora constan
    powerBootLog(0);
    mockSerialCapture(true);
    powerReport();
    CHECK(mockSerialOutput().find("sin hora") != std::string::npos);
    // cada 5 min, la salud: con la memoria guardada
    mockSerialCapture(true);
    pasa(5 * 60000 + 10000);
    CHECK(mockSerialOutput().find("nvs=") != std::string::npos);
    mockSerialCapture(false);
    apunta(0) = 1;
    consola("WIPE");
  }), (int)F_REINICIO);
  CHECK_EQ(apunta(0), 1u);
}

// acariciar encima del mensajero no es acariciar al compañero
TEST(sistema, frotar_sobre_el_mensajero_no_es_una_caricia) {
  Placa p;
  p.enciende([] {
    conCompa();
    yardView = false;
    consola("MAIL FAKE c");
    int mx = 0, my = 0;
    CHECK(pasaHasta(60000, [&] {
      for (int y = 130; y < 300 && !mx; y += 10)
        for (int x = 150; x < 320 && !mx; x += 10)
          if (mailHoldsTouch(x, y) && inPetZone(x, y)) mx = x, my = y;
      return mx != 0;
    }));
    gMockSfx = -1;
    for (int i = 0; i < 80; i++) dedo(mx + ((i / 8) & 1 ? -30 : 0) + i % 8 * ((i / 8) & 1 ? 4 : -4), my), pasa(20);
    levanta();
    vuelta();
    CHECK(!strokeFired);
    CHECK(gMockSfx != SFX_HEART);
  });
}

// los gestos sobre el compañero y las paginas de la ficha y la pokedex
TEST(sistema, los_gestos_hacen_lo_suyo_y_las_paginas_no_se_salen) {
  Placa p;
  p.enciende([] {
    conCompa();
    consola("HEAL");
    yardView = false;
    sisDespeja();
    // caricia: ida y vuelta sobre el
    for (int i = 0; i < 60; i++) dedo(beh.x + (i % 12 < 6 ? i % 6 : 6 - i % 6) * 10 - 30, beh.y - 30), vuelta();
    CHECK(strokeFired);
    levanta();
    pasa(6000);
    sisDespeja();
    // arrastrar: quieto un momento y el va detras del dedo
    const int x0 = beh.x, fin = x0 < 233 ? 360 : 100, y = beh.y - 30;
    dedo(x0, y), pasa(400);
    for (int i = 1; i <= 40; i++) dedo(x0 + (fin - x0) * i / 40, y), vuelta();
    pasa(1500);
    CHECK(abs((int)beh.x - fin) < abs(x0 - fin));
    levanta();
    pasa(6000);
    // una vuelta entera a su alrededor: gira
    const float cx = beh.x, cy = (gPmdTopY + petGround()) / 2.0f;
    for (int i = 0; i <= 60; i++) dedo(cx + 110 * cosf(i * PI / 24), cy + 110 * sinf(i * PI / 24)), vuelta();
    CHECK(circFired);
    levanta();
    pasa(3000);
    for (int i = 0; i < 5; i++) agita(200), pasa(200);  // varias sacudidas seguidas
    CHECK(timeLeft(dizzyUntil));
    pasa(8000);
    CHECK(!timeLeft(dizzyUntil));
    // la ficha: izquierda avanza, no pasa de la primera ni de la ultima
    desliza(400, 340, 400, 130), pasa(700);
    CHECK(cardOpen);
    for (int i = 0; i < CARD_PAGES + 1; i++) {
      CHECK_EQ((int)cardPage, min(i, CARD_PAGES - 1));
      desliza(360, 233, 100, 233), pasa(300);
    }
    for (int i = 0; i < CARD_PAGES + 1; i++) desliza(100, 233, 360, 233), pasa(300);
    CHECK_EQ((int)cardPage, 0);
    desliza(400, 130, 400, 340), desliza(400, 340, 400, 130), pasa(700);
    CHECK(!clockOpen);
    cardOpen = false;
    pasa(700);
    // la pokedex: portadas a la izquierda, rejilla, ficha y de vuelta
    desliza(100, 233, 360, 233), pasa(700);
    CHECK(galleryOpen);
    desliza(100, 233, 360, 233), pasa(700);
    CHECK_EQ((int)galleryRegion, 1);
    desliza(360, 233, 100, 233), pasa(700);
    sisTras(233, 233);
    CHECK(galleryGrid);
    const int pag = galleryPage;
    desliza(400, 340, 400, 130), pasa(500);
    CHECK_EQ((int)galleryPage, pag + 1);
    desliza(400, 130, 400, 340), pasa(500);
    desliza(400, 130, 400, 340), pasa(500);
    CHECK_EQ((int)galleryPage, pag);
    desliza(100, 233, 360, 233), pasa(700);
    CHECK(!galleryGrid && galleryOpen);
    desliza(360, 233, 100, 233), pasa(700);
    CHECK(!galleryOpen);
    CHECK_EQ((int)pet.speciesId, 25);
  });
}

// comer y jugar gastan y alimentan lo que toca, y la reaccion queda dentro de la pantalla
TEST(sistema, comer_jugar_y_dejar_que_ruede) {
  Placa p;
  p.enciende([] {
    conCompa();
    consola("HEAL");
    sisDespeja();
    // cuesta abajo: corre hacia el lado bajo
    for (float lado : { 1.0f, -1.0f }) {
      gravedad(0, lado * 0.6f, 0.8f * FACE_UP_SIGN);
      const bool corre = pasaHasta(4000, [] { return walkSpeed > 30; });
      CHECK(corre);
      gravedad(0, 0, FACE_UP_SIGN);
      pasa(4000);
      CHECK(walkSpeed <= 30);
    }
    // cada comida del menu: baya, chuche y medicina
    for (int c = 0; c < 3; c++) {
      pet.fullness = 30;
      sisDespeja();
      sisTras(buttons[0].cx, buttons[0].cy);
      CHECK(feedMenuUntil);
      const int h = pet.fullness;
      sisTras(FEED_X + c * 66 + 33, FEED_Y + FEED_H / 2);
      CHECK(!feedMenuUntil);
      CHECK((int)pet.fullness >= h);
      pasa(5000);
    }
    // jugar varias veces: sale alguna de cada reaccion y no se queda nada colgado
    for (int i = 0; i < 3; i++) {
      consola("HEAL");
      sisDespeja();
      sisTras(buttons[1].cx, buttons[1].cy);
      sisTras(233, 20);
      pasa(9000);
      consola("RUNNO");
    }
    CHECK_EQ((int)pet.speciesId, 25);
  });
}

// restaurar cuando ahora hay otro de la misma especie: ese no se pierde
TEST(sistema, restaurar_no_pierde_al_de_la_misma_especie) {
  Placa p;
  CHECK_EQ((int)p.enciendeYMira([] {
    sisCompa(25);
    sisGuardaCopia();
    sisCompa(25, 50);
    pet.bornEpoch += 5000;  // otro distinto
    pet.markDirty();
    pet.flushSave();
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);
    contesta(true);
    pasa(2000);
  }), (int)F_REINICIO);
  p.enciende([] {
    pasa(1000);
    CHECK_EQ((int)pet.speciesId, 25);
    CHECK(pet.inFarm(25));
  });
}

// una restauracion cortada que ya no se puede acabar: se sigue jugando, se avisa, y la copia buena no se pierde
TEST(sistema, restauracion_a_medias_que_no_se_puede_acabar) {
  Placa base;
  base.enciende([] {
    sisCompa(25);
    sisGuardaCopia();
    sisCompa(4);
  });
  const std::string buena = base.sd.files["/backup.bin"].bytes;
  Placa p = base;
  CHECK_EQ((int)p.enciendeYMira([] {
    pasa(1000);
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);
    mockNvsCutAt(6);
    contesta(true);
  }), (int)F_CORTE);
  p.sd.files["/backup.bin"].bytes = buena.substr(0, buena.size() / 2);
  p.enciende([] {
    pasa(100);
    CHECK(toastMsg == T(S_BK_FAIL) && timeLeft(toastUntil));
    CHECK(backupPending() && !pet.awaitingStarter());
  });
  // la tarjeta vuelve a ir bien: no se restaura sola, borraria lo jugado
  p.sd.files["/backup.bin"].bytes = buena;
  p.enciende([] {
    pasa(100);
    CHECK(toastMsg == T(S_BK_FAIL) && timeLeft(toastUntil));
    apunta(0) = pet.speciesId;
    CHECK(mockSdBytes("/backup.bin").size() > 100);
  });
  // a mano y falla (la memoria llena): sigue pendiente
  Placa q = p;
  q.enciende([] {
    pasa(5000);
    sisAjustes();
    sisBoton(1, 1);
    sisMenuCopia(1);
    mockNvsFull(true);
    contesta(true);
    CHECK(backupPending());
  });
  q.enciende([] {
    pasa(100);
    CHECK(backupPending());
  });
  // guardar a mano: vale lo de ahora, y la de antes queda apartada
  p.enciende([] {
    pasa(5000);
    CHECK_EQ((uint32_t)pet.speciesId, apunta(0));
    const std::string antes = sisCopia();
    consola("BACKUP");
    CHECK(mockSdBytes("/backup.old") == antes);
    CHECK(!backupPending());
  });
  p.enciende([] {
    pasa(100);
    CHECK(!backupPending() && toastMsg != T(S_BK_FAIL));
  });
}

// con algo de la partida sin poder leerse no se gasta nada ni se pierde nada (se guardaria a medias)
TEST(sistema, con_algo_sin_leer_no_se_gasta_nada) {
  Placa p;
  p.enciende([] {
    conCompa(6);
    pet.rename("Ascua");
    for (int i = 0; i < ITEM_COUNT; i++) pet.bag[i] = 3;
    pet.markDirty();
    pet.flushSave();
  });
  mockNvsFail("?nick", 1000);
  CHECK_EQ((int)p.enciendeYMira([] {}), (int)F_REINICIO);  // el primer arranque que no puede leer se reinicia solo
  p.enciende([] {
    apunta(0) = 1;
    CHECK(pet.aMedias());
    CHECK(!pet.useMint());
    CHECK(!pet.usePotion(ITEM_POTION_STR));
    CHECK(!pet.useShinyCandy());
    CHECK_EQ((int)pet.useMegaStone(), (int)MEGA_BUSY);
    CHECK_EQ((int)pet.eatFruit(ITEM_FRUIT_STA), (int)FRUIT_NO);
    CHECK_EQ((int)pet.evoBlock(), (int)EVO_BUSY);
    pet.release();
    CHECK(pet.ceremony == CER_NONE);
    CHECK(!pet.eggAtOnce());
    for (int i : { ITEM_MINT, ITEM_POTION_STR, ITEM_SHINY_CANDY, ITEM_MEGA_STONE, ITEM_FRUIT_STA }) CHECK_EQ((int)pet.bag[i], 3);
  });
  mockNvsFail(nullptr, 0);
  CHECK_EQ((int)apunta(0), 1);
  p.enciende([] {
    CHECK_EQ((int)pet.speciesId, 6);
    CHECK_EQ((int)pet.bag[ITEM_MINT], 3);
  });
}

// echar la siesta de dia con la pantalla apagada tambien forja resistencia
TEST(sistema, la_siesta_de_dia_forja_resistencia) {
  Placa p;
  p.enciende([] {
    conCompa(6);
    const int antes = pet.trDef;
    botonPwr();
    CHECK(screenOff && pet.sleeping);
    for (int i = 1; i <= 2; i++) {  // dos siestas de 100 minutos bien cuidado
      pet.fullness = pet.joy = pet.energy = pet.hygiene = 100;
      pet.update(millis() + i * 100 * PET_TICK_MS);
    }
    CHECK((int)pet.trDef > antes);
  });
}
// un premio de region, con un corte en cualquier momento: o sigue sin cobrar, o el huevo es el suyo
TEST(sistema, un_corte_al_abrir_el_premio_de_region_no_lo_pierde) {
  Placa base;
  base.enciende([] {
    conCompa();
    pet.vacant = true, pet.speciesId = -1;
    pet.regionEggs = 1;
    pet.bag[ITEM_SHINY_CHARM] = 3;
    pet.markDirty(), pet.flushSave();
  });
  int cortes = 0;
  auto huevo = [](Placa &p) { auto &t = p.nvs["tamapoke"]; return std::make_pair(t["eggT2"], t["eshy"]); };
  Placa entera = base;
  entera.enciende([] { CHECK(pet.hatchRegionEgg()); });
  for (int n = 1; n < 200; n++) {
    Placa p = base;
    const Fin fin = p.enciendeYMira([n] {
      CHECK_EQ((int)pet.regionEggs, 1);
      mockNvsCutAt(n);
      CHECK(pet.hatchRegionEgg());
    });
    CHECK(fin == F_CORTE || fin == F_BIEN);
    cortes += fin == F_CORTE;
    const bool suyo = huevo(p) == huevo(entera);
    p.enciende([suyo] {
      CHECK(pet.regionEggs == 1 || (suyo && pet.isEgg() && !pet.vacant));
      CHECK_EQ((int)pet.bag[ITEM_SHINY_CHARM], 3);
    });
    if (fin == F_BIEN || !testFailures().empty()) break;
  }
  CHECK(cortes > 5);
}
// un fallo al escribir vale para ese guardado: el siguiente lo guarda todo
TEST(sistema, tras_un_guardado_que_falla_el_siguiente_vale) {
  Placa p;
  p.enciende([] {
    conCompa();
    pet.bag[ITEM_MINT] = 5;
    mockNvsFail("+bag", 1000);
    pet.markDirty(), pet.flushSave();
    CHECK(mockNvsFails() > 0);
    mockNvsFail(nullptr, 0);
    pet.bag[ITEM_MINT] = 6;
    pet.markDirty(), pet.flushSave();
  });
  p.enciende([] { CHECK_EQ((int)pet.bag[ITEM_MINT], 6); });
}
// lo que no se pudo leer era del de antes: lo del que nace se guarda
TEST(sistema, lo_que_no_se_leyo_del_de_antes_no_estorba_al_que_nace) {
  Placa p;
  p.enciende([] { pasa(1500); pet.chooseStarter(STARTER_DEX[0]); pet.flushSave(); CHECK(pet.isEgg()); });
  mockNvsFail("?gatk", 100000);
  CHECK_EQ((int)p.enciendeYMira([] {}), (int)F_REINICIO);
  p.enciende([] {
    CHECK(pet.aMedias());
    for (int i = 0; i < 9 && pet.isEgg(); i++) pet.eggTap();
    CHECK(!pet.isEgg() && !pet.aMedias());
    pet.geneAtk = 123;
    pet.markDirty(), pet.flushSave();
  });
  mockNvsFail(nullptr, 0);
  p.enciende([] { CHECK_EQ((int)pet.geneAtk, 123); });
}
TEST(sistema, los_descuidos_no_vuelven_a_cero) {
  Placa p;
  p.enciende([] {
    conCompa();
    pet.careMistakes = 255;
    pet.sick = true;
    pet.sickMinutes = SICK_MISTAKE_MIN - 1;
    CHECK(pasaHasta(180000, [] { return pet.sickMinutes >= SICK_MISTAKE_MIN || !pet.sick; }));
    CHECK(pet.sick);
    CHECK_EQ((int)pet.careMistakes, 255);
  });
}
// con algo encima de la principal, sacudir la placa no le llega al compañero
TEST(sistema, lo_que_tapa_la_principal_la_tapa_entera) {
  Placa p;
  p.enciende([] {
    conCompa();
    std::vector<bool *> tapas = { &cardOpen, &kbOpen, &clockOpen };
    for (int i = 0; i < PAGE_COUNT; i++) tapas.push_back(const_cast<bool *>(PAGES[i].open));
    for (size_t i = 0; i <= tapas.size(); i++) {
      pasa(9000);
      sisDespeja();
      CHECK_MSG(mainScreenFree() && !timeLeft(dizzyUntil), "antes de la tapa " + std::to_string(i));
      if (i < tapas.size() && tapas[i] == &linkOpen) openLink();  // sin el enlace en marcha se cierra sola
      else if (i < tapas.size()) *tapas[i] = true;
      else wifiPortalStart(true);
      CHECK_MSG(!mainScreenFree(), "tapa " + std::to_string(i));
      for (int k = 0; k < 5; k++) agita(200), pasa(200);
      CHECK_MSG(!timeLeft(dizzyUntil), "tapa " + std::to_string(i));
      if (i < tapas.size() && tapas[i] == &linkOpen) closeLink();
      else if (i < tapas.size()) *tapas[i] = false;
      else wifiPortalStop();
    }
    pasa(9000);
    sisDespeja();
    for (int k = 0; k < 5; k++) agita(200), pasa(200);
    CHECK(timeLeft(dizzyUntil));  // y sin nada encima, si
  });
}
