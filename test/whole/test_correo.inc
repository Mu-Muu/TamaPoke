// Amigos lejos (mail_ui.ino, mailbox.cpp) y estancias (guest_ui.ino, guest_scene.ino): dos placas que se hacen
// amigas una vez y luego, cada una por su cuenta, se escriben por un buzon de mentira que vive en un fichero
// (asi dura entre encendidos y cortes de luz)
#include <fstream>
int64_t boardWall();

#include <unistd.h>
static const std::string gBuzon = "whole/build/correo_buzon_" + std::to_string(getpid()) + ".txt";  // uno por ejecucion
#define BUZON gBuzon.c_str()
static struct BorraBuzon { ~BorraBuzon() { remove(BUZON); } } borraBuzon;  // las placas salen con _exit: solo al final
enum { RED_BIEN, RED_CAIDA, RED_500, RED_SIN_RESPUESTA, RED_CORTADA, RED_DOBLE };
static int gModoRed = RED_BIEN;

static Respuesta buzonFichero(const std::string &metodo, const std::string &url, const std::string &body) {
  if (url.rfind("https://ntfy.sh/", 0) != 0) return {};
  if (gModoRed == RED_500) return { 500, "" };
  const std::string r = url.substr(16), tema = r.substr(0, r.find('/'));
  const uint32_t ahora = (uint32_t)(boardWall() + 5 * 3600);
  if (metodo == "POST") {
    std::ofstream(BUZON, std::ios::app) << ahora << ' ' << tema << ' ' << body << '\n';
    return { gModoRed == RED_SIN_RESPUESTA ? -11 : 200, "{}" };
  }
  const size_t s = r.find("since=");
  const uint32_t desde = s == std::string::npos ? 0 : (uint32_t)atoll(r.c_str() + s + 6);
  Respuesta out{ 200, "" };
  std::ifstream f(BUZON);
  uint32_t t;
  std::string tm, texto;
  while (f >> t >> tm >> texto) {
    if (tm != tema || t < desde) continue;
    const std::string l = "{\"time\":" + std::to_string(t) + ",\"event\":\"message\",\"message\":\"" + texto + "\"}\n";
    out.body += gModoRed == RED_DOBLE ? l + l : l;
  }
  out.cortada = gModoRed == RED_CORTADA && !out.body.empty();
  return out;
}

static Respuesta (*gBuzonDe)(const std::string &, const std::string &, const std::string &) = buzonFichero;  // test_voz.inc pone el suyo
static void enRed() {
  hayWifi();
  gRed.servidor = gBuzonDe;
  gRed.internet = gModoRed != RED_CAIDA;
}

static int gets() {
  int n = 0;
  for (auto &p : gRed.pedidas) n += p.rfind("GET https://ntfy", 0) == 0;
  return n;
}
static void recoge() {  // una vuelta del correo: sale lo que haya y se recoge el buzon
  const int n = gets();
  mailSyncSoon();
  pasaHasta(90000, [n] { return gets() > n; });
  pasa(3000);
}

static int enMochila() { return pet.bag[ITEM_CANDY]; }  // lo unico que se regala aqui
// las especies de la granja y el compañero, ordenadas: un viaje no puede perder ni repetir ninguna
static std::vector<int> losMios() {
  std::vector<int> v{ pet.speciesId };
  for (int i = 0; i < farmCount(); i++) v.push_back(farmAt(i).speciesId);
  std::sort(v.begin(), v.end());
  return v;
}

static bool dice(StrId id) { return toastMsg && timeLeft(toastUntil) && !strcmp(toastMsg, T(id)); }

// ---- dedos ----
static void fila(int row) { toca(233, HUB_ROW_Y0 + row * HUB_ROW_STEP + 20); }
static void casilla(int k) { toca(FARM_X0 + (k % 3) * FARM_CELL + 50, FARM_Y0 + 12 + (k / 3) * FARM_CELL + 50); }
static void espera(uint32_t ms = 800) { pasa(ms); }  // que se pase el tapGuard
static void atras() { desliza(80, 233, 380, 233); }
static void masPagina() { desliza(380, 233, 80, 233); }
static void abreAmigos(int amigo) {  // por la pagina de actividades
  if (eggsAsking()) desliza(380, 390, 80, 390), pasa(800);  // la pregunta del huevo de la granja: fuera
  desliza(380, 390, 80, 390);  // por abajo: encima del compañero seria una caricia
  pasa(300);
  CHECK(hubOpen);
  toca(233, HUB6_Y0 + HUB_LINK * HUB6_STEP + 20);
  espera();
  CHECK(friendsOpen);
  if (amigo >= 0) fila(amigo + 1), espera();
}
static void despideMensajero() {  // sin mirar los 3 minutos que se queda
  if (mv.on) mv.until = millis();
  pasaHasta(60000, [] { wakeScreen(millis()); return !mv.on; });
}
static bool llegaMensajero() {  // que se pare y espere
  return pasaHasta(20000, [] {
    if (mv.on && (mv.phase == MV_WAIT || mv.phase == MV_STAY)) return true;
    wakeScreen(millis());
    return false;
  });
}
static void tocaMensajero() {
  espera();
  toca((int)mv.x, visitorGround(0) - 20);
  espera();
}

