// Descanso de los padres (playtimer.cpp, rest_ui.ino, phonesteps.cpp, console.ino, wifi_ui.ino)

static void ptTocaTecla(int idx) {
  const int x = PT_PIN_X0 + (idx % 3) * PT_PIN_SX + PT_PIN_KW / 2;
  const int y = PT_PIN_Y0 + (idx / 3) * PT_PIN_SY + PT_PIN_KH / 2;
  toca(x, y);
  pasa(60);
}

static void ptTeclea(const char *code) {
  for (int i = 0; code[i]; i++) {
    int d = code[i] - '0';
    ptTocaTecla(d == 0 ? 10 : d - 1);
  }
  ptTocaTecla(11);  // OK
  pasa(650);
}

static void ptAbreCandadoAjustes() {
  sisAjustes();
  toca(PT_SET_LOCK_X + PT_SET_LOCK_W / 2, PT_SET_LOCK_Y + PT_SET_LOCK_H / 2);
  pasa(650);
  CHECK(pinPadOpen());
}

static void ptAbreCandadoDescanso() {
  toca(PT_REST_LOCK_X + PT_REST_LOCK_W / 2, PT_REST_LOCK_Y + PT_REST_LOCK_H / 2);
  pasa(650);
  CHECK(pinPadOpen());
}

// 1. Elegir codigo dos veces, fallo al repetir, y 5 intentos fallidos -> esperar un minuto + cierre por inactividad
TEST(descanso, codigo_elegir_fallos_y_espera) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(!playPinSet());
    ptAbreCandadoAjustes();
    CHECK_EQ((int)ptPinMode, (int)PIN_SET1);

    // escribir mal la segunda vez -> aviso y vuelta a empezar
    ptTeclea("0427");
    CHECK_EQ((int)ptPinMode, (int)PIN_SET2);
    ptTeclea("0428");
    CHECK_EQ((int)ptPinMode, (int)PIN_SET1);
    CHECK_EQ((int)ptPinMsg, (int)S_PT_MISMATCH);
    CHECK(!playPinSet());

    // tecla de borrar (<-) y elegir bien dos veces
    ptTocaTecla(0);  // 1
    ptTocaTecla(9);  // <-
    CHECK_EQ((int)ptPinLen, 0);
    ptTeclea("0427");
    CHECK_EQ((int)ptPinMode, (int)PIN_SET2);
    ptTeclea("0427");
    CHECK(playPinSet());
    CHECK(ptParentOpen && !pinPadOpen() && !clockOpen);

    // 60 s sin tocar cierra la pagina de los padres
    pasa(61000);
    CHECK(!ptParentOpen);

    // volver a entrar: 5 intentos malos -> PIN_WAIT ("wait a minute")
    ptAbreCandadoAjustes();
    CHECK_EQ((int)ptPinMode, (int)PIN_ENTER);
    for (int i = 0; i < PIN_TRIES; i++) {
      ptTeclea("1111");
      CHECK(pinPadOpen() && !ptParentOpen);
      CHECK_EQ((int)ptPinMsg, (int)S_PT_WRONG);
    }
    // incluso el bueno falla durante el minuto de espera
    ptTeclea("0427");
    CHECK(pinPadOpen() && !ptParentOpen);
    CHECK_EQ((int)ptPinMsg, (int)S_PT_WAIT);

    // 30 s sin tocar cierra el teclado
    pasa(31000);
    CHECK(!pinPadOpen());

    // pasado el minuto de espera el bueno ya entra
    pasa(35000);
    ptAbreCandadoAjustes();
    ptTeclea("0427");
    CHECK(ptParentOpen && !pinPadOpen());

    // cambiar el codigo desde la pagina de los padres
    toca(PT_CHG_X + PT_CHG_W / 2, PT_CHG_Y + PT_CHG_H / 2);
    pasa(650);
    CHECK_EQ((int)ptPinMode, (int)PIN_CHG1);
    ptTeclea("9081");
    CHECK_EQ((int)ptPinMode, (int)PIN_CHG2);
    ptTeclea("9081");
    CHECK(ptParentOpen && !pinPadOpen());
    CHECK(toastMsg == T(S_PT_CODE_OK));
    CHECK_EQ((int)playPinTry("9081", millis()), (int)PIN_OK);
    CHECK_EQ((int)playPinTry("0427", millis()), (int)PIN_BAD);

    // deslizar cierra la pagina de los padres
    desliza(340, 233, 120, 233);
    pasa(200);
    CHECK(!ptParentOpen);
  });
}

// 2. Arrancar desde la pagina, avisos de 5 y 1 min, pantalla de descanso, cierre de paginas y vuelta sola
TEST(descanso, arrancar_avisos_descanso_y_fin_solo) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(playPinPut("0427"));
    ptAbreCandadoAjustes();
    ptTeclea("0427");
    CHECK(ptParentOpen);
    CHECK_EQ(PT_PLAY_OPTS[ptPlayIdx], 30u);
    CHECK_EQ(PT_REST_OPTS[ptRestIdx], 30u);

    // bajar juego de 30 -> 20 -> 15 -> 10 (3 toques a '-') y descanso de 30 -> 15 -> 10 -> 5 (3 toques a '-')
    for (int i = 0; i < 3; i++) { toca(PT_MINUS_X + PT_PM_W / 2, PT_ROW1_Y + PT_ROW_H / 2); pasa(120); }
    for (int i = 0; i < 3; i++) { toca(PT_MINUS_X + PT_PM_W / 2, PT_ROW2_Y + PT_ROW_H / 2); pasa(120); }
    CHECK_EQ(PT_PLAY_OPTS[ptPlayIdx], 10u);
    CHECK_EQ(PT_REST_OPTS[ptRestIdx], 5u);

    // empezar: aviso y vuelta al juego
    toca(PT_START1_X + PT_START1_W / 2, PT_ACT_Y + PT_ACT_H / 2);
    pasa(650);
    CHECK(!ptParentOpen);
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    CHECK(toastMsg == T(S_PT_STARTED));

    // a los 5 min: aviso "5 more minutes" y sonido
    gMockSfx = -1;
    pasa(302000);
    CHECK(toastMsg == T(S_PT_WARN5));
    CHECK(gMockSfx >= 0);

    // abrir una pagina (tienda) y el portal Wi-Fi antes de que toque descansar: el descanso los cierra
    openShop(0);
    CHECK(shopOpen);
    // a 1 min: aviso "1 more minute"
    gMockSfx = -1;
    pasa(240000);
    CHECK(toastMsg == T(S_PT_WARN1));
    CHECK(gMockSfx >= 0);

    // llega el descanso: cierra la tienda y enseña la pantalla de descanso (estatica salvo el minuto)
    pasa(65000);
    CHECK(restActive());
    CHECK(!shopOpen && !mainScreenFree());
    const uint32_t volcAntes = gPanel.volcados;
    pasa(5000);
    CHECK_EQ(gPanel.volcados, volcAntes);  // pantalla quieta: no repinta en el mismo minuto

    // acaba solo (5 min): avisa y suena con pantalla encendida; se queda OFF (una sola vez)
    gMockSfx = -1;
    pasa(305000);
    CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
    CHECK(!restActive());
    CHECK(toastMsg == T(S_PT_DONE));
    CHECK(gMockSfx >= 0);

    // si la pantalla esta apagada al acabar, NO la enciende
    CHECK(playTimerStart(0, 5, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive());
    botonPwr();
    pasa(400);
    CHECK(screenOff);
    pasa(305000);
    CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
    CHECK(screenOff);
  });
}

