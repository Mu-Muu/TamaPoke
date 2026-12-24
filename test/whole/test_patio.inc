// El patio: los dos de casa, los huevos, lo que se pinta y que nada se salga del cristal

// uno mas en la granja, con lo del compañero
static void mete(int dex) {
  PetRec r;
  pet.exportRec(r);
  r.speciesId = dex;
  r.bornEpoch = r.farmEpoch = pet.lastSeenEpoch - dex * 100;
  farmPut(pet, r);
}
// compañero, alguien en la granja y el patio a la vista con los dos dentro
static void conDos(int yo, int el) {
  conCompa(yo, 30);
  mete(el);
  yardView = true;
  pet.giftSeen();  // la tarjeta de los huevos de la actualizacion
  pasa(3000);
  eggsCancel();
  consola("VISIT");
  CHECK(pasaHasta(60000, [] { return yf.dex && yf.phase == YR_STAY; }));
  pasa(1000);
}
static void reparte() { pet.energy = pet.joy = pet.fullness = pet.hygiene = 90; pet.sick = false; }
static bool enSuSitio(float x, float y) {
  float cx = x, cy = y;
  yardClamp(cx, cy);
  return fabsf(cx - x) + fabsf(cy - y) < 30;
}
// el patio, como si nada: la escena no sigue, el de la granja sigue (puede estar apartado en una esquina)
static void patioNormal(const char *que, int s) {
  pasaHasta(60000, [] { return !yf.dex || yf.phase == YR_STAY; });
  const bool ok = !duosOn() && enSuSitio(beh.x, beh.y) && (!yf.dex || (yf.phase == YR_STAY && hypotf(yf.x - 233, yf.y - 233) < 200));
  if (!ok) testFail(que, s, "el patio no ha vuelto a la normalidad");
}

// cada escena y cada paso, de principio a fin: los dos la hacen (se mueven), acaba sola y sin contar para nada (DUO)
TEST(patio, cada_escena_entera_por_la_consola) {
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    du.next = millis() + 100000000;
    const uint8_t puntos = relPoints(rel, du.me, du.he);
    const auto antes = mockNvsCopy()["tamapoke"];
    for (int s = 0; s < DS_COUNT; s++) {
      const int paso = s % 4;
      reparte();
      consola("DUO " + std::to_string(s) + " " + std::to_string(paso));
      pasa(1500);
      if (!duosOn()) { testFail("escena", s, "DUO no la deja en marcha"); continue; }  // ni la corta el mismo bucle
      const uint32_t t0 = millis();
      int cambios = 0;
      static uint16_t foto0[PANEL_H][PANEL_W];
      memcpy(foto0, gPanel.px, sizeof(foto0));
      for (; duosOn() && millis() - t0 < 60000; pasa(500)) cambios += memcmp(foto0, gPanel.px, sizeof(foto0)) != 0;
      CHECK(cambios > 0);
      patioNormal("entera", s);
      du.next = millis() + 100000000;
    }
    CHECK_EQ((int)relPoints(rel, du.me, du.he), (int)puntos);
    for (const char *k : { "duogard", "duoman", "duoonce", "duowed" }) CHECK(mockNvsCopy()["tamapoke"][k] == (antes.count(k) ? antes.at(k) : std::vector<uint8_t>()));
  });
}

// lo que le puede pasar a media escena, y como se vuelve de ello
static void corta(int k) {
  switch (k) {
    case 0: toca((int)beh.x, (int)beh.y - 30); break;                            // lo acarician
    case 1: if (yf.dex) toca((int)yf.x, (int)yf.y - 30); break;                  // al otro
    case 2: botonPwr(); pasa(3000); botonPwr(); break;                           // pantalla apagada
    case 3: desliza(400, 233, 60, 233); pasa(1500); desliza(60, 233, 400, 233); break;  // otra pagina y vuelta
    case 4: consola("FARM"); pasa(2000); consola("FARM"); break;                 // la granja
    case 5: consola("LIGHT"); pasa(3000); consola("LIGHT"); break;               // a dormir
    case 6: consola("SICK"); pasa(2000); consola("SICK"); break;                 // se pone malo
    case 7: gravedad(0, 0, -FACE_UP_SIGN); pasa(3000); gravedad(0, 0, FACE_UP_SIGN); break;  // boca abajo
    case 8: toca(233, 233); break;
    default: consola("SHOP"); pasa(1500); consola("SHOP"); break;
  }
}
static void alPrincipal() {  // cierra lo que haya quedado abierto y enciende
  consola("WAKE");
  cardOpen = galleryOpen = farmOpen = shopOpen = hubOpen = clockOpen = funOpen = mapbookOpen = linkOpen = friendsOpen = chOpen = gymsOpen = false;
  feedMenuUntil = actionUntil = confirmUntil = 0;
  choiceKind = 0;
  pasa(500);
}