// ---- las dos placas: amigas, con la wifi de casa y con gente en la granja ----
struct Par { Placa a, b; };
static const Par &amigas() {
  static Par par;
  static bool hechas = false;
  if (!hechas) {
    hechas = true;
    par.b.id = 2;
    ponWifi(par.a);
    ponWifi(par.b);
    auto vive = [] {
      conCompa(turnoDe() ? 4 : 25);
      PetRec r;
      pet.exportRec(r);
      for (int dex : { 1, 7 }) {
        r.speciesId = dex;
        CHECK(farmPut(pet, r));
      }
      pet.give(ITEM_CANDY, 5);
      pet.flushSave();
      CHECK(seVen());
      pasa(8000);  // la otra aun esta acabando: si se cierra ya, deja de verla
      closeLink();
      pasa(1000);
      CHECK(mailFriendReady(linkFriendAt(0).pid));
    };
    enciendeDos(par.a, vive, par.b, vive);
  }
  return par;
}
static Par nuevas() {  // una copia limpia, con el buzon vacio
  Par p = amigas();
  remove(BUZON);
  gModoRed = RED_BIEN;
  return p;
}
static void ses(Placa &p, const std::function<void()> &que, bool corte = false) {  // corte: puede quedarse sin luz
  const auto sesion = [&] {
    enRed();
    pasa(3000);  // al arrancar se ignoran los toques un momento
    que();
  };
  // sin poder leer la partida, el juego se reinicia solo una vez antes de seguir
  const Fin f = p.enciendeYMira(sesion);
  CHECK(f == F_BIEN || f == F_REINICIO || (corte && f == F_CORTE));
  if (f == F_REINICIO) p.enciende(sesion);
}

TEST(correo, postal_regalo_y_visita_con_el_dedo) {
  Par p = nuevas();
  ses(p.a, [] {
    abreAmigos(-1);
    toca(233, 400);  // "立即收发"
    CHECK(dice(S_ML_SYNCING));
    fila(3);  // no hay tercer amigo
    espera();
    CHECK_EQ((int)muStage, (int)MU_LIST);
    fila(1);
    espera();
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    // la postal: mensajero, frase (pasando pagina), pegatina y el si
    const int antes = enMochila();
    fila(MUR_CARD);
    espera();
    CHECK_EQ((int)muStage, (int)MU_MESSENGER);
    masPagina();  // no hay segunda pagina de mensajeros
    CHECK_EQ((int)muPage, 0);
    casilla(0);
    espera();
    masPagina();
    CHECK_EQ((int)muPage, 1);
    toca(233, 86 + 20);  // la primera de la segunda pagina
    espera();
    CHECK_EQ((int)muStage, (int)MU_STICKER);
    atras();
    atras();
    CHECK_EQ((int)muStage, (int)MU_MESSENGER);
    casilla(0);
    espera();
    toca(233, 86 + 48 + 20);  // la segunda frase
    espera();
    toca(CX - 168 + 3 * 84 + 42, 170);  // la cuarta pegatina
    espera();
    CHECK(muAsk);
    atras();  // un gesto quita la pregunta sin mandar
    CHECK(!muAsk);
    CHECK_EQ((int)mailOutCount(muPid()), 0);
    toca(CX - 168 + 3 * 84 + 42, 170);
    espera();
    contesta(true);
    CHECK_EQ((int)mailOutCount(muPid()), 1);
    CHECK_EQ(enMochila(), antes);
    // el regalo: el caramelo sale de la mochila al decir si
    espera();
    fila(MUR_GIFT);
    espera();
    casilla(0);
    espera();
    CHECK_EQ((int)muStage, (int)MU_ITEM);
    toca(CX - 144 + 48, 96 + 48);
    espera();
    CHECK(muAsk);
    contesta(false);
    CHECK_EQ(enMochila(), antes);
    espera();
    toca(CX - 144 + 48, 96 + 48);
    espera();
    contesta(true);
    CHECK_EQ(enMochila(), antes - 1);
    // visitas: tres al dia, la cuarta no
    for (int i = 0; i < 4; i++) {
      espera(3000);
      fila(MUR_VISIT);
      if (i == 3) break;
      espera();
      CHECK(muAsk);
      contesta(true);
    }
    CHECK(dice(S_ML_LIMIT));
    atras();
    CHECK_EQ((int)muStage, (int)MU_LIST);
    atras();
    CHECK(!friendsOpen);
    recoge();
  });
  ses(p.b, [] {
    const int antes = enMochila();
    recoge();
    int postales = 0, regalos = 0, visitas = 0;
    for (int i = 0; i < 6 && llegaMensajero(); i++) {
      if (mv.m.type == MT_VISIT) {
        visitas++;
        tocaMensajero();  // un corazon
        CHECK(mv.on);
      } else {
        const bool regalo = mv.m.type == MT_GIFT;
        tocaMensajero();
        CHECK(mailPanelOpen());
        if (regalo) {
          regalos++;
          CHECK_EQ((int)mv.m.item, (int)ITEM_CANDY);
        } else {
          postales++;
          CHECK_EQ((int)mv.m.phrase, 1);
          CHECK_EQ((int)mv.m.sticker, 3);
        }
        CHECK_EQ(enMochila(), antes + regalos);
        if (postales && !regalo) toca(233, 233), espera();  // se cierra con un toque
        else pasa(9000);                                    // o sola
        CHECK(!mailPanelOpen());
      }
      despideMensajero();
    }
    CHECK_EQ(postales, 1);
    CHECK_EQ(regalos, 1);
    CHECK(visitas >= 1);
    CHECK_EQ(enMochila(), antes + 1);
    recoge();
  });
  ses(p.a, [] {  // llegan los acuses: nada queda en camino ni vuelve
    const int antes = enMochila();
    recoge();
    CHECK_EQ((int)mailOutCount(linkFriendAt(0).pid), 0);
  });
  p.a.hora += 20 * 86400;
  ses(p.a, [] {
    pasa(5000);
    CHECK_EQ(enMochila(), 4);  // confirmado: tampoco vuelve pasados los 14 dias
  });
}