// 3. Durante el descanso NINGUN gesto del niño juega (desde el patio Y desde una pagina abierta), y nada cambia en la partida;
// el boton PWR y ponerla boca abajo siguen encendiendo/apagando, y el codigo del padre lo termina antes sin caer en el patio
TEST(descanso, gestos_bloqueados_y_desbloqueo) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    CHECK(playPinPut("0427"));
    pet.points = 50;
    pet.fullness = pet.joy = pet.energy = pet.hygiene = 60;
    pet.markDirty();
    pet.flushSave();

    // poner un huevo en el nido y un visitante de la granja en el patio para probar toques sobre ellos
    pet.bag[ITEM_EGG_COMMON] = 1;
    CHECK_EQ((int)pet.layEgg(EGG_COMMON), (int)NEST_OK);
    pet.nest[0].ready = 1;
    pet.markDirty();
    pet.flushSave();

    // abrir pagina + radio + portal: PTE_REST los cierra todos
    openLink();
    pasa(400);
    CHECK(linkOpen && linkActive());
    CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive());
    CHECK(!linkOpen && !linkActive());

    // foto de la partida y de la NVS (tamapoke) antes de todos los gestos prohibidos
    pet.flushSave();
    const auto nvsAntes = mockNvsCopy()["tamapoke"];
    const uint8_t full0 = pet.fullness, joy0 = pet.joy, ene0 = pet.energy, hyg0 = pet.hygiene;
    const int32_t pts0 = pet.points;
    const bool slp0 = pet.sleeping;
    const uint16_t play0 = pet.playSeq;
    const int x0 = (int)beh.x;

    // toques en los 4 botones del patio, en los puntos (tienda), en el compañero, en el nido y en el centro
    for (int i = 0; i < 4; i++) toca(buttons[i].cx, buttons[i].cy), pasa(100);
    toca((gPtsX0 + gPtsX1) / 2, (gPtsY0 + gPtsY1) / 2); pasa(100);
    toca((int)beh.x, (int)beh.y - 20); pasa(100);
    toca(170, 150); pasa(100);  // zona de huevos/visitantes/buzon
    toca(233, 233); pasa(100);

    // deslizar en las 4 direcciones
    desliza(100, 233, 360, 233); pasa(120);
    desliza(360, 233, 100, 233); pasa(120);
    desliza(233, 100, 233, 360); pasa(120);
    desliza(233, 360, 233, 100); pasa(120);
    CHECK(!galleryOpen && !hubOpen && !clockOpen && !cardOpen && !shopOpen && !feedMenuUntil && !eggsAsking() && !hatchOn());

    // pulsacion larga sobre el bicho (no abre Recoger/Soltar)
    for (int i = 0; i < 180; i++) dedo((int)beh.x, (int)beh.y - 20), vuelta();
    levanta();
    CHECK(!actionUntil && !confirmUntil);

    // caricia (vaiven horizontal)
    for (int i = 0; i < 60; i++) dedo(beh.x + (i % 12 < 6 ? i % 6 : 6 - i % 6) * 10 - 30, beh.y - 20), vuelta();
    levanta();

    // arrastre
    dedo((int)beh.x, (int)beh.y - 20); pasa(350);
    for (int i = 1; i <= 30; i++) dedo((int)beh.x + i * 3, (int)beh.y - 20), vuelta();
    levanta();

    // circulo alrededor del bicho
    for (int i = 0; i <= 60; i++) dedo(233 + (int)(110 * cosf(i * PI / 24)), 233 + (int)(110 * sinf(i * PI / 24))), vuelta();
    levanta();

    // sacudir (no marea) e inclinar (no camina)
    for (int i = 0; i < 5; i++) agita(200), pasa(200);
    CHECK(!timeLeft(dizzyUntil));
    gravedad(0, 0.6f, 0.8f * FACE_UP_SIGN); pasa(1200);
    gravedad(0, 0, FACE_UP_SIGN); pasa(200);
    CHECK_EQ((int)beh.x, x0);

    // nada cambio en la partida ni en lo guardado por estos gestos
    CHECK_EQ(pet.fullness, full0);
    CHECK_EQ(pet.joy, joy0);
    CHECK_EQ(pet.energy, ene0);
    CHECK_EQ(pet.hygiene, hyg0);
    CHECK_EQ(pet.points, pts0);
    CHECK_EQ(pet.sleeping, slp0);
    CHECK_EQ(pet.playSeq, play0);
    CHECK(mockNvsCopy()["tamapoke"] == nvsAntes);

    // el boton PWR y boca abajo siguen apagando y encendiendo la pantalla
    botonPwr(); pasa(400);
    CHECK(screenOff);
    botonPwr(); pasa(400);
    CHECK(!screenOff && restActive());
    gravedad(0, 0, -FACE_UP_SIGN); pasa(2200);
    CHECK(screenOff);
    gravedad(0, 0, FACE_UP_SIGN); pasa(400);
    CHECK(!screenOff && restActive());

    // reloj de espera enchufado sigue funcionando y un toque despierta al descanso
    pasa(POWER_DIM1_MS + 3000);
    CHECK(standbyClock(powerCtx(millis())));
    toca(233, 233);
    pasa(700);  // deja pasar el tapGuard del despertar
    CHECK(!standbyClock(powerCtx(millis())) && restActive());

    // desbloquear con el codigo del padre termina el descanso y tapGuard evita que el toque caiga en el patio
    ptAbreCandadoDescanso();
    for (int i = 0; i < 4; i++) {
      int d = "0427"[i] - '0';
      ptTocaTecla(d == 0 ? 10 : d - 1);
    }
    ptTocaTecla(11);  // OK: desbloquea con tapGuard(600)
    // toque inmediato en boton de comida del patio debe ser ignorado por tapGuard
    toca(buttons[0].cx, buttons[0].cy);
    pasa(200);
    CHECK(!restActive() && playTimerPhase() == PT_OFF);
    CHECK(!feedMenuUntil && !shopOpen && !cardOpen);
  });

  // tambien si el descanso salta desde una pagina abierta (tienda y portal Wi-Fi): cierra todo y gestos bloqueados
  Placa p2;
  p2.enciende([] {
    conCompa();
    pet.points = 100;
    pet.markDirty();
    pet.flushSave();
    openShop(0);
    pasa(300);
    CHECK(shopOpen);
    CHECK(playTimerStart(0, 10, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive() && !shopOpen);
    pet.flushSave();
    const auto nvsAntes = mockNvsCopy()["tamapoke"];
    // intentar comprar/tocar/deslizar durante el descanso: nada cambia
    toca(160, 160); pasa(100);
    toca(233, 233); pasa(100);
    desliza(360, 233, 100, 233); pasa(100);
    CHECK_EQ((int)pet.points, 100);
    CHECK(mockNvsCopy()["tamapoke"] == nvsAntes);
    CHECK(playTimerStop());

    wifiPortalStart(false);
    pasa(300);
    CHECK(wifiPortalActive());
    CHECK(playTimerStart(0, 10, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive() && !wifiPortalActive());
  });
}

// 4. Reinicio, apagado y encendido despues, cambio de hora (otra ciudad) durante el descanso, y consola TIMER
TEST(descanso, reinicio_apagado_reloj_y_consola) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(playPinPut("0427"));
    std::string out = consola("TIMER");
    CHECK(out.find("timer=off") != std::string::npos && out.find("pin=1") != std::string::npos);
    CHECK(out.find("0427") == std::string::npos);  // nunca escribe el codigo
    CHECK(out.find("DONE") != std::string::npos);

    out = consola("TIMER START 0 20");
    CHECK(out.find("DONE") != std::string::npos);
    pasa(2000);
    CHECK(restActive());
    out = consola("TIMER");
    CHECK(out.find("timer=rest") != std::string::npos && out.find("0427") == std::string::npos);

    // cambio de hora de otra ciudad (+6 h) en mitad del descanso: no lo acorta ni lo alarga
    const uint32_t q = playTimerLeft();
    horaSalta(6 * 3600);
    pasa(5000);
    CHECK(restActive());
    CHECK(playTimerLeft() + 15 >= q && playTimerLeft() <= q);
  });

  // reinicio 5 min despues: arranca ya en descanso desde el primer fotograma
  p.hora += 5 * 60;
  p.enciende([] {
    CHECK(restActive());
    vuelta();
    CHECK(restActive() && playTimerLeft() >= 850 && playTimerLeft() <= 920);
  });

  // apagada otros 20 min: al encender ya acabo el descanso
  p.hora += 20 * 60;
  p.enciende([] {
    CHECK(!restActive() && playTimerPhase() == PT_OFF);
    // TIMER CLEAR borra cuenta y codigo
    std::string out = consola("TIMER CLEAR");
    CHECK(out.find("DONE") != std::string::npos);
    CHECK(!playPinSet() && playTimerPhase() == PT_OFF);
  });
}

