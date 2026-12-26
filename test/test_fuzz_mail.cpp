// pruebas al azar: mail (fuzz.h)
// Dos placas con el programa de verdad (blobsafe, link, mailbox y guest_ui: una copia por placa, este fichero se incluye
// a si mismo), cada una con su NVS, y entre las dos un buzon que pierde, repite, retrasa y desordena.
#ifndef PLACA
#include "fuzz.h"
#include <algorithm>
#include <map>
#include <memory>
#include <set>
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/WiFi.h"
#include "shim/esp_now.h"
#include "shim/nvs.h"
// lo que lleva MailMsg o MailBox se declara dentro de cada placa: fuera tambien, la llamada seria ambigua
#define mailMyBox fuera_mailMyBox
#define mailBoxFromWire fuera_mailBoxFromWire
#define mailBoxToWire fuera_mailBoxToWire
#define mailSetFriendBox fuera_mailSetFriendBox
#define mailSend fuera_mailSend
#define mailFindArrival fuera_mailFindArrival
#define mailPeekArrival fuera_mailPeekArrival
#define mailFakeArrival fuera_mailFakeArrival
#define nvsReadBlob fuera_nvsReadBlob
#include "../mailbox.h"
#undef mailMyBox
#undef mailBoxFromWire
#undef mailBoxToWire
#undef mailSetFriendBox
#undef mailSend
#undef mailFindArrival
#undef mailPeekArrival
#undef mailFakeArrival
#undef nvsReadBlob
#include "../blobsafe.h"
#include "../config.h"
#include "../friendmsg.h"
#include "../guest.h"
#include "../i18n.h"
#define linkMyTag fuera_linkMyTag  // llevan LinkTag
#define linkSetFriendName fuera_linkSetFriendName
#include "../link.h"
#undef linkMyTag
#undef linkSetFriendName
#include "../pet.h"
#include "../rtcbat.h"
#include "../sdmon.h"
#include "../voicemsg.h"
#include "../wifisync.h"
#if defined(__linux__) && defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#else
static void __lsan_disable() {}
static void __lsan_enable() {}
#endif

// ---------- el mundo: la hora, las averias, el buzon y la cuenta de lo mandado ----------

static uint32_t real;          // la hora de verdad (la del buzon)
static uint32_t suerte;        // sale del paso: la misma tanda sale siempre igual
static uint32_t nEsp;          // esp_random: nunca repite
static bool wifi, redBuena;
static int respuesta = 200;    // con la red buena, lo que contesta el buzon (la carta llega siempre)
static std::string rota;       // lo que no se deja leer: "mail" (no se abre) o "mail/out"
static int rotas;              // cuantas veces mas
static bool lleno;
static bool corte;             // hay un corte de luz preparado
static void corta(uint32_t n) { corte = n; mockNvsCutAt(n); }
static int actual;             // la placa que esta haciendo algo: la que se apaga con el corte
static std::string roto;       // la primera regla que no se cumplio

static uint32_t mezcla(uint32_t x) {
  x = (x ^ (x >> 16)) * 0x45d9f3bu;
  x = (x ^ (x >> 16)) * 0x45d9f3bu;
  return x ^ (x >> 16);
}
static uint32_t azar(uint32_t n) { return mezcla(suerte += 0x9e3779b9u) % n; }
static bool falla(const std::string &que) {
  if (rotas <= 0 || rota != que) return false;
  rotas--;
  return true;
}
static bool averias() { return rotas > 0 || lleno; }
static void mal(const std::string &que) { if (roto.empty()) roto = que; }

struct Cosa {  // una carta, por su id
  int de = 0;
  uint8_t tipo = 0;
  bool estancia = false;       // invitacion o respuesta: la recoge guest_ui, no se abre
  bool pagada = false;         // salio de la mochila
  bool llego = false;          // al buzon del amigo
  bool confirmada = false;     // quien la recibio mando el acuse
  bool servido = false;        // y el acuse ya lo recogio, entero, quien la mando
  std::string llave;           // con que clave: si ya no la tiene, un acuse que no quedo guardado no se vuelve a abrir
  uint32_t acuse = 0;          // la hora del ultimo acuse en el buzon
  uint32_t acuseVisto = 0;     // y la del que recogio
  int pendNota = -1;           // salio: hasta la vuelta siguiente puede no constar (tries) en la NVS
  bool sinNota = false;        // y se reinicio asi: 14 dias despues puede volver sin mirar el buzon
  bool plazo = false;          // recogio su buzon hasta el final con el plazo ya pasado
  int abierta = 0, abrir = 1;  // veces que se abrio, y las que se permiten
  int devuelta = 0, devolver = 1;
  int pendAbrir = -1, pendDevolver = -1;  // aun no consta en la NVS: vueltas sanas que llevaba la placa
};
static std::map<uint32_t, Cosa> cosas;

struct Carta {
  std::string buzon, cuerpo, clave;
  uint32_t t, sale;  // su hora y desde cuando se ve
  MailMsg m;
};
static std::vector<Carta> red;
static std::set<std::string> claves;     // todas las que ha habido, para saber que lleva cada carta
static std::set<std::string> clavesHoy;  // las de la placa que recoge
static std::vector<uint32_t> servidos;   // acuses entregados en esta recogida
static bool entera;                      // esta recogida llego al final

static int deQuien(uint64_t numero);
static int sanasDe(uint64_t numero);
static void echa(const std::string &buzon, const std::string &cuerpo, uint32_t t, uint32_t sale) {
  Carta c;
  c.buzon = buzon, c.cuerpo = cuerpo, c.t = t, c.sale = sale;
  uint8_t s[MAIL_SEALED_MAX], p[64];
  size_t sn = b64Decode(cuerpo.c_str(), s, sizeof(s)), pn = 0;
  for (auto &k : claves)
    if (sn && mailOpen((const uint8_t *)k.data(), s, sn, p, pn) && mailDecode(p, pn, c.m)) c.clave = k;
  if (c.m.type != MT_ACK) {
    cosas[c.m.id].llego = true;
    cosas[c.m.id].de = deQuien(c.m.from);
    cosas[c.m.id].tipo = c.m.type;
    if (c.m.type == MT_CARD && guestKind(c.m.gx)) cosas[c.m.id].estancia = true;
    cosas[c.m.id].pendNota = sanasDe(c.m.from);
  } else if (c.m.ackOf) cosas[c.m.ackOf].acuse = t;  // 0: de nada, el saludo (saluda)
  red.push_back(c);
}