// de A: invita a B en el modo m
static void invita(int m) {
  abreAmigos(0);
  fila(MUR_GUEST);
  espera();
  CHECK_EQ((int)muStage, (int)MU_GUESTMODE);
  toca(233, 92 + m * 92 + 40);
  espera();
  CHECK(muAsk);
  contesta(true);
  CHECK(gst.pending.id != 0);
  espera();
  atras();
  atras();
  recoge();
}
// de B: llega la invitacion y manda al compañero; en el hueco que deja, uno de la granja
static void mandaCompa() {
  recoge();
  CHECK(llegaMensajero());
  CHECK(mv.invite);
  tocaMensajero();
  CHECK(mailPanelOpen());
  toca(321, 278);  // "下次吧"... pero no
  espera();
  CHECK(muDeclineAsk);
  toca(233, 140);
  espera();
  CHECK(!muDeclineAsk);
  toca(233, 140);  // en el texto del panel: nada
  CHECK(mailPanelOpen());
  toca(20, 233);  // fuera: se queda esperando
  espera();
  CHECK(!mailPanelOpen());
  tocaMensajero();
  toca(145, 278);  // "选一个"
  espera();
  CHECK_EQ((int)muStage, (int)MU_GUESTSEND);
  atras();  // se arrepiente: la invitacion sigue
  CHECK(!friendsOpen);
  CHECK(mailPanelOpen());
  espera();
  toca(145, 278);
  espera();
  const int fue = pet.speciesId;
  casilla(0);
  espera();
  CHECK(muAsk);
  contesta(true);
  CHECK(gst.abroad.on);
  CHECK_EQ((int)gst.abroad.dex, fue);
  CHECK(pasaHasta(20000, [] { return friendsOpen && muStage == MU_GUESTSWAP; }));
  espera(1500);
  atras();  // hay que elegir
  CHECK(friendsOpen);
  casilla(0);
  CHECK(pasaHasta(20000, [] { return !friendsOpen && mainScreenFree(); }));
  CHECK(pet.speciesId != fue);
  CHECK(!gst.abroad.needSwap);
  recoge();
}
static bool hayInvitado() {
  return pasaHasta(60000, [] {
    if (gv.drawn) return true;
    wakeScreen(millis());
    return false;
  });
}

TEST(correo, una_estancia_de_punta_a_punta) {
  Par p = nuevas();
  static std::vector<int> deB;
  ses(p.a, [] { invita(GS_STAY); });
  ses(p.b, [] {
    deB = losMios();
    for (size_t i = 0; i < deB.size(); i++) apunta(i) = deB[i];
    mandaCompa();
    CHECK(losMios() == deB);
  });
  ses(p.a, [] {
    recoge();
    CHECK(gst.here.on);
    CHECK_EQ((int)gst.here.dex, 4);
    CHECK(!gst.pending.id);
    CHECK(hayInvitado());
    pasa(2000);
    CHECK(gst.here.greeted);
  });
  ses(p.b, [] {
    recoge();
    CHECK(gst.abroad.arrived);
    abreAmigos(-1);  // la lista dice donde esta
    pasa(500);
    fila(1);
    espera();
    fila(MUR_GUEST);  // con uno de viaje si se puede invitar (no hay invitado ni invitacion)
    espera();
  });
  p.a.hora += 26 * 3600;  // "estar" dura hasta un dia despues
  p.b.hora += 26 * 3600;
  ses(p.a, [] {
    CHECK(pasaHasta(60000, [] { return !gst.here.on; }));
    pasa(6000);  // la despedida
    CHECK(!gv.dex);
  });
  ses(p.b, [] {
    CHECK(pasaHasta(60000, [] { return !gst.abroad.on; }));
    CHECK(gst.report.on);
    CHECK(gst.report.met);
    CHECK(pasaHasta(60000, [] {
      if (guestReportOn()) return true;
      wakeScreen(millis());
      return false;
    }));
    CHECK(pasaHasta(30000, [] {
      wakeScreen(millis());
      return !guestReportOn();
    }));
    CHECK(!gst.report.on);
    std::vector<int> v = losMios(), antes;
    for (int i = 0; i < 3; i++) antes.push_back(apunta(i));
    CHECK(antes[0] == 0 || v == antes);
    CHECK_EQ((int)v.size(), 3);
    CHECK(std::adjacent_find(v.begin(), v.end()) == v.end());
  });
}

