// Correo con amigos lejos (mail.h): mensajes, cifrado y firma, base64, reintentos y repetidos.
#include "framework.h"
#include "../mail.h"
#include "../guest.h"
#include "../linkproto.h"
#include <cstring>
#include <string>

static std::string hexs(const uint8_t *d, size_t n) {
  static const char *H = "0123456789abcdef";
  std::string s;
  for (size_t i = 0; i < n; i++) { s += H[d[i] >> 4]; s += H[d[i] & 15]; }
  return s;
}

TEST(mail, el_mensaje_va_y_vuelve) {
  MailMsg m;
  m.type = MT_GIFT; m.id = 0xDEADBEEF; m.from = 0x1122334455667788ull; m.species = 1025; m.shiny = 1;
  m.level = 178; m.phrase = 11; m.sticker = 7; m.item = 9; m.qty = 2; m.ackOf = 0x01020304;
  uint8_t b[MAIL_MSG_LEN];
  CHECK_EQ(mailEncode(b, m), (size_t)MAIL_MSG_LEN);
  MailMsg r;
  CHECK(mailDecode(b, sizeof(b), r));
  CHECK(r.type == MT_GIFT && r.id == 0xDEADBEEF && r.from == 0x1122334455667788ull && r.species == 1025);
  CHECK(r.shiny == 1 && r.level == 178 && r.phrase == 11 && r.sticker == 7 && r.item == 9 && r.qty == 2);
  CHECK(r.ackOf == 0x01020304u);
  b[0] = MAIL_VER + 1;
  CHECK(!mailDecode(b, sizeof(b), r));  // otra version: no
  b[0] = MAIL_VER;
  b[1] = 9;
  CHECK(!mailDecode(b, sizeof(b), r));  // tipo desconocido: no
  CHECK(!mailDecode(b, MAIL_MSG_LEN - 1, r));
}

TEST(mail, hmac_sha256_vector_rfc4231) {
  uint8_t key[20];
  memset(key, 0x0b, sizeof(key));
  uint8_t out[32];
  mailHmac(key, sizeof(key), (const uint8_t *)"Hi There", 8, out);
  CHECK(hexs(out, 32) == "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7");
}

TEST(mail, sellado_se_abre_con_la_misma_clave) {
  uint8_t key[16], nonce[MAIL_NONCE];
  for (int i = 0; i < 16; i++) key[i] = (uint8_t)(i * 7 + 1);
  for (int i = 0; i < MAIL_NONCE; i++) nonce[i] = (uint8_t)(200 - i);
  uint8_t msg[MAIL_MSG_LEN];
  MailMsg m;
  m.type = MT_CARD; m.id = 42; m.phrase = 3;
  mailEncode(msg, m);
  uint8_t sealed[MAIL_SEALED_MAX];
  size_t n = mailSeal(key, nonce, msg, sizeof(msg), sealed);
  CHECK_EQ(n, (size_t)(MAIL_NONCE + MAIL_MSG_LEN + MAIL_TAG));
  CHECK(memcmp(sealed + MAIL_NONCE, msg, sizeof(msg)) != 0);  // no va en claro
  uint8_t back[64];
  size_t bn = 0;
  CHECK(mailOpen(key, sealed, n, back, bn));
  CHECK_EQ(bn, (size_t)MAIL_MSG_LEN);
  CHECK(memcmp(back, msg, bn) == 0);
  // cambiar un byte (del cifrado, del nonce o de la etiqueta): no abre
  for (size_t pos : { (size_t)0, (size_t)MAIL_NONCE + 3, n - 1 }) {
    uint8_t t[MAIL_SEALED_MAX];
    memcpy(t, sealed, n);
    t[pos] ^= 0x10;
    CHECK(!mailOpen(key, t, n, back, bn));
  }
  uint8_t otra[16];
  memcpy(otra, key, 16);
  otra[5] ^= 1;
  CHECK(!mailOpen(otra, sealed, n, back, bn));  // otra pareja: no
  CHECK(!mailOpen(key, sealed, MAIL_NONCE + MAIL_TAG - 1, back, bn));
}