// escenas de verdad (las que cuentan), cortadas a medias de cualquier manera: el patio vuelve a lo suyo
TEST(patio, escenas_cortadas_a_medias) {
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    Dado d(7);
    for (int i = 0; i < DS_COUNT; i++) {
      alPrincipal();
      reparte();
      if (pet.sleeping) pet.toggleLight();
      yardView = true;
      if (!yf.dex || yf.phase != YR_STAY) { consola("VISIT"); pasaHasta(60000, [] { return yf.dex && yf.phase == YR_STAY; }); }
      if (du.mode != DU_FREE) duEnd(millis(), false);
      const int s = i;
      duStart(s, d(4), false);
      pasa(d(9000));
      du.next = millis() + 100000000;
      const int k = d(10);
      corta(k);
      alPrincipal();
      du.next = millis() + 100000000;
      du.hello = false;
      du.mini = millis() + 100000000;
      if (!pasaHasta(90000, [] { return !duosOn(); })) testFail("cortada", s * 100 + k, "la escena no acaba");
      pasa(1000);
      patioNormal("cortada", s * 100 + k);
      CHECK(!rel.quarrelA || du.mode != DU_FREE || millis() - rel.quarrelMs < DU_PEACE_MAX_MS);
    }
    // y el compañero aun responde
    alPrincipal();
    reparte();
    du.next = millis() + 100000000;
    pasa(8000);
    toca((int)beh.x, (int)beh.y - 30);
    CHECK(timeLeft(reactUntil) || timeLeft(yardInfoUntil));
  });
}

// la orden DUO entra a media vuelta: aunque todavia tengan que acercarse, la escena no se corta nada mas empezar
TEST(patio, la_escena_pedida_no_se_corta_al_empezar) {
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    du.next = millis() + 100000000;
    gMockSerialLineMs = 5;
    for (int s = 0; s < DS_COUNT; s += 10) {
      reparte();
      beh.x = 150;
      yf.x = 320;
      consola("DUO " + std::to_string(s));
      pasa(300);
      if (!duosOn()) testFail("escena", s, "cortada en la misma vuelta");
      for (uint32_t t0 = millis(); duosOn() && millis() - t0 < 60000;) pasa(500);
      patioNormal("pedida", s);
      du.next = millis() + 100000000;
    }
  });
}

// ---- los huevos ----

static int bolsaHuevos() {
  int n = 0;
  for (int k = 0; k < EGG_KINDS; k++) n += pet.bag[eggItem(k)];
  for (int r = 0; r < 16; r++) n += pet.regionEggs >> r & 1;
  return n;
}
static int enNido() { return pet.nest[0].ready != 0 ? 1 + (pet.nest[1].ready != 0) + (pet.nest[2].ready != 0) : (pet.nest[1].ready != 0) + (pet.nest[2].ready != 0); }
static int diasNido() { return pet.eggDaysLeft(0) + pet.eggDaysLeft(1) + pet.eggDaysLeft(2); }
static void quietoElPatio() {
  alPrincipal();
  reparte();
  yardView = true;
  du.next = millis() + 100000000;
}
static void conHuevos() {
  conCompa(25, 30);
  yardView = true;
  pet.giftSeen();
  pasa(3000);
  eggsCancel();
  alPrincipal();
  pasa(5000);  // el huevo de hoy, ya dado
  eggsCancel();
  for (int k = 0; k < EGG_KINDS; k++) pet.bag[eggItem(k)] = 3;
  pet.bag[ITEM_POTION_HATCH] = 20;
  pet.regionEggs = 3;
  pet.flushSave();
}
static void tocaHuevo(int i) {
  const EggSpot *e = eggSpots();
  toca(2 * e[i].x, 2 * e[i].b - 2 * EGG_CY);
}
static void siONo(bool si, int abajo = 0) { pasa(700); toca(si ? 169 : 325, 278 + abajo); }

// poner, pocion, esperar dias y abrir al azar: los huevos salen de la cuenta solo naciendo, y sobreviven a apagar
TEST(patio, huevos_al_azar_la_cuenta_siempre_sale) {
  Placa p;
  p.enciende([] {
    conHuevos();
    Dado d(11);
    const int habia = bolsaHuevos(), antes = pet.raisedCount, granja = farmCount();
    int hallados = 0, abiertos = 0, pociones = 0;
    for (int paso = 0; paso < 55; paso++) {
      quietoElPatio();
      const int q = d(7), nac = pet.raisedCount;
      if (q < 2) {
        const bool lleno = enNido() == NEST_MAX;
        eggAskLay(d(EGG_KINDS + 1));
        CHECK(!lleno || !eggsAsking());  // lleno: ni pregunta
        if (eggsAsking()) siONo(d(4) != 0, 40);
        pasa(1000);
      } else if (q == 2) {
        const int quedan = pet.bag[ITEM_POTION_HATCH], dias = diasNido();
        eggAskPotion();
        if (eggsAsking()) {
          const int n = enNido();
          pasa(700);
          toca(233 - (n - 1) * 52 + d(n) * 104, 230);
        }
        CHECK_EQ(quedan - (int)pet.bag[ITEM_POTION_HATCH], dias - diasNido());  // cada pocion quita un dia justo
        pociones += quedan - pet.bag[ITEM_POTION_HATCH];
      } else if (q == 3) {
        const int comunes = pet.bag[ITEM_EGG_COMMON];
        horaSalta(86400);
        quietoElPatio();
        CHECK(pasaHasta(180000, [] { return eggsAsking(); }));  // la tarjeta del dia (espera a que acabe la escena que haya)
        CHECK_EQ((int)pet.bag[ITEM_EGG_COMMON], comunes + 1);
        hallados++;
        pasa(700);
        toca(233, 180);
        CHECK(!eggsAsking());
      } else if (enNido()) {
        int i = d(NEST_MAX);
        while (!pet.nest[i].ready) i = (i + 1) % NEST_MAX;
        const bool listo = pet.eggReady(i);
        const bool duerme = d(5) == 0;
        if (duerme) pet.toggleLight();
        tocaHuevo(i);
        for (int k = 0; k < 2 && eggsAsking(); k++) siONo(d(5) != 0);
        CHECK(listo || !hatchOn());  // antes de tiempo no nace
        if (hatchOn()) {
          pasa(1400);
          if (d(2)) { toca(233, 233); pasa(900); toca(233, 233); }
          CHECK(pasaHasta(30000, [] { return !hatchOn(); }));
        }
      }
      abiertos += pet.raisedCount - nac;
      CHECK_EQ(bolsaHuevos() + enNido() + (pet.raisedCount - antes), habia + hallados);
      if (!testFailures().empty()) break;
    }
    CHECK(abiertos >= 4);
    CHECK(pociones >= 2);
    CHECK(hallados >= 4);
    CHECK(farmCount() >= granja + 1);
    CHECK_EQ(pet.raisedCount - antes, abiertos);
    apunta(0) = bolsaHuevos();
    apunta(1) = enNido();
    apunta(2) = pet.raisedCount;
    apunta(3) = farmCount();
    pet.flushSave();
  });
  p.enciende([] {
    CHECK_EQ(bolsaHuevos(), (int)apunta(0));
    CHECK_EQ(enNido(), (int)apunta(1));
    CHECK_EQ((int)pet.raisedCount, (int)apunta(2));
    CHECK_EQ(farmCount(), (int)apunta(3));
  });
}