TEST(correo, rechazar_y_con_el_nuestro_de_viaje) {
  Par p = nuevas();
  ses(p.a, [] { invita(GS_WORK); });
  ses(p.b, [] {
    recoge();
    CHECK(llegaMensajero());
    tocaMensajero();
    toca(321, 278);
    espera();
    contesta(true);
    CHECK(!mv.invite);
    CHECK(!gst.abroad.on);
    recoge();
  });
  ses(p.a, [] {
    recoge();
    CHECK(!gst.pending.id);
    CHECK(!gst.here.on);
    CHECK(guestDeclinedPid != 0);
    CHECK(llegaMensajero());  // el "下次吧" llega como postal
    abreAmigos(0);
    fila(MUR_GUEST);  // puede volver a invitar ya
    espera();
    CHECK_EQ((int)muStage, (int)MU_GUESTMODE);
    atras(), atras(), atras();
    invita(GS_STAY);
  });
  ses(p.b, [] {  // con uno de viaje hasta despues del plazo: se contesta solo que no
    gst.abroad.on = 1;
    gst.abroad.dex = 7;
    gst.abroad.host = 1234;
    gst.abroad.start = guestNow();
    gst.abroad.end = (uint16_t)(guestHour(guestNow()) + 30);
    gst.abroad.fromFarm = 1;
    recoge();
    pasa(3000);
    CHECK(!(mv.on && mv.invite));
    recoge();
  });
  ses(p.a, [] {
    recoge();
    CHECK(!gst.pending.id);
    CHECK(!gst.here.on);
  });
}

TEST(correo, lo_que_llega_cuando_ya_no_cabe_se_devuelve) {
  Par p = nuevas();
  ses(p.a, [] { invita(GS_STAY); });
  ses(p.b, [] { mandaCompa(); });
  p.a.hora += 3 * 86400;  // lo recoge dias despues: ya no puede recibirlo
  ses(p.a, [] {
    recoge();
    CHECK(!gst.here.on);
    CHECK(!gst.pending.id);
    recoge();
  });
  ses(p.b, [] {
    recoge();
    CHECK(!gst.abroad.on);
    CHECK(!(gst.report.on && gst.report.met));
    CHECK_EQ((int)losMios().size(), 3);
  });
}

TEST(correo, sin_wifi_no_sale_nada_de_la_mochila) {
  Par p = nuevas();
  p.a.nvs.erase("wifi");
  p.a.enciende([] {
    pasa(3000);
    abreAmigos(0);
    toca(233, 400);
    CHECK(dice(S_ML_NO_WIFI));
    espera(3000);
    fila(MUR_GIFT);
    CHECK(dice(S_ML_NO_WIFI));
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId;
    const int antes = enMochila();
    muSend();
    CHECK_EQ(enMochila(), antes);
    CHECK_EQ((int)mailOutCount(muPid()), 0);
  });
}

// regalos con la red fallando de todas las maneras y apagones: al final ni uno se pierde, y solo un apagon
// justo al abrir puede repetirlo (mail_ui.ino lo prefiere a perderlo)
TEST(correo, regalos_con_mala_red_y_apagones) {
  Par p = nuevas();
  static int total;
  p.a.enciende([] { total = 0; apunta(0) = enMochila(); });
  Dado d(7);
  int cortes = 0, inicial = 10;  // 5 caramelos cada una
  for (int i = 0; i < 6; i++) {
    gModoRed = 1 + i % 5;
    const uint32_t corte = i % 2 ? 1 + d(6) : 0;
    ses(p.a, [&] {
      muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1;
      mockNvsCutAt(corte);
      muSend();
      recoge();
    }, corte);
    ses(p.b, [&] {
      mockNvsCutAt(corte);
      recoge();
      if (llegaMensajero()) tocaMensajero();
    }, corte);
    cortes += corte != 0;
  }
  gModoRed = RED_BIEN;
  static uint32_t a, b;
  for (int vuelta = 0; vuelta < 3; vuelta++) {
    p.a.hora += 5 * 3600;
    ses(p.a, [] { recoge(); });
    ses(p.b, [] {
      recoge();
      for (int i = 0; i < 8 && llegaMensajero(); i++) {
        tocaMensajero();
        pasa(9000);
        despideMensajero();
        recoge();
      }
    });
  }
  p.a.hora += 20 * 86400;
  ses(p.a, [] { recoge(); recoge(); pasa(5000); });
  // lo que quede en cada mochila, contado dentro de cada placa y devuelto por la NVS de apuntes
  int suma = 0;
  for (Placa *q : { &p.a, &p.b }) {
    q->enciende([] { pasa(1000); testFailRaw("#" + std::to_string(enMochila())); });
    const auto f = testFailures();
    suma += atoi(f.back().c_str() + 1);
    testFailuresClear();
    for (size_t i = 0; i + 1 < f.size(); i++) testFailRaw(f[i]);
  }
  CHECK(suma >= inicial);
  CHECK(suma <= inicial + cortes);
}

static void saltaHoras(int h) {  // hasta que el juego lo ve (lee el reloj de vez en cuando)
  const uint32_t w = guestNow();
  horaSalta(h * 3600);
  CHECK(pasaHasta(180000, [&] { return guestNow() >= w + h * 3600; }));
}