// 5. HTTP /timer (todas las respuestas, codigo de estadisticas rechazado, cola -> bucle) y Stack-chan
TEST(descanso, movil_http_y_stackchan) {
  Placa p;
  ponWifi(p);
  const char *u = "ws://xiaozhi:81/mcp/?token=1";
  p.nvs["wifi"]["mcp"].assign(u, u + strlen(u) + 1);
  p.enciende([] {
    hayWifi();
    conCompa(25);
    CHECK(pasaHasta(60000, [] { return redPide("GET", "/").code == 200; }));
    CHECK(pasaHasta(60000, redStackUp));

    // sin codigo de padres aun: 409 nocode
    auto r = redPide("GET", "/timer", { { "k", "0427" } });
    CHECK_EQ(r.code, 409);
    CHECK(r.body.find("\"nocode\"") != std::string::npos);

    // poner codigo de padres distinto del de estadisticas
    const std::string statsCode = std::to_string(phoneStepsCode());
    const std::string pin = (statsCode == "0427") ? "0428" : "0427";
    CHECK(playPinPut(pin.c_str()));

    // el codigo de estadisticas se rechaza (403)
    r = redPide("GET", "/timer", { { "k", statsCode }, { "play", "10" }, { "rest", "10" } });
    CHECK_EQ(r.code, 403);
    CHECK(r.body.find("\"code\"") != std::string::npos);

    // 400 min: fuera de rango o no es entero puro
    for (const char *mal : { "30abc", "3.5", "-5", "", "241" }) {
      r = redPide("GET", "/timer", { { "k", pin }, { "play", mal } });
      CHECK_EQ(r.code, 400);
      CHECK(r.body.find("\"min\"") != std::string::npos);
    }
    for (const char *mal : { "4", "721", "10x", "" }) {
      r = redPide("GET", "/timer", { { "k", pin }, { "rest", mal } });
      CHECK_EQ(r.code, 400);
      CHECK(r.body.find("\"min\"") != std::string::npos);
    }

    // solo uno de play/rest -> el otro vale 30 por defecto; consulta; y despierta la pantalla
    botonPwr(); pasa(400);
    CHECK(screenOff);
    r = redPide("GET", "/timer", { { "k", pin }, { "play", "15" } });
    CHECK_EQ(r.code, 200);
    CHECK(r.body.find("\"state\":\"play\"") != std::string::npos && r.body.find("\"left\":900") != std::string::npos);
    pasa(200);
    CHECK(!screenOff && toastMsg == T(S_PT_STARTED));
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);

    // consulta
    r = redPide("GET", "/timer", { { "k", pin } });
    CHECK_EQ(r.code, 200);
    CHECK(r.body.find("\"state\":\"play\"") != std::string::npos);

    // empezar descanso ya (play=0)
    r = redPide("GET", "/timer", { { "k", pin }, { "play", "0" }, { "rest", "20" } });
    CHECK_EQ(r.code, 200);
    CHECK(r.body.find("\"state\":\"rest\"") != std::string::npos && r.body.find("\"left\":1200") != std::string::npos);
    pasa(1500);
    CHECK(restActive());

    // durante el descanso: puntos del movil (/reward, /steps) siguen contando
    pet.points = 10;
    CHECK_EQ(redPide("GET", "/reward", { { "k", statsCode }, { "pts", "5" } }).code, 200);
    pasa(200);
    CHECK_EQ((int)pet.points, 15);

    // Stack-chan: ordenes que cambian algo se rechazan en ingles; status/info siguen contestando
    pet.fullness = 40;
    pet.bag[ITEM_CANDY] = 2;
    const std::string feedRes = jUsa("tamapoke_care", "{\"action\":\"feed\"}");
    CHECK(jTiene(feedRes, "resting"));
    CHECK_EQ((int)pet.fullness, 40);
    const std::string buyRes = jUsa("tamapoke_buy", "{\"item\":\"candy\"}");
    CHECK(jTiene(buyRes, "resting"));
    CHECK_EQ((int)pet.points, 15);
    const std::string stRes = jUsa("tamapoke_status");
    CHECK(jTiene(stRes, "积分 15"));
    const std::string pxRes = jUsa("tamapoke_info", "{\"kind\":\"pokedex\"}");
    CHECK(pxRes.size() > 20 && !jTiene(pxRes, "resting"));

    // parar por HTTP (off=1): vuelve a funcionar Stack-chan
    r = redPide("GET", "/timer", { { "k", pin }, { "off", "1" } });
    CHECK_EQ(r.code, 200);
    CHECK(r.body.find("\"state\":\"off\"") != std::string::npos && r.body.find("\"left\":0") != std::string::npos);
    pasa(200);
    CHECK(!restActive() && playTimerPhase() == PT_OFF);
    CHECK(jTiene(jUsa("tamapoke_care", "{\"action\":\"feed\"}"), "喂了一颗树果"));
    CHECK(pet.fullness > 40);

    // 5 fallos por HTTP -> 429 wait
    for (int i = 0; i < PIN_TRIES; i++)
      CHECK_EQ(redPide("GET", "/timer", { { "k", "9999" } }).code, 403);
    r = redPide("GET", "/timer", { { "k", pin } });
    CHECK_EQ(r.code, 429);
    CHECK(r.body.find("\"wait\"") != std::string::npos);
  });
}

