// mailbox.cpp: lo que llega se guarda una vez, aunque se vaya la luz a media escritura o no quepa (criterios N3)
#include "framework.h"
#include <map>
#include <set>
#include "../mailbox.cpp"

// los amigos (link.cpp lleva la radio): dos, con su clave
static LinkFriend amigos[2];
void linkFriendsLoad() {}
uint8_t linkFriendCount() { return 2; }
bool linkFriendRam(uint8_t) { return false; }
bool linkFriendsLost() { return false; }
const LinkFriend &linkFriendAt(uint8_t i) { return amigos[i]; }
static std::string yo;  // el nombre que puso el niño ("": ninguno)
const char *linkMyName() { return yo.empty() ? "Trainer" : yo.c_str(); }
static uint32_t yoV;  // y de cuando es
LinkTag linkMyTag() {
  LinkTag t = { yoV, "" };
  strncpy(t.s, linkMyName(), LINK_NAME);
  return t;
}
static std::vector<std::pair<uint64_t, std::string>> dichos;  // lo que se le dice a link.cpp
void linkSetFriendName(uint64_t pid, const LinkTag &t, bool enPersona) {
  CHECK(!enPersona);
  dichos.push_back({ pid, t.s });
}

static void enciende() {  // como un arranque: solo queda lo que hay en la NVS
  frN = inN = 0;
  memset(inq, 0, sizeof(inq));
  memset(outq, 0, sizeof(outq));
  seen = MailSeen();
  miTag = {};
  cursor = 0;
  outPend = inPend = false;
  outFailAt = 0;
  blobRepair();
  mailBegin();
}

static void empieza() {
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCutAt(0);
  for (int i = 0; i < 2; i++) {
    amigos[i] = LinkFriend();
    amigos[i].pid = 0x1000 + i;
    memset(amigos[i].key, 7 + i, LINK_KEY);
  }
  enciende();
  MailBox b = {};
  strcpy(b.url, "https://ejemplo.test");
  strcpy(b.box, "tp0123456789abcdef0123");
  for (auto &a : amigos) mailSetFriendBox(a.pid, b);
}

static std::string carta(uint32_t id) {  // un regalo del primer amigo, como sale del buzon
  MailMsg m;
  m.type = MT_GIFT;
  m.id = id;
  m.from = amigos[0].pid;
  m.species = 25;
  m.level = 5;
  m.item = 1;
  m.qty = 1;
  uint8_t claro[MAIL_MSG_LEN], nonce[MAIL_NONCE] = { (uint8_t)id }, cerrado[MAIL_SEALED_MAX];
  mailEncode(claro, m);
  char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
  b64Encode(cerrado, mailSeal(amigos[0].key, nonce, claro, sizeof(claro), cerrado), b64, sizeof(b64));
  return b64;
}

static int acuses() {
  int n = 0;
  for (auto &o : outq) n += o.on && o.msg.type == MT_ACK;
  return n;
}

TEST(mailbox, un_corte_al_recibir_o_al_abrir_no_repite_ni_pierde_regalos) {
  int cortes = 0;
  for (int corte = 1; corte < 60; corte++)
    for (int otro = 0; otro < 6; otro++) {  // y otro al arrancar
      empieza();
      std::map<uint32_t, int> abiertas;
      uint32_t abriendo = 0;
      auto abre = [&] {  // como mail_ui: a la mochila y luego fuera de la cola
        MailMsg m;
        if (!mailPeekArrival(m)) return false;
        abiertas[abriendo = m.id]++;
        mailPopArrivalId(m.id);
        abriendo = 0;
        return true;
      };
      const uint32_t IDS[] = { 11, 12, 13, 14 };
      mockNvsCutAt(corte);
      bool cortado = false;
      try {
        for (int i = 0; i < 3; i++) received(1000, carta(IDS[i]).c_str(), false);
        abre();
        received(1000, carta(IDS[3]).c_str(), false);
        abre();
      } catch (MockCut &) { cortado = true; }
      cortes += cortado;
      const uint32_t aMedias = abriendo;  // el que se abria al irse la luz puede volver: mejor uno de mas
      mockNvsCutAt(otro);
      try { enciende(); } catch (MockCut &) {}
      mockNvsCutAt(0);
      enciende();
      for (uint32_t id : IDS) received(1000, carta(id).c_str(), false);  // el buzon los da otra vez: el cursor no se guardo
      while (abre()) {}
      for (uint32_t id : IDS) {
        CHECK(abiertas[id] >= 1);
        CHECK(abiertas[id] <= (id == aMedias ? 2 : 1));
      }
    }
  CHECK(cortes > 100);
}

