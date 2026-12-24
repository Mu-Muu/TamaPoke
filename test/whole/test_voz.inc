// Mensajes de voz (voice_ui.ino, mailbox.cpp): dos placas amigas con un buzon propio (el de test_correo.inc, que
// tambien guarda voces). Lo que oye una tiene que ser lo que grabo la otra
#include <filesystem>
namespace fsx = std::filesystem;
static const std::string gVocesDir = gBuzon + ".voces";
static struct BorraVoces { ~BorraVoces() { std::error_code e; fsx::remove_all(gVocesDir, e); } } borraVocesDir;
static int vocesEnBuzon() {
  std::error_code e;
  int n = 0;
  for (auto &f : fsx::directory_iterator(gVocesDir, e)) (void)f, n++;
  return n;
}
static int vozFalla = 0;       // las proximas n peticiones de voz contestan vozCodigo
static int vozCodigo = 500;
static int vozPeticiones = 0;
static Respuesta buzonVoces(const std::string &metodo, const std::string &url, const std::string &body) {
  const size_t b = url.find("/blob/");
  if (b == std::string::npos) {
    std::string u = url;
    if (u.rfind("https://buzon.test/", 0) == 0) u = "https://ntfy.sh/" + u.substr(19);  // las cartas, al mismo fichero
    return buzonFichero(metodo, u, body);
  }
  vozPeticiones++;
  if (gModoRed == RED_500) return { 500, "" };
  if (vozFalla) { vozFalla--; return { vozCodigo, "" }; }
  std::string caja = url.substr(0, b);
  caja = caja.substr(caja.rfind('/') + 1);
  const std::string f = gVocesDir + "/" + caja + "_" + url.substr(b + 6);
  fsx::create_directories(gVocesDir);
  if (metodo == "POST") {
    std::ofstream(f, std::ios::binary) << body;
    return { gModoRed == RED_SIN_RESPUESTA ? -11 : 200, "ok" };
  }
  if (metodo == "DELETE") return fsx::remove(f), Respuesta{ 200, "ok" };
  std::ifstream i(f, std::ios::binary);
  if (!i) return { 404, "" };
  Respuesta r{ 200, std::string(std::istreambuf_iterator<char>(i), {}) };
  r.cortada = gModoRed == RED_CORTADA;
  return r;
}
static void buzonPropio() {  // el amigo tiene su Worker, no ntfy.sh
  const uint64_t pid = linkFriendAt(0).pid;
  char k[16];
  snprintf(k, sizeof(k), "b%012llx", (unsigned long long)(pid & 0xFFFFFFFFFFFFull));
  MailBox b = {};
  Preferences p;
  p.begin("mail", true);
  CHECK_EQ(p.getBytes(k, &b, sizeof(b)), sizeof(b));
  p.end();
  strcpy(b.url, "https://buzon.test");
  mailSetFriendBox(pid, b);
}
static void yaSeSabe() { mailSetFriendCaps(linkFriendAt(0).pid, MAIL_CAP_VOICE); }
static Par conVoz() {
  Par p = nuevas();
  std::error_code e;
  fsx::remove_all(gVocesDir, e);
  vozFalla = 0, vozCodigo = 500;
  return p;
}
static void sesV(Placa &p, const std::function<void()> &que, bool corte = false) {
  gBuzonDe = buzonVoces;
  ses(p, [&] {
    linkFriendsLoad();
    mailMyCaps = MAIL_CAP_VOICE;
    if (!mailFriendVoice(linkFriendAt(0).pid)) buzonPropio(), yaSeSabe();
    audioSetEnabled(true);
    que();
  }, corte);
  gBuzonDe = buzonFichero;
}
static int ficheros(const char *dir) {
  int n = 0;
  File d = SD_MMC.open(dir);
  if (!d) return 0;
  for (File f = d.openNextFile(); f; f = d.openNextFile()) n++;
  return n;
}
static void abreVoz() {
  abreAmigos(0);
  fila(MUR_VOICE);
  espera();
  CHECK(muStage == MU_VOICE);
}
static void habla(uint32_t ms) {
  dedo(VZ_X, VZ_Y);
  pasa(ms);
  levanta();
  pasa(200);
}
static uint32_t suma(const std::vector<int16_t> &v) {
  uint32_t h = 2166136261u;
  for (int16_t s : v) h = (h ^ (uint16_t)s) * 16777619u;
  return h ? h : 1;
}
static void mandaVoz(uint32_t ms) {
  abreVoz();
  habla(ms);
  CHECK(vzSt == VZ_REVIEW);
  apunta(0) = suma(gVozOida);  // se oye al soltar: lo que tiene que llegar
  pasa(700);
  toca(316, VZ_BTN_Y + 20);  // "寄出"
  pasa(300);
  CHECK(dice(S_ML_SENT));
  CHECK(muStage == MU_FRIEND);
  atras(), atras(), atras();
  pasa(500);
}
static void oyeVoz() {
  CHECK(llegaMensajero());
  CHECK_EQ((int)mv.m.type, (int)MT_VOICE);
  const uint32_t antes = gVoces;
  tocaMensajero();
  CHECK_EQ(gVoces, antes + 1);
  CHECK(gVozMensaje);
  CHECK_EQ(suma(gVozOida), apunta(0));
}