static int redPost(const std::string &url, const std::string &cuerpo) {
  const std::string b = url.substr(url.rfind('/') + 1);
  if (redBuena) { echa(b, cuerpo, real, real); return respuesta; }
  switch (azar(14)) {
    case 0: return -1;                                                    // no conecta
    case 1: return 500;
    case 2: echa(b, cuerpo, real, real); return -11;                      // llego, y la respuesta no
    case 3: wifi = false; return -11;
    case 4: return 200;                                                   // se pierde
    case 5: echa(b, cuerpo, real, real); echa(b, cuerpo, real, real); break;
    case 6: { uint32_t t = real + azar(6 * 3600); echa(b, cuerpo, t, t); break; }  // se retrasa
    case 7: {                                                             // y sale otra vez una vieja
      echa(b, cuerpo, real, real);
      size_t n = red.size(), k = n - 1 - azar(n < 12 ? n : 12);
      const Carta v = red[k];
      echa(v.buzon, v.cuerpo, real, real);
      break;
    }
    case 8: echa(b, cuerpo, real, real); wifi = false; return -5;
    default: echa(b, cuerpo, real, real + azar(100));                     // la lista tarda en enseñarla: desorden
  }
  return 200;
}

static int redGet(const std::string &url, std::string &resp, int &largo) {
  const size_t j = url.find("/json"), a = url.rfind('/', j - 1) + 1, s = url.find("since=") + 6;
  const std::string b = url.substr(a, j - a);
  const uint32_t desde = url.compare(s, 3, "all") ? strtoul(url.c_str() + s, nullptr, 10) : 0;
  if (!redBuena) switch (azar(12)) {
    case 0: return -1;
    case 1: return 500;
    case 2: wifi = false; return -11;
  }
  std::vector<const Carta *> hay;
  for (size_t i = 0; i < red.size();) {
    const Carta &c = red[i];
    if (c.buzon == b && ((c.t < desde && c.t + 86400 < real) || c.t + 30 * 86400 < real)) red.erase(red.begin() + i);
    else i++;
  }
  for (auto &c : red)
    if (c.buzon == b && c.t >= desde && c.sale <= real) hay.push_back(&c);
  std::stable_sort(hay.begin(), hay.end(), [](const Carta *x, const Carta *y) { return x->t < y->t; });
  if (hay.size() > MAIL_GET_MAX) hay.resize(MAIL_GET_MAX);
  std::vector<size_t> fin;
  for (auto *c : hay) {
    resp += "{\"id\":\"x\",\"time\":" + std::to_string(c->t) + ",\"event\":\"message\",\"message\":\"" + c->cuerpo + "\"}\n";
    fin.push_back(resp.size());
  }
  largo = (int)resp.size();
  if (!redBuena && !resp.empty() && !azar(8)) resp.resize(azar((uint32_t)resp.size()));  // se corta
  const size_t llega = resp.size() < 16000 ? resp.size() : 0;
  for (size_t i = 0; i < hay.size(); i++)
    if (fin[i] <= llega && hay[i]->m.type == MT_ACK && hay[i]->m.ackOf && clavesHoy.count(hay[i]->clave)) servidos.push_back(hay[i]->m.ackOf), cosas[hay[i]->m.ackOf].llave = hay[i]->clave;
  entera = (int)resp.size() == largo && hay.size() < MAIL_GET_MAX;
  return 200;
}

struct Placa {  // lo que las pruebas hacen con una placa (abajo, una copia por placa)
  bool on = true, sinHora = false;
  bool dudosa = false;          // arranco sin poder leerlo todo: la RAM no dice lo que hay
  int32_t desfase = 0;
  int sanas = 0;                // vueltas con todo bien desde hace un minuto
  uint32_t averiada = 0;
  uint64_t numero = 0;          // el que conocen los amigos
  std::string buzon;            // y el buzon que les dijo
  std::set<uint64_t> firmes;    // amigos guardados
  uint32_t enMano = 0;          // la carta que se esta abriendo
  uint32_t salioDeCasa = 0;     // el que esta de visita: a que hora de verdad se fue
  uint32_t reloj() const { return sinHora ? 0 : real + desfase; }
  void (*arranca)();
  void (*vuelta)();
  bool (*abreLink)();
  void (*cierraLink)();
  void (*empareja)(uint64_t, const uint8_t *);
  std::string (*claveDe)(uint64_t);
  bool (*tiene)(uint64_t);
  void (*olvida)(uint64_t);
  size_t (*miBuzon)(uint8_t *, size_t);
  void (*suBuzon)(uint64_t, const uint8_t *, size_t);
  void (*manda)(uint8_t, uint64_t);
  void (*recoge)();
  bool (*abre)();
  bool (*sale)(uint32_t);
  bool (*hay)(uint32_t);
  int (*cola)();
  void (*invita)(uint64_t, uint8_t);
  void (*contesta)(bool);
  bool (*todosEnCasa)();
  void (*llama)(const char *);           // el niño se cambia el nombre
  std::string (*yoSoy)();
  bool (*listo)(uint64_t);
  std::string (*comoLlama)(uint64_t);    // el que tiene apuntado de un amigo
};
static Placa placas[2];
static int deQuien(uint64_t numero) { return numero == placas[1].numero; }
static int sanasDe(uint64_t numero) { return placas[deQuien(numero)].sanas; }
#define TERCERO 0xCCCC0000CCCCull

#define PLACA placaA
#define YO 0
#include "test_fuzz_mail.cpp"
#undef PLACA
#undef YO
#define PLACA placaB
#define YO 1
#include "test_fuzz_mail.cpp"

// ---------- los pasos ----------

static void enciende(int i) {  // tambien se puede ir la luz al arrancar
  Placa &p = placas[i];
  actual = i;
  p.on = true;
  p.dudosa = averias();
  p.arranca();
}

static void seApaga() {  // el corte: solo queda la NVS
  corta(0);
  Placa &p = placas[actual];
  if (p.enMano) cosas[p.enMano].abrir++;  // a medio abrir puede volver: mejor uno de mas (mail_ui.ino)
  p.enMano = 0;
  if (!azar(3)) corta(1 + azar(6));
  try { enciende(actual); } catch (MockCut &) {
    corta(0);
    enciende(actual);
  }
  corta(0);
}

static void cura() {
  rotas = 0;
  lleno = false;
  mockNvsFull(false);
}