// un corte de luz en cualquier escritura al poner, echar la pocion o abrir: nunca falta un huevo ni nadie
TEST(patio, corte_de_luz_con_los_huevos) {
  Placa base;
  base.enciende([] {
    conHuevos();
    eggAskLay(EGG_COMMON);
    siONo(true, 40);
    pasa(1000);
    horaSalta(86400);
    pasa(40000);  // ya dado el huevo de mañana
    eggsCancel();
    pet.flushSave();
    apunta(0) = bolsaHuevos() + enNido();
    apunta(1) = pet.raisedCount;
    apunta(2) = farmCount();
    apunta(3) = pet.bag[ITEM_POTION_HATCH] + diasNido();
  });
  int cortes = 0;
  for (int n = 1; n < 60; n += 2) {
    Placa p = base;
    apunta(5) = n;
    const Fin f = p.enciendeYMira([] {
      quietoElPatio();
      CHECK(pet.eggReady(0));
      mockNvsCutAt(apunta(5));
      eggAskLay(EGG_RARE);
      siONo(true, 40);
      pasa(700);
      eggAskPotion();
      pasa(700);
      toca(233 + 52, 230);
      pasa(3000);
      quietoElPatio();
      tocaHuevo(0);
      for (int k = 0; k < 2 && eggsAsking(); k++) siONo(true);
      CHECK(pasaHasta(30000, [] { return !hatchOn(); }));
      pet.flushSave();
      mockNvsCutAt(0);
    });
    cortes += f == F_CORTE;
    p.enciende([] {
      const int hay = bolsaHuevos() + enNido() + (pet.raisedCount - (int)apunta(1));
      const int antes = (int)apunta(0);
      CHECK(hay >= antes);
      CHECK(hay <= antes + 1);
      // sigue el compañero, o (cortado a mitad del cambio) queda el hueco y el de antes esta en la granja
      CHECK((!pet.isEgg() && pet.speciesId > 0) || (pet.vacant && farmCount() > (int)apunta(2)));
      CHECK(farmCount() >= (int)apunta(2) + (pet.raisedCount > (int)apunta(1)));
    });
    if (f != F_CORTE || !testFailures().empty()) break;
  }
  CHECK(cortes > 5);
}

// ---- el texto, dentro del cristal ----