TEST(voz, de_una_a_otra_se_oye_lo_mismo_y_no_queda_nada_suelto) {
  Par p = conVoz();
  sesV(p.a, [] {
    mandaVoz(3000);
    recoge();
    CHECK_EQ(vocesEnBuzon(), 1);
    CHECK_EQ(ficheros("/voice/out"), 1);  // hasta que lo confirme
  });
  sesV(p.b, [] {
    recoge();
    pasa(5000);
    CHECK_EQ(ficheros("/voice/in"), 1);
    oyeVoz();
    CHECK(mailPanelOpen());
    const uint32_t v = gVoces;
    toca(CX, 222);  // otra vez, en el panel
    CHECK_EQ(gVoces, v + 1);
    CHECK_EQ(suma(gVozOida), apunta(0));
    CHECK(mailPanelOpen());
    pasa(800);
    toca(CX, 60);  // fuera: se cierra
    pasa(800);
    CHECK(!mailPanelOpen());
    recoge();  // el acuse
    CHECK_EQ(ficheros("/voice/in"), 0);
    despideMensajero();
    abreVoz();  // y en su pagina, la ultima
    CHECK(vzHayUltimo);
    const uint32_t w = gVoces;
    toca(CX, VZ_BTN_Y + 20);
    CHECK_EQ(gVoces, w + 1);
    CHECK_EQ(suma(gVozOida), apunta(0));
  });
  sesV(p.a, [] {
    recoge();
    pasa(1000);
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0);
    CHECK_EQ(vocesEnBuzon(), 0);  // ya la tiene: borrada del buzon
  });
  sesV(p.a, [] { pasa(12000); CHECK_EQ(ficheros("/voice/out"), 0); });
  sesV(p.b, [] { recoge(); CHECK(!llegaMensajero()); });  // una sola vez
}