TEST(mailbox, si_no_cabe_no_se_confirma_y_lo_de_antes_sigue) {
  empieza();
  received(1000, carta(21).c_str(), false);
  received(1000, carta(22).c_str(), false);
  CHECK_EQ(inN, 2);
  CHECK_EQ(acuses(), 2);
  mockNvsFull(true);
  received(1000, carta(23).c_str(), false);
  CHECK_EQ(inN, 2);       // como si no hubiera llegado...
  CHECK_EQ(acuses(), 2);  // ...y el amigo lo vuelve a mandar
  mailPopArrivalId(21);
  enciende();
  CHECK_EQ(inN, 2);  // la cuenta nueva con la cola vieja perdia la 22
  CHECK_EQ(inq[1].id, 22u);
  mockNvsFull(false);
  received(1000, carta(23).c_str(), false);
  CHECK_EQ(inN, 3);
}

TEST(mailbox, las_colas_de_antes_se_leen_igual) {  // con restos detras de la cuenta
  empieza();
  MailMsg q[MAIL_INQ];
  for (int i = 0; i < MAIL_INQ; i++) { q[i].id = 31 + i; q[i].from = amigos[0].pid; }
  Preferences p;
  p.begin("mail");
  p.putBytes("in", q, sizeof(q));
  p.putUChar("inN", 3);
  p.end();
  enciende();
  CHECK_EQ(inN, 3);
  CHECK_EQ(inq[2].id, 33u);
}

TEST(mailbox, al_olvidar_a_un_amigo_se_borra_solo_su_buzon) {
  empieza();
  size_t antes = mockNvsKeyCount("mail");
  mailForget(amigos[0].pid);
  CHECK_EQ(mockNvsKeyCount("mail"), antes - 1);
  mailRefreshFriends();
  CHECK(!mailFriendReady(amigos[0].pid));
  CHECK(mailFriendReady(amigos[1].pid));
}

// la espera tras un fallo vale desde el mismo milisegundo, sea par o impar (y en el 0)
TEST(mailbox, si_no_cabe_no_se_reescribe_enseguida) {
  for (uint32_t t : { 0u, 1000u, 1001u, 0xFFFFFFFFu }) {
    mockSetMillis(5000);
    empieza();
    mailTick(1800000000u);
    mockSetMillis(t);
    mockNvsFull(true);
    MailMsg m;
    m.type = MT_ACK;
    CHECK(!mailSend(amigos[0].pid, m, nullptr, true));
    CHECK(outFailAt && millis() - outFailAt < 1000);
    mockNvsFull(false);
  }
  mockSetMillis(0);
}

// ---- lo que sabe recibir cada amigo (la fila "语音") ----

static const uint8_t DE_FABRICA = mailMyCaps;  // con el buzon de config.h (ntfy.sh)

static bool escribe(uint32_t id, int caps, bool otraVez = false, uint8_t tipo = MT_ACK) {  // una carta del primer amigo; caps -1: de un programa de antes
  MailMsg m;
  m.type = tipo, m.id = id, m.from = amigos[0].pid, m.species = 25, m.phrase = 1;
  uint8_t claro[MAIL_MSG_LEN + 1], nonce[MAIL_NONCE] = { (uint8_t)id }, cerrado[MAIL_SEALED_MAX];
  mailEncode(claro, m);
  claro[MAIL_MSG_LEN] = (uint8_t)caps;
  char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
  b64Encode(cerrado, mailSeal(amigos[0].key, nonce, claro, caps < 0 ? MAIL_MSG_LEN : MAIL_MSG_LEN + 1, cerrado), b64, sizeof(b64));
  received(1000, b64, otraVez);
  return mailFriendVoice(amigos[0].pid);
}

