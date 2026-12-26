// Mi nombre y los apodos de los amigos (mail_ui.ino): con el dedo, por carta y al verse

static void nTecla(char c) {  // '<' borra, '!' es OK
  const int i = c == '<' ? 28 : c == '!' ? 29 : (int)(strchr(KB_KEYS, c) - KB_KEYS);
  toca(KB_X + (i % KB_COLS) * KB_W + 20, KB_Y + (i / KB_COLS) * KB_H + 20);
  pasa(150);
}
static void nEscribe(const char *s) {
  espera();
  while (nameLen) nTecla('<');
  for (; *s; s++) nTecla(*s);
  nTecla('!');
  espera();
}
static void nMio(const char *s) {  // desde la lista
  toca(233, 58);
  pasa(100);
  CHECK_EQ((int)muStage, (int)MU_MYNAME);
  nEscribe(s);
  CHECK_EQ((int)muStage, (int)MU_LIST);
}
static void nApodo(const char *s) {  // desde la pagina del amigo
  toca(233, 58);
  pasa(100);
  CHECK_EQ((int)muStage, (int)MU_NICK);
  nEscribe(s);
  CHECK_EQ((int)muStage, (int)MU_FRIEND);
}
static void nSale() { friendsOpen = false; hubOpen = false; pasa(600); }

static bool nSeLee(const char *s) {  // en la pantalla, ahora
  pasa(200);
  for (auto &t : gVolcado)
    if (t.que == Pintado::TEXTO && t.s.find(s) != std::string::npos) return true;
  return false;
}

TEST(nombre, por_carta_y_con_apodo) {
  Par p = nuevas();
  ses(p.a, [] {
    recoge();  // el saludo de siempre, fuera
    CHECK_STREQ(linkMyName(), OWNER_NAME);
    abreAmigos(-1);
    nMio("BOB");
    CHECK(dice(S_NAME_SAVED));
    CHECK_STREQ(linkMyName(), "BOB");
    nSale();
    recoge();
  });
  ses(p.b, [] {
    recoge();
    CHECK_STREQ(friendName(0), "BOB");  // sin que le escriba nada
    CHECK(!mv.on);                      // ni salga ningun mensajero
    abreAmigos(0);
    nApodo("PIP");
    CHECK_STREQ(friendName(0), "PIP");
    CHECK_STREQ(guestFriendName(linkFriendAt(0).pid), "PIP");
    CHECK(nSeLee("PIP"));
    fila(MUR_VISIT);
    CHECK(muAsk && nSeLee("PIP") && !nSeLee("BOB"));
    contesta(false);
    espera();
    atras();
    CHECK(muStage == MU_LIST && nSeLee("PIP") && !nSeLee("BOB"));  // y en la lista, que es donde hay que distinguirlos
    CHECK_STREQ(pet.nick, "");  // el teclado es el mismo que el del bicho
  });
  ses(p.a, [] {
    CHECK_STREQ(linkMyName(), "BOB");
    CHECK_STREQ(friendName(0), OWNER_NAME);  // el apodo que me puso el no se sabe aqui
    abreAmigos(-1);
    nMio("ZED");
    nSale();
    recoge();
  });
  ses(p.b, [] {
    CHECK_STREQ(friendName(0), "PIP");
    recoge();
    CHECK_STREQ(friendName(0), "PIP");
    abreAmigos(0);
    nApodo("");
    CHECK_STREQ(friendName(0), "ZED");
  });
}

TEST(nombre, al_verse_sin_wifi) {
  Par p = nuevas();
  auto uno = [] {
    pasa(3000);
    if (turnoDe() == 0) CHECK(linkSetMyName("ANA"));
    CHECK(seVen());
    CHECK(pasaHasta(20000, [] { return turnoDe() == 0 || !strcmp(friendName(0), "ANA"); }));
    pasa(8000);
    closeLink();
    pasa(1000);
    CHECK_STREQ(friendName(0), turnoDe() ? "ANA" : OWNER_NAME);
  };
  enciendeDos(p.a, uno, p.b, uno);
  p.b.enciende([] { pasa(1000); CHECK_STREQ(friendName(0), "ANA"); });
}