TEST(voz, grabar_oir_repetir_y_salir) {
  Par p = conVoz();
  sesV(p.a, [] {
    abreVoz();
    CHECK(!vzHayUltimo);
    habla(200);  // un toque suelto
    CHECK(vzSt == VZ_READY && dice(S_VZ_SHORT));
    habla(2000);
    CHECK(vzSt == VZ_REVIEW);
    CHECK(voxSamples(vzVox) > 1700 * 16 && voxSamples(vzVox) < 2300 * 16);
    pasa(700);
    const uint32_t v = gVoces;
    toca(VZ_X, VZ_Y);
    CHECK_EQ(gVoces, v + 1);
    toca(150, VZ_BTN_Y + 20);  // "重录"
    pasa(700);
    CHECK(vzSt == VZ_READY && !vzVox && !vzPcm);
    dedo(VZ_X, VZ_Y);  // mas de diez segundos: se para sola, y el dedo que sigue puesto no empieza otra
    pasa(12500);
    CHECK(vzSt == VZ_REVIEW);
    CHECK_EQ(voxSamples(vzVox), VOX_MAX_N);
    levanta();
    pasa(700);
    CHECK(vzSt == VZ_REVIEW);
    toca(150, VZ_BTN_Y + 20);
    pasa(700);
    dedo(VZ_X, VZ_Y);  // el dedo se va lejos hablando: ni para ni cambia de pagina
    pasa(200);
    dedo(VZ_X + 150, VZ_Y);
    pasa(400);
    CHECK(vzSt == VZ_REC);
    levanta();
    pasa(200);
    CHECK(muStage == MU_VOICE && vzSt == VZ_REVIEW);
    atras();  // sin mandar: fuera
    CHECK(muStage == MU_FRIEND);
    pasa(100);
    CHECK(vzSt == VZ_READY && !vzVox && !vzPcm);
    fila(MUR_VOICE), espera();
    dedo(VZ_X, VZ_Y);  // y apagar la pantalla hablando
    pasa(1000);
    CHECK(vzSt == VZ_REC);
    botonPwr();
    pasa(500);
    CHECK(vzSt == VZ_READY && !vzVox && !vzPcm && !micOn());
    levanta();
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0);
    CHECK_EQ(ficheros("/voice/out"), 0);
  });
}

TEST(voz, lo_que_falta_se_dice) {
  Par p = conVoz();
  sesV(p.a, [] {
    abreVoz();
    gMicRoto = true;
    habla(1000);
    CHECK(vzSt == VZ_READY && dice(S_VZ_NOMIC) && !vzPcm);
    gMicRoto = false;
    audioSetEnabled(false);
    habla(1000);
    CHECK(vzSt == VZ_REVIEW && dice(S_VZ_MUTE));  // grabada queda, pero no se oye
    audioSetEnabled(true);
    pasa(700);
    mockSdRoom(1);
    toca(316, VZ_BTN_Y + 20);
    pasa(300);
    CHECK(vzSt == VZ_REVIEW && vzVox);  // no cabe: sigue ahi, y nada en la cola
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0);
    mockSdRoom((size_t)-1);
    pasa(700);
    toca(316, VZ_BTN_Y + 20);
    pasa(300);
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 1);
  });
}

// las dos se ponen al dia: la fila sale sola en las dos, sin que nadie escriba y sin que se note nada
TEST(voz, al_ponerse_al_dia_sale_la_fila_sola) {
  Par p = conVoz();
  const auto dia = [&](Placa &q, const std::function<void()> &que) {
    gBuzonDe = buzonVoces;
    ses(q, [&] {
      linkFriendsLoad();
      mailMyCaps = MAIL_CAP_VOICE;
      que();
    });
    gBuzonDe = buzonFichero;
  };
  const auto hayFila = [](bool si) {
    CHECK_EQ(mailFriendVoice(linkFriendAt(0).pid), si);
    abreAmigos(0);
    fila(MUR_VOICE);
    espera();
    CHECK(muStage == (si ? MU_VOICE : MU_FRIEND));
    if (si) atras();
    atras(), atras(), atras();
    pasa(500);
  };
  const auto nadaRaro = [] {
    CHECK(!llegaMensajero());
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0);
  };
  dia(p.a, [&] { buzonPropio(), hayFila(false), recoge(); });
  dia(p.b, [&] { buzonPropio(), recoge(), hayFila(true), nadaRaro(), recoge(); });
  dia(p.a, [&] { recoge(), hayFila(true), nadaRaro(); });
  dia(p.b, [&] { hayFila(true); });  // apagada y encendida
}