static void seVen() {  // "见面": si hace falta se hacen amigos (otra clave), y cada uno dice su buzon
  bool ok[2] = {};
  try {
    for (int i = 0; i < 2; i++) {
      actual = i;
      ok[i] = placas[i].abreLink();
      if (!ok[i] && !averias()) mal("\"见面\" no se abre");
    }
    if (ok[0] && ok[1]) {
      const uint64_t n[2] = { placas[0].numero, placas[1].numero };
      const std::string a = placas[0].claveDe(n[1]), b = placas[1].claveDe(n[0]);
      if (a.empty() || a != b) {
        std::string k;
        for (int i = 0; i < LINK_KEY; i++) k += (char)azar(256);
        claves.insert(k);
        for (int i = 0; i < 2; i++) actual = i, placas[i].empareja(n[!i], (const uint8_t *)k.data());
      }
      for (int i = 0; i < 2; i++) {
        uint8_t w[MAIL_WIRE_MAX];
        actual = i;
        size_t wn = placas[i].miBuzon(w, sizeof(w));
        actual = !i;
        if (wn) placas[!i].suBuzon(n[i], w, wn);
      }
    }
  } catch (MockCut &) { ok[actual] = false; seApaga(); }
  for (int i = 0; i < 2; i++)
    if (ok[i]) {
      actual = i;
      try { placas[i].cierraLink(); } catch (MockCut &) { seApaga(); }
    }
}

static void revisa() {
  for (auto &x : cosas) {
    const Cosa &c = x.second;
    if (c.estancia) continue;
    const Placa &de = placas[c.de], &a = placas[!c.de];
    const std::string id = " (carta " + std::to_string(x.first) + ")";
    if (c.abierta > c.abrir) mal("abierta dos veces" + id);
    if (c.devuelta > c.devolver) mal("devuelta dos veces" + id);
    if (!a.on || a.dudosa || c.abierta || a.hay(x.first)) continue;
    if (c.confirmada) mal("confirmada y quien la recibio no la tiene" + id);
    if (c.pagada && c.tipo == MT_GIFT && !c.devuelta && de.on && !de.dudosa && !de.sale(x.first)) mal("regalo perdido" + id);
  }
}

static void vueltas() {
  for (int i = 0; i < 2; i++)
    if (placas[i].on) {
      actual = i;
      try { placas[i].vuelta(); } catch (MockCut &) { seApaga(); }
    }
}

static int enterados;  // veces que se miro si el amigo sabia el nombre nuevo
static const char *const NOMBRES[] = { "", "A", "BOB", "ABCDEFGHIJKLMNOP", "%s" };
static void paso(uint32_t x, bool estancias) {
  suerte = x;
  const int i = x >> 4 & 1;
  Placa &p = placas[i], &q = placas[!i];
  const uint32_t n = azar(1000);
  actual = i;
  if (!azar(5)) corta(1 + azar(16));
  wifi = azar(8) != 0;
  try {
    switch (x & 15) {
      case 0: case 1: case 2:
        if (!p.on) break;
        if (!estancias) p.manda(n < 600 ? MT_GIFT : n < 850 ? MT_CARD : MT_VISIT, q.numero);
        else if ((x & 15) == 0) p.invita(q.numero, n % 3);
        else p.contesta(n < 750);
        break;
      case 3: case 4: case 5: if (p.on) p.recoge(); break;
      case 6:
        if (p.on) p.abre();
        if (p.on && n < 400) p.llama(NOMBRES[n % 5]);
        break;
      case 7: real += 600 + n * 18; mockAdvanceMillis(600000); break;
      case 8: real += n < 850 || estancias ? 3600 + n * 40 : 15 * 86400; mockAdvanceMillis(3600000); break;
      case 9:
        if (n < 600 || !p.on) enciende(i);
        else p.on = false;
        break;
      case 10: if (p.on && q.on) seVen(); break;
      case 11: {
        static const char *const QUE[] = { "mail", "link", "mail/out", "mail/in", "mail/seen", "mail/inN", "mail/cur", "mail/box",
                                           "mail/gk", "link/pid", "link/f0", "link/f1", "link/f2", "mail/~out", "mail/~in", "mail/gst" };
        static const int VECES[] = { 1, 1, 3, 8, 100000 };
        rota = QUE[n % 16];
        rotas = VECES[azar(5)];
        if (azar(2)) enciende(i);  // donde mas se lee
        break;
      }
      case 12: mockNvsFull(lleno = n < 600); break;
      case 13: cura(); break;
      case 14:
        if (estancias) p.desfase = (int32_t)(n % 7200) - 3600;
        else if (n < 250) p.sinHora = !p.sinHora;
        else if (n < 500) p.desfase = 0;
        else p.desfase = (int32_t)(azar(2 * 40 * 86400)) - 40 * 86400;
        break;
      case 15:
        if (p.on && n < 200) p.olvida(n < 150 ? q.numero : TERCERO);
        else if (p.on) p.recoge();
    }
  } catch (MockCut &) { seApaga(); }
  if (azar(2)) mockAdvanceMillis(61000);
  vueltas();
  corta(0);
  wifi = true;
  revisa();
}

static void mundo(uint32_t hora, bool tercero) {  // dos placas que ya son amigas, y todo va bien
  mockNvsReset();
  mockNvsFail(nullptr, 0);
  mockNvsCap(0);
  corta(0);
  cura();
  mockSetMillis(1000);
  real = 1790000000u + hora;
  suerte = nEsp = 1;
  wifi = redBuena = true;
  roto.clear();
  cosas.clear();
  red.clear();
  claves.clear();
  for (int i = 0; i < 2; i++) {
    Placa &p = placas[i], limpia;
    p.on = true, p.sinHora = p.dudosa = false, p.desfase = p.sanas = p.averiada = 0, p.numero = 0, p.enMano = p.salioDeCasa = 0;
    p.buzon.clear();
    p.firmes.clear();
    enciende(i);
    if (tercero) {
      uint8_t k[LINK_KEY] = { 3 };
      if (p.abreLink()) p.empareja(TERCERO, k), p.cierraLink();
    }
  }
  seVen();
}