// 6. 12 horas de descanso con bateria: el compañero no enferma, no se llena de cacas ni se escapa
TEST(descanso, doce_horas_en_bateria_no_sufre) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    gPmu.usb = false;
    pet.fullness = pet.joy = pet.energy = pet.hygiene = 80;
    pet.poops = 0;
    pet.sick = false;
    pet.careMistakes = 0;
    CHECK(playTimerStart(0, 720, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive());

    // primeras 2 horas tocando la pantalla cada 2 min (pantalla encendida con bateria: exige setGuardian)
    for (int i = 0; i < 60; i++) {
      pasa(120000UL);
      toca(233, 233);
      CHECK(!pet.sick);
      CHECK(pet.poops <= 2);
      CHECK(!pet.canRunawayNow());
      CHECK_EQ((int)pet.careMistakes, 0);
    }
    // las 10 horas siguientes en bateria hasta completar las 12 h
    for (int h = 0; h < 10; h++) {
      pasa(3600000UL);
      CHECK(!pet.sick);
      CHECK(pet.poops <= 2);
      CHECK(!pet.canRunawayNow());
      CHECK_EQ((int)pet.careMistakes, 0);
    }
    pasa(10000);
    CHECK(!restActive() && playTimerPhase() == PT_OFF);
    CHECK(!pet.sick && !pet.canRunawayNow() && pet.careMistakes == 0);
  });
}

// 7. Casos ocupados (eclosion y grabacion de voz) acaban antes de entrar en descanso
TEST(descanso, espera_a_eclosion_y_grabacion) {
  // eclosion
  Placa p1;
  p1.enciende([] {
    conCompa(25, 20);
    pet.bag[ITEM_EGG_COMMON] = 1;
    CHECK_EQ((int)pet.layEgg(EGG_COMMON), (int)NEST_OK);
    pet.nest[0].ready = 1;
    eggOpen(0, EU_LAST);
    CHECK(hatchOn());
    CHECK(playTimerStart(0, 10, millis(), rtcEpoch()));
    pasa(5000);
    CHECK(!restActive() && playTimerPhase() == PT_PLAY);  // espera a que acabe la eclosion
    CHECK(pasaHasta(30000, [] { return !hatchOn(); }));
    CHECK(pasaHasta(5000, [] { return restActive(); }));
  });

  // grabacion de voz
  Placa p2;
  p2.enciende([] {
    conCompa(25, 20);
    // amigo ficticio para abrir la pantalla de voz
    LinkFriend f = {};
    f.ver = 2; f.pid = 0x12345; f.pairedAt = f.seenAt = rtcEpoch();
    strcpy(f.name, "Ana");
    Preferences pr;
    pr.begin("link", false);
    pr.putBytes("f0", &f, sizeof(f));
    pr.end();
    openFriends();
    muFi = 0;
    vzAbre();
    pasa(500);
    dedo(VZ_X, VZ_Y);
    CHECK(pasaHasta(2000, [] { return vozGrabando(); }));
    CHECK(playTimerStart(0, 10, millis(), rtcEpoch()));
    pasa(3000);
    CHECK(!restActive() && playTimerPhase() == PT_PLAY);  // espera mientras graba
    levanta();
    CHECK(pasaHasta(5000, [] { return restActive(); }));
    CHECK(!friendsOpen && !micOn());
  });
}

// 8. Restaurar una copia de seguridad no quita ni devuelve el descanso ni el codigo
TEST(descanso, restaurar_copia_no_quita_el_descanso) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    pet.markDirty();
    pet.flushSave();
    // copia ANTES de poner el codigo y el descanso
    CHECK(backupSave(pet.lastSeenEpoch));
    CHECK(playPinPut("0427"));
    CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive());
    CHECK(backupRestore());
  });
  p.enciende([] {
    CHECK(playPinSet());
    CHECK_EQ((int)playPinTry("0427", millis()), (int)PIN_OK);
    CHECK(restActive());
  });
}

// ---------- segunda vuelta ----------

// el aviso se ve: su caja, encima de lo que haya en el panel
static bool ptAviso() {
  for (int x = CX - 20; x <= CX + 20; x++)
    if (gPanel.px[96][x] != UI_INK) return false;
  return true;
}
static void ptDescansa() {
  CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
  CHECK(pasaHasta(200000, restActive));  // lo que esta a medias tiene 180 s
}
// apagar ya, sin otra vuelta que lo arregle, y encender: queda lo mismo
static void ptQuedaIgual(Placa &p, uint32_t left) {
  p.enciende([left] {
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    CHECK(playTimerLeft() + 5 >= left && playTimerLeft() <= left + 5);
  });
}

// 9. Cambiar la hora y apagar en el acto: ni se come la cuenta ni la alarga
TEST(descanso, cambia_la_hora_y_se_apaga_en_el_acto) {
  for (const char *orden : { "TIME ", "RTCSET " }) {
    Placa p;
    p.enciende([orden] {
      conCompa();
      CHECK(playTimerStart(60, 30, millis(), rtcEpoch()));
      pasa(3000);
      const auto antes = mockNvsCopy()["ptimer"];
      rtcMoveTo(rtcEpoch() + 8);  // unos segundos del NTP: ni una escritura
      CHECK(mockNvsCopy()["ptimer"] == antes);
      consola(orden + std::to_string(rtcEpoch() + 5 * 3600));
    });
    ptQuedaIgual(p, 3597);
  }
}

// la ciudad del portal: su desfase llega con el tiempo y el NTP corrige el reloj seis horas de golpe
TEST(descanso, otra_ciudad_y_se_apaga_en_el_acto) {
  Placa p;
  ponWifi(p);
  p.enciende([] {
    hayWifi();
    gRed.servidor = [](const std::string &, const std::string &url, const std::string &) -> Respuesta {
      if (url.find("geocoding-api") != std::string::npos)
        return { 200, "{\"results\":[{\"name\":\"Lyon\",\"country\":\"France\",\"latitude\":45.75,\"longitude\":4.85,"
                      "\"timezone\":\"Europe/Paris\"}]}" };
      if (url.find("latitude=45.75") != std::string::npos)
        return { 200, "{\"utc_offset_seconds\":3600,\"current\":{\"weather_code\":0,\"temperature_2m\":9},\"daily\":"
                      "{\"sunrise\":[\"2026-12-20T08:16\"],\"sunset\":[\"2026-12-20T17:00\"]}}" };
      return { -1, "" };
    };
    conCompa();
    CHECK(pasaHasta(60000, [] { return weatherNow().valid; }));
    pasa(5000);
    CHECK(playTimerStart(60, 30, millis(), rtcEpoch()));
    wifiPortalStart(false);
    pasa(300);
    CHECK_EQ(redPide("POST", "/save", { { "city", "Lyon, France" } }).code, 200);
    CHECK(pasaHasta(10000, [] { return !wifiPortalActive(); }));
    const uint32_t t0 = rtcEpoch(), ms0 = millis();
    CHECK(pasaHasta(600000, [=] { return rtcEpoch() - t0 > (millis() - ms0) / 1000 + 5 * 3600; }));
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    apunta(0) = playTimerLeft();
  });
  ptQuedaIgual(p, apunta(0));
}