TEST(correo, las_tres_escenas_con_el_invitado) {
  Placa p;
  p.enciende([] {
    conCompa();
    for (int modo = 0; modo < 3; modo++) {
      if (modo == GS_NIGHT) saltaHoras(7);  // de noche
      consola("GUEST FAKE " + std::to_string(modo) + " 4");
      CHECK(hayInvitado());
      pasa(2500);
      if (eggsAsking()) eggsCancel();
      toca(gv.drawnX, visitorGround(0) - 20);
      CHECK(guestSceneOn());
      CHECK_EQ((int)gs.mode, modo);
      pasa(1500);
      if (modo == GS_STAY) {
        toca(20, 20);
        CHECK(!gs.shot);
        dedo(gs.ballX, gs.ballY), pasa(40), levanta(), pasa(100);
        CHECK(gs.shot);
      } else if (modo == GS_WORK) {
        for (int i = 0; i < 24; i++) toca(60, 300);
        CHECK_EQ(gs.extra, 18);
      } else {
        const bool luz = gs.lamp;
        toca(233, 230);
        pasa(200);
        CHECK(gs.lamp != luz);
        toca(40, 230);
        CHECK(gs.lamp != luz);
      }
      pasa(16000);  // se acaba solo
      CHECK(!guestSceneOn());
      // y la vuelta a casa de cada modo se cuenta
      consola("GUEST END");
      pasa(9000);
      CHECK(!gv.dex);
      consola("GUEST BACK " + std::to_string(4 + modo));
      gvDemoReport.mode = modo;
      CHECK(pasaHasta(30000, [] { wakeScreen(millis()); return guestReportOn(); }));
      pasa(6000);
      CHECK(gvReportRead);
      pasa(7000);
      CHECK(!guestReportOn());
      CHECK(!gvDemoReport.on);
    }
    // dormido, el juego es el de dormir; de dia, "dormir aqui" juega a la pelota
    saltaHoras(10);
    consola("GUEST FAKE 1 4");
    CHECK(hayInvitado());
    pasa(2500);
    toca(gv.drawnX, visitorGround(0) - 20);
    CHECK_EQ((int)gs.mode, (int)(guestNow() / 3600 % 24 < 19 ? GS_STAY : GS_NIGHT));
    guestStopScene();
  });
}

// ---- dos toques seguidos: el segundo no puede caer en lo que sale debajo del dedo ----
static void si_ya() { toca(BK_YES_X + BK_YN_W / 2, BK_BTN_Y + BK_BTN_H / 2); }
TEST(correo, un_doble_toque_no_manda_ni_elige_nada) {
  Par p = nuevas();
  ses(p.a, [] {
    abreAmigos(-1);
    fila(1), fila(MUR_CARD);  // la pagina del amigo sale bajo el dedo
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    espera();
    fila(MUR_CARD), casilla(0);
    CHECK_EQ((int)muStage, (int)MU_MESSENGER);
    espera();
    casilla(0), toca(233, 86 + 20);
    CHECK_EQ((int)muStage, (int)MU_PHRASE);
    espera();
    toca(233, 86 + 20), toca(CX - 168 + 42, 170);
    CHECK_EQ((int)muStage, (int)MU_STICKER);
    CHECK(!muAsk);
    espera();
    toca(CX - 168 + 42, 170), si_ya();
    CHECK(muAsk);
    CHECK_EQ((int)mailOutCount(muPid()), 0);
    contesta(true);
    CHECK_EQ((int)mailOutCount(muPid()), 1);
    fila(MUR_GIFT);  // justo tras el "si"
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    espera();
    const int antes = enMochila();
    fila(MUR_GIFT), espera(), casilla(0), espera();
    toca(CX - 144 + 48, 96 + 48), si_ya();
    CHECK(muAsk);
    CHECK_EQ(enMochila(), antes);
    atras(), atras(), atras(), espera();
    CHECK_EQ((int)muStage, (int)MU_FRIEND);
    fila(MUR_VISIT), si_ya();
    CHECK(muAsk);
    atras(), espera();
    fila(MUR_GUEST), toca(233, 92 + 40);
    CHECK_EQ((int)muStage, (int)MU_GUESTMODE);
    CHECK(!muAsk);
    espera();
    toca(233, 92 + 40), si_ya();
    CHECK(muAsk);
    CHECK_EQ((int)gst.pending.id, 0);
    contesta(true);
    CHECK(gst.pending.id != 0);
    recoge();
  });
  ses(p.b, [] {
    recoge();
    CHECK(llegaMensajero());
    for (int i = 0; i < 3 && !mv.invite; i++) {  // antes va la postal
      tocaMensajero();
      pasa(9000);
      despideMensajero();
      llegaMensajero();
    }
    CHECK(mv.invite);
    espera();
    toca((int)mv.x, visitorGround(0) - 20), pasa(450), toca(321, 278);  // doble toque lento sobre el mensajero
    CHECK(mailPanelOpen());
    CHECK(!muDeclineAsk);
    espera();
    toca(145, 278), casilla(0);  // "选一个"
    CHECK_EQ((int)muStage, (int)MU_GUESTSEND);
    CHECK(!muAsk);
    espera();
    const int fue = pet.speciesId;
    casilla(0), si_ya();
    CHECK(muAsk);
    CHECK(!gst.abroad.on);
    contesta(true);
    CHECK(pasaHasta(20000, [] { return friendsOpen && muStage == MU_GUESTSWAP; }));
    casilla(0);  // el selector acaba de salir solo
    CHECK_EQ((int)pet.speciesId, fue);
    espera(1500);
    casilla(0);
    pasa(440);  // la rejilla se va bajo el dedo: un doble toque lento tampoco vale
    CHECK(tapGuarded());
    toca(233, 250);
    CHECK(pet.speciesId != fue);
    CHECK(!actionUntil && !confirmUntil && !feedMenuUntil);
  });
}