// cada letra que se pinta: ninguna de sus esquinas puede caer fuera del circulo
static std::set<std::string> gFuera;
static std::string gPagina;
static long gLetras = 0;
struct Espia : FastCanvas {
  Espia() : FastCanvas(LCD_WIDTH, LCD_HEIGHT, panel, LCD_CS) {}
  size_t write(uint8_t c) override {
    const int16_t x0 = getCursorX(), y = getCursorY();
    const size_t n = FastCanvas::write(c);
    const int x1 = getCursorX() - gTextSize;  // la columna de separacion no pinta
    if (c == ' ' || c == '\n' || getCursorY() != y || x1 <= x0) return n;
    const int arriba = gFontAscent ? y - gFontAscent * gTextSize : y;
    const int abajo = gFontAscent ? y : y + 7 * gTextSize;
    gLetras++;
    for (int px : { (int)x0, x1 - 1 })
      for (int py : { arriba + 1, abajo - 1 })
        if (hypotf(px - 233, py - 233) > 235) {
          gFuera.insert(gPagina + " (" + std::to_string(x0) + "," + std::to_string(arriba) + " t" + std::to_string(gTextSize) + ")");
          return n;
        }
    return n;
  }
};
static void espia() {
  auto *e = new Espia();
  e->begin(80000000);
  gfx = e;
  applyLangFont();
}
static void cierraTodo() {
  cardOpen = galleryOpen = farmOpen = shopOpen = hubOpen = clockOpen = funOpen = mapbookOpen = linkOpen = friendsOpen = chOpen = gymsOpen = kbOpen = statsOpen = false;
  feedMenuUntil = actionUntil = confirmUntil = toastUntil = bubbleUntil = 0;
  choiceKind = 0;
  eggsCancel();
}
static const struct { const char *nombre; void (*abre)(); } PAGINAS[] = {
  { "patio", [] { yardView = true; } },
  { "paisaje", [] { yardView = false; } },
  { "comida", [] { feedMenuUntil = millis() + 4000; } },
  { "ficha0", [] { consola("CARD 0"); } },
  { "ficha1", [] { consola("CARD 1"); } },
  { "ficha2", [] { consola("CARD 2"); } },
  { "ficha3", [] { consola("CARD 3"); } },
  { "ficha4", [] { consola("CARD 4"); } },
  { "pokedex", [] { consola("GAL"); } },
  { "tienda0", [] { openShop(0); } },
  { "tienda1", [] { openShop(1); } },
  { "tienda2", [] { openShop(2); } },
  { "tienda3", [] { openShop(3); } },
  { "ajustes", [] { openClock(); } },
  { "granja", [] { openFarm(); } },
  { "album", [] { consola("ALBUM"); } },
  { "jugar", [] { openHub(); } },
  { "ocio", [] { openFun(); } },
  { "gimnasios", [] { openGyms(); } },
  { "deportes", [] { openSports(); } },
  { "vernos", [] { openLink(); } },
  { "amigos", [] { openFriends(); } },
  { "mapas", [] { openMapbook(); } },
  { "apodo", [] { openKeyboard(); } },
  { "huevo?", [] { eggAskLay(EGG_LEGEND); } },
  { "pocion?", [] { eggAskPotion(); } },
  { "evoluciona?", [] { choiceKind = 1; } },
  { "despedida?", [] { choiceKind = 2; } },
  { "liberar?", [] { confirmUntil = millis() + 4000; } },
};

// en los 11 idiomas, ninguna pagina escribe fuera de la pantalla redonda
TEST(patio, texto_dentro_del_cristal) {
  Placa p;
  p.enciende([] {
    conHuevos();
    mete(6);
    pet.points = 99999;
    pet.streak = pet.bestStreak = 999;
    eggAskLay(EGG_RARE);
    siONo(true, 40);
    pasa(1000);
    espia();
    for (int l = 0; l <= 10; l++) {
      consola("LANG " + std::to_string(l));
      for (const auto &pg : PAGINAS) {
        cierraTodo();
        reparte();
        gPagina = "idioma " + std::to_string(l) + " " + pg.nombre;
        const long habia = gLetras;
        pg.abre();
        pasa(600);
        if (l == 0 && strcmp(pg.nombre, "patio") && strcmp(pg.nombre, "paisaje") && gLetras == habia) testFail("sin texto", 0, pg.nombre);
      }
    }
    CHECK(gLetras > 3000);
    for (const auto &f : gFuera) testFail("fuera", 0, f);
  });
}

TEST(patio, la_suerte_del_ocio_cabe_en_todos_los_idiomas) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    espia();
    for (int l = 0; l < LANG_COUNT; l++) {
      consola("LANG " + std::to_string(l));
      for (int suerte : { LUCK_NONE, LUCK_PLAYED, LUCK_WON }) {
        pet.chessDay = suerte == LUCK_NONE ? 0 : pet.dayNow();
        pet.chessWinDay = suerte == LUCK_WON ? pet.dayNow() : 0;
        CHECK_EQ((int)pet.chessLuck(), suerte);
        openFun();
        pasa(300);
        funOpen = false;
      }
    }
    for (const auto &f : gFuera) testFail("fuera", 0, f);
  });
}

// ---- el cielo, las fiestas y los finales ----

// un fotograma sin que pase el tiempo: dos iguales salen iguales, y lo que cambie es por lo que se ha cambiado
static std::vector<uint16_t> fotograma() {
  screenKeyValid = false;
  render();
  const uint16_t *fb = gfx->getFramebuffer();
  return std::vector<uint16_t>(fb, fb + LCD_WIDTH * LCD_HEIGHT);
}
static long distintos(const std::vector<uint16_t> &a, const std::vector<uint16_t> &b) {
  long n = 0;
  for (size_t i = 0; i < a.size(); i++) n += a[i] != b[i];
  return n;
}
static long luz(const std::vector<uint16_t> &a) {
  long n = 0;
  for (uint16_t p : a) n += (p >> 11) * 2 + (p >> 5 & 63) + (p & 31) * 2;
  return n;
}
static void cielo(int fiesta, int estacion, int fase, int tiempo) {
  consola("HOLI " + std::to_string(fiesta));
  consola("SEASON " + std::to_string(estacion));
  consola("PHASE " + std::to_string(fase));
  consola("WXSET " + std::to_string(tiempo));
}