static std::string tanda(const FuzzSteps &s, bool estancias) {
  mundo(s.empty() ? 0 : s[0] % 86400, !s.empty() && s[0] & 0x100);  // sin el tercero, olvidar al otro deja la lista vacia
  redBuena = false;
  __lsan_disable();  // al irse la luz (una excepcion) no se llega a los free(): en la placa se borra toda la RAM
  for (uint32_t x : s) {
    paso(x, estancias);
    if (!roto.empty()) break;
  }
  __lsan_enable();
  if (!roto.empty()) return roto;

  // y ahora todo va bien: el correo se vacia, cada regalo acaba en un sitio y todos vuelven a casa
  cura();
  redBuena = true;
  for (int i = 0; i < 2; i++) {
    Placa &p = placas[i];
    p.sinHora = false, p.desfase = 0;
    if (!p.on || p.dudosa || i) enciende(i);
  }
  for (int r = 0; r < 9; r++) {
    for (int i = 0; i < 2; i++) {
      actual = i;
      placas[i].recoge();
      while (placas[i].abre()) {}
    }
    mockAdvanceMillis(61000);
    for (int k = 0; k < MAIL_OUTQ + 1; k++) vueltas();  // devuelve uno cada vez
    revisa();
    real += r == 5 ? 15 * 86400 : 5 * 3600;
  }
  // se cambian el nombre y no se escriben nada: los dos se enteran
  const std::string k0 = placas[0].claveDe(placas[1].numero);
  for (int i = 0; i < 2; i++) actual = i, placas[i].llama(i ? "ZED" : "YAN");
  for (int r = 0; r < 4; r++) {
    actual = r & 1;
    placas[actual].recoge();
    while (placas[actual].abre()) {}
    mockAdvanceMillis(61000);
    vueltas();
    real += 60;
  }
  for (int i = 0; i < 2; i++) {
    const uint64_t otro = placas[!i].numero;
    if (placas[i].yoSoy() != (i ? "ZED" : "YAN")) mal("el nombre no se cambio");
    if (k0.empty() || k0 != placas[1].claveDe(placas[0].numero) || !placas[0].listo(placas[1].numero) || !placas[1].listo(placas[0].numero)) continue;
    enterados++;
    if (placas[i].comoLlama(otro) != placas[!i].yoSoy()) mal("el amigo no se entera del nombre nuevo");
  }
  for (int i = 0; i < 2; i++) {
    Placa &p = placas[i];
    if (p.cola()) mal("la cola de salida no se vacia");
    if (!p.todosEnCasa()) mal("alguien no ha vuelto a casa");
    enciende(i);
    for (uint64_t f : p.firmes)
      if (!p.tiene(f)) mal("falta un amigo");
    if (!p.abreLink()) mal("\"见面\" no se abre");
    else p.cierraLink();
  }
  for (auto &x : cosas)
    if (x.second.pagada && x.second.tipo == MT_GIFT && !x.second.abierta && !x.second.devuelta) mal("un regalo ni llego ni volvio");
  return roto;
}

// ---------- lo que encontraron las tandas, paso a paso ----------

static const uint32_t PLAZO = 14 * 86400 + 1;

static void haz(int i, void (*Placa::*que)()) { actual = i, (placas[i].*que)(); }
static uint32_t regala(int i) {  // el id del regalo (uno por prueba)
  actual = i;
  placas[i].manda(MT_GIFT, placas[!i].numero);
  for (auto &x : cosas)
    if (x.second.pagada && x.second.tipo == MT_GIFT) return x.first;
  return 0;
}
static bool abre(int i) { actual = i; return placas[i].abre(); }
static void pasa(int vuelta = 2) {  // unas vueltas del bucle, cada una mas de un minuto despues
  while (vuelta--) mockAdvanceMillis(61000), vueltas();
}
static void rompe(const char *que) { rota = que, rotas = 100000; }

// el numero de jugador o el nombre del buzon no se dejan leer: se hacia otro, y los amigos no nos reconocian
TEST(fuzz_mail, lo_que_no_se_deja_leer_no_se_cambia_por_otro) {
  for (const char *que : { "link", "link/pid", "mail", "mail/box" }) {
    mundo(0, true);
    const std::string buzon = placas[0].buzon;
    rompe(que);
    enciende(0);
    seVen();
    pasa();
    CHECK_MSG(roto.empty(), roto);
    cura();
    pasa();  // sin apagarla: se vuelve a leer sola
    seVen();
    CHECK_MSG(roto.empty() && placas[0].buzon == buzon, que + roto);
    enciende(0);
    seVen();
    CHECK_MSG(roto.empty() && placas[0].tiene(placas[1].numero) && placas[0].tiene(TERCERO), que + roto);
    CHECK(regala(0));  // y se puede mandar
  }
  cura();
}

// la cola no se deja leer: la siguiente carta la guardaba vacia, y el regalo de antes no estaba en ningun sitio
TEST(fuzz_mail, una_cola_que_no_se_deja_leer_no_se_pisa) {
  mundo(0, false);
  const uint32_t id = regala(0);
  rompe("mail/out");
  enciende(0);
  placas[0].manda(MT_CARD, placas[1].numero);
  pasa();
  cura();
  enciende(0);
  CHECK(placas[0].sale(id));
  cura();
}

// el buzon tiene la carta pero la respuesta no llego: a los 14 dias volvia sin mirar si habia acuse, y la tenian los dos
TEST(fuzz_mail, lo_que_quiza_salio_no_vuelve_sin_mirar_el_buzon) {
  for (int r : { -11, -5, 500 }) {
    mundo(0, false);
    const uint32_t id = regala(0);
    respuesta = r;
    haz(0, &Placa::recoge);
    respuesta = 200;
    haz(1, &Placa::recoge);
    CHECK(abre(1));
    real += PLAZO;
    pasa();
    CHECK_EQ(cosas[id].devuelta, 0);
    haz(0, &Placa::recoge);
    pasa();
    CHECK_EQ(cosas[id].devuelta, 0);
    CHECK_EQ(placas[0].cola(), 0);
  }
}

// un corte al devolverlo: salia de la cola antes de estar en la mochila
TEST(fuzz_mail, un_corte_al_devolver_un_regalo_no_lo_pierde) {
  __lsan_disable();
  for (int n = 1; n < 12; n++) {
    mundo(0, false);
    const uint32_t id = regala(0);
    real += PLAZO;
    corta(n);
    vueltas();
    corta(0);
    pasa();
    CHECK_RANGE(cosas[id].devuelta, 1, 2);  // justo entre las dos escrituras, uno de mas
    CHECK_EQ(placas[0].cola(), 0);
  }
  __lsan_enable();
}

// al olvidar al ultimo amigo ya no se recogia nada: el regalo se quedaba en la cola para siempre
TEST(fuzz_mail, sin_amigos_el_regalo_tambien_vuelve) {
  mundo(0, false);
  const uint32_t id = regala(0);
  haz(0, &Placa::recoge);
  actual = 0;
  placas[0].olvida(placas[1].numero);
  real += PLAZO;
  pasa(1);
  haz(0, &Placa::recoge);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 1);
  CHECK_EQ(placas[0].cola(), 0);
}