TEST(voz, con_ntfy_no_se_ofrece) {
  Par p = nuevas();
  ses(p.a, [] {
    abreAmigos(0);
    fila(MUR_VOICE);
    espera();
    CHECK(muStage == MU_FRIEND);
  });
}

TEST(voz, con_mala_red_llega_una_vez) {
  for (int modo : { RED_CAIDA, RED_500, RED_SIN_RESPUESTA, RED_CORTADA, RED_DOBLE }) {
    Par p = conVoz();
    gModoRed = modo;
    sesV(p.a, [] { mandaVoz(1500); recoge(); });
    gModoRed = RED_BIEN;
    p.a.hora += 5 * 3600;
    sesV(p.a, [] { recoge(); recoge(); });
    p.b.hora = p.a.hora;
    gModoRed = modo;
    sesV(p.b, [] { recoge(); pasa(5000); });
    gModoRed = RED_BIEN;
    p.b.hora += 5 * 3600;
    sesV(p.b, [] {
      recoge();
      pasa(40000);
      oyeVoz();
      pasa(800);
      toca(CX, 60);
      despideMensajero();
      recoge();
      CHECK(!llegaMensajero());
    });
    p.a.hora = p.b.hora;
    sesV(p.a, [] { recoge(); pasa(500); CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0); });
  }
}

// la voz no se deja bajar: se intenta unas pocas veces, sin parar la placa ni las demas cartas
TEST(voz, una_que_no_baja_no_atasca) {
  Par p = conVoz();
  sesV(p.a, [] {
    mandaVoz(1500);
    recoge();
    muFi = 0, muKind = MT_CARD, muPhrase = 1, muSticker = 1, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
  });
  vozFalla = 1000;
  sesV(p.b, [] {
    recoge();
    vozPeticiones = 0;
    pasa(3 * 60000);
    CHECK(vozPeticiones <= 2 * MAIL_VOICE_TRIES);
    wakeUI(), pet.declineEvolve();  // el boton de evolucionar, sobre un mensajero que lleva rato esperando
    pasa(500);
    CHECK(llegaMensajero());
    CHECK_EQ((int)mv.m.type, (int)MT_CARD);  // la postal, que venia detras
    tocaMensajero();
    toca(CX, 60);
    despideMensajero();
    vozPeticiones = 0;
    recoge(), recoge();  // la relectura del buzon (120 s antes) no la trae otra vez: solo si la repiten
    CHECK_EQ(vozPeticiones, 0);
  });
  vozFalla = 0;
  p.a.hora += 5 * 3600, p.b.hora += 5 * 3600;
  sesV(p.a, [] { recoge(), recoge(); });
  sesV(p.b, [] { recoge(); pasa(5000); oyeVoz(); });
}

// llego la carta y la voz no baja: sin acuse, que quien la manda la borraria del buzon
TEST(voz, sin_la_voz_no_hay_acuse) {
  Par p = conVoz();
  sesV(p.a, [] { mandaVoz(1500); recoge(); });
  vozFalla = 1000;
  sesV(p.b, [] { recoge(); pasa(2000); });
  vozFalla = 0;
  sesV(p.a, [] {
    recoge();
    CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 1);
    CHECK_EQ(vocesEnBuzon(), 1);
  });
  sesV(p.b, [] { recoge(); pasa(5000); oyeVoz(); });
}

static void postal() {
  muFi = 0, muKind = MT_CARD, muPhrase = 1, muSticker = 1, muDex = pet.speciesId, muLevel = 1;
  muSend();
}
static void otroDia(Par &p, int horas = 5) { p.a.hora += horas * 3600, p.b.hora += horas * 3600; }
static std::string vozEn(const char *dir) {  // la unica que hay ahi
  File d = SD_MMC.open(dir), f = d.openNextFile();
  CHECK(f);
  return std::string(dir) + "/" + (strrchr(f.name(), '/') ? strrchr(f.name(), '/') + 1 : f.name());
}