// ---- lo que se ve y se toca alrededor del invitado y del mensajero ----
static std::vector<uint16_t> pantalla() {
  pasa(1200);
  return std::vector<uint16_t>(&gPanel.px[0][0], &gPanel.px[0][0] + sizeof(gPanel.px) / 2);
}
static void sinPregunta() {  // la del huevo del dia tapa la principal
  pasa(8000);
  if (eggsAsking()) eggsCancel();
  pasa(1500);
}
static void tocaInvitado() { toca(gv.drawnX, visitorGround(0) - 20); }

TEST(correo, el_invitado_no_roba_toques) {
  Placa p;
  p.enciende([] {
    conCompa();
    sinPregunta();
    consola("GUEST FAKE 0 4");
    CHECK(hayInvitado());
    pasa(2500);
    tocaInvitado();
    CHECK(guestSceneOn());
    desliza(380, 390, 80, 390);  // se deja el juego
    CHECK(!guestSceneOn());
    tocaInvitado();  // el toque que ya venia
    CHECK(!guestSceneOn());
    pasa(2000);
    consola("MAIL FAKE c");
    CHECK(llegaMensajero());
    tocaMensajero();
    CHECK(mailPanelOpen());
    tocaInvitado();
    CHECK(!guestSceneOn());
    pasa(9000);  // la carta se cierra; el mensajero se queda un rato
    CHECK(mailVisitorBusy());
    CHECK(hayInvitado());
    mv.goal = mv.x = 100;
    gv.goal = gv.x = 360;
    pasa(1500);
    tocaInvitado();  // con correo abierto solo saluda
    CHECK(!guestSceneOn());
  });
}

TEST(correo, con_el_reloj_sin_confirmar_se_lee_lo_mismo) {
  Par p = nuevas();
  ses(p.a, [] {
    invita(GS_STAY);
    abreAmigos(0);
    const auto antes = pantalla();
    clockUnsure = true;
    CHECK(pantalla() == antes);
  });
  ses(p.b, [] {
    mandaCompa();
    recoge();
  });
  ses(p.a, [] { recoge(); });
  ses(p.b, [] {
    recoge();
    CHECK(gst.abroad.arrived);
    abreAmigos(-1);
    const auto antes = pantalla();
    clockUnsure = true;
    CHECK(pantalla() == antes);
  });
}

TEST(correo, la_cola_llena_de_postales_deja_sitio_a_invitar) {
  Par p = nuevas();
  ses(p.a, [] {
    gRed.internet = false;
    abreAmigos(0);
    for (int i = 0; i < 20 && !dice(S_ML_FULL); i++) muFi = 0, muKind = MT_CARD, muDex = pet.speciesId, muLevel = 1, muSend(), pasa(100);
    CHECK(dice(S_ML_FULL));
    fila(MUR_GUEST);
    espera();
    toca(233, 92 + 40);
    espera();
    contesta(true);
    CHECK(gst.pending.id != 0);
  });
}

TEST(correo, sin_poder_leer_la_memoria_no_se_pierde_nada) {
  Par p = nuevas();
  static std::string caja;
  ses(p.a, [] {  // un regalo en la cola, sin red
    gRed.internet = false;
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1;
    muSend();
    MailBox b;
    mailMyBox(b);
    pasa(500);
  });
  for (const char *k : { "out", "box" }) {
    mockNvsFail(k, 1000000);
    p.a.enciende([] {
      enRed();
      pasa(1500);
      const int hay = enMochila();
      muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1;
      muSend();  // no se sabe que hay en la cola: no sale nada de la mochila
      CHECK_EQ(enMochila(), hay);
      CHECK(mailOutHas(12345));  // ni se da nada por entregado
      MailMsg m;
      m.type = MT_CARD;
      CHECK(!mailFakeArrival(m));
      MailBox b;
      mailMyBox(b);  // ni se inventa otro buzon
    });
    mockNvsFail(nullptr, 0);
    p.a.enciende([] {
      pasa(1500);
      CHECK_EQ((int)mailOutCount(linkFriendAt(0).pid), 1);
    });
  }
}

TEST(correo, una_estancia_guardada_por_la_version_anterior_sigue) {
  Placa p;
  p.enciende([] {
    conCompa();
    GuestState s;
    s.version = 1;
    s.report.on = 1;
    s.report.dex = 4;
    s.report.mode = GS_STAY;
    s.report.end = guestNow();
    s.report.start = s.report.end - 3600;
    Preferences pr;
    pr.begin("mail", false);
    pr.putBytes("gst", &s, GUEST_V1_SIZE);
    pr.end();
  });
  p.enciende([] {
    CHECK(gst.report.on);
    CHECK_EQ((int)gst.report.dex, 4);
    CHECK(gst.report.met);
  });
}