// una copia de una placa que iba cinco horas adelantada, por los ajustes, y con un corte en cualquier momento
TEST(descanso, copia_de_horas_mas_tarde_con_la_cuenta_en_marcha) {
  Placa otra;
  otra.hora += 5 * 3600;
  otra.enciende([] {
    sisCompa(25);
    sisGuardaCopia();
  });
  Placa base;
  base.sd = otra.sd;
  base.enciende([] {
    sisCompa(4);
    CHECK(playTimerStart(60, 30, millis(), rtcEpoch()));
    pet.flushSave();
  });
  int cortes = 0;
  for (int n = 0; n < 400; n += n < 12 ? 1 : 9) {  // 0: sin cortes
    Placa p = base;
    Fin f = p.enciendeYMira([n] {
      pasa(1000);
      sisAjustes();
      sisBoton(1, 1);
      sisMenuCopia(1);
      apunta(0) = playTimerLeft();
      if (n) mockNvsCutAt(n);
      contesta(true);
    });
    if (n && f != F_CORTE) break;
    cortes += f == F_CORTE;
    for (int i = 0; i < 4 && f != F_BIEN; i++)
      f = p.enciendeYMira([] {
        const uint32_t left = apunta(0);
        CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
        CHECK(playTimerLeft() + 60 >= left && playTimerLeft() <= left + 5);
      });
    CHECK_EQ((int)f, (int)F_BIEN);
  }
  CHECK(cortes > 5);
}

// 10. Si no se puede guardar, no se abre: en la placa y por el movil. Y al acabar solo, lo repite
TEST(descanso, si_no_se_puede_guardar_sigue_el_descanso) {
  Placa p;
  ponWifi(p);
  p.enciende([] {
    hayWifi();
    conCompa();
    CHECK(pasaHasta(60000, [] { return redPide("GET", "/").code == 200; }));
    CHECK(playPinPut("0427"));
    ptDescansa();
    mockNvsFail("-st", 1000);
    pasa(700);
    ptAbreCandadoDescanso();
    ptTeclea("0427");
    CHECK(restActive() && pinPadOpen());
    CHECK_EQ((int)ptPinLen, 0);
    CHECK(toastMsg == T(S_NAME_FAIL));
    CHECK_EQ(gMockSfx, (int)SFX_DENY);
    toastMsg = nullptr;
    CHECK_EQ(redPide("GET", "/timer", { { "k", "0427" }, { "off", "1" } }).code, 200);
    pasa(200);
    CHECK(restActive() && toastMsg == T(S_NAME_FAIL));
    mockNvsFail(nullptr, 0);
    ptTeclea("0427");
    CHECK(!restActive() && !pinPadOpen());

    CHECK(playTimerStart(0, 5, millis(), rtcEpoch()));
    pasa(2000);
    CHECK(restActive());
    mockNvsFail("-st", 1);
    CHECK(pasaHasta(310000, [] { return playTimerPhase() == PT_OFF; }));
    CHECK_EQ(mockNvsFails(), 1);
    CHECK(mockNvsCopy()["ptimer"].count("st"));
    pasa(32000);
    CHECK(!mockNvsCopy()["ptimer"].count("st"));
  });
}

// 11. Doble toque en "parar": no la vuelve a empezar
TEST(descanso, doble_toque_en_parar) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(playPinPut("0427"));
    CHECK(playTimerStart(30, 30, millis(), rtcEpoch()));
    ptAbreCandadoAjustes();
    ptTeclea("0427");
    CHECK(ptParentOpen);
    const int x = PT_STOP2_X + PT_ACT2_W / 2, y = PT_ACT_Y + PT_ACT_H / 2;
    toca(x, y);
    toca(x, y);
    pasa(100);
    CHECK(ptParentOpen);
    CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
    pasa(700);
    toca(x, y);
    pasa(100);
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  });
}

// 12. El codigo de las estadisticas (lo ven los niños) no vale para los padres, ni al elegir ni al cambiar
TEST(descanso, el_codigo_de_las_estadisticas_no_vale) {
  Placa p;
  p.enciende([] {
    conCompa();
    char pasos[8];
    snprintf(pasos, sizeof(pasos), "%04u", phoneStepsCode());
    const char *otro = strcmp(pasos, "0427") ? "0427" : "0428";
    ptAbreCandadoAjustes();
    ptTeclea(pasos);
    CHECK_EQ((int)ptPinMode, (int)PIN_SET1);
    CHECK_EQ((int)ptPinMsg, (int)S_PT_OTHER);
    CHECK_EQ((int)ptPinLen, 0);
    CHECK(!playPinSet());
    ptTeclea(otro);
    ptTeclea(otro);
    CHECK(playPinSet() && ptParentOpen);
    toca(PT_CHG_X + PT_CHG_W / 2, PT_CHG_Y + PT_CHG_H / 2);
    pasa(650);
    ptTeclea(pasos);
    CHECK_EQ((int)ptPinMode, (int)PIN_CHG1);
    CHECK_EQ((int)ptPinMsg, (int)S_PT_OTHER);
    CHECK_EQ((int)playPinTry(otro, millis()), (int)PIN_OK);
  });
}

// 13. "jugar: ahora" se entendia al reves
TEST(descanso, el_valor_cero_dice_descansar_ya) {
  Placa p;
  p.enciende([] {
    conCompa();
    std::set<std::string> dicen;
    for (int l = 0; l < LANG_COUNT; l++) {
      setLang((Lang)l);
      applyLangFont();
      CHECK_MSG(textW(T(S_PT_NOW), 2) <= 174, std::string("no cabe: ") + T(S_PT_NOW));
      dicen.insert(T(S_PT_NOW));
    }
    CHECK_EQ((int)dicen.size(), (int)LANG_COUNT);
    CHECK(dicen.count("Rest now") && dicen.count("马上休息"));
  });
}