// abrirla con la tarjeta que no se deja leer: el mensajero se va, pasan los demas, y vuelve al rato con ella
TEST(voz, no_se_deja_leer_al_abrir) {
  Par p = conVoz();
  sesV(p.a, [] { mandaVoz(1500); recoge(); postal(); recoge(); });
  sesV(p.b, [] {
    recoge(), pasa(5000);
    CHECK(llegaMensajero());
    int postales = 0;
    for (int vez = 0; vez < 4; vez++) {
      mockSdFaultAt(1, SDF_FAIL, 1000000);
      const uint32_t v = gVoces;
      CHECK_EQ((int)mv.m.type, (int)MT_VOICE);
      tocaMensajero();
      CHECK(dice(S_TRIP_CHECK_SD));
      mockSdFaultAt(0, SDF_FAIL);
      CHECK_EQ(gVoces, v);
      CHECK(!mailPanelOpen());
      if (llegaMensajero()) {  // se fue, y no vuelve enseguida: el siguiente es el de la postal
        CHECK_EQ((int)mv.m.type, (int)MT_CARD);
        postales++;
        tocaMensajero(), toca(CX, 60), despideMensajero();
      }
      pasa(10 * 60000);
      wakeUI(), pet.declineEvolve(), pasa(500);
      if (vez < 3) CHECK(llegaMensajero());
    }
    CHECK_EQ(postales, 1);
    oyeVoz();
  });
}
// estropeada de verdad: a la tercera se deja, y no vuelve
TEST(voz, estropeada_en_la_tarjeta) {
  Par p = conVoz();
  sesV(p.a, [] { mandaVoz(1500); recoge(); });
  sesV(p.b, [] {
    recoge(), pasa(5000);
    mockSdPut(vozEn("/voice/in"), std::string(12012, 'x'));
    for (int vez = 0; vez < 3; vez++) {
      CHECK(llegaMensajero());
      tocaMensajero();
      CHECK(dice(S_TRIP_CHECK_SD));
      pasa(10 * 60000);
      wakeUI(), pet.declineEvolve(), pasa(500);
    }
    CHECK(!llegaMensajero());
    CHECK_EQ(mailInHas(1), false);
  });
}
// quien la manda: un fallo de la tarjeta la retrasa; estropeada, no sale y se dice
TEST(voz, la_tarjeta_falla_al_mandar) {
  for (int rota : { 0, 1 }) {
    Par p = conVoz();
    sesV(p.a, [] { recoge(); });  // el saludo (saluda), antes de quedarse sin red
    gModoRed = RED_CAIDA;
    sesV(p.a, [rota] {
      abreVoz();
      habla(1500);
      pasa(700);
      apunta(0) = suma(gVozOida);
      toca(316, VZ_BTN_Y + 20);
      if (rota) mockSdPut(vozEn("/voice/out"), std::string(12012, 'x'));
      else mockSdFaultAt(1, SDF_FAIL, 1000000);
      bool dicho = false;
      pasaHasta(5000, [&] { dicho |= dice(S_TRIP_CHECK_SD); return false; });
      CHECK_EQ(dicho, (bool)rota);
      pasa(10000);
      mockSdFaultAt(0, SDF_FAIL);
      CHECK_EQ(mailOutCount(linkFriendAt(0).pid), rota ? 0 : 1);
      CHECK(!dice(S_TRIP_CHECK_SD));  // se dijo, y ya
    });
    gModoRed = RED_BIEN;
    otroDia(p);
    sesV(p.a, [] { recoge(), pasa(12000), recoge(); });
    sesV(p.b, [rota] { recoge(), pasa(5000); if (rota) CHECK(!llegaMensajero()); else oyeVoz(); });
  }
}
// quien la recibe tiene la tarjeta llena: se dice, no se baja sin parar, lo demas llega, y con sitio se oye
TEST(voz, no_cabe_al_recibir) {
  Par p = conVoz();
  sesV(p.a, [] { mandaVoz(1500); recoge(); postal(); recoge(); });
  vozFalla = 1000000;  // al arrancar aun no
  sesV(p.b, [] {
    mockSdRoom(1);
    vozFalla = 0, vozPeticiones = 0;
    bool dicho = false;
    recoge();
    pasaHasta(5 * 60000, [&] { dicho |= dice(S_TRIP_CHECK_SD); return false; });
    CHECK(dicho);
    CHECK(vozPeticiones <= MAIL_VOICE_TRIES);
    for (int k = 0; k < 5; k++) recoge();
    CHECK(vozPeticiones <= MAIL_VOICE_TRIES);
    wakeUI(), pet.declineEvolve(), pasa(500);
    CHECK(llegaMensajero());
    CHECK_EQ((int)mv.m.type, (int)MT_CARD);
    tocaMensajero(), toca(CX, 60), despideMensajero();
    mockSdRoom((size_t)-1);
  });
  vozFalla = 0;
  otroDia(p);
  sesV(p.a, [] { recoge(), recoge(); });
  sesV(p.b, [] { recoge(), pasa(5000), oyeVoz(); });
}
// la voz no pasa (mala wifi, o un buzon que no las conoce): las cartas de detras, si; y no se insiste sin parar
TEST(voz, la_que_no_sube_no_tapa_a_las_demas) {
  for (int codigo : { -11, 404 }) {
    Par p = conVoz();
    vozCodigo = codigo, vozFalla = 1000000, vozPeticiones = 0;
    sesV(p.a, [codigo] {
      mandaVoz(1500);
      postal();
      for (int k = 0; k < 6; k++) recoge(), pasa(20 * 60000);
      if (codigo == 404) CHECK_EQ(vozPeticiones, 1);
      CHECK(vozPeticiones <= 12);
    });
    sesV(p.b, [] { recoge(); CHECK(llegaMensajero()); CHECK_EQ((int)mv.m.type, (int)MT_CARD); });
  }
}
// el dedo ya puesto cuando acaba el freno de los toques: empieza entonces
TEST(voz, pulsar_nada_mas_entrar) {
  Par p = conVoz();
  sesV(p.a, [] {
    abreAmigos(0);
    fila(MUR_VOICE);
    pasa(60);
    dedo(VZ_X, VZ_Y);
    pasa(1500);
    CHECK(vzSt == VZ_REC);
    levanta();
    pasa(100);
    CHECK(vzSt == VZ_REVIEW);
  });
}