// la NVS llena al devolver o al abrir: no se volvia a intentar, y al encender otra vez salia de nuevo
TEST(fuzz_mail, sin_poder_leer_a_los_amigos_no_se_pasa_de_largo_su_regalo) {
  mundo(0, false);
  regala(0);  // algo por salir: por eso se recoge aunque no se sepa de ningun amigo
  regala(1);
  haz(1, &Placa::recoge);
  real += 2 * MAIL_LOOKBACK_S;  // y mas tarde una carta: el cursor quedaba en ella, y el regalo atras
  placas[1].manda(MT_CARD, placas[0].numero);
  haz(1, &Placa::recoge);
  rompe("link/f0");
  enciende(0);
  haz(0, &Placa::recoge);
  cura();
  enciende(0);
  haz(0, &Placa::recoge);
  CHECK(abre(0) && abre(0));  // el regalo y la carta
}

TEST(fuzz_mail, si_no_cabe_no_se_devuelve_ni_se_abre_dos_veces) {
  mundo(0, false);
  uint32_t id = regala(0);
  real += PLAZO;
  mockNvsFull(lleno = true);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 1);
  cura();
  pasa();
  enciende(0);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 1);

  mundo(0, false);
  id = regala(0);
  haz(0, &Placa::recoge);
  haz(1, &Placa::recoge);
  mockNvsFull(lleno = true);
  CHECK(abre(1));
  cura();
  pasa();
  enciende(1);
  CHECK(!abre(1));
  CHECK_EQ(cosas[id].abierta, 1);
}

// llega el acuse y no se puede guardar: el buzon se daba por recogido, y tras un reinicio volvia lo que el amigo ya tenia
TEST(fuzz_mail, un_acuse_que_no_se_pudo_guardar_se_recoge_otra_vez) {
  mundo(0, false);
  const uint32_t id = regala(0);
  haz(0, &Placa::recoge);
  haz(1, &Placa::recoge);
  real += 1000;
  actual = 1;
  placas[1].manda(MT_CARD, placas[0].numero);
  haz(1, &Placa::recoge);
  mockNvsFull(lleno = true);
  haz(0, &Placa::recoge);
  enciende(0);
  cura();
  real += PLAZO;
  pasa(1);
  haz(0, &Placa::recoge);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 0);
  CHECK_EQ(placas[0].cola(), 0);
}

// ni sin poder leer a los amigos: su acuse no se abria, y el regalo volvia como si no hubiera llegado
TEST(fuzz_mail, sin_poder_leer_a_los_amigos_no_vuelve_lo_que_ya_tienen) {
  mundo(0, false);
  const uint32_t id = regala(0);
  haz(0, &Placa::recoge);
  haz(1, &Placa::recoge);
  CHECK(abre(1));
  real += PLAZO;
  rompe("link/f0");
  enciende(0);
  haz(0, &Placa::recoge);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 0);
  cura();
  pasa();  // sin apagar: se vuelven a leer solos
  haz(0, &Placa::recoge);
  pasa();
  CHECK_EQ(cosas[id].devuelta, 0);
  CHECK_EQ(placas[0].cola(), 0);
}

// el reloj va un mes atras y vuelve: la recogida de antes parecia posterior al plazo
TEST(fuzz_mail, un_reloj_que_va_y_vuelve_no_devuelve_sin_mirar_el_buzon) {
  mundo(0, false);
  const uint32_t id = regala(0);
  haz(0, &Placa::recoge);
  haz(1, &Placa::recoge);
  placas[0].desfase = -30 * 86400;
  pasa();
  placas[0].desfase = 0;
  pasa();
  CHECK_EQ(cosas[id].devuelta, 0);
}

// ---------- las tandas ----------

TEST(fuzz_mail, cartas_y_regalos_ni_se_pierden_ni_se_repiten) {
  enterados = 0;
  fuzz("cartas", 300, 60, [](const FuzzSteps &s) { return tanda(s, false); });
  if (!getenv("FUZZ_STEPS")) CHECK_MSG(enterados > 100, std::to_string(enterados));
  cura();
}

TEST(fuzz_mail, el_que_va_de_visita_siempre_vuelve_a_casa) {
  fuzz("estancias", 200, 60, [](const FuzzSteps &s) { return tanda(s, true); });
  cura();
}