TEST(mail, base64_ida_y_vuelta) {
  const char *v[][2] = { { "", "" }, { "f", "Zg==" }, { "fo", "Zm8=" }, { "foo", "Zm9v" }, { "foobar", "Zm9vYmFy" } };
  for (auto &p : v) {
    char out[32];
    size_t n = b64Encode((const uint8_t *)p[0], strlen(p[0]), out, sizeof(out));
    CHECK(std::string(out, n) == p[1]);
    uint8_t back[32];
    size_t bn = b64Decode(p[1], back, sizeof(back));
    CHECK(std::string((const char *)back, bn) == p[0]);
  }
  uint8_t bin[MAIL_SEALED_MAX];
  for (int i = 0; i < MAIL_SEALED_MAX; i++) bin[i] = (uint8_t)(i * 37);
  char txt[200];
  size_t tn = b64Encode(bin, sizeof(bin), txt, sizeof(txt));
  CHECK(tn > 0);
  uint8_t back[MAIL_SEALED_MAX];
  CHECK_EQ(b64Decode(txt, back, sizeof(back)), sizeof(bin));
  CHECK(memcmp(back, bin, sizeof(bin)) == 0);
  CHECK_EQ(b64Decode("Zm9", back, sizeof(back)), (size_t)0);    // largo malo
  CHECK_EQ(b64Decode("Zm!v", back, sizeof(back)), (size_t)0);   // caracter malo
  char poco[4];
  CHECK_EQ(b64Encode((const uint8_t *)"foo", 3, poco, sizeof(poco)), (size_t)0);  // no cabe
}

TEST(mail, nombres_de_buzon) {
  CHECK(mailBoxValid("tp3f9a01c2d4e5"));
  CHECK(mailBoxValid("ABC_def-123"));
  CHECK(!mailBoxValid("short"));
  CHECK(!mailBoxValid("tiene espacio"));
  CHECK(!mailBoxValid("a/b/../../etc"));
  CHECK(!mailBoxValid(nullptr));
}

TEST(mail, se_repite_hasta_el_acuse_y_luego_se_deja) {
  MailOut o;
  o.on = true;
  o.msg.type = MT_GIFT;
  o.msg.id = 77;
  o.firstAt = o.nextAt = 1000;
  CHECK(mailOutDue(o, 1000));
  mailOutSent(o, 1000);
  CHECK(o.on);
  CHECK(!mailOutDue(o, 1000 + MAIL_RESEND_S - 1));
  CHECK(mailOutDue(o, 1000 + MAIL_RESEND_S));
  CHECK(!mailOutExpired(o, 1000 + MAIL_GIVEUP_S - 1));
  CHECK(mailOutExpired(o, 1000 + MAIL_GIVEUP_S));
  CHECK(!mailOutAcked(o, 78));
  CHECK(mailOutAcked(o, 77));
  CHECK(!o.on);
  CHECK(!mailOutAcked(o, 77));  // un acuse repetido no hace nada
  MailOut v;  // una visita sale una vez y ya
  v.on = true;
  v.msg.type = MT_VISIT;
  mailOutSent(v, 5);
  CHECK(!v.on);
  CHECK(!mailOutExpired(v, 5 + MAIL_GIVEUP_S));
}

TEST(mail, un_regalo_caducado_espera_a_recoger_el_buzon) {
  MailOut o;
  o.on = true;
  o.msg.type = MT_GIFT;
  o.firstAt = o.nextAt = 1000;
  uint32_t fin = 1000 + MAIL_GIVEUP_S;
  CHECK(!mailOutRefundReady(o, fin - 1, fin));       // aun no caduca
  CHECK(mailOutRefundReady(o, fin, 0));              // nunca llego a su buzon: vuelve ya
  mailOutSent(o, 1000);
  CHECK(!mailOutRefundReady(o, fin + 5, 0));         // salio: sin recoger desde que se encendio, no
  CHECK(!mailOutRefundReady(o, fin + 5, fin - 1));   // una recogida de antes del plazo no cuenta
  CHECK(mailOutRefundReady(o, fin + 5, fin));        // recogido con el plazo pasado y sin acuse: vuelve
  CHECK(mailPollComplete(200, true, MAIL_GET_MAX - 1));
  CHECK(!mailPollComplete(200, true, MAIL_GET_MAX));   // vino llena: puede quedar su acuse
  CHECK(!mailPollComplete(200, false, 3));             // cortada
  CHECK(!mailPollComplete(500, true, 0));
  MailOut c;  // una postal caducada se quita sin esperar
  c.on = true;
  c.msg.type = MT_CARD;
  c.firstAt = 1000;
  mailOutSent(c, 1000);
  CHECK(mailOutRefundReady(c, fin, 0));
}