// cada fiesta, estacion, hora del dia y tiempo se nota, en el patio y en el paisaje
TEST(patio, cada_fiesta_estacion_y_tiempo_se_ve) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    pet.giftSeen();
    pasa(3000);
    cierraTodo();
    for (int patio = 0; patio < 2; patio++) {
      yardView = patio;
      du.next = millis() + 100000000;
      cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
      pasa(1000);
      const auto base = fotograma();
      CHECK_EQ(distintos(base, fotograma()), 0L);
      for (int h = HOL_NONE + 1; h < HOL_COUNT; h++) {
        cielo(h, SEASON_SUMMER, PH_DAY, WX_CLEAR);
        pasa(400);
        const auto con = fotograma();
        cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
        if (!(distintos(con, fotograma()) > 40)) testFail(patio ? "fiesta en el patio" : "fiesta en el paisaje", h, "no se nota");
      }
      for (int e = 0; e < 4; e++) {
        cielo(HOL_NONE, e, PH_DAY, WX_CLEAR);
        const auto con = fotograma();
        cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
        if (e != SEASON_SUMMER && !(distintos(con, fotograma()) > 40)) testFail("estacion", e, "no se nota");
      }
      cielo(HOL_NONE, SEASON_SUMMER, PH_NIGHT, WX_CLEAR);
      const auto noche = fotograma();
      cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
      CHECK(luz(noche) < luz(fotograma()) * 8 / 10);
      cielo(HOL_NONE, SEASON_SUMMER, PH_TWILIGHT, WX_CLEAR);
      const auto tarde = fotograma();
      cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
      CHECK(distintos(tarde, fotograma()) > 1000);
      for (int w = WX_CLEAR + 1; w <= WX_STORM; w++)
        for (int fase : { PH_DAY, PH_NIGHT }) {
          cielo(HOL_NONE, SEASON_SUMMER, fase, w);
          pasa(1000);
          const auto con = fotograma();
          cielo(HOL_NONE, SEASON_SUMMER, fase, WX_CLEAR);
          if (!(distintos(con, fotograma()) > 40)) testFail("tiempo", w * 10 + fase, "no se nota");
        }
    }
    // y todo revuelto, andando, sin que nada se rompa
    Dado d(3);
    for (int i = 0; i < 25; i++) {
      yardView = d(2);
      reparte();
      cielo(d(HOL_COUNT), d(4), d(3), d(WX_STORM + 1));
      if (d(4) == 0) pet.sick = true;
      pasa(600 + d(1500));
    }
  });
}

// enfermo se ve la pildora; con la luz apagada, a oscuras; enchufado y sin tocar, el reloj de espera
TEST(patio, enfermo_dormido_y_reloj_de_espera) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    pet.giftSeen();
    pasa(3000);
    cierraTodo();
    yardView = false;
    cielo(HOL_NONE, SEASON_SUMMER, PH_DAY, WX_CLEAR);
    du.next = millis() + 100000000;
    pasa(1000);
    const auto sano = fotograma();
    pet.sick = true;
    CHECK(distintos(sano, fotograma()) > 200);
    pet.sick = false;
    pet.toggleLight();
    CHECK(luz(fotograma()) < luz(sano) * 8 / 10);
    pet.toggleLight();
    const long claro = luz(fotograma());
    pasa(200000);
    CHECK(standbyClock(powerCtx(millis())));
    CHECK(luz(fotograma()) < claro / 3);
    toca(233, 233);
    pasa(2000);
    CHECK(!standbyClock(powerCtx(millis())));
  });
}

// la tarjeta del huevo de hoy, ya contestada
static void sinTarjetas() {
  pet.giftSeen();
  pasa(32000);
  cierraTodo();
  pasa(500);
  reparte();
}

// evolucionar o quedarse; despedirse (se va a la granja); escaparse (no deja a nadie)
TEST(patio, evolucion_despedida_y_escapada) {
  Placa p;
  p.enciende([] {
    conCompa(4, 30);
    sinTarjetas();
    pet.ageMinutes = EVO1_AGE_MIN;
    pasa(1000);
    CHECK(pet.wantEvolveButton());
    const int evoY = EVO_BTN_Y + 20;
    toca(233, evoY);
    CHECK_EQ((int)choiceKind, 1);
    pasa(700);
    toca(233, 294);  // que se quede como esta
    pasa(1000);
    CHECK_EQ((int)pet.speciesId, 4);
    CHECK(!pet.wantEvolveButton() && !choiceKind);
    consola("LVL 40");
    sinTarjetas();
    CHECK(pet.wantEvolveButton());
    toca(233, evoY);
    CHECK_EQ((int)choiceKind, 1);
    pasa(700);
    toca(233, 232);
    pasa(8000);
    CHECK_EQ((int)pet.speciesId, 5);
    CHECK(pet.isRegistered(5));
  });
  p.enciende([] {
    CHECK_EQ((int)pet.speciesId, 5);
    consola("SPEC 6");
    sinTarjetas();
    reparte();
    pet.ageMinutes = FAREWELL_AGE_MIN;
    pasa(1000);
    CHECK(pet.wantFarewellButton());
    toca(233, FAR_BTN_Y + 20);
    CHECK_EQ((int)choiceKind, 2);
    pasa(700);
    toca(233, 232);
    pasa(2000);
    CHECK(pasaHasta(60000, [] { return pet.vacant && mainScreenFree(); }));
    CHECK(pet.inFarm(6));
    pasa(3000);
  });
  p.enciende([] {
    CHECK(pet.vacant && pet.inFarm(6));
  });
  Placa q;
  q.enciende([] {
    conCompa(25, 20);
    sinTarjetas();
    const int granja = farmCount();
    pet.dbgRunawayReady();
    pasa(1000);
    CHECK(pet.canRunawayNow());
    toca(233, FAR_BTN_Y + 20);
    pasa(1000);
    CHECK(pet.ceremony == CER_RUNAWAY);
    CHECK(pasaHasta(60000, [] { return pet.ceremony == CER_NONE; }));
    CHECK(pet.speciesId != 25);
    CHECK_EQ(farmCount(), granja);
  });
}

