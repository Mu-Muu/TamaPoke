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

static void enciende() {  // como un arranque: solo queda lo que hay en la NVS
  frN = inN = 0;
  memset(inq, 0, sizeof(inq));
  memset(outq, 0, sizeof(outq));
  seen = MailSeen();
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