TEST(mailbox, la_voz_solo_a_quien_la_sabe_recibir) {
  empieza();
  const uint64_t uno = amigos[0].pid, dos = amigos[1].pid;
  CHECK(!mailFriendVoice(uno));  // aun no se sabe
  CHECK(!escribe(1, -1));
  CHECK(!escribe(2, 0));
  CHECK(escribe(3, MAIL_CAP_VOICE));
  CHECK(!mailFriendVoice(dos));  // solo el
  enciende();
  CHECK(mailFriendVoice(uno));  // y se recuerda
  CHECK(escribe(4, -1, true));  // una de antes que se relee no lo quita
  CHECK(!escribe(5, -1));       // volvio a un programa de antes
  CHECK(escribe(7, MAIL_CAP_VOICE, true));  // una que llego tarde al buzon si cuenta
  CHECK(escribe(6, 0xFF) && fr[0].caps == 0x7F);  // lo de mas adelante no se confunde con "ya dicho"
  MailBox b = fr[0].box;
  strcpy(b.url, "https://ntfy.sh");
  mailSetFriendBox(uno, b);
  CHECK(!mailFriendVoice(uno));
  mailForget(uno);
  mailRefreshFriends();
  CHECK_EQ((int)fr[0].caps, 0);
  enciende();
  CHECK_EQ((int)fr[0].caps, 0);
}

TEST(mailbox, al_olvidado_no_se_le_escribe_mas) {  // ni queda su clave en la NVS
  empieza();
  self = 0x99;
  int cartas = 0;
  gMockHttp = [&](const std::string &m, const std::string &) { return m == "POST" ? cartas++, 200 : 500; };
  const uint8_t antes = mailMyCaps, n = frN;
  mailMyCaps = MAIL_CAP_VOICE;
  for (uint8_t i = 0; i < n; i++) capsPon(fr[i], MAIL_CAP_VOICE | CAPS_DICHO);
  mailForget(amigos[0].pid);
  CHECK_EQ((int)frN, n - 1);
  CHECK(!mailFriendReady(amigos[0].pid) && mailFriendVoice(amigos[1].pid));
  mailNetSync();
  CHECK_EQ(cartas, 0);
  char k[16];
  boxKey(amigos[0].pid, k);
  k[0] = 'c';
  Preferences p;
  p.begin("mail", true);
  CHECK(!p.isKey(k));
  p.end();
  mailMyCaps = antes;
  gMockHttp = nullptr;
  self = 0;
}

TEST(mailbox, un_amigo_recien_hecho_tambien_lo_dice) {  // al verse aun no esta en la lista del correo
  empieza();
  const MailBox b = fr[0].box;
  mockNvsReset();
  enciende();
  frN = 0;
  mailSetFriendBox(amigos[0].pid, b);
  mailSetFriendCaps(amigos[0].pid, MAIL_CAP_VOICE);
  mailRefreshFriends();
  CHECK(mailFriendVoice(amigos[0].pid) && !mailFriendVoice(amigos[1].pid));
  capsPon(fr[0], fr[0].caps | CAPS_DICHO);
  frN = 0;
  mailSetFriendCaps(amigos[0].pid, MAIL_CAP_VOICE);  // verse otra vez no repite el saludo
  mailRefreshFriends();
  CHECK_EQ((int)fr[0].caps, MAIL_CAP_VOICE | CAPS_DICHO);
}

TEST(mailbox, al_verse_se_dice_lo_que_se_sabe_recibir) {
  empieza();
  MailBox b = fr[0].box, r;
  uint8_t w[MAIL_WIRE_MAX], caps = 9;
  LinkTag nom;
  mailMyCaps = MAIL_CAP_VOICE;
  const size_t todo = mailBoxToWire(b, w, sizeof(w)), n = todo - 5 - strlen("Trainer");
  CHECK(mailBoxFromWire(w, todo, r, &caps, &nom) && !strcmp(nom.s, "Trainer"));
  for (size_t k = n; k < todo; k++) CHECK(mailBoxFromWire(w, k, r, &caps, &nom) && !nom.s[0]);  // cortado, o sin nombre
  mailMyCaps = 0;
  CHECK(mailBoxFromWire(w, n, r, &caps) && !strcmp(r.url, b.url) && !strcmp(r.box, b.box));
  CHECK_EQ((int)caps, MAIL_CAP_VOICE);
  CHECK(mailBoxFromWire(w, n - 1, r, &caps));  // de un programa de antes
  CHECK_EQ((int)caps, 0);
  memset(b.url, 'a', sizeof(b.url) - 1), memcpy(b.url, "https://", 8);  // lo mas largo tambien cabe
  memset(b.box, 'b', sizeof(b.box) - 1), memset(b.auth, 'c', sizeof(b.auth) - 1);
  yo = "ABCDEFGHIJKLMNOP", yoV = 7;
  mailRefreshFriends();
  CHECK_EQ(mailBoxToWire(b, w, sizeof(w)), sizeof(w));
  CHECK(mailBoxFromWire(w, sizeof(w), r, &caps, &nom) && nom.s == yo && nom.v == 7 && !strcmp(r.auth, b.auth));
  yo = "", yoV = 0;
  mailSetFriendCaps(amigos[1].pid, MAIL_CAP_VOICE);
  CHECK(mailFriendVoice(amigos[1].pid) && !mailFriendVoice(amigos[0].pid));
}