TEST(nombre, dos_desconocidos_ya_con_su_nombre) {
  Placa a, b;
  b.id = 2;
  auto vive = [] {
    conCompa(turnoDe() ? 4 : 25);
    CHECK(linkSetMyName(turnoDe() ? "ABCDEFGHIJK" : "BOB"));
    CHECK(seVen());
    CHECK_STREQ(friendName(0), turnoDe() ? "BOB" : "ABCDEFGHIJK");
    closeLink();
  };
  enciendeDos(a, vive, b, vive);
}

TEST(nombre, el_dedo_no_se_cuela_ni_se_pierde_nada) {
  Par p = nuevas();
  ses(p.a, [] {
    abreAmigos(-1);
    toca(233, 58), toca(233, KB_Y + 20);  // doble toque: la tecla de debajo no cuenta
    pasa(100);
    CHECK_EQ((int)muStage, (int)MU_MYNAME);
    CHECK_EQ((int)nameLen, 0);
    espera();
    nTecla('Q');
    toca(10, 233), toca(460, 233), toca(233, 440);  // fuera de las teclas
    pasa(200);
    CHECK_EQ((int)muStage, (int)MU_MYNAME);
    masPagina();
    pasa(300);
    CHECK_EQ((int)muStage, (int)MU_MYNAME);
    atras();  // sin OK: como estaba
    espera();
    CHECK_EQ((int)muStage, (int)MU_LIST);
    CHECK_STREQ(linkMyName(), OWNER_NAME);
    toca(233, 58);
    espera();
    CHECK_EQ((int)nameLen, 0);  // lo de antes no se queda escrito
    nTecla('!');
    CHECK(friendsOpen && muStage == MU_LIST);
    toca(233, 400);  // OK con el dedo encima de "ya": no manda nada seguido
    CHECK(!dice(S_ML_SYNCING));
    espera();
    fila(1);
    espera();
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    nApodo("ZZZZZZZZZZZZZZZZZZZZ");
    CHECK_EQ((int)strlen(friendName(0)), (int)sizeof(nameBuf) - 1);
    fila(MUR_VISIT);  // y las filas de debajo siguen en su sitio
    espera();
    CHECK(muAsk);
  });
}

TEST(nombre, sin_sitio_en_la_memoria_lo_dice) {
  Par p = nuevas();
  ses(p.a, [] {
    abreAmigos(-1);
    mockNvsFull(true);
    nMio("BOB");
    CHECK(dice(S_NAME_FAIL));
    CHECK_STREQ(linkMyName(), OWNER_NAME);
    mockNvsFull(false);
    nMio("BOB");
    CHECK_STREQ(linkMyName(), "BOB");
  });
}

TEST(nombre, al_volver_a_la_copia_sigo_llamandome_igual) {  // y el apodo, el de la copia
  Par p = nuevas();
  ses(p.a, [] {
    CHECK(linkSetMyName("BOB") && linkSetFriendNick(0, "PIP"));
    CHECK(backupSave(pet.lastSeenEpoch));
    CHECK(linkSetMyName("ANA") && linkSetFriendNick(0, ""));
  });
  const Fin f = p.a.enciendeYMira([] { pasa(3000); restoreBackupNow(); });
  CHECK_EQ((int)f, (int)F_REINICIO);
  p.a.enciende([] {
    pasa(1000);
    CHECK_STREQ(linkMyName(), "ANA");
    CHECK_STREQ(friendName(0), "PIP");
  });
}

TEST(nombre, cada_pagina_tapa_la_de_antes) {  // venga de donde venga, sale igual: nada de la de antes por debajo
  Par p = nuevas();
  ses(p.a, [] {
    friendsOpen = true, muFi = 0;
    auto pinta = [](uint8_t e) {
      muStage = e;
      renderFriends();
      const uint16_t *f = gfx->getFramebuffer();
      return std::vector<uint16_t>(f, f + 466 * 466);
    };
    for (uint8_t e : { MU_LIST, MU_FRIEND, MU_MYNAME, MU_NICK }) {
      gfx->fillScreen(0x1234);
      const auto limpia = pinta(e);
      for (uint8_t antes : { MU_LIST, MU_FRIEND, MU_MYNAME, MU_PHRASE }) {
        pinta(antes);
        CHECK(pinta(e) == limpia);
      }
    }
    muStage = MU_LIST, friendsOpen = false;
  });
}