// 13b. Sin tarjeta tambien se ve al compañero dormido, con el dibujo de la flash (salia vacia: visto en la placa)
TEST(descanso, sin_tarjeta_se_ve_al_companero) {
  Placa p;
  p.enciende([] {
    conCompa(4);
    pet.markDirty();  // lo que pone SPEC no se guarda solo
    pet.flushSave();
  });
  p.conTarjeta = false;
  p.enciende([] {
    CHECK(!sdReady && !pmd.loaded);
    CHECK_EQ((int)pet.speciesId, 4);
    CHECK(playTimerStart(0, 5, millis(), rtcEpoch()));
    pasa(1500);
    CHECK(restActive());
    const uint16_t *fb = gfx->getFramebuffer();
    int n = 0;
    for (int y = 146; y < 242; y++) for (int x = CX - 48; x < CX + 48; x++) n += fb[y * LCD_WIDTH + x] != C565(0x10, 0x18, 0x28);
    CHECK_MSG(n > 2000, "puntos dibujados: " + std::to_string(n));
    if (const char *f = getenv("VE_PPM")) foto(f);
  });
}

// 14. El aviso se ve en todas las pantallas, y al irse no deja rastro
TEST(descanso, el_aviso_se_ve_en_todas_las_pantallas) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    jGranja(143);
    pet.flushSave();
    // el de verdad, de los 5 minutos, con la pokedex abierta
    galleryOpen = galleryDirty = true;
    galleryRegion = galleryPage = galleryDetail = 0;
    galleryGrid = false;
    CHECK(playTimerStart(6, 30, millis(), rtcEpoch()));
    pasa(1000);
    CHECK(pasaHasta(62000, [] { return toastMsg == T(S_PT_WARN5) && timeLeft(toastUntil); }));
    pasa(100);
    CHECK(ptAviso());
    CHECK(playTimerStop());
    galleryOpen = false;
    pasa(3000);

    auto mira = [](const char *cual, bool quieta) {
      wakeUI();
      pasa(500);
      CHECK_MSG(!ptAviso(), std::string("antes ya estaba: ") + cual);
      static uint16_t antes[PANEL_H][PANEL_W];
      memcpy(antes, gPanel.px, sizeof(antes));
      toast(T(S_PT_WARN5));
      pasa(100);
      CHECK_MSG(ptAviso(), std::string("no se ve en ") + cual);
      pasa(2700);
      CHECK_MSG(!ptAviso(), std::string("se queda en ") + cual);
      if (quieta) CHECK_MSG(!memcmp(antes, gPanel.px, sizeof(antes)), std::string("deja rastro en ") + cual);
    };
    void (*const abre[])() = { [] { openShop(0); }, openFarm, openSports, openGyms, openMapbook, openFun, openLink, openFriends, openHub,
                               [] { galleryOpen = galleryDirty = true; } };
    CHECK_EQ((int)(sizeof(abre) / sizeof(abre[0])), PAGE_COUNT);
    for (int i = 0; i < PAGE_COUNT; i++) {
      abre[i]();
      CHECK_EQ(pageOn(), i);
      mira(("la pagina " + std::to_string(i)).c_str(), false);
      if (i == 6) closeLink();
      shopOpen = farmOpen = chOpen = gymsOpen = mapbookOpen = funOpen = friendsOpen = hubOpen = galleryOpen = false;
    }
    // la pokedex por dentro, que no repinta sola
    galleryOpen = galleryDirty = true;
    mira("la portada", true);
    galleryGrid = galleryDirty = true;
    mira("la rejilla", true);
    galleryDetail = 25;
    mira("la ficha de la pokedex", false);
    galleryOpen = galleryGrid = false;
    galleryDetail = 0;
    galleryPmd.unload();
    // el torneo por dentro
    openSports();
    pasa(700);
    jCasillaPrueba(0);
    pasa(300);
    CHECK(chStage != CH_MENU);
    mira("la prueba", false);
    closeSports();
    hubOpen = false;

    cardOpen = true;
    for (cardPage = 0; cardPage < CARD_PAGES; cardPage++) mira(("la ficha " + std::to_string(cardPage)).c_str(), cardPage != 0);
    cardPage = 0;
    openKeyboard();
    CHECK(kbOpen);
    mira("el teclado", true);
    kbOpen = cardOpen = false;
    openClock();
    mira("los ajustes", false);
    statsOpen = true;
    mira("las estadisticas", false);
    clockOpen = statsOpen = false;
    ptOpenParent();
    mira("los padres", true);
    ptParentOpen = false;
    wifiPortalStart(false);
    mira("el portal", false);
    wifiPortalStop();
    mira("la principal", false);

    // en el reloj de espera, no
    pasa(POWER_DIM1_MS + 3000);
    CHECK(standbyClock(powerCtx(millis())));
    toast(T(S_PT_WARN5));
    pasa(1500);
    CHECK(standbyClock(powerCtx(millis())) && !ptAviso());
  });
}

// 15. Con un amigo: lo que esta a medias espera, y al cortar se le dice
TEST(descanso, espera_a_jugar_con_un_amigo_y_a_lo_que_falta_por_confirmar) {
  Placa a = am_amigas().a, b = am_amigas().b;
  auto vive = [] {
    const bool yo = !turnoDe();
    am_reune();
    if (yo) am_fila(FPM_PLAY);
    CHECK(am_espera(5000, [] { return fpStage == FP_PLAY; }));
    am_junto();
    CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
    pasa(3000);
    CHECK(fpStage == FP_PLAY && !restActive());
    CHECK(am_espera(30000, restActive));
    CHECK(!linkActive());
    CHECK_EQ((int)fpStage, (int)FP_MENU);
    CHECK(playTimerStop());
    restOnStopped();
    pasa(700);
    // un mensaje que aun no ha confirmado
    am_reune();
    if (yo) {
      pasa(1000);
      CHECK(!linkSending() && !playTimerBusy());
      perdidas(100);
      friendCancel(0);
      CHECK(linkSending() && playTimerBusy());
      perdidas(0);
      CHECK(am_espera(3000, [] { return !linkSending(); }));
      CHECK(!playTimerBusy());
      // sin nada a medias, con sus fotos abiertas: no queda la pagina a medias para otro dia
      am_fila(FPM_PHOTO);
      pasa(300);
      CHECK_EQ((int)fpStage, (int)FP_PHOTOS);
      CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
      pasa(1500);
      CHECK(restActive() && !linkActive() && !friendScreenOpen());
      CHECK_EQ((int)fpStage, (int)FP_MENU);
      am_junto();
    } else am_adios();
  };
  am_dos(a, vive, b, vive);
}