#else  // ---------- una placa ----------
namespace PLACA {
static Placa &yo = placas[YO];
static uint32_t esp_random() { return mezcla(++nEsp) | 1; }
static uint32_t rtcEpoch() { return yo.reloj(); }

// la NVS, con el nombre de la placa delante, y lo que no se deja leer
static std::string mio(const char *ns) { return std::string(1, (char)('a' + YO)) + "." + ns; }
struct Preferences : ::Preferences {
  std::string n;
  bool rompe(const char *k) { return falla(n + "/" + k); }
  bool begin(const char *ns, bool ro = false) {  // sin crear no se abre para leer
    n = ns;
    return !falla(n) && !(ro && !mockNvsKeyCount(mio(ns).c_str())) && ::Preferences::begin(mio(ns).c_str(), ro);
  }
  // con un corte en la misma escritura no: blobPut toma ese 0 por una clave nueva y la escribe sin copia (blobsafe.cpp)
  size_t getBytesLength(const char *k) { return !corte && rompe(k) ? 0 : ::Preferences::getBytesLength(k); }
  size_t getBytes(const char *k, void *b, size_t m) { return rompe(k) ? 0 : ::Preferences::getBytes(k, b, m); }
  uint64_t getULong64(const char *k, uint64_t d) { return rompe(k) ? d : ::Preferences::getULong64(k, d); }
  uint32_t getUInt(const char *k, uint32_t d) { return rompe(k) ? d : ::Preferences::getUInt(k, d); }
  uint8_t getUChar(const char *k, uint8_t d) { return rompe(k) ? d : ::Preferences::getUChar(k, d); }
  bool isKey(const char *k) { return !rompe(k) && ::Preferences::isKey(k); }
  size_t getString(const char *k, char *b, size_t m) {
    if (rompe(k)) { b[0] = 0; return 0; }
    return ::Preferences::getString(k, b, m);
  }
};
enum nvs_open_mode_t { NVS_READONLY, NVS_READWRITE };
static std::string abierto;
static esp_err_t nvs_open(const char *ns, nvs_open_mode_t modo, nvs_handle_t *h) {
  if (falla(ns)) return ESP_FAIL;
  if (modo == NVS_READONLY && !mockNvsKeyCount(mio(ns).c_str())) return ESP_ERR_NVS_NOT_FOUND;
  abierto = ns;
  return ::nvs_open(mio(ns).c_str(), ::NVS_READWRITE, h);
}
#define LEE(f, T)                                              \
  static esp_err_t nvs_get_##f(nvs_handle_t h, const char *k, T *v) { return falla(abierto + "/" + k) ? ESP_FAIL : ::nvs_get_##f(h, k, v); }
LEE(u8, uint8_t) LEE(u32, uint32_t) LEE(u64, uint64_t)
#undef LEE
static esp_err_t nvs_get_blob(nvs_handle_t h, const char *k, void *v, size_t *n) {
  return falla(abierto + "/" + k) ? ESP_FAIL : ::nvs_get_blob(h, k, v, n);
}
static esp_err_t nvs_get_str(nvs_handle_t h, const char *k, char *v, size_t *n) {
  return falla(abierto + "/" + k) ? ESP_FAIL : ::nvs_get_str(h, k, v, n);
}
struct Itera;  // recorrer solo lo de esta placa
typedef Itera *nvs_iterator_t;
static esp_err_t mias(esp_err_t e, nvs_iterator_t *it) {
  nvs_entry_info_t i;
  while (e == ESP_OK && ::nvs_entry_info((::nvs_iterator_t)*it, &i) == ESP_OK && i.namespace_name[0] != 'a' + YO)
    e = ::nvs_entry_next((::nvs_iterator_t *)it);
  return e;
}
static esp_err_t nvs_entry_find(const char *p, const char *ns, nvs_type_t t, nvs_iterator_t *it) {
  return mias(::nvs_entry_find(p, ns, t, (::nvs_iterator_t *)it), it);
}
static esp_err_t nvs_entry_next(nvs_iterator_t *it) { return mias(::nvs_entry_next((::nvs_iterator_t *)it), it); }
static esp_err_t nvs_entry_info(nvs_iterator_t it, nvs_entry_info_t *o) {
  esp_err_t e = ::nvs_entry_info((::nvs_iterator_t)it, o);
  memmove(o->namespace_name, o->namespace_name + 2, sizeof(o->namespace_name) - 2);
  return e;
}
static void nvs_release_iterator(nvs_iterator_t it) { ::nvs_release_iterator((::nvs_iterator_t)it); }

namespace nv {
#include "../blobsafe.cpp"
}
using nv::blobPut;
using nv::blobRepair;

namespace correo {
void mailForget(uint64_t pid);
void mailTellName();
int nvsReadBlob(uint32_t h, const char *key, void *d, size_t n);
}
namespace enlace {
static void netRadioTake() {}
static void netRadioGive() {}
using correo::mailForget;
using correo::mailTellName;
using correo::nvsReadBlob;
#include "../link.cpp"
}

namespace correo {
using enlace::linkFriendAt;
using enlace::linkFriendCount;
using enlace::linkFriendRam;
using enlace::linkFriendsLost;
using enlace::linkFriendsLoad;
using enlace::linkMyName;
using enlace::linkMyTag;
using enlace::linkSetFriendName;
struct WiFiClient {
  std::string d;
  size_t at = 0;
  int available() { return (int)(d.size() - at); }
  bool connected() { return false; }
  int read(uint8_t *b, int n) {
    memcpy(b, d.data() + at, n);
    at += n;
    return n;
  }
};
struct WiFiClientSecure : WiFiClient { void setInsecure() {} };
struct HTTPClient {
  std::string url;
  WiFiClient cuerpo;
  int largo = 0;
  void setTimeout(int) {}
  void setUserAgent(const char *) {}
  void useHTTP10(bool) {}
  bool begin(WiFiClient &, const String &u) { url = u; return true; }
  void addHeader(const char *, const char *) {}
  int POST(const String &b);
  int GET() { return redGet(url, cuerpo.d, largo); }
  int sendRequest(const char *, uint8_t *, size_t) { return 500; }  // las voces, en whole/test_voz.inc
  int getSize() { return largo; }
  WiFiClient *getStreamPtr() { return &cuerpo; }
  void end() {}
};
static struct { int status() { return wifi ? WL_CONNECTED : 0; } } WiFi;
bool mailSend(uint64_t to, MailMsg m, uint32_t *sentId = nullptr, bool control = false);
bool mailFindArrival(uint8_t kind, MailMsg &m, uint8_t skip = 0);
bool mailPeekArrival(MailMsg &m, uint8_t at = 0);
void mailRefreshFriends();  // se usa antes de estar: sin esto seria la de fuera
#include "../mailbox.cpp"

int HTTPClient::POST(const String &b) {  // el acuse que sale: lo suyo tiene que estar ya guardado
  for (auto &o : outq) {
    uint8_t s[MAIL_SEALED_MAX], p[64];
    size_t pn = 0;
    MailMsg m;
    if (!o.on || o.msg.type != MT_ACK) continue;
    const size_t sn = b64Decode(b.c_str(), s, sizeof(s));
    for (uint8_t k = 0; k < frN; k++)
      if (mailOpen(fr[k].key, s, sn, p, pn) && mailDecode(p, pn, m) && m.id == o.msg.id && m.ackOf) cosas[m.ackOf].confirmada = true;
  }
  return redPost(url, b);
}
}  // namespace correo

namespace visita {
using namespace correo;
using enlace::linkFriendAt;
using enlace::linkFriendCount;
using enlace::linkFriendShown;
static GuestState gst;
static GuestHere guestFake;
static int32_t guestTimeOffset = 0;
static uint64_t guestDeclinedPid = 0;
static bool farmDirty = false, clockUnsure = false;
static struct {
  int16_t speciesId = 25;
  uint32_t lastSeenEpoch = 0;
  bool vacant = false, ceremony = false;
  bool isEgg() { return false; }
  bool questAway() { return false; }
  bool inFarm(int16_t d) { return d == 7; }
  void friendPlay() {}
  void flushSave() {}
} pet;
static struct { int16_t speciesId; } granja = { 7 };
static int farmCount() { return 1; }
static decltype(granja) &farmAt(int) { return granja; }
enum { DEX_COUNT = PET_DEX_MAX };
static const char *dexName(int16_t) { return ""; }
static const char *shownName(const char *s) { return s; }
static void toast(const char *) {}
static void guestBeginFarewell(uint32_t) {}
static void guestVisualTick(uint32_t) {}
static void guestSwapTick() {}
void guestSave();
#include "../guest_ui.ino"
}  // namespace visita

// ---------- lo que hacen las pruebas ----------
using namespace correo;

static void apunta() {  // la mochila, a la NVS (pet.flushSave)
  ::Preferences p;
  p.begin(mio("bolsa").c_str());
  p.putUInt("n", p.getUInt("n", 0) + 1);
}

static void apuntaClaves() {
  clavesHoy.clear();
  for (uint8_t k = 0; k < correo::frN; k++) clavesHoy.insert(std::string((const char *)correo::fr[k].key, LINK_KEY));
}

static bool enNvs(const char *key, uint32_t id) {  // la carta sigue guardada en esa cola
  MailMsg in[MAIL_INQ];
  MailOut out[MAIL_OUTQ];
  const bool es = !strcmp(key, "in");
  ::Preferences p;
  p.begin(mio("mail").c_str(), true);
  for (std::string k : { std::string(key), std::string("~") + key }) {
    if (es && p.getBytes(k.c_str(), in, sizeof(in)) == sizeof(in))
      for (auto &m : in)
        if (m.id == id) return true;
    if (!es && p.getBytes(k.c_str(), out, sizeof(out)) == sizeof(out))
      for (auto &o : out)
        if (o.on && o.msg.id == id) return true;
  }
  return false;
}

static void arranca() {
  // lo que no llego a guardarse antes de apagar puede pasar otra vez
  for (auto &x : cosas) {
    Cosa &c = x.second;
    if (c.de == YO) {
      if (c.pendDevolver == yo.sanas && enNvs("out", x.first)) c.devolver++;
      if (c.pendNota == yo.sanas) c.sinNota = true;
      c.pendDevolver = c.pendNota = -1;
    } else {
      if (c.pendAbrir == yo.sanas && enNvs("in", x.first)) c.abrir++;
      c.pendAbrir = -1;
    }
  }
  // la RAM, de cero
  correo::frN = inN = 0;
  memset((void *)correo::fr, 0, sizeof(correo::fr));
  enlace::mio = {};
  memset((void *)inq, 0, sizeof(inq));
  memset((void *)outq, 0, sizeof(outq));
  seen = MailSeen();
  cursor = wallNow = lastPollWall = lastSync = outFailAt = 0;
  myBox[0] = 0;
  correo::self = 0;
  wantNow = synced = loaded = outPend = inPend = false;
  enlace::active = enlace::frPend = false;
  enlace::frN = 0;
  enlace::frBad = (1 << LINK_FRIENDS) - 1;
  enlace::self = 0;
  visita::gst = GuestState();
  visita::guestSavePending = false;
  visita::guestRetryAt = 0;
  visita::guestDeclinedPid = 0;
  // y como setup()
  blobRepair();
  mailBegin();
  visita::guestBegin();
  mailTick(visita::pet.lastSeenEpoch = yo.reloj());
  if (!yo.dudosa)
    for (uint64_t f : yo.firmes) {
      bool esta = false;
      for (uint8_t i = 0; i < enlace::frN; i++) esta |= enlace::fr[i].pid == f;
      if (!esta) mal("falta un amigo al arrancar");
    }
}

static bool tieneClave(const std::string &k) {
  for (uint8_t i = 0; i < frN; i++)
    if (!memcmp(fr[i].key, k.data(), LINK_KEY)) return true;
  return false;
}
static void vuelta() {  // lo del bucle principal que toca al correo (TamaPoke.ino)
  const uint32_t w = yo.reloj();
  visita::pet.lastSeenEpoch = w;
  const bool ya = averias();
  mailTick(w);
  if (ya || averias()) yo.averiada = millis();
  else if (millis() - yo.averiada > 60000) yo.sanas++;  // lo que no se pudo guardar se reintenta cada minuto
  std::vector<uint32_t> antes;
  for (auto &o : outq)
    if (o.on && o.msg.type == MT_GIFT) antes.push_back(o.msg.id);
  uint8_t item;
  if (mailTakeRefund(item))
    for (uint32_t id : antes) {
      if (mailOutHas(id)) continue;
      Cosa &c = cosas[id];
      c.de = YO;  // tambien la que un corte dejo salir sin quitarla de la mochila
      c.tipo = MT_GIFT;
      if (c.servido && (sinAmigos || tieneClave(c.llave)) && c.acuseVisto + 30 * 86400 > real && !c.sinNota) mal("devuelto y su acuse ya se habia recogido");
      if (c.llego && !c.plazo && !c.sinNota) mal("devuelto sin recoger antes el buzon");
      apunta();
      c.devuelta++;
      c.pendDevolver = yo.sanas;
      break;
    }
  visita::guestTick(millis());
  const GuestAbroad &a = visita::gst.abroad;
  if (!a.on) yo.salioDeCasa = 0;
  else if (yo.salioDeCasa && w && real - yo.salioDeCasa > 30 * 3600) mal("de visita mas de lo que toca");
}

static bool abreLink() {
  if (!enlace::linkStart(LINK_IDLE_MS)) return false;
  if (yo.numero && enlace::self != yo.numero) mal("otro numero de jugador");
  yo.numero = enlace::self;
  return true;
}
static void cierraLink() {
  enlace::linkStop();
  mailRefreshFriends();
  if (enlace::frPend) return;
  for (uint8_t i = 0; i < enlace::frN; i++) yo.firmes.insert(enlace::fr[i].pid);
}
static void empareja(uint64_t pid, const uint8_t *clave) {
  enlace::pair.peer = pid;
  memcpy(enlace::pair.key, clave, LINK_KEY);
  enlace::pairDone();
}
static int amigo(uint64_t pid) { return enlace::friendOf(pid); }
static std::string claveDe(uint64_t pid) {
  const int f = amigo(pid);
  return f < 0 ? "" : std::string((const char *)enlace::fr[f].key, LINK_KEY);
}
static bool tiene(uint64_t pid) { return amigo(pid) >= 0; }
static void olvida(uint64_t pid) {
  if (!abreLink()) return;
  const int f = amigo(pid);
  if (f >= 0) {
    yo.firmes.erase(pid);
    enlace::linkForget((uint8_t)f);
  }
  cierraLink();
}

static size_t miBuzon(uint8_t *w, size_t cap) {
  MailBox b;
  mailMyBox(b);
  if (!b.box[0]) return 0;
  if (!yo.buzon.empty() && yo.buzon != b.box) mal("otro buzon: los demas amigos escriben al de antes");
  yo.buzon = b.box;
  return mailBoxToWire(b, w, cap);
}
static void suBuzon(uint64_t pid, const uint8_t *w, size_t n) {
  MailBox b;
  uint8_t caps;
  LinkTag nombre;
  if (!tiene(pid) || !mailBoxFromWire(w, n, b, &caps, &nombre)) return;
  enlace::linkSetFriendName(pid, nombre, true);
  mailSetFriendBox(pid, b);
  mailSetFriendCaps(pid, caps);
}

static void manda(uint8_t tipo, uint64_t pid) {  // muSend
  if (!tiene(pid) || !mailFriendReady(pid)) return;
  MailMsg m;
  m.type = tipo;
  m.species = 25;
  m.item = m.qty = 1;
  uint32_t id = 0;
  if (!mailSend(pid, m, &id)) return;
  Cosa &c = cosas[id];
  c.de = YO;
  c.tipo = tipo;
  if (tipo == MT_GIFT) apunta();  // un corte aqui: sigue en la mochila y ademas sale
  c.pagada = true;
}

static void recoge() {
  std::vector<uint32_t> caducos;
  for (auto &o : outq)
    if (mailOutExpired(o, wallNow)) caducos.push_back(o.msg.id);
  servidos.clear();
  entera = false;
  apuntaClaves();
  mailNetSync();
  if (entera)
    for (uint32_t id : caducos) cosas[id].plazo = true;
  for (uint32_t id : servidos) cosas[id].servido = true, cosas[id].acuseVisto = cosas[id].acuse;
}

static bool abre() {  // el mensajero (mail_ui.ino): a la mochila y luego fuera de la bandeja
  MailMsg m;
  for (uint8_t at = 0; mailPeekArrival(m, at); at++) {
    const uint8_t k = m.type == MT_CARD ? guestKind(m.gx) : (uint8_t)GX_NORMAL;
    if (k == GX_GUEST || (k == GX_INVITE && guestHourDiff(m.item | m.qty << 8, guestHour(yo.reloj())) > 0)) continue;
    Cosa &c = cosas[m.id];
    c.de = !YO;
    c.tipo = m.type;
    yo.enMano = m.id;
    if (m.type == MT_GIFT) apunta();
    c.abierta++;
    mailPopArrivalId(m.id);
    yo.enMano = 0;
    if (enNvs("in", m.id)) c.pendAbrir = yo.sanas;
    return true;
  }
  return false;
}

static bool sale(uint32_t id) { return mailOutHas(id); }
static bool hay(uint32_t id) {
  for (uint8_t i = 0; i < inN; i++)
    if (inq[i].id == id) return true;
  return false;
}
static int cola() {
  int n = 0;
  for (auto &o : outq) n += o.on;
  return n;
}

static void invita(uint64_t pid, uint8_t modo) {  // muSendInvite
  GuestState &g = visita::gst;
  const uint32_t w = visita::guestNow();
  if (!w || g.here.on || g.pending.id || !guestCooldownOver(g.lastInviteAt, w) || !guestCanInviteAt(modo, w) || !mailFriendReady(pid)) return;
  const uint16_t plazo = guestReplyDeadline(modo, w);
  MailMsg m;
  m.type = MT_CARD;
  m.gx = guestGx(GX_INVITE, modo);
  m.phrase = 2;
  m.item = (uint8_t)plazo;
  m.qty = plazo >> 8;
  m.species = 25;
  uint32_t id;
  if (!mailSend(pid, m, &id, true)) return;
  cosas[id].de = YO;
  g.lastInviteAt = w;
  g.pending.id = id;
  g.pending.to = pid;
  g.pending.mode = modo;
  g.pending.deadline = plazo;
  visita::guestSave();
}

static void contesta(bool si) {  // muReply
  GuestState &g = visita::gst;
  const uint32_t w = visita::guestNow();
  MailMsg v, m;
  if (!w || g.abroad.on || !mailFindArrival(GX_INVITE, v) || !mailFriendReady(v.from)) return;
  if (guestHourDiff(v.item | v.qty << 8, guestHour(w)) <= 0) return;
  const uint8_t modo = guestMode(v.gx);
  const uint16_t fin = guestEndHour(modo, w);
  uint32_t id;
  m.type = MT_CARD;
  m.gx = guestGx(si ? GX_GUEST : GX_DECLINE, modo);
  m.ackOf = v.id;
  m.species = 7;
  if (si) m.item = (uint8_t)fin, m.qty = fin >> 8, m.sticker = 2;
  else m.phrase = 3;
  if (!mailSend(v.from, m, &id, true)) return;
  cosas[id].de = YO;
  cosas[v.id].abierta++;
  yo.enMano = v.id;
  mailPopArrivalId(v.id);
  yo.enMano = 0;
  if (enNvs("in", v.id)) cosas[v.id].pendAbrir = yo.sanas;
  if (si) {
    g.abroad = {};
    g.abroad.on = 1;
    g.abroad.dex = m.species;
    g.abroad.host = v.from;
    g.abroad.mode = modo;
    g.abroad.msgId = id;
    g.abroad.start = w;
    g.abroad.end = fin;
    g.abroad.fromFarm = 1;
    yo.salioDeCasa = real;
  }
  guestNoteAnswered(g, v.id);
  visita::guestSave();
}

static void llama(const char *s) { enlace::linkSetMyName(s); }
static std::string yoSoy() { return enlace::linkMyName(); }
static bool listo(uint64_t pid) { return mailFriendReady(pid); }
static std::string comoLlama(uint64_t pid) {
  const int f = amigo(pid);
  return f < 0 ? "" : enlace::linkFriendAt((uint8_t)f).name;
}
static bool todosEnCasa() { return !visita::gst.abroad.on && !visita::gst.here.on && !visita::gst.pending.id; }

static bool pon() {
  yo.arranca = arranca, yo.vuelta = vuelta, yo.abreLink = abreLink, yo.cierraLink = cierraLink, yo.empareja = empareja;
  yo.claveDe = claveDe, yo.tiene = tiene, yo.olvida = olvida, yo.miBuzon = miBuzon, yo.suBuzon = suBuzon, yo.manda = manda;
  yo.recoge = recoge, yo.abre = abre, yo.sale = sale, yo.hay = hay, yo.cola = cola, yo.invita = invita, yo.contesta = contesta;
  yo.todosEnCasa = todosEnCasa, yo.llama = llama, yo.yoSoy = yoSoy, yo.comoLlama = comoLlama, yo.listo = listo;
  return true;
}
static const bool puesta = pon();
}  // namespace PLACA
#endif