// la parte de la pantalla en la que se ve el suelo de alli (el patio o el mapa), en tanto por ciento
static int sueloVisto() {
  const uint16_t *fb = gfx->getFramebuffer();
  long n = 0;
  if (yardPx) for (int y = 0; y < LCD_HEIGHT; y++) for (int x = 0; x < LCD_WIDTH; x++) n += fb[y * LCD_WIDTH + x] == yardAt(x / 2, y / 2);
  return (int)(n * 100 / (LCD_WIDTH * LCD_HEIGHT));
}
// mientras dure, no se cambia de sitio: ni un frame con el paisaje, y empieza donde estaba el compañero
static void sinSalirDeAlli(const char *que, const std::function<bool()> &dura) {
  const float x = beh.x, y = beh.y;
  const int16_t otro = yf.dex;
  int menos = 100, fuera = 0, n = 0;
  float salto = 0;
  for (; dura() && n < 700; n++) {
    vuelta();
    if (!dura()) break;
    fuera += !yardOn() || yf.dex != otro;
    // los botones, en su sitio (tapan la sombra del dibujo del patio); en una despedida, apagados (los 10 primeros pases, aun el frame de antes)
    for (int i = 0; n > 10 && i < 4; i++) fuera += gfx->getFramebuffer()[(buttons[i].cy - 19) * LCD_WIDTH + buttons[i].cx] != (buttonOff(i) ? UI_TRACK : UI_WHITE) || (pet.ceremony && !buttonOff(i));
    menos = min(menos, sueloVisto());
    salto = max(salto, hypotf(beh.x - x, beh.y - y));
  }
  CHECK_MSG(n > 100 && !fuera && menos > 40 && salto < 5, std::string(que) + ": " + std::to_string(n) + " vueltas, " + std::to_string(fuera) + " fuera, suelo " + std::to_string(menos) + " %, salto " + std::to_string((int)salto));
}
static void evolucionaYa() {
  consola("LVL 40");
  reparte();
  sinTarjetas();
  pet.evolve();  // como al decir que si en la pregunta (touch.ino)
  evoPmd.load(pet.prevSpeciesId, pet.shiny);
  duosEvolved(pet.prevSpeciesId);
}

// se ve a alguien de pie en x: lo que no es suelo, donde iria su cuerpo
static bool alguienEn(int x, int y) {
  int n = 0;
  for (int j = y - 34; j < y - 6; j++) for (int i = x - 14; i < x + 14; i++) n += gfx->getFramebuffer()[j * LCD_WIDTH + i] != yardAt(i / 2, j / 2);
  return n > 28 * 28 / 3;
}

// evolucionar y despedirse se hacen alli mismo, con los demas mirando: antes la pantalla saltaba al paisaje y volvia
TEST(patio, evolucion_y_despedidas_sin_salir_de_alli) {
  for (int k = 0; k < 4; k++) {
    Placa p;
    p.enciende([k] {
      conDos(4, 25);
      du.next = millis() + 100000000;
      pasaHasta(20000, [] { return hypotf(beh.x - 233, beh.y - YARD_CY) > 25; });  // que no este ya en el centro
      if (k == 0) {
        evolucionaYa();
        pasa(300);
        toca((int)yf.x, (int)yf.y - 30);  // mientras, tocar al otro no hace nada
        CHECK(pet.evolving() && !yf.nameUntil);
        sinSalirDeAlli("evolucion", [] { return pet.evolving(); });
        CHECK_EQ((int)pet.speciesId, 5);
        pasa(1000);
        CHECK(yardOn() && yf.dex == 25);
      } else {
        if (k == 1) consola("BYE");
        else if (k == 2) collectCurrent();
        else pet.startRunaway();
        CHECK(pet.ceremony != CER_NONE);
        sinSalirDeAlli(k == 1 ? "despedida" : k == 2 ? "recoger" : "escapada", [] { return pet.ceremony != CER_NONE; });
        pasa(1000);
        CHECK(pet.vacant && !yf.dex);
      }
    });
  }
}