// dos en la cola y la red cae: ni se pierden ni se piden una a otra sin parar
TEST(voz, dos_seguidas) {
  Par p = conVoz();
  sesV(p.a, [] {
    vozFalla = 1000, vozPeticiones = 0;
    mandaVoz(1000);
    mandaVoz(1200);
    CHECK(vozPeticiones > 0);
    pasa(5 * 60000);
    CHECK(vozPeticiones <= 6);
    vozFalla = 0;
    pasa(61000);
    recoge(), recoge(), recoge();
    CHECK_EQ(vocesEnBuzon(), 2);
  });
  sesV(p.b, [] {
    recoge();
    pasa(20000);
    int n = 0;
    while (n < 3 && llegaMensajero()) {
      CHECK_EQ((int)mv.m.type, (int)MT_VOICE);
      const uint32_t v = gVoces;
      tocaMensajero();
      CHECK_EQ(gVoces, v + 1);
      toca(CX, 60);
      despideMensajero();
      n++;
    }
    CHECK_EQ(n, 2);
  });
}

// la luz se va en cualquier escritura (tarjeta o NVS) al mandar, al recibir o al abrir: si quedo mandada, se oye (al
// abrir, un corte la puede repetir), y no quedan ficheros sueltos ni la cola atascada
static void cortesVoz(int fase, int desde, int hasta) {
  for (int k = desde; k <= hasta; k++) {
    Par p = conVoz();
    auto corta = [k] {  // las pares, en la tarjeta; las impares, en la NVS
      if (k % 2) mockNvsCutAt(k / 2 + 1);
      else mockSdFaultAt(k / 2, k % 4 ? SDF_CUT_BEFORE : SDF_CUT_AFTER);
    };
    auto limpia = [] { mockNvsCutAt(0); mockSdPowerOn(); };
    sesV(p.a, [&] {
      abreVoz();
      habla(1200);
      apunta(0) = suma(gVozOida);
      pasa(700);
      if (fase == 0) corta();
      toca(316, VZ_BTN_Y + 20);
      pasa(500);
      recoge();
    }, fase == 0);
    limpia();
    sesV(p.a, [] { pasa(12000); recoge(); apunta(1) = mailOutCount(linkFriendAt(0).pid); });
    const bool mandada = apunta(1);
    apunta(2) = 0;
    sesV(p.b, [&] {
      if (fase == 1) corta();
      recoge();
      pasa(8000);
      if (fase == 2 && llegaMensajero()) {
        corta();
        tocaMensajero();
        apunta(2) = apunta(2) + 1;
      }
    }, fase > 0);
    limpia();
    p.b.hora += 5 * 3600;
    p.a.hora += 5 * 3600;
    sesV(p.a, [] { recoge(); pasa(1000); recoge(); });  // la repite si no se confirmo
    sesV(p.b, [] {
      recoge();
      pasa(12000);
      if (llegaMensajero()) {
        CHECK_EQ((int)mv.m.type, (int)MT_VOICE);
        tocaMensajero();
        CHECK_EQ(suma(gVozOida), apunta(0));
        apunta(2) = apunta(2) + 1;
        toca(CX, 60);
        despideMensajero();
      }
      recoge();
      CHECK(!llegaMensajero());
      char ult[40];
      voxLastPath(ult, sizeof(ult), linkFriendAt(0).pid);
      if (!apunta(2) && SD_MMC.exists(ult)) {  // el corte llego justo al abrirla, ya sonando: esta en la pagina del amigo
        abreVoz();
        toca(CX, VZ_BTN_Y + 20);
        CHECK_EQ(suma(gVozOida), apunta(0));
        apunta(2) = 1;
      }
    });
    if (mandada ? apunta(2) < 1 || apunta(2) > 2 : apunta(2) != 0)
      testFail("voz", __LINE__, "fase " + std::to_string(fase) + " k " + std::to_string(k) + " mandada " + std::to_string(mandada) + " oida " + std::to_string(apunta(2)));
    sesV(p.a, [] { recoge(); pasa(12000); CHECK_EQ(mailOutCount(linkFriendAt(0).pid), 0); });
    sesV(p.a, [] { pasa(12000); CHECK_EQ(ficheros("/voice/out"), 0); });
    sesV(p.b, [] { pasa(12000); CHECK_EQ(ficheros("/voice/in"), 0); });
    if (fase) CHECK(mandada);
  }
}
TEST(voz, un_corte_al_mandar_1) { cortesVoz(0, 1, 7); }
TEST(voz, un_corte_al_mandar_2) { cortesVoz(0, 8, 14); }
TEST(voz, un_corte_al_recibir_1) { cortesVoz(1, 1, 7); }
TEST(voz, un_corte_al_recibir_2) { cortesVoz(1, 8, 14); }
TEST(voz, un_corte_al_recibir_3) { cortesVoz(1, 15, 20); }
TEST(voz, un_corte_al_abrir_1) { cortesVoz(2, 1, 7); }
TEST(voz, un_corte_al_abrir_2) { cortesVoz(2, 8, 14); }
TEST(voz, un_corte_al_abrir_3) { cortesVoz(2, 15, 22); }