TEST(mailbox, saluda_una_vez_y_solo_con_buzon_propio) {
  empieza();
  self = 0x99;
  int cartas = 0, codigo = 200;
  gMockHttp = [&](const std::string &m, const std::string &) {
    if (m != "POST") return 500;
    cartas += codigo == 200;
    return codigo;
  };
  mailMyCaps = DE_FABRICA;
  mailNetSync();
  CHECK_EQ(cartas, 0);  // con ntfy, nada
  mailMyCaps = MAIL_CAP_VOICE;
  MailMsg m;
  m.type = MT_CARD, m.species = 25;
  for (int k = 0; k < MAIL_OUTQ - MAIL_OUT_RESERVE; k++) CHECK(mailSend(amigos[0].pid, m));
  codigo = 500;
  mailNetSync();
  CHECK_EQ(acuses(), 0);  // llena y sin salir: no quita el sitio de las estancias
  codigo = 200;
  memset(outq, 0, sizeof(outq));
  mailNetSync();
  CHECK_EQ(cartas, 2);  // una a cada uno
  CHECK_EQ(acuses(), 0);
  mailNetSync();
  enciende();
  self = 0x99;
  mailNetSync();
  CHECK_EQ(cartas, 2);
  escribe(8, -1);  // y su carta no hace que se repita
  mailNetSync();
  CHECK_EQ(cartas, 2);
  mailMyCaps = 0;
  gMockHttp = nullptr;
}

TEST(mailbox, un_buzon_que_rechaza_la_voz_solo_para_a_ese_amigo) {
  empieza();
  self = 0x99;
  const uint64_t uno = amigos[0].pid, dos = amigos[1].pid;
  for (uint8_t i = 0; i < frN; i++) mailSetFriendCaps(fr[i].pid, MAIL_CAP_VOICE);
  MailBox b = fr[1].box;
  strcpy(b.url, "https://otro.test");
  mailSetFriendBox(dos, b);
  int codigo = 404, aUno = 0, aDos = 0;
  gMockHttp = [&](const std::string &m, const std::string &u) {
    if (m != "POST" || u.find("/blob/") == std::string::npos) return m == "POST" ? 200 : 500;
    if (u.find("ejemplo.test") != std::string::npos) return aUno++, codigo;
    return aDos++, 200;
  };
  uint32_t ids[3] = { 11, 12, 13 };
  auto manda = [&](int k, uint64_t a) {
    MailMsg m;
    m.type = MT_VOICE, m.id = ids[k], m.species = 25;
    CHECK(mailSend(a, m));
  };
  auto vueltas = [&](int n) {  // la red y, como el bucle, la tarjeta
    while (n--) {
      mailNetSync();
      const uint32_t id = mailVoiceWanted();
      if (id) mailVoiceGive(id, (uint8_t *)calloc(1, VOX_PRE + VOX_SEAL + VOX_BYTES(100)), VOX_BYTES(100));
    }
  };
  manda(0, uno);
  vueltas(4);
  CHECK_EQ(aUno, 1);
  CHECK(!mailFriendVoice(uno) && mailFriendVoice(dos));
  manda(1, dos);  // al otro sale ya
  vueltas(4);
  CHECK_EQ(aDos, 1);
  mailRefreshFriends();  // la espera no se pierde
  mockAdvanceMillis(4 * 3600000UL - 1000);
  vueltas(3);
  CHECK_EQ(aUno, 1);
  mockAdvanceMillis(2000);
  CHECK(mailFriendVoice(uno));
  codigo = -11;  // ahora es la red: al minuto otra vez, y la fila sigue
  vueltas(3);
  CHECK_EQ(aUno, 2);
  CHECK(mailFriendVoice(uno));
  mockAdvanceMillis(61000);
  codigo = 200;
  vueltas(3);
  CHECK_EQ(aUno, 3);
  CHECK(mailFriendVoice(uno));
  codigo = 404;
  manda(2, uno);
  vueltas(3);
  CHECK(!mailFriendVoice(uno));
  strcpy(b.url, "https://nuevo.test");  // estrena buzon: se le vuelve a ofrecer
  mailSetFriendBox(uno, b);
  CHECK(mailFriendVoice(uno));
  fr[0].subeFallo = millis(), fr[0].subeEspera = VOZ_NO_MS;
  mockAdvanceMillis(VOZ_NO_MS + 1000);
  mailTick(1000);
  mockAdvanceMillis((uint32_t)(0u - VOZ_NO_MS - 500));  // casi 50 dias despues, millis() ha dado la vuelta
  CHECK(mailFriendVoice(uno));
  gMockHttp = nullptr;
  self = 0;
  mockSetMillis(0);
}