// el que iba saliendo y el invitado de un amigo tampoco se esfuman al empezar una despedida
TEST(patio, en_una_despedida_no_se_esfuma_nadie) {
  Placa p;
  p.enciende([] {
    conDos(4, 25);
    du.next = millis() + 100000000;
    CHECK(yardFarmLeave());
    pasa(300);
    CHECK(yf.phase == YR_LEAVE);
    consola("BYE");
    pasa(100);
    CHECK(pet.ceremony && yf.dex == 25);
    sinSalirDeAlli("con uno saliendo", [] { return pet.ceremony != CER_NONE; });
  });
  Placa q;
  q.enciende([] {
    conCompa(4, 30);
    yardView = true;
    pet.giftSeen();
    pasa(3000);
    eggsCancel();
    consola("GUEST FAKE 1 7");
    CHECK(pasaHasta(60000, [] { return gv.drawn && gv.act == PMD_IDLE; }));
    pasa(3000);
    const int x = (int)gv.x;
    CHECK(alguienEn(x, visitorGround(4)));
    consola("BYE");
    pasa(500);
    CHECK(pet.ceremony && gv.dex == 7 && alguienEn(x, visitorGround(4)));
    sinSalirDeAlli("con un invitado", [] { return pet.ceremony != CER_NONE; });
  });
}

// ---- a su aire: lo que hacen solos, las riñas y las paces ----

// alguien mirando: que no se atenue ni salga el reloj de espera (sin patio a la vista no hay escenas)
static void mirando() { lastInteract = millis(); }

// dos, a su aire: en ningun nivel de amistad se queda nada colgado ni nadie fuera del cristal
TEST(patio, los_dos_a_su_aire) {
  Placa p;
  p.enciende([] {
    conDos(7, 4);  // uno de agua y uno de fuego
    consola("PHASE 0");
    Dado d(5);
    int escenas = 0, ratos = 0, larga = 0;
    static const uint8_t PTS[RL_COUNT] = { 0, 30, 60, 90 };
    for (int nivel = 0; nivel < RL_COUNT; nivel++)
      for (int vez = 0; vez < 4; vez++) {
        reparte();
        cierraTodo();
        yardView = true;
        if (const RelRec *r = relFind(rel, du.me, du.he)) { const_cast<RelRec *>(r)->pts = PTS[nivel]; duPair(); }
        consola("WXSET " + std::to_string(vez % 3 == 1 ? WX_RAIN : vez % 3 == 2 ? WX_SNOW : WX_CLEAR));
        const int hora = vez == 3 ? 22 : 13;
        consola("CLOCKAT " + std::to_string(hora) + " 00");
        if (vez % 2) du.mini = millis(), du.next = millis() + 60000;
        else du.next = millis();
        uint32_t desde = 0;
        for (int k = 0; k < 30; k++) {
          mirando();
          pasa(500);
          if (d(25) == 0) toca((int)beh.x, (int)beh.y - 30);
          if (!duosOn()) desde = 0;
          else {
            if (!desde) { desde = millis(); (du.scene < DS_COUNT ? escenas : ratos)++; }
            larga = max(larga, (int)(millis() - desde));
          }
          CHECK(hypotf(beh.x - 233, beh.y - 233) < 200);
        }
      }
    CHECK(escenas > 3);
    CHECK(ratos > 3);
    CHECK(larga < 150000);
    botonPwr();  // a oscuras se guarda lo suyo
    pasa(3000);
    apunta(0) = relPoints(rel, du.me, du.he);
    apunta(1) = relFind(rel, du.me, du.he) != nullptr;
  });
  p.enciende([] {
    CHECK_EQ((int)apunta(1), 1);
    CHECK_EQ((int)relPoints(rel, relMine(), relOf(farmIdx(4))), (int)apunta(0));
  });
}

// ya amigos (hace falta para reñir); una riña al dia
static void aRenir() {
  CHECK(pasaHasta(90000, [] { mirando(); du.next = millis(); return relFind(rel, relMine(), relOf(farmIdx(yf.dex))) && !duosOn(); }));
  du.next = millis() + 100000000;
  if (const RelRec *r = relFind(rel, du.me, du.he)) const_cast<RelRec *>(r)->pts = 60;
  du.me = relMine();
  relScene(rel, du.me, du.he, duToday());  // solo se rine despues de haber jugado algo hoy
  duPair();
  reparte();
  duStart(DS_QUARREL, 0, false);
}

// riñen y hacen las paces solos; si se apaga a media riña, las paces se ven cuando vuelven a estar juntos
TEST(patio, rinen_y_hacen_las_paces) {
  Placa p;
  p.enciende([] {
    conDos(25, 4);
    du.next = millis() + 100000000;
    aRenir();
    pasa(8000);
    CHECK(rel.quarrelA != 0);
    const int renidos = relPoints(rel, du.me, du.he);
    CHECK(pasaHasta(120000, [] { mirando(); return !rel.quarrelA && !duosOn(); }));
    CHECK((int)relPoints(rel, du.me, du.he) > renidos);  // hacer las paces une mas
    horaSalta(86400);
    sinTarjetas();
    du.next = millis() + 100000000;
    CHECK(pasaHasta(90000, [] { mirando(); du.next = millis() + 100000000; return !duosOn() && yf.dex && yf.phase == YR_STAY; }));
    aRenir();
    pasa(8000);
    CHECK(rel.quarrelA != 0);
    botonPwr();
    pasa(3000);
    CHECK(!rel.quarrelA && !duosOn());
    apunta(0) = mockNvsCopy()["tamapoke"].count("duowed");
  });
  CHECK_EQ((int)apunta(0), 1);
  p.enciende([] {
    CHECK(du.owedA != 0);
    yardView = true;
    pet.giftSeen();
    reparte();
    CHECK(pasaHasta(180000, [] { mirando(); reparte(); return !du.owedA; }));  // la flor: ya se han visto
  });
  p.enciende([] { CHECK_EQ((int)du.owedA, 0); });
}