TEST(mail, un_repetido_se_reconoce) {
  MailSeen s;
  CHECK(!s.seen(5));
  s.add(5);
  CHECK(s.seen(5));
  for (uint32_t i = 100; i < 100 + MAIL_SEEN; i++) s.add(i);
  CHECK(!s.seen(5));  // los mas viejos salen
  CHECK(s.seen(100 + MAIL_SEEN - 1));
}

TEST(mail, lineas_de_ntfy) {
  uint32_t t = 0;
  char m[64];
  CHECK(mailParseLine("{\"id\":\"abc\",\"time\":1794782000,\"event\":\"message\",\"topic\":\"tpx\",\"message\":\"Zm9v\"}", t, m, sizeof(m)));
  CHECK_EQ(t, (uint32_t)1794782000);
  CHECK(std::string(m) == "Zm9v");
  CHECK(!mailParseLine("{\"id\":\"k\",\"time\":1,\"event\":\"keepalive\",\"topic\":\"tpx\"}", t, m, sizeof(m)));
  CHECK(!mailParseLine("{\"id\":\"o\",\"time\":1,\"event\":\"open\"}", t, m, sizeof(m)));
  CHECK(!mailParseLine("no es json", t, m, sizeof(m)));
}

// una visita (o un acuse) que no puede salir, a un amigo olvidado o con el buzon caido, ocupaba un
// sitio de la cola para siempre: con 8 asi ya no salia nada mas ("信太多了")
TEST(mail, lo_que_no_sale_tampoco_se_queda_para_siempre) {
  for (uint8_t tipo : { (uint8_t)MT_VISIT, (uint8_t)MT_ACK, (uint8_t)MT_CARD, (uint8_t)MT_GIFT }) {
    MailOut o;
    o.on = true;
    o.msg.type = tipo;
    o.firstAt = o.nextAt = 1800000000u;
    CHECK(!mailOutExpired(o, 1800000000u + MAIL_GIVEUP_S - 1));
    CHECK(mailOutExpired(o, 1800000000u + MAIL_GIVEUP_S));
  }
}

// regalo mandado sin hora (RTC sin pila: la hora de pared es 0): cuando llega la hora, "now - 0"
// eran 56 años y volvia a la mochila al momento mientras seguia saliendo (regalo repetido)
TEST(mail, regalo_sin_hora_no_vuelve_al_momento) {
  MailOut o;
  o.on = true;
  o.msg.type = MT_GIFT;
  o.firstAt = o.nextAt = 0;
  const uint32_t ahora = 1800000000u;
  CHECK(!mailOutExpired(o, ahora));  // sin hora de salida no se da por perdido
  CHECK(mailOutFixClock(o, ahora));
  CHECK_EQ(o.firstAt, ahora);
  CHECK(mailOutDue(o, ahora));        // y sale ya
  CHECK(!mailOutExpired(o, ahora + MAIL_GIVEUP_S - 1));
  CHECK(mailOutExpired(o, ahora + MAIL_GIVEUP_S));  // los 14 dias, desde que se supo la hora
  CHECK(!mailOutFixClock(o, ahora + 60));  // ya bien: no se toca
  MailOut sinHora;  // sin hora todavia: nada
  sinHora.on = true;
  CHECK(!mailOutFixClock(sinHora, 0));
  CHECK(!mailOutExpired(sinHora, 0));
}