// ---- los nombres ----

static void escribeN(uint32_t id, const char *nombre, uint32_t v, bool otraVez = false) {  // el primer amigo, con su nombre detras
  MailMsg m;
  m.type = MT_ACK, m.id = id, m.from = amigos[0].pid;
  LinkTag t = { v, "" };
  strcpy(t.s, nombre);
  uint8_t claro[MAIL_PLAIN_MAX], nonce[MAIL_NONCE] = { (uint8_t)id }, cerrado[MAIL_SEALED_MAX];
  mailEncode(claro, m);
  char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
  b64Encode(cerrado, mailSeal(amigos[0].key, nonce, claro, mailTail(claro, 0, t), cerrado), b64, sizeof(b64));
  received(1000, b64, otraVez);
}
static std::string ultimo() {  // lo que se le dijo a link.cpp en esta vuelta del bucle
  dichos.clear();
  mailTick(1000);
  CHECK(dichos.size() <= 1);
  CHECK(dichos.empty() || dichos[0].first == amigos[0].pid);
  return dichos.empty() ? "-" : dichos[0].second;
}

TEST(mailbox, el_nombre_que_dice_un_amigo_en_una_carta) {
  empieza();
  CHECK(ultimo() == "-");
  escribeN(1, "BOB", 100);
  mailRefreshFriends();  // entre medias no se pierde
  CHECK(ultimo() == "BOB" && ultimo() == "-");
  escribe(2, 0);  // de un programa de antes: no dice nada, y no lo quita
  escribeN(3, "", 300);
  CHECK(ultimo() == "-");
  escribeN(4, "ZED", 200);
  CHECK(ultimo() == "ZED");
  for (int k = 0; k < 2; k++) {  // las dos, releidas en cada recogida: ni parpadea
    escribeN(1, "BOB", 100, true);
    CHECK(ultimo() == "-");
    escribeN(4, "ZED", 200, true);
    CHECK(ultimo() == "-");
  }
  escribeN(5, "ANA", 150);  // una de antes que llega tarde
  CHECK(ultimo() == "-");
  escribeN(6, "BOB", 201);  // y vuelve al primero
  CHECK(ultimo() == "BOB");
}

TEST(mailbox, mi_nombre_nuevo_se_dice_una_vez_a_cada_amigo) {
  for (uint8_t caps : { (uint8_t)0, (uint8_t)MAIL_CAP_VOICE }) {  // con ntfy tambien
    empieza();
    yo = "", yoV = 0;
    self = 0x99;
    int cartas = 0, codigo = 200;
    gMockHttp = [&](const std::string &m, const std::string &) { return m == "POST" ? cartas += codigo == 200, codigo : 500; };
    mailMyCaps = caps;
    mailRefreshFriends();
    mailNetSync();
    CHECK_EQ(cartas, caps ? 2 : 0);  // el saludo de siempre
    cartas = 0;
    yo = "BOB", yoV = 100;
    mailTellName();
    CHECK_STREQ(miTag.s, "BOB");
    CHECK(mailSyncWanted());
    codigo = 500;
    mailNetSync();  // no sale: se queda esperando, tambien tras apagar
    enciende();
    self = 0x99;
    codigo = 200;
    mailNetSync();
    CHECK_EQ(cartas, 2);
    mailNetSync();
    enciende();
    self = 0x99;
    mailNetSync();
    CHECK_EQ(cartas, 2);
    yo = "", yoV = 101;  // otra vez el de fabrica: ellos tienen "BOB", hay que decirlo, aunque se apague antes
    mailTellName();
    enciende();
    self = 0x99;
    mailNetSync();
    CHECK_EQ(cartas, 4);
  }
  mailMyCaps = 0;
  gMockHttp = nullptr;
  self = 0;
}