TEST(correo, un_regalo_no_acaba_en_las_dos_mochilas) {
  // confirmado, pero la recogida llega a medias: no vuelve
  Par p = nuevas();
  ses(p.a, [] { muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend(); recoge(); });
  ses(p.b, [] {
    recoge();
    CHECK(llegaMensajero());
    tocaMensajero();
  });
  gModoRed = RED_CORTADA;
  p.a.hora += 20 * 86400;
  ses(p.a, [] {
    recoge(), recoge();
    pasa(3000);
    CHECK_EQ(enMochila(), 4);
  });
  // sin red hasta que caduca: ya no sale, y vuelve a la mochila
  Par q = nuevas();
  ses(q.a, [] {
    gRed.internet = false;
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend();
    CHECK_EQ(enMochila(), 4);
    pasa(100);
    muFi = 0, muKind = MT_VISIT, muSend();
  });
  q.a.hora += 20 * 86400;
  ses(q.a, [] {
    recoge(), recoge();
    CHECK(pasaHasta(60000, [] { return enMochila() == 5; }));
    CHECK_EQ((int)mailOutCount(linkFriendAt(0).pid), 0);
  });
  ses(q.b, [] {
    recoge();
    CHECK(!mailVisitorBusy() && !llegaMensajero());
  });
}

TEST(correo, un_regalo_que_salio_y_nadie_recogio_vuelve_una_sola_vez) {
  Par p = nuevas();
  ses(p.a, [] {
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
  });
  static long antes;
  antes = std::ifstream(BUZON).seekg(0, std::ios::end).tellg();
  p.a.hora += 20 * 86400;
  ses(p.a, [] {
    recoge(), recoge();
    CHECK(pasaHasta(60000, [] { return enMochila() == 5; }));
    CHECK_EQ((long)std::ifstream(BUZON).seekg(0, std::ios::end).tellg(), antes);  // caducado: no sale mas
  });
}

TEST(correo, tras_volver_a_emparejarse_sale_otra_vez) {
  Par p = nuevas();
  ses(p.a, [] {
    muFi = 0, muKind = MT_CARD, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
    const long antes = std::ifstream(BUZON).seekg(0, std::ios::end).tellg();
    LinkFriend f;  // vuelven a emparejarse: otra clave
    Preferences pr;
    pr.begin("link", false);
    CHECK(pr.getBytes("f0", &f, sizeof(f)) == sizeof(f));
    f.key[0] ^= 1;
    pr.putBytes("f0", &f, sizeof(f));
    pr.end();
    mailRefreshFriends();
    recoge();
    CHECK((long)std::ifstream(BUZON).seekg(0, std::ios::end).tellg() > antes);
  });
}

TEST(correo, el_mensajero_se_deja_ver_y_tocar) {
  Placa p;
  p.enciende([] {
    conCompa();
    sinPregunta();
    consola("GUEST FAKE 0 4");
    CHECK(hayInvitado());
    consola("MAIL FAKE v");
    CHECK(llegaMensajero());
    Dado d(3);
    for (int i = 0; i < 8; i++) {  // donde estuvieran los otros dos, se aparta de ellos
      beh.x = beh.targetX = 100 + d(270);
      gv.goal = gv.x = 80 + d(300);
      mv.goal = mv.x = i % 2 ? beh.x : gv.x;
      pasa(300);
      float gx;
      if (fabsf(beh.x - gv.goal) < 100) continue;  // sin sitio para los tres
      CHECK(fabsf(mv.goal - beh.x) >= 89);
      if (guestSpot(gx)) CHECK(fabsf(mv.goal - gx) >= 89);
    }
    despideMensajero();
    consola("MAIL FAKE c");
    CHECK(llegaMensajero());
    pasa(1500);
    toca((mvLblX0 + mvLblX1) / 2, mvLblY0 + 8);  // el cartel tambien es suyo
    CHECK(mailPanelOpen());
    mv.until += 5;  // el reloj de prueba va de 20 en 20: que no caiga justo en la vuelta (eso es "la cerro un toque")
    CHECK(pasaHasta(30000, [] { return !mailPanelOpen(); }));
    CHECK(tapGuarded());  // se cerro sola: el toque que ya venia no vale
  });
}

TEST(correo, sin_poder_leer_los_amigos_no_se_pierde_ni_se_duplica) {
  Par p = nuevas();
  ses(p.a, [] {  // un regalo de A que llega y se confirma
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
  });
  ses(p.b, [] {
    recoge();
    CHECK(llegaMensajero());
    tocaMensajero();
    despideMensajero();
    muFi = 0, muKind = MT_CARD, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
  });
  p.a.hora += 20 * 86400;
  mockNvsFail("f0", 1000000);  // A arranca sin poder leer a su amigo
  ses(p.a, [] {
    recoge();
    CHECK_EQ(enMochila(), 4);  // no se sabe de quien es el acuse: el regalo no vuelve
    mockNvsFail(nullptr, 0);
    pasa(70000);  // vuelve a leer los amigos solo
    recoge(), recoge();
    CHECK_EQ(enMochila(), 4);
    CHECK(llegaMensajero());  // y la postal del amigo sigue ahi
  });
  mockNvsFail(nullptr, 0);
}