// el reloj hacia atras (el NTP corrige un RTC adelantado, o se cambia la ciudad a otro huso):
// "now - firstAt" sin signo daba la vuelta y el regalo volvia a la mochila enseguida
TEST(mail, reloj_hacia_atras_no_devuelve_el_regalo) {
  const uint32_t salio = 1800000000u;
  MailOut o;
  o.on = true;
  o.msg.type = MT_GIFT;
  o.firstAt = o.nextAt = salio;
  mailOutSent(o, salio);  // proximo intento: salio + 4 h
  const uint32_t ahora = salio - 13 * 3600;  // 13 h atras (de UTC+8 a UTC-5)
  CHECK(!mailOutExpired(o, ahora));
  CHECK(mailOutFixClock(o, ahora));
  CHECK_EQ(o.firstAt, ahora);
  CHECK_EQ(o.nextAt, ahora);  // no espera 17 h al siguiente intento
  CHECK(!mailOutExpired(o, ahora + MAIL_GIVEUP_S - 1));
  CHECK(mailOutExpired(o, ahora + MAIL_GIVEUP_S));
  // unos segundos atras con el reintento a menos de 4 h: el reintento se deja como esta
  MailOut p;
  p.on = true;
  p.msg.type = MT_CARD;
  p.firstAt = salio - 3600;
  p.nextAt = salio + 3 * 3600;
  CHECK(!mailOutFixClock(p, salio - 20) || p.nextAt == salio + 3 * 3600);
  CHECK_EQ(p.nextAt, salio + 3 * 3600);
}

// cada repeticion del amigo (cada 4 h) ponia otro acuse en la cola; si su buzon no contesta,
// en un dia la llenaban y ya no salian ni postales ni regalos
TEST(mail, acuse_repetido_no_llena_la_cola) {
  MailOut q[8];
  CHECK_EQ(mailQueueAck(q, 8, 0xAAull, 0x11ull, 500, 1, 1000), 1);
  for (int i = 0; i < 20; i++) CHECK_EQ(mailQueueAck(q, 8, 0xAAull, 0x11ull, 500, 100 + i, 1000 + i), 0);
  int usados = 0;
  for (auto &o : q) usados += o.on;
  CHECK_EQ(usados, 1);
  CHECK(q[0].msg.type == MT_ACK && q[0].msg.ackOf == 500 && q[0].to == 0xAAull && q[0].msg.from == 0x11ull);
  CHECK_EQ(q[0].msg.id, (uint32_t)1);
  CHECK_EQ(mailQueueAck(q, 8, 0xBBull, 0x11ull, 500, 2, 1000), 1);  // el mismo id de otro amigo: otro acuse
  CHECK_EQ(mailQueueAck(q, 8, 0xAAull, 0x11ull, 501, 3, 1000), 1);  // otro mensaje: otro acuse
  CHECK(mailOutAcked(q[0], 0) == false);
  q[0].on = false;  // ya salio: un repetido despues si vuelve a confirmar
  CHECK_EQ(mailQueueAck(q, 8, 0xAAull, 0x11ull, 500, 4, 2000), 1);
  for (auto &o : q) o.on = true;
  CHECK_EQ(mailQueueAck(q, 8, 0xCCull, 0x11ull, 9, 5, 2000), -1);  // llena
}

// la lista de vistos va tal cual a la NVS: con n o pos estropeados, seen() leia y add() escribia
// fuera del array
TEST(mail, vistos_estropeados_se_vacian) {
  MailSeen s;
  s.add(7);
  CHECK(!s.repair());
  CHECK(s.seen(7));
  s.n = 200;
  CHECK(s.repair());
  CHECK_EQ(s.n, 0);
  CHECK(!s.seen(7));
  s.add(8);
  s.pos = MAIL_SEEN;
  CHECK(s.repair());
  s.add(9);  // y sigue funcionando
  CHECK(s.seen(9));
  CHECK_EQ(s.n, 1);
}

// algo que esta placa no tiene (un objeto o una frase nuevos de un amigo con firmware mas nuevo):
// antes se confirmaba, se enseñaba el objeto 0 y no se daba nada; el regalo se perdia
TEST(mail, lo_que_esta_placa_no_tiene_no_se_confirma) {
  MailMsg m;
  m.species = 25;
  m.type = MT_GIFT;
  m.item = 19;
  m.qty = 1;
  CHECK(mailMsgUsable(m, 20, 1025));
  CHECK(!mailMsgUsable(m, 19, 1025));  // una placa con un objeto menos
  m.type = MT_CARD;
  m.phrase = MAIL_PHRASES - 1;
  m.sticker = MAIL_STICKERS - 1;
  CHECK(mailMsgUsable(m, 20, 1025));
  m.phrase = MAIL_PHRASES;
  CHECK(!mailMsgUsable(m, 20, 1025));
  m.phrase = 0;
  m.sticker = MAIL_STICKERS;
  CHECK(!mailMsgUsable(m, 20, 1025));
  m.type = MT_VISIT;
  CHECK(mailMsgUsable(m, 20, 1025));
  m.species = 0;
  CHECK(!mailMsgUsable(m, 20, 1025));
  m.species = 1026;
  CHECK(!mailMsgUsable(m, 20, 1025));
  m.type = MT_ACK;  // un acuse no lleva mensajero
  CHECK(mailMsgUsable(m, 20, 1025));
}