// el que reta al gimnasio elige equipo, o el que le ayuda espera: los dos cuentan como ocupados, y si se corta, nadie espera
TEST(descanso, gimnasio_en_pareja_espera_y_al_cortar_se_lo_dice) {
  for (int corta = 0; corta < 3; corta++) {  // 0: el que reta, eligiendo; 1: ya en el orden; 2: el que ayuda
    Placa a = am_amigas().a, b = am_amigas().b;
    am_dos(a, [=] {
      pet.energy = pet.joy = pet.fullness = 90;
      am_reune();
      am_fila(FPM_GYM);
      pasa(700);
      toca(CX - 80, GL_Y0 + GL_H / 2);
      pasa(700);
      toca(233, 323);
      CHECK(am_espera(20000, [] { return gyStage == GY_TEAM; }));
      if (corta == 1) {
        pasa(700);
        toca(FT_X0 + 40, FT_Y0 + 40);
        pasa(200);
        toca(233, 360);
        CHECK_EQ((int)gyStage, (int)GY_ORDER);
      }
      pasa(1000);
      CHECK(!linkSending() && playTimerBusy());
      am_junto();
      if (corta < 2) {
        restCloseEverything();  // a los 180 s
        CHECK(!gymsOpen && !linkActive() && !friendScreenOpen());
        CHECK_EQ((int)gyFriend, -1);
        am_junto();
      } else {
        pasa(1500);
        CHECK_EQ((int)gyStage, (int)GY_TEAM);  // ya tiene los datos del que ayuda: sigue sin el, como siempre
        am_desliza();
        CHECK_EQ((int)gyStage, (int)GY_DETAIL);
        am_junto();
        closeLink();
      }
    }, b, [=] {
      am_reune();
      CHECK(am_espera(20000, [] { return fpIn == FPI_GYM; }));
      pasa(700);
      am_si();
      CHECK(am_espera(5000, [] { return fpWaitHost >= 0; }));
      pasa(1000);
      CHECK(playTimerBusy());
      am_junto();
      if (corta == 2) {
        restCloseEverything();
        CHECK(!gyHelper && fpWaitHost < 0 && !linkActive());
        am_junto();
      } else {
        CHECK(am_espera(1500, [] { return toastMsg == T(S_FR_GONE); }));
        CHECK(fpWaitHost < 0);
        am_junto();
        gyHelper = true;  // la radio se cierra sola mientras ayudo: no queda como si siguiera
        closeLink();
        CHECK(!gyHelper);
      }
    });
  }
}

// invito a correr, o me invitan, y se corta sin contestar: el otro no se queda con la pregunta ni esperando
TEST(descanso, invitacion_a_correr_cortada) {
  for (int corta = 0; corta < 2; corta++) {
    Placa a = am_amigas().a, b = am_amigas().b;
    am_dos(a, [=] {
      pet.energy = pet.joy = pet.fullness = 90;
      am_reune();
      am_fila(FPM_RACE);
      pasa(700);
      am_carrera();
      CHECK_EQ((int)chStage, (int)CH_WAIT);
      am_junto();
      if (!corta) {
        restCloseEverything();
        CHECK(!chOpen && !linkActive());
        am_junto();
      } else {
        CHECK(am_espera(1500, [] { return chStage == CH_MENU; }));
        CHECK(toastMsg == T(S_LINK_SAID_NO));
        am_junto();
        closeSports();
        closeLink();
      }
    }, b, [=] {
      am_reune();
      CHECK(am_espera(20000, [] { return fpIn == FPI_RACE; }));
      am_junto();
      if (corta) {
        restCloseEverything();
        CHECK(fpIn == FPI_NONE && !linkActive());
        am_junto();
      } else {
        CHECK(am_espera(1500, [] { return fpIn == FPI_NONE; }));
        am_junto();
        closeLink();
      }
    });
  }
}

// 16. Lo pagado y sin acabar vuelve, una vez y guardado
TEST(descanso, la_piedra_y_la_cana_a_medias_devuelven_los_puntos) {
  Placa p;
  p.enciende([] {
    conCompa(74, 20);
    auto entra = [](int act) {
      openFun();
      pasa(700);
      toca(act % 2 ? CX + 88 : CX - 88, FL_Y0 + 62 + (act / 2) * (FL_H + 8));
      CHECK(fnStage == FN_PLAY && fnAct == act);
      pasa(700);
    };
    pet.points = 100;
    entra(FUN_MINE);
    toca(233, 380);
    contesta(true);
    CHECK(mnRock);
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_MINE]);
    toca(MN_X, MN_Y);
    CHECK_EQ((int)mnHits, 1);
    ptDescansa();
    CHECK(!funOpen);
    CHECK_EQ((int)pet.points, 100);
    restCloseEverything();
    CHECK_EQ((int)pet.points, 100);
    CHECK(playTimerStop());
    restOnStopped();
    pasa(700);

    // con el premio ya dado, no
    entra(FUN_MINE);
    toca(233, 380);
    contesta(true);
    for (int i = 0; i < MN_HITS; i++) toca(MN_X, MN_Y);
    CHECK_EQ((int)fnStage, (int)FN_LOOT);
    restCloseEverything();
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_MINE]);
    pasa(700);

    // de practica no se pago
    funPractice(FUN_MINE);
    pasa(700);
    toca(233, 380);
    contesta(true);
    CHECK(mnRock);
    restCloseEverything();
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_MINE]);
    pasa(700);

    consola("SPEC 7");
    pasaHasta(20000, [] { return !hatchOn(); });
    pet.points = 100;
    pet.flushSave();
    entra(FUN_FISH);
    toca(233, FS_BTN + 20);
    contesta(true);
    CHECK_EQ((int)fsStage, (int)FS_WAIT);
    CHECK_EQ((int)pet.points, 100 - FUN_COST[FUN_FISH]);
    pet.flushSave();  // el gasto ya esta en la NVS
    restCloseEverything();
    CHECK_EQ((int)pet.points, 100);
  });  // y se apaga ya
  p.enciende([] { CHECK_EQ((int)pet.points, 100); });
}

TEST(descanso, el_gimnasio_y_la_liga_a_medias_devuelven_el_intento) {
  Placa p;
  p.enciende([] {
    conCompa(25, 40);
    jGranja(143);
    jGranja(130);
    pet.flushSave();
    openGyms();
    pasa(700);
    jAlOrden(0);
    restCloseEverything();  // sin empezar no habia intento que devolver
    CHECK(!pet.gymTriedToday(0, 0));
    sisDespeja();
    openGyms();
    pasa(700);
    jAlOrden(0);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    CHECK(pet.gymTriedToday(0, 0) && chOpen);
    ptDescansa();
    CHECK(!gymsOpen && !chOpen);
    CHECK(!pet.gymTriedToday(0, 0));
    CHECK(playTimerStop());
    restOnStopped();
    pasa(700);
  });
  p.enciende([] {
    CHECK(!pet.gymTriedToday(0, 0));
    // ganado: el intento y la medalla se quedan
    sisDespeja();
    pet.energy = pet.joy = pet.fullness = 90;
    openGyms();
    pasa(700);
    jAlOrden(0);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    jSerie([](int) { return true; });
    CHECK_EQ((int)gyStage, (int)GY_END);
    CHECK(pet.hasBadge(0, 0));
    restCloseEverything();
    CHECK(pet.gymTriedToday(0, 0) && pet.hasBadge(0, 0));
    pasa(700);

    // de practica: el intento de verdad de hoy no se toca
    for (int k = 1; k < 8; k++) {
      uint8_t premio = 0;
      pet.winGym(0, k, premio);
    }
    CHECK(pet.startLeague(0));
    gymsPractice(0, 8);
    pasa(700);
    CHECK_EQ((int)gyStage, (int)GY_DETAIL);
    toca(233, 320);
    CHECK_EQ((int)gyStage, (int)GY_TEAM);
    pasa(300);
    toca(FT_X0 + 40, FT_Y0 + 40);
    toca(FT_X0 + FT_CELL + 40, FT_Y0 + 40);
    toca(233, 361);
    pasa(700);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    CHECK(chOpen);
    restCloseEverything();
    CHECK(pet.leagueTriedToday(0));
    pasa(700);

    // la liga, entre un rival y el siguiente
    horaSalta(86400);
    mockAdvanceMillis(31000);
    pasa(500);
    sisDespeja();
    pet.energy = pet.joy = pet.fullness = 90;
    CHECK(!pet.leagueTriedToday(0));
    openGyms();
    pasa(700);
    jAlOrden(8);
    toca(233, OR_Y0 + 3 * OR_H + 25);
    CHECK(pet.leagueTriedToday(0));
    for (int r = 0; r < 5 && chOpen; r++) {
      pasa(700);
      toca(233, 233);
      jDecide(true);
      jCorre();
      pasa(1700);
      toca(233, 233);
      pasa(200);
    }
    CHECK(!chOpen && gyStage == GY_ORDER && lgMember > 0);
    pet.flushSave();  // el intento ya esta en la NVS
    restCloseEverything();
    CHECK(!pet.leagueTriedToday(0));
  });  // y se apaga ya
  p.enciende([] { CHECK(!pet.leagueTriedToday(0)); });
}