TEST(correo, sin_mochila_el_regalo_espera) {
  Par p = nuevas();
  ses(p.a, [] {
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
  });
  mockNvsFail("bag", 1000000);
  ses(p.b, [] {
    recoge();
    CHECK(pet.sinBolsa());
    CHECK(!llegaMensajero());  // ni se asoma: abrirlo lo perderia
  });
  mockNvsFail(nullptr, 0);
  ses(p.b, [] {
    const int antes = enMochila();
    CHECK(llegaMensajero());
    tocaMensajero();
    CHECK_EQ(enMochila(), antes + 1);
  });
}

TEST(correo, sin_tarjeta_el_cambio_de_companero_espera) {
  Placa p;
  p.enciende([] {
    conCompa();
    PetRec r;
    pet.exportRec(r);
    r.speciesId = 7;
    CHECK(farmPut(pet, r));
    gst.abroad = {};
    gst.abroad.on = 1;
    gst.abroad.dex = pet.speciesId;
    gst.abroad.needSwap = 1;
    gst.abroad.host = 1;
    gst.abroad.start = guestNow();
    gst.abroad.end = guestHour(guestNow()) + 20;
    guestSave();
    pet.give(ITEM_CANDY, 1);  // lo que pone SPEC no se guarda solo
    pet.flushSave();
  });
  p.conTarjeta = false;
  p.enciende([] {
    CHECK(!sdReady);
    pasa(8000);
    CHECK(gst.abroad.needSwap);  // sin ver la granja no se da por hecho
  });
  p.conTarjeta = true;
  p.enciende([] { CHECK(pasaHasta(30000, [] { wakeScreen(millis()); return friendsOpen && muStage == MU_GUESTSWAP; })); });
}

TEST(correo, la_pregunta_de_la_invitacion_se_va_con_el_mensajero) {
  Par p = nuevas();
  ses(p.a, [] { invita(GS_STAY); });
  ses(p.b, [] {
    recoge();
    CHECK(llegaMensajero());
    tocaMensajero();
    toca(321, 278);  // "下次吧"
    espera();
    CHECK(muDeclineAsk);
    // la pregunta se ve, con su SI y su NO
    CHECK(gPanel.px[BK_BTN_Y + BK_BTN_H / 2][BK_NO_X + BK_YN_W - 6] == (uint16_t)UI_BAR_BAD);
    saltaHoras(30);  // caduca sin contestar
    CHECK(pasaHasta(30000, [] { wakeScreen(millis()); return !mv.on || !mv.invite; }));
    CHECK(!muDeclineAsk);
  });
}

// lo que no se lee es del compañero (su nombre): la mochila si se guarda, asi que el regalo no espera a otro arranque
TEST(correo, un_regalo_devuelto_llega_aunque_no_se_lea_el_nombre) {
  Par p = nuevas();
  ses(p.a, [] {
    muFi = 0, muKind = MT_GIFT, muItem = ITEM_CANDY, muDex = pet.speciesId, muLevel = 1, muSend();
    recoge();
    CHECK_EQ(enMochila(), 4);
    pet.rename("Ascua");
    pet.markDirty(), pet.flushSave();
  });
  p.a.hora += 20 * 86400;
  mockNvsFail("?nick", 100000);
  ses(p.a, [] {
    CHECK(pet.aMedias() && !pet.sinBolsa());
    recoge(), recoge();
    CHECK(pasaHasta(60000, [] { return enMochila() == 5; }));
  });
  mockNvsFail(nullptr, 0);
  p.a.enciende([] { pasa(500); CHECK_EQ(enMochila(), 5); });
}
// una visita no se abre: la grabacion del amigo suena la primera vez que se toca al que la trae, y solo esa
TEST(correo, la_voz_del_amigo_suena_una_vez_por_visita) {
  Placa p;
  p.enciende([] {
    conCompa();
    sinPregunta();
    audioSetEnabled(true);
    consola("MAIL FAKE v");
    CHECK(llegaMensajero());
    CHECK(pasaHasta(30000, [] { return mv.phase == MV_STAY; }));
    char ruta[32];
    voicePath(ruta, sizeof(ruta), mv.m.from, VOICE_VISIT);
    const uint32_t n = 3200, h[] = { 0x46464952, 36 + n, 0x45564157, 0x20746d66, 16, 0x00010001, VOICE_RATE, VOICE_RATE * 2, 0x00100002, 0x61746164, n };
    SD_MMC.mkdir("/voice");
    *strrchr(ruta, '/') = 0;
    SD_MMC.mkdir(ruta);
    voicePath(ruta, sizeof(ruta), mv.m.from, VOICE_VISIT);
    File f = SD_MMC.open(ruta, FILE_WRITE);
    f.write((const uint8_t *)h, sizeof(h));
    const std::string muestras(n, 7);
    f.write((const uint8_t *)muestras.data(), n);
    f.close();
    CHECK_EQ(gVoces, 0u);
    for (int i = 0; i < 3; i++) {
      beh.x = beh.targetX = mv.x < CX ? 380 : 90;  // el suyo, lejos: el toque es del otro
      toca(mv.x, visitorGround(0) - 40);
      pasa(1500);
      CHECK_EQ(gVoces, 1u);
      CHECK(!gVozMensaje);  // esta, al volumen de siempre
    }
  });
}