TEST(mail, estancias_compatibles_con_postales_antiguas) {
  const uint8_t phrases[] = { 0, 2, 0, 3 };
  const uint8_t stickers[] = { 0, 1, 2, 0 };
  for (uint8_t k = GX_INVITE; k <= GX_DECLINE; k++) {
    MailMsg m;
    m.type = MT_CARD;
    m.species = 4;
    m.gx = guestGx(k, GS_NIGHT);
    m.phrase = phrases[k];
    m.sticker = stickers[k];
    m.item = 255;
    m.qty = 222;
    m.ackOf = k == GX_INVITE ? 0 : 17;
    uint8_t b[MAIL_MSG_LEN];
    mailEncode(b, m);
    CHECK_EQ(b[27], m.gx | 0x80);
    MailMsg r;
    CHECK(mailDecode(b, sizeof(b), r));
    CHECK_EQ(r.gx, b[27]);
    CHECK_EQ(r.ackOf, m.ackOf);
    CHECK_EQ(r.item, m.item);
    CHECK_EQ(r.qty, m.qty);
    CHECK(mailMsgUsable(r, 3, 1025));
    b[27] = 0;
    CHECK(mailDecode(b, sizeof(b), r));
    CHECK_EQ(guestKind(r.gx), GX_NORMAL);
  }
  MailMsg ack;
  ack.type = MT_ACK;
  uint8_t b[MAIL_MSG_LEN];
  mailEncode(b, ack);
  CHECK_EQ(b[27], 0x80);
}

TEST(mail, busca_estancias_en_toda_la_cola) {
  MailMsg q[6];
  for (auto &m : q) m.type = MT_CARD;
  q[1].gx = guestGx(GX_INVITE, GS_WORK) | 0x80;
  q[2].gx = q[1].gx;
  q[2].type = MT_GIFT;
  q[3].gx = 4 | 0x80;
  q[4].gx = guestGx(GX_INVITE, GS_STAY);
  q[5].gx = guestGx(GX_GUEST, GS_NIGHT);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_NORMAL, 0), 0);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_INVITE, 0), 1);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_INVITE, 1), 4);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_INVITE, 2), -1);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_GUEST, 0), 5);
  CHECK_EQ(mailArrivalIndex(q, 6, GX_DECLINE, 0), -1);
}

// la bandeja guarda sitio: postales y regalos dejan dos huecos; una visita, una invitacion o un "no"
// (que pueden quedarse esperando un toque) uno; el "voy" (plazo de horas, se atiende al momento) entra
// hasta en el ultimo
TEST(mail, la_bandeja_guarda_sitio_a_las_estancias) {
  MailMsg card, gift, visit, invite, guest, decline;
  card.type = MT_CARD;
  gift.type = MT_GIFT;
  visit.type = MT_VISIT;
  invite.type = guest.type = decline.type = MT_CARD;
  invite.gx = guestGx(GX_INVITE, GS_STAY);
  guest.gx = guestGx(GX_GUEST, GS_NIGHT);
  decline.gx = guestGx(GX_DECLINE, GS_WORK);
  CHECK(mailInboxRoom(5, 8, card));
  CHECK(!mailInboxRoom(6, 8, card));
  CHECK(mailInboxRoom(5, 8, gift));
  CHECK(!mailInboxRoom(6, 8, gift));
  CHECK(mailInboxRoom(6, 8, visit));
  CHECK(!mailInboxRoom(7, 8, visit));
  CHECK(mailInboxRoom(6, 8, invite));
  CHECK(!mailInboxRoom(7, 8, invite));
  CHECK(mailInboxRoom(6, 8, decline));
  CHECK(!mailInboxRoom(7, 8, decline));
  CHECK(mailInboxRoom(7, 8, guest));
  CHECK(!mailInboxRoom(8, 8, guest));
  CHECK(!mailInboxRoom(9, 8, guest));
  CHECK(!mailInboxRoom(0, 2, card));  // sin sitio que guardar no cabe nada normal
  CHECK(!mailInboxRoom(0, 1, invite));
  CHECK(mailInboxRoom(0, 1, guest));
  CHECK(!mailInboxRoom(0, 0, guest));
  // un correo normal con el byte de estancia de una version futura (tipo desconocido) cuenta como normal
  MailMsg odd;
  odd.type = MT_CARD;
  odd.gx = 0x80 | 5;
  CHECK(!mailInboxRoom(6, 8, odd));
}