// 17. Ya estaba malo: descansando va como uno sano. Cuidandose solo sin descanso, lo de siempre
TEST(descanso, malo_no_empeora_descansando) {
  for (int malo = 0; malo < 2; malo++) {
    Placa p;
    p.enciende([malo] {
      conCompa(25, 20);
      gPmu.usb = false;
      pet.bond = 50;
      pet.careMistakes = 0;
      pet.bag[ITEM_MEDICINE] = 0;
      CHECK(playTimerStart(0, 300, millis(), rtcEpoch()));
      pasa(2000);
      CHECK(restActive());
      pet.sick = malo;
      for (int i = 0; i < 145; i++) pasa(120000), toca(233, 233);  // encendida: sin siesta
      CHECK(restActive());
      CHECK(pet.sick == !!malo);
      CHECK_EQ((int)pet.careMistakes, 0);
      if (!malo) apunta(0) = pet.fullness, apunta(1) = pet.joy, apunta(2) = pet.bond;
      else {
        CHECK_EQ((uint32_t)pet.fullness, apunta(0));
        CHECK_EQ((uint32_t)pet.joy, apunta(1));
        CHECK_EQ((uint32_t)pet.bond, apunta(2));
      }
    });
  }
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    pet.careMistakes = 0;
    pet.bag[ITEM_MEDICINE] = 0;
    pet.sick = true;
    pet.setGuardian(true);
    for (int i = 0; i < 5 * 60; i++) pet.update(millis() + (i + 1) * PET_TICK_MS);
    CHECK(pet.careMistakes > 0);
  });
}

// 18. El dedo ya estaba arrastrando al compañero, o quedo una pagina abierta debajo: nada le hace caso
TEST(descanso, empieza_a_mitad_de_un_arrastre) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    beh.mode = 0;
    const int x0 = (int)beh.x, y0 = (int)beh.y - 20;
    dedo(x0, y0);
    pasa(350);
    for (int i = 1; i <= 15; i++) dedo(x0 + i * 3, y0), vuelta();
    CHECK(dragOn);
    CHECK(playTimerStart(0, 30, millis(), rtcEpoch()));
    pasa(1500);
    CHECK(restActive());
    const int destino = x0 > 233 ? 100 : 366;
    for (int i = 0; i < 20; i++) dedo(destino, y0), vuelta();
    CHECK((int)beh.targetX != destino);
    levanta();
    pasa(200);
    CHECK(!dragOn && restActive() && !actionUntil && !hubOpen && !galleryOpen);
    // lo primero que toca al acabar va bien
    CHECK(playTimerStop());
    restOnStopped();
    sisDespeja();
    desliza(400, 233, 60, 233);
    CHECK(hubOpen);
  });
}

TEST(descanso, una_pagina_abierta_debajo_no_se_mueve) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    ptDescansa();
    pasa(700);
    galleryOpen = galleryGrid = true;
    galleryRegion = galleryPage = galleryDetail = 0;
    desliza(233, 360, 233, 100);
    pasa(200);
    CHECK_EQ((int)galleryPage, 0);
    desliza(100, 233, 360, 233);
    pasa(200);
    toca(233, 233);
    pasa(200);
    CHECK(galleryOpen && galleryGrid && !galleryDetail && restActive());
  });
}

// perder y esperar al descanso con el resultado en pantalla no devuelve el intento; ganar asi, si da la medalla
TEST(descanso, el_reto_ya_decidido_cuenta) {
  for (int gana = 0; gana < 2; gana++) {
    Placa p;
    p.enciende([gana] {
      conCompa(25, 40);
      jGranja(143);
      jGranja(130);
      pet.flushSave();
      openGyms();
      pasa(700);
      jAlOrden(0);
      toca(233, OR_Y0 + 3 * OR_H + 25);
      pasa(700);
      for (int r = 0; r < 2; r++) {
        CHECK_EQ((int)chStage, (int)CH_READY);
        pasa(200);
        toca(233, 233);
        jDecide(gana);
        jCorre();
        pasa(1700);
        if (!r) toca(233, 233), pasa(200);
      }
      CHECK(chOpen && chStage == CH_DONE && gyStage == GY_ORDER);  // decidido, y nadie toca
      ptDescansa();
      CHECK(!gymsOpen && !chOpen);
      CHECK(pet.gymTriedToday(0, 0));
      CHECK_EQ(pet.hasBadge(0, 0), (bool)gana);
    });
    p.enciende([gana] {
      CHECK(pet.gymTriedToday(0, 0));
      CHECK_EQ(pet.hasBadge(0, 0), (bool)gana);
    });
  }
}

// la pantalla de "sincronizando" se dibuja por su cuenta: la quieta que tapo vuelve a salir
TEST(descanso, tras_sincronizar_se_repinta_la_que_habia) {
  Placa p;
  p.enciende([] {
    conCompa();
    galleryOpen = galleryDirty = true;
    pasa(700);
    CHECK(galleryOpen && !galleryDirty);
    screenKeyValid = true;  // como tras una pantalla quieta (los ajustes)
    runChessSync(false);
    CHECK(galleryDirty && !screenKeyValid);
    CHECK(farmDirty && shopDirty && mapbookDirty);
  });
}

TEST(descanso, el_cartel_de_la_victoria_no_vuelve) {
  Placa p;
  p.enciende([] {
    conCompa();
    fpGymWon = true;
    fpMsgUntil = millis() + 20000;
    CHECK(friendOverlay());
    friendLinkClosed();
    CHECK(!friendOverlay());
  });
}