bool diarioLee(int de, uint32_t &p, uint8_t &que, std::string &s, uint32_t &t);  // board.cpp: lo que ha salido por la radio (1)
static std::string nRadio() {  // todo lo que ha mandado esta placa por la radio
  std::string todo, x, tm;
  uint32_t p = 0, t;
  for (uint8_t que; diarioLee(0, p, que, x, t);)
    if (que == 1) todo += x + "\n";
  return todo;
}
static std::string nCartas() {  // y lo que hay en el buzon de todos, abierto
  std::string todo, x, tm;
  uint32_t t;
  std::ifstream f(BUZON);
  while (f >> t >> tm >> x) {
    uint8_t s[MAIL_SEALED_MAX], claro[64];
    size_t n = b64Decode(x.c_str(), s, sizeof(s)), l = 0;
    if (n && mailOpen(linkFriendAt(0).key, s, n, claro, l)) todo += std::string((char *)claro, l) + "\n";
  }
  return todo;
}

TEST(nombre, el_apodo_no_sale_de_aqui) {
  Par p = nuevas();
  ses(p.a, [] {
    CHECK(linkSetMyName("BOB") && linkSetFriendNick(0, "PIP"));
    recoge();
    CHECK(mailSend(linkFriendAt(0).pid, [] { MailMsg m; m.type = MT_CARD, m.species = 25, m.level = 5; return m; }()));
    recoge();
    const std::string s = nCartas();
    CHECK(s.find("BOB") != std::string::npos);  // se mira donde es
    CHECK(s.find("PIP") == std::string::npos);
  });
  auto uno = [] {
    pasa(3000);
    if (turnoDe() == 0) CHECK_STREQ(friendName(0), "PIP");
    CHECK(seVen());
    pasa(8000);
    const std::string s = nRadio();
    if (turnoDe() == 0) CHECK(s.find("BOB") != std::string::npos && s.find("PIP") == std::string::npos);
    closeLink();
    pasa(1000);
  };
  enciendeDos(p.a, uno, p.b, uno);
}

TEST(nombre, una_carta_de_antes_no_quita_el_nombre_que_dijo_al_verse) {
  Par p = nuevas();
  ses(p.a, [] { CHECK(linkSetMyName("BOB")); recoge(); CHECK(nCartas().find("BOB") != std::string::npos); });  // B aun no la recoge
  auto uno = [] {
    pasa(3000);
    if (turnoDe() == 0) CHECK(linkSetMyName("ZED"));  // sin wifi
    CHECK(seVen());
    pasa(8000);
    closeLink();
    pasa(1000);
    CHECK_STREQ(friendName(0), turnoDe() ? "ZED" : OWNER_NAME);
  };
  enciendeDos(p.a, uno, p.b, uno);
  for (int k = 0; k < 2; k++)  // al llegar, y al releerla tras apagar
    ses(p.b, [] {
      recoge();
      CHECK_STREQ(friendName(0), "ZED");
      recoge();
      CHECK_STREQ(friendName(0), "ZED");
    });
}

TEST(nombre, una_carta_que_llega_con_el_teclado_abierto_espera) {
  Par p = nuevas();
  ses(p.a, [] {
    CHECK(mailSend(linkFriendAt(0).pid, [] { MailMsg m; m.type = MT_CARD, m.species = 25, m.level = 5; return m; }()));
    recoge();
  });
  ses(p.b, [] {
    abreAmigos(-1);
    toca(233, 58);
    espera();
    nTecla('B');
    recoge();
    MailMsg m;
    CHECK(mailPeekArrival(m));  // ya esta aqui
    CHECK(muStage == MU_MYNAME && !mv.on && !strcmp(nameBuf, "B"));
    nTecla('O');
    nTecla('!');
    CHECK_STREQ(linkMyName(), "BO");
    nSale();
    CHECK(llegaMensajero());
  });
}