// lo que sabe recibir quien manda va detras de la carta: los programas de antes leen la misma carta
TEST(mail, lo_que_sabe_recibir_va_detras) {
  MailMsg m, r;
  m.type = MT_CARD, m.id = 77, m.from = 5, m.species = 25, m.phrase = 3;
  uint8_t b[MAIL_MSG_LEN + 1], clave[16] = { 9 }, nonce[MAIL_NONCE] = {}, sellado[MAIL_SEALED_MAX], claro[64];
  mailEncode(b, m);
  b[MAIL_MSG_LEN] = MAIL_CAP_VOICE;
  size_t n = 0;
  CHECK(mailOpen(clave, sellado, mailSeal(clave, nonce, b, sizeof(b), sellado), claro, n));
  CHECK_EQ(n, sizeof(b));
  CHECK(mailDecode(claro, n, r));  // como la leia ya la version de antes: el mismo mailDecode
  CHECK(r.id == 77 && r.phrase == 3 && r.from == 5);
  CHECK_EQ((int)mailCaps(claro, n), MAIL_CAP_VOICE);
  CHECK_EQ((int)mailCaps(claro, MAIL_MSG_LEN), 0);
}

// el nombre va detras de lo que sabe recibir; lo que no cuadra es como si no viniera
TEST(mail, el_nombre_va_detras) {
  MailMsg m, r;
  m.type = MT_ACK, m.id = 78, m.from = 6;
  uint8_t b[MAIL_PLAIN_MAX], clave[16] = { 9 }, nonce[MAIL_NONCE] = {}, sellado[MAIL_SEALED_MAX], claro[64];
  LinkTag t;
  for (const char *s : { "", "A", "ABCDEFGHIJKLMNOP" }) {
    LinkTag yo = { 0x01020304, "" };
    strcpy(yo.s, s);
    mailEncode(b, m);
    const size_t l = mailTail(b, MAIL_CAP_VOICE, yo);
    CHECK_EQ(l, MAIL_MSG_LEN + 6 + strlen(s));
    size_t n = 0;
    CHECK(mailOpen(clave, sellado, mailSeal(clave, nonce, b, l, sellado), claro, n) && n == l);
    CHECK(mailDecode(claro, n, r) && r.id == 78 && mailCaps(claro, n) == MAIL_CAP_VOICE);
    CHECK(mailTag(claro, n, t) == (*s != 0));
    CHECK_STREQ(t.s, s);
    CHECK_EQ(t.v, *s ? 0x01020304u : 0u);
    for (size_t k = 0; k < n; k++) CHECK(!mailTag(claro, k, t) && !t.s[0] && !t.v);  // cortada: sin nombre, no medio
  }
  b[MAIL_MSG_LEN + 5] = 255;  // un largo que no cuadra
  CHECK(!mailTag(b, sizeof(b), t));
  uint32_t x = 1;  // cualquier cosa: ni se sale ni deja letras raras (con asan)
  for (int v = 0; v < 20000; v++) {
    std::vector<uint8_t> z(x % 65);
    for (auto &c : z) x = x * 1103515245u + 12345u, c = (uint8_t)(x >> 16);
    x = x * 1103515245u + 12345u;
    if (mailTag(z.data(), z.size(), t)) CHECK(t.s[0] > ' ' && strlen(t.s) <= LINK_NAME);
  }
}