// ---- el de la granja en el patio ----

// llega, se le toca y dice quien es, se va y viene otro; y ni el ni el compañero se plantan sobre un huevo
TEST(patio, el_de_la_granja_viene_se_toca_y_se_va) {
  Placa p;
  p.enciende([] {
    conCompa(25, 30);
    for (int dex : { 4, 7, 1 }) mete(dex);
    sinTarjetas();
    yardView = true;
    du.next = millis() + 100000000;
    consola("VISIT");
    CHECK(pasaHasta(60000, [] { return yf.dex && yf.phase == YR_STAY; }));
    pet.bag[ITEM_EGG_COMMON] = 3;
    for (int i = 0; i < 3; i++) { eggAskLay(EGG_COMMON); siONo(true, 40); pasa(1500); }
    CHECK_EQ(enNido(), 3);
    Dado d(9);
    int quietos = 0, otros = 0, nombres = 0;
    for (int vuelta = 0; vuelta < 9; vuelta++) {
      reparte();
      cierraTodo();
      yardView = true;
      du.next = du.mini = millis() + 100000000;
      const int antes = yf.dex;
      if (vuelta % 3 == 2) {  // le toca irse
        yf.change = millis();
        CHECK(pasaHasta(90000, [antes] { return yf.dex && yf.dex != antes && yf.phase == YR_STAY; }));
        otros++;
      }
      if (vuelta % 4 == 1) pet.poops = 3;
      for (int k = 0; k < 30; k++) {
        du.next = du.mini = millis() + 100000000;
        pasa(500);
        if (!duosOn() && millis() - yf.still > 3000 && yf.phase == YR_STAY) {
          quietos++;
          if (!eggsStandOk(yf.x, yf.y)) testFail("vuelta", vuelta, "el de la granja, plantado sobre un huevo");
        }
      }
      for (int i = 0; i < pet.poops; i++) {
        int x = 0, y = 0;
        eggsPoop(i, x, y);
        for (int e = 0; e < 3; e++) {
          const EggSpot s = eggSpots()[e];
          if (s.b && abs(x + 16 - 2 * s.x) < 20 && abs(y + 48 - 2 * s.b) < 20) testFail("caca", i, "cae sobre un huevo");
        }
      }
      if (yf.dex && yf.phase == YR_STAY) {
        toca((int)yf.x, (int)yf.y - 25);
        nombres += timeLeft(yf.nameUntil) != 0;
        pasa(500);
      }
    }
    CHECK(quietos > 20);
    CHECK(otros >= 3);
    CHECK(nombres >= 4);
  });
}

// ---- cosas que ya se arreglaron ----

// al dar la vuelta el contador de milisegundos (49 dias encendida), el compañero sigue haciendo cosas
TEST(patio, la_vuelta_del_reloj_de_milisegundos) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    sinTarjetas();
    yardView = false;
    du.next = millis() + 100000000;
    mockSetMillis(0u - 45000u);
    horaSalta(-4294900);
    beh.until = millis() + 2000;  // como si llevara encendida todo ese tiempo
    bool vuelto = false;
    for (int v = 0; v < 6; v++) {
      int cambios = 0;
      uint32_t hasta = beh.until;
      for (int k = 0; k < 1500; k++) {
        if (k % 250 == 0) { reparte(); toca(233, 40); }  // que no se oscurezca
        vuelta();
        if (!vuelto && millis() < 100000) { vuelto = true; horaSalta(4294968); }
        cambios += beh.until != hasta;
        hasta = beh.until;
      }
      if (!(cambios >= 1 && cambios < 80)) testFail("tramo", v, "cambia " + std::to_string(cambios) + " veces en 30 s");
    }
    CHECK(vuelto);
  });
}

// en ajustes, todo boton que cambia algo se ve al momento, no al cambiar el minuto
TEST(patio, ajustes_se_repinta_al_tocar) {
  Placa p;
  p.enciende([] {
    conCompa(25, 20);
    sinTarjetas();
    auto puesto = [] {
      return std::to_string(audioEnabled()) + " " + std::to_string(audioVolume()) + " " + std::to_string(userDim) + " " + std::to_string(tempF) +
             " " + std::to_string(clock12) + " " + std::to_string(yardView) + " " + std::to_string(batAlways) + " " + std::to_string(gLang);
    };
    int cambiados = 0;
    static uint16_t antes[PANEL_H][PANEL_W];
    for (int y = 90; y <= 390; y += 30)
      for (int x = 100; x <= 370; x += 90) {
        if (!clockOpen || statsOpen) { cierraTodo(); openClock(); }
        pasa(800);
        const std::string era = puesto();
        memcpy(antes, gPanel.px, sizeof(antes));
        const uint32_t minuto = pet.lastSeenEpoch / 60;
        toca(x, y);
        pasa(600);
        if (era == puesto() || !clockOpen || minuto != pet.lastSeenEpoch / 60) continue;
        cambiados++;
        if (!memcmp(antes, gPanel.px, sizeof(antes))) testFail("boton", y * 1000 + x, "cambia algo y la pantalla sigue igual");
      }
    CHECK(cambiados >= 4);
  });
}
