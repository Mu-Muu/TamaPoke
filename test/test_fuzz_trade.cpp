// pruebas al azar: trade (fuzz.h). Dos placas con friend_play.ino y farm.cpp de verdad, cada una con su tarjeta;
// de mentira solo la pantalla, la radio (pierde, repite, retrasa y desordena) y lo guardado en la NVS
#include "fuzz.h"
#include <algorithm>
#include <map>
#include <set>
#include "shim/Arduino.h"
#include "shim/Preferences.h"  // MockCut
#include "shim/SD_MMC.h"
#include "../audio.h"
#include "../friendmsg.h"
#include "../gym.h"
#include "../gyms.h"
#include "../i18n.h"
#include "../link.h"
#include "../mailbox.h"
#include "../pet.h"
#include "../regions.h"
#include "../sdmon.h"
#include "../sport.h"
#if defined(__linux__) && defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#else
static void __lsan_disable() {}
static void __lsan_enable() {}
#endif

// con estos el compilador dudaba entre los de aqui y los de link.h
#define linkSendGame enlaceManda
#define linkFriendTakeDay enlaceDia
namespace amigos {
// ---------- lo que friend_play.ino y farm.cpp usan de lo demas ----------
enum { CX = 233, CY = 233, PET_GROUND = 304 };
enum : uint16_t { UI_INK, UI_WHITE, UI_TRACK, UI_BAR_OK, UI_BAR_BAD, UI_BG_DAY, UI_HINT, RGB565_BLACK };
#define C565(r, g, b) (uint16_t)((r) << 8 | (g) << 3 | (b) >> 3)
struct Lienzo {
  template <class... A> void fillScreen(A...) {}
  template <class... A> void fillRect(A...) {}
  template <class... A> void fillCircle(A...) {}
  template <class... A> void fillTriangle(A...) {}
  template <class... A> void fillRoundRect(A...) {}
  template <class... A> void drawRoundRect(A...) {}
  template <class... A> void setTextColor(A...) {}
  void flush() {}
};
Lienzo lienzo, *gfx = &lienzo;
enum : uint8_t { PMD_IDLE, PMD_HOP, PMD_POSE, PMD_WALKL, PMD_WALKR, PMD_ATTACK };
struct PmdMon {
  bool loaded = false;
  bool has(uint8_t) { return true; }
  void load(int16_t, bool) {}
  void unload() {}
} pmd, visitorPmd;
struct Minis { const uint8_t *get(int) { return nullptr; } } thumbs;
const char *const *SPR_ICON_PLAY, *const *SPR_ICON_CANDY, *const *SPR_ICON_FARM, *const *SPR_ICON_TROPHY,
    *const *SPR_ICON_GYM, *const *SPR_ICON_STAR, *const *SPR_HEART;
const StrId ITEM_NAME[ITEM_COUNT] = {}, EV_NAME[EV_COUNT] = {};
template <class... A> void drawMap(A...) {}
template <class... A> void drawThumbIn(A...) {}
template <class... A> void drawItemIcon(A...) {}
template <class... A> void drawPmdActM(A...) {}
template <class... A> void hubRowAt(A...) {}
template <class... A> void lkPanel(A...) {}
template <class... A> void drawAskBox(A...) {}
template <class... A> void setSize(A...) {}
template <class... A> void setCur(A...) {}
template <class... A> void printT(A...) {}
template <class... A> void albumDate(A...) {}
void drawBackground() {}
void drawToast() {}
void drawGymHelperWin() {}
int textW(const char *, int) { return 0; }
int centerX(const char *, int) { return 0; }
int roomAt(int, int) { return 0; }
template <class... A> void fitText(A...) {}
void pageBlank() {}
void pageTitle(const char *, int, int) {}
void toast(const char *) {}
void tapGuard(uint32_t) {}
void wakeScreen(uint32_t) {}
const char *shownName(const char *s) { return s; }
int askTap(int16_t x, int16_t y) { return x >= 118 && x <= 218 && y >= 252 && y <= 304; }  // farm_ui.ino
uint32_t lastUserAt = 0;
uint32_t idleSince(uint32_t, uint32_t) { return 0; }

// deportes y gimnasios: no hay
bool chOpen = false, gymsOpen = false;
Athlete petAthlete() { return athleteOf(25); }
const char *sportsBlocked() { return "no"; }
bool sportsLeaveForFriend(uint8_t) { return true; }
bool gymsLeaveForFriend(uint8_t) { return true; }
void sportsFriendAnswer(uint8_t, const FInviteAns &) {}
void gymsFriendAnswer(uint8_t, const FInviteAns &) {}
void sportsJoinRace(uint8_t, const FRace &) {}
void gymsHelperRound(const FRound &) {}
void gymsHelperWin(const FGymEnd &, bool) {}
void gymsHelperEnd() {}
void sportsFriendGone(uint8_t) {}
void gymsFriendGone(uint8_t) {}
bool sportsWithFriendNow() { return false; }
bool gymsWithFriendNow() { return false; }
void sportsWithFriend(uint8_t) {}
void gymsWithFriend(uint8_t) {}

// ---------- las dos placas ----------
struct Mascota : Pet {  // la NVS de su placa es Placa: lo que importa aqui es que se guarda y cuando
  void flushSave();
  void friendPlay();
} *mascota = nullptr;
struct Placa {
  std::vector<uint8_t> ram;  // las variables de friend_play.ino y farm.cpp mientras corre la otra
  Mascota *pet = nullptr;
  std::string raiz;                  // su tarjeta
  uint32_t reloj = 0, idaAt = 0;     // su millis(); cuando se dejo de oir
  bool abierto = false;              // "见面"
  int16_t fuera = 0, busca = 0;      // de visita en casa de un amigo; de busqueda del tesoro
  uint16_t bolsa[ITEM_COUNT] = {};   // lo guardado en la NVS
  PetRec comp;
  bool diaJugado = false;
  int juegos = 0;
};
Placa *const placas = new Placa[2];  // no se destruyen: dentro de ram va el puntero a su granja
int yo = 0;  // la que corre

struct Paquete {
  int a;
  uint8_t type;
  std::vector<uint8_t> b;
  uint32_t at;
  bool copia;
};
std::vector<Paquete> aire;
bool sucio = false;      // algo salio mal: puede quedar una copia (friendmsg.h: un mensaje que no llega, uno que se va...)
int corteGuardar = 0;    // se va la luz al guardar en la NVS: 1 antes, 2 despues
uint32_t txid = 0;
int toques = 0;          // operaciones con las tarjetas
std::set<uint32_t> dichoNo;  // regalos rechazados
std::set<int16_t> ofrecio[2];  // desde la ultima mirada: en la misma tanda puede empezar otro intercambio

uint32_t millis() { return ::millis() + placas[yo].reloj; }
uint32_t esp_random() { return ++txid ? txid : ++txid; }  // no se repiten, y dan la vuelta
uint32_t rtcEpoch() { return 1799650800u; }

struct Tarjeta {
  String ruta(const String &p) { return toques++, String(placas[yo].raiz + p); }
  bool mkdir(const String &p) { return ::SD_MMC.mkdir(ruta(p)); }
  bool exists(const String &p) { return ::SD_MMC.exists(ruta(p)); }
  bool remove(const String &p) { return ::SD_MMC.remove(ruta(p)); }
  bool rename(const String &a, const String &b) { return ::SD_MMC.rename(ruta(a), ruta(b)); }
  File open(const String &p, const char *m = FILE_READ) { return ::SD_MMC.open(ruta(p), m); }
} SD_MMC;

// el enlace (link.cpp): cifrado, de uno en uno, y lo repetido por la radio ya quitado
bool linkOpen = true;
bool linkActive() { return placas[yo].abierto; }
void linkTouch() {}
uint64_t linkSelfId() { return 100 + yo; }
uint8_t linkFriendCount() { return 1; }
bool linkFriendRam(uint8_t) { return false; }
LinkFriend amigoFr;
const LinkFriend &linkFriendAt(uint8_t) { return amigoFr.pid = 101 - yo, amigoFr; }
const char *linkFriendShown(uint8_t) { return amigoFr.name; }
LinkPeer amigoCerca;
LinkPair pareja;
const LinkPair &linkPairing() { return pareja; }
const LinkPeer &linkNearby(uint8_t) { return amigoCerca.caps = CAP_GIFT | CAP_TRADE | CAP_PLAY, amigoCerca; }
int linkFriendNearby(uint8_t) {  // al apagarse el otro tarda en saberse (LINK_GONE_MS)
  const Placa &o = placas[!yo];
  return o.abierto || ::millis() - o.idaAt < LINK_GONE_MS ? 0 : -1;
}
bool linkSendGame(uint8_t fi, uint8_t type, const uint8_t *b, uint16_t n, bool fiable) {
  if (!linkActive() || linkFriendNearby(fi) < 0) return false;
  if (type == FM_DEX) return true;
  int sinAck = 0;
  for (const Paquete &p : aire) sinAck += p.a == !yo && !p.copia && ::millis() - p.at < 800;
  if (fiable && sinAck >= 3) return sucio = true, false;  // LINK_OUTS
  if (type == FM_GIFT_ANS && !b[4]) dichoNo.insert(linkGet32(b));
  aire.push_back({ !yo, type, std::vector<uint8_t>(b, b + n), ::millis(), false });
  return true;
}
bool linkFriendTakeDay(uint8_t, uint8_t what) {
  if (what != LDAY_PLAY || placas[yo].diaJugado) return false;
  return placas[yo].diaJugado = true;
}

bool guestAbroad(int16_t dex) { return placas[yo].fuera == dex; }
bool outOnQuest(int16_t dex) { return placas[yo].busca == dex; }
int farmHomeCount();
int farmHomeAt(int k);
static void fpTrCancel(uint8_t why);  // el prototipo que pone Arduino

#include "../photos.h"
bool photoAdd(const FriendPhoto &) { return false; }
int photoCount() { return 0; }
bool photoGet(int, FriendPhoto &) { return false; }

#define pet (*mascota)
#include "../farm.cpp"
#include "../friend_play.ino"
#undef pet

int farmHomeCount() {  // guest_ui.ino
  int n = 0;
  for (int i = 0; i < farmCount(); i++) n += !guestAbroad(farmAt(i).speciesId);
  return n;
}
int farmHomeAt(int k) {
  for (int i = 0; k >= 0 && i < farmCount(); i++)
    if (!guestAbroad(farmAt(i).speciesId) && k-- == 0) return i;
  return -1;
}

void Mascota::flushSave() {
  if (!savePending()) return;
  mockAdvanceMillis(1000);  // la NVS congela la placa
  int corte = corteGuardar;
  corteGuardar = 0;
  if (corte == 1) throw MockCut();
  Pet::flushSave();
  memcpy(placas[yo].bolsa, bag, sizeof(bag));
  if (corte == 2) throw MockCut();
}
void Mascota::friendPlay() {
  placas[yo].juegos++;
  Pet::friendPlay();
}

// las variables de una placa: si se añade una en friend_play.ino, aqui tambien
struct Trozo { void *p; size_t n; };
#define V(x) { (void *)&x, sizeof(x) }
const Trozo RAM[] = {
  V(entries), V(count), V(fpFi), V(fpStage), V(fpPlayT0), V(fpPlayUntil), V(fpFiveAt), V(fpFive), V(fpGift), V(fpGiftSeen),
  V(fpGiftAsk), V(fpGiftPage), V(fpPhotoPage), V(fpIn), V(fpInFi), V(fpInItem), V(fpInTx), V(fpInUntil), V(fpInInv),
  V(fpWaitHost), V(fpWaitUntil), V(fpGymWon), V(fpMsgUntil), V(fpMsgAt), V(fpDexSent), V(fpBoxSent), V(fpWasActive),
  V(fpPhotoN), V(fpTr), V(fpTrFi), V(fpTrPage), V(fpTrDoneAt), V(fpTest), V(fpIO.fi), V(mascota),
};
#undef V
std::vector<uint8_t> copiaRam() {
  std::vector<uint8_t> v;
  for (const Trozo &t : RAM) v.insert(v.end(), (uint8_t *)t.p, (uint8_t *)t.p + t.n);
  return v;
}
void ponRam(const std::vector<uint8_t> &v) {
  size_t i = 0;
  for (const Trozo &t : RAM) memcpy(t.p, &v[i], t.n), i += t.n;
}
const std::vector<uint8_t> &ramCero() {  // recien encendida
  static const std::vector<uint8_t> v = copiaRam();
  return v;
}
void usa(int p) {
  if (p == yo) return;
  placas[yo].ram = copiaRam();
  yo = p;
  ponRam(placas[yo].ram.empty() ? ramCero() : placas[yo].ram);
}

void enciende(int p) {  // solo queda lo guardado
  usa(p);
  Placa &x = placas[p];
  free(entries);
  delete x.pet;
  ponRam(ramCero());
  mascota = x.pet = new Mascota();
  mascota->lastSeenEpoch = rtcEpoch();
  mascota->importRec(x.comp);
  memcpy(mascota->bag, x.bolsa, sizeof(x.bolsa));
  mascota->flushSave();
  x.abierto = false;
  x.idaAt = ::millis();
  x.diaJugado = false;  // el dia se guarda al cerrar "见面"
  x.juegos = 0;
  aire.erase(std::remove_if(aire.begin(), aire.end(), [&](const Paquete &q) { return q.a == p; }), aire.end());
  sucio = true;
  for (bool ok = false; !ok;) {
    try {
      farmLoad(*mascota);
      ok = true;
    } catch (MockCut &) { mockSdPowerOn(); }
  }
}
template <class F> void con(int p, F f) {  // algo que hace la placa p; si se va la luz, vuelve a encenderse
  usa(p);
  try {
    f();
  } catch (MockCut &) {
    mockSdPowerOn();
    enciende(p);
  }
}

void vuelta(int p) { con(p, [] { friendLoop(millis()); }); }
void abre(int p) {
  placas[p].abierto = true;
  vuelta(p);
}

// ---------- quien esta donde ----------
const int16_t ESPECIES[] = { 1, 4, 7, 20, 25, 63, 133, 150, 201, 202 };
uint32_t nacidos = 0;
PetRec ficha(int16_t dex) {
  PetRec r;
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = dex;
  r.fullness = r.joy = r.energy = r.hygiene = 80;
  r.geneAtk = r.geneDef = r.geneSpe = 100;
  r.bornEpoch = ++nacidos;  // quien es
  r.farmEpoch = rtcEpoch();
  return r;
}
std::string fichero(int p, int16_t dex) {
  char s[40];
  snprintf(s, sizeof(s), "%s/farm/f%04d.bin", placas[p].raiz.c_str(), dex);
  return s;
}
void aLaGranja(int p, const PetRec &r) { mockSdPut(fichero(p, r.speciesId), std::string((const char *)&r, sizeof(r))); }
// los de la placa p, por quien es: lo que se lee de verdad en su tarjeta, y el compañero
std::map<uint32_t, int16_t> gente(int p) {
  std::map<uint32_t, int16_t> m;
  for (int16_t d : ESPECIES) {
    std::string b = mockSdBytes(fichero(p, d));
    PetRec r;
    if (b.size() != sizeof(r)) continue;
    memcpy((void *)&r, b.data(), sizeof(r));
    if (r.speciesId == d) m[r.bornEpoch] = d;
  }
  m[placas[p].comp.bornEpoch] = placas[p].comp.speciesId;
  return m;
}

void empieza(uint32_t tx, uint32_t t) {
  ramCero();
  mockSdReset();
  sdReady = true;
  mockSetMillis(t);
  aire.clear();
  dichoNo.clear();
  for (auto &o : ofrecio) o.clear();
  corteGuardar = 0;
  txid = tx;
  nacidos = 0;
  linkOpen = true;
  for (int p = 0; p < 2; p++) {
    Placa &x = placas[p];
    x.raiz = p ? "/b" : "/a";
    ::SD_MMC.mkdir(x.raiz);
    ::SD_MMC.mkdir(x.raiz + "/farm");
    x.reloj = p ? 0x1234567 : 0;
    x.fuera = x.busca = 0;
    x.diaJugado = false;
    x.juegos = 0;
    memset(x.bolsa, 0, sizeof(x.bolsa));
    x.bolsa[ITEM_CANDY] = x.bolsa[ITEM_MINT] = 3;
    x.comp = ficha(p ? 63 : 25);
    for (int16_t d : p ? std::vector<int16_t>{ 20, 133, 150 } : std::vector<int16_t>{ 1, 4, 7 }) aLaGranja(p, ficha(d));
  }
  for (int p = 0; p < 2; p++) enciende(p);
  for (int p = 0; p < 2; p++) abre(p);
  sucio = false;
}

// ---------- lo que pasa ----------
void llega(size_t i) {
  if (i >= aire.size()) return;
  Paquete q = aire[i];
  aire.erase(aire.begin() + i);
  if (!placas[q.a].abierto) return void(sucio = true);
  // una copia de un regalo ya rechazado no llega: el enlace la quita (LinkDedupe)
  if (q.copia && q.type == FM_GIFT && dichoNo.count(linkGet32(q.b.data()))) return;
  usa(q.a);
  ofrecio[q.a].insert(fpTr.mine);
  con(q.a, [&] { friendRx(0, q.type, q.b.data(), (uint16_t)q.b.size()); });
  vuelta(q.a);
}
void llegaTodo() {
  for (int k = 0; k < 40 && !aire.empty(); k++) llega(0);
}
bool deRegalo(const Paquete &q) { return q.type == FM_GIFT || q.type == FM_GIFT_ANS; }
void pasa(uint32_t ms) {
  for (; ms; ) {
    uint32_t d = std::min(ms, (uint32_t)500);
    ms -= d;
    mockAdvanceMillis(d);
    for (size_t i = aire.size(); i--;) {
      if (::millis() - aire[i].at <= 1000) continue;
      sucio = true;
      if (deRegalo(aire[i])) aire.erase(aire.begin() + i);  // el enlace lo deja a los 0,8 s
    }
    // el plazo que se acaba con un si ya dado: el otro puede estar guardandolo
    for (int p = 0; p < 2; p++) {
      usa(p);
      if (fpTr.active() && fpTr.iOk && (int32_t)(millis() - fpTr.until) >= 0) sucio = true;
      vuelta(p);
    }
  }
}
void toca(int p, int x, int y) {  // linkTap
  if (!placas[p].abierto) return;
  con(p, [&] {
    if (friendOverlayTap(x, y)) return;
    if (friendScreenOpen()) friendTap(x, y);
    else openFriendMenu(0);
  });
}
void desliza(int p, int dir) {  // linkSwipe
  if (!placas[p].abierto) return;
  con(p, [&] {
    if (!friendOverlaySwipe() && friendScreenOpen()) friendSwipe(dir);
  });
}
const int SI[2] = { 160, 278 }, NO[2] = { 300, 278 };                       // la pregunta (farm_ui.ino)
const int CAMBIAR[2] = { CX - 80, FPT_BTN_Y + 20 }, DEJARLO[2] = { CX + 80, FPT_BTN_Y + 20 };
int filaY(int row) { return FPM_Y0 + row * FPM_STEP + 10; }
void casilla(int p, int k) { toca(p, FPK_X0 + (k % 3) * FPK_CELL + 40, FPK_Y0 + (k / 3) * FPK_CELL + 40); }

// el toque que toca para acabar un intercambio (o un regalo), con la casilla k
void sigue(int p, int k, bool regalo) {
  usa(p);
  if (!placas[p].abierto) return abre(p);
  if (friendOverlay()) return toca(p, SI[0], SI[1]);
  if (!friendScreenOpen()) return toca(p, CX, CY);
  switch (fpStage) {
    case FP_MENU: return toca(p, CX, filaY(regalo ? FPM_GIFT : FPM_TRADE));
    case FP_TRADE_PICK: return casilla(p, k);
    case FP_GIFT: return toca(p, FP_GRID_X + (k % 2) * FP_CELL + 40, FP_GRID_Y + 40);
    case FP_TRADE: return toca(p, CAMBIAR[0], CAMBIAR[1]);
    default: return desliza(p, 1);
  }
}
// uno de la granja sale de compañero y el que habia entra (farmSwapIn, farm_ui.ino, en su orden)
void cambiaCompa(int p, int k) {
  mockSdFaultAt(0, SDF_FAIL);  // si la tarjeta falla aqui es cosa de farm.cpp y farm_ui.ino
  con(p, [&] {
    int i = farmHomeAt(farmCount() ? k % farmCount() : 0);
    PetRec sale, cur = placas[yo].comp;
    if (i < 0 || guestAbroad(farmAt(i).speciesId) || !farmPeek(farmAt(i).speciesId, sale)) return;
    if (mascota->inFarm(cur.speciesId) || mockSdHas(fichero(yo, cur.speciesId)) || !farmPut(*mascota, cur)) return;
    mascota->importRec(sale);
    placas[yo].comp = sale;
    farmTake(*mascota, sale.speciesId, sale);
  });
}
void cierra(int p) {
  usa(p);
  placas[p].abierto = false;
  placas[p].idaAt = ::millis() - LINK_GONE_MS;  // se despide (LT_BYE)
  sucio = true;
  vuelta(p);
}

int objetos() {  // en las dos mochilas, y el que va de camino
  int n = 0;
  for (int p = 0; p < 2; p++) {
    usa(p);
    n += mascota->bag[ITEM_CANDY] + mascota->bag[ITEM_MINT];
  }
  return n;
}

struct Mundo {
  std::map<uint32_t, int16_t> antes[2];
  std::string mal;
  int visto = -1;
  bool regalo;

  void falla(const std::string &s) { if (mal.empty()) mal = s; }
  void mira() {  // cada uno en alguna parte, y de una placa solo se va el que ella ofrecio
    if (visto == toques) {
      for (auto &o : ofrecio) o.clear();
      return;
    }
    visto = toques;
    std::map<uint32_t, int16_t> g[2] = { gente(0), gente(1) };
    for (uint32_t id = 1; id <= nacidos; id++)
      if (!g[0].count(id) && !g[1].count(id)) return falla("se perdio el " + std::to_string(id));
    for (int p = 0; p < 2; p++) {
      usa(p);
      for (auto &x : antes[p])
        if (!g[p].count(x.first) && x.second != fpTr.mine && !ofrecio[p].count(x.second))
          falla("se fue uno que no se ofrecio: " + std::to_string(x.first));
      antes[p] = g[p];
      ofrecio[p].clear();
    }
    if (mockSdMisuse()) falla("un fichero abierto se borro o se reescribio");
  }
  void paso(uint32_t x, bool limpio) {
    const int p = (x >> 5) & 1, k = (x >> 6) % 9;
    const uint32_t n = x >> 6;
    int op = x % 32;
    if (limpio && op >= 14 && op != 16) op = op < 24 ? 0 : 10;  // un mensaje repetido no es excusa
    switch (op) {
      default: sigue(p, k, regalo); break;  // 0..9
      case 10: case 11: case 12: case 13: llegaTodo(); break;
      case 14: if (aire.size() > 1) llega(n % aire.size()); break;
      case 15:
        if (aire.empty()) break;
        aire.erase(aire.begin() + n % aire.size());
        sucio = true;
        break;
      case 16:
        if (aire.empty()) break;
        aire.push_back(aire[n % aire.size()]);
        aire.back().copia = true;
        break;
      case 17: case 18: {
        static const uint32_t MS[] = { 100, 900, 2500, 11000, 29700, 61000 };
        pasa(MS[n % 6]);
        break;
      }
      case 19: toca(p, NO[0], n % 2 ? NO[1] : DEJARLO[1]); break;
      case 20: desliza(p, n % 3 ? 1 : -1); break;
      case 21: enciende(p); break;
      case 22: mockSdFaultAt(1 + n % 14, (MockSdFault)((n >> 6) % SDF_COUNT)); sucio = true; break;
      case 23: corteGuardar = 1 + n % 2; break;
      case 24: if (placas[p].abierto) cierra(p); break;
      case 25: cambiaCompa(p, k); sucio = true; break;
      case 26: case 27: {  // se va de visita o a por un tesoro, o vuelve
        usa(p);
        int16_t &d = op == 26 ? placas[p].fuera : placas[p].busca;
        int i = farmHomeAt(k);
        d = d || i < 0 ? 0 : farmAt(i).speciesId;
        sucio = true;
        break;
      }
      case 28: {  // la tarjeta llena, o ya no
        size_t usado = 0;
        for (int q = 0; q < 2; q++)
          for (int16_t d : ESPECIES) usado += mockSdBytes(fichero(q, d)).size();
        mockSdRoom(n % 2 ? SIZE_MAX : usado + (n >> 1) % 80);
        sucio = true;
        break;
      }
      case 29: con(p, [] { mascota->flushSave(); }); break;  // atenuada, o durmiendo
      case 30: toca(p, CX - 60, regalo ? filaY(FPM_PLAY) : 200); break;
      case 31: {  // uno nuevo en su granja: los dos pueden tener la misma especie
        con(p, [&] {
          int16_t d = ESPECIES[n % 8];  // el 201 y el 202, para el final
          if (nacidos > 14 || mascota->ownsSpecies(d) || mockSdHas(fichero(yo, d))) return;
          PetRec r = ficha(d);
          aLaGranja(yo, r);
          indexPut(entryOf(r));
          setBit(*mascota, d, true);
          toques++;
        });
        sucio = true;
        break;
      }
    }
    mira();
  }
  // todo acaba: nadie se queda colgado, y despues se puede volver a cambiar
  void fin(int tenian) {
    mockSdFaultAt(0, SDF_FAIL);
    mockSdRoom(SIZE_MAX);
    corteGuardar = 0;
    bool limpio = !sucio;
    llegaTodo();
    for (int k = 0; k < 9; k++) pasa(10000), llegaTodo();
    mira();
    for (int p = 0; p < 2; p++) {
      usa(p);
      if (fpTr.active() || fpGift.on || fpIn != FPI_NONE) falla("se quedo a medias la placa " + std::to_string(p));
      if (placas[p].juegos > 1) falla("jugar juntos dio animo dos veces en un dia");
    }
    int n = objetos();
    if (n < tenian) falla("se perdio un objeto: " + std::to_string(n));
    if (limpio) {
      if (n > tenian) falla("un regalo de mas: " + std::to_string(n));
      std::map<uint32_t, int16_t> a = gente(0), b = gente(1);
      for (auto &x : a)
        if (b.count(x.first)) falla("dos copias sin motivo del " + std::to_string(x.first));
    }
    if (!mal.empty()) return;
    // con las dos recien encendidas la granja es lo que hay en la tarjeta
    for (int p = 0; p < 2; p++) {
      placas[p].fuera = placas[p].busca = 0;
      if (nacidos & 1) enciende(p);
      abre(p);
      usa(p);
      if (fpFi < 0) toca(p, CX, CY);
      for (int k = 0; k < 3 && fpStage != FP_MENU; k++) desliza(p, 1);
      if (fpStage != FP_MENU) return falla("no se puede volver al menu");
    }
    aire.clear();
    int16_t da = 201, db = 202;
    for (int p = 0; p < 2; p++) {
      int16_t d = p ? db : da;
      con(p, [&] { farmPut(*mascota, ficha(d)); });
    }
    if (!cambian(da, db)) return falla("ya no se puede cambiar");
    mira();
    std::map<uint32_t, int16_t> a = gente(0), b = gente(1);
    if (a.count(nacidos - 1) || b.count(nacidos) || !a.count(nacidos) || !b.count(nacidos - 1))
      falla("el ultimo intercambio salio mal");
  }
  static bool elige(int p, int16_t dex) {  // en la rejilla, pasando paginas
    usa(p);
    if (fpStage != FP_TRADE_PICK) return false;
    for (int k = 0; k < farmHomeCount(); k++)
      if (farmAt(farmHomeAt(k)).speciesId == dex) {
        for (int g = 0; g < k / 9; g++) desliza(p, -1);
        casilla(p, k % 9);
        return true;
      }
    return false;
  }
  // un intercambio sin tropiezos: la 0 da da y la 1 contesta con db
  static bool cambian(int16_t da, int16_t db) {
    toca(0, CX, filaY(FPM_TRADE));
    if (!elige(0, da)) return false;
    llegaTodo();
    toca(1, SI[0], SI[1]);
    if (!elige(1, db)) return false;
    llegaTodo();
    for (int p = 0; p < 2; p++) toca(p, CAMBIAR[0], CAMBIAR[1]);
    llegaTodo();
    pasa(4000);
    usa(0);
    bool hecho = fpTr.removed;
    usa(1);
    return hecho && fpTr.removed;
  }
};

std::string corre(const FuzzSteps &s, bool regalo) {
  __lsan_disable();  // al irse la luz a medias quedan ficheros sin soltar
  // el primero: por donde van los numeros y el reloj (cerca de dar la vuelta) y si hay fallos
  const uint32_t c = s.empty() ? 0 : s[0];
  empieza(c & 1 ? 0xFFFFFFFFu - c % 5 : 1000, c & 2 ? 0xFFFFFFFFu - (c >> 8) % 120000 : 1000);
  Mundo m;
  m.regalo = regalo;
  for (int p = 0; p < 2; p++) m.antes[p] = gente(p);
  for (size_t i = 1; i < s.size() && m.mal.empty(); i++) m.paso(s[i], c % 16 < 4);
  if (m.mal.empty()) m.fin(12);
  __lsan_enable();
  return m.mal;
}
}  // namespace amigos
using namespace amigos;

TEST(fuzz_trade, nadie_se_pierde_al_cambiar) {
  fuzz("cambiar", 300, 90, [](const FuzzSteps &s) { return corre(s, false); });
}

TEST(fuzz_trade, un_choque_por_pareja_y_un_regalo_visto_se_recuerda) {
  fuzz("chocar", 300, 60, [](const FuzzSteps &s) {
    HiFive h;
    GiftSeen g;
    std::vector<uint32_t> vistos;
    uint32_t now = s.empty() ? 0 : 0u - s[0] % 20000, mio = 0, suyo = 0, id = 0u - (s.empty() ? 0 : s[0] % 9);
    bool hayMio = false, haySuyo = false;  // toques que aun no han chocado
    for (uint32_t x : s) {
      now += (x >> 4) % 1500;
      bool m = x & 1;
      (m ? mio : suyo) = now;
      (m ? hayMio : haySuyo) = true;
      bool debe = hayMio && haySuyo && (m ? now - suyo : now - mio) < FRIEND_TAP_MS;
      if ((m ? h.tapMine(now) : h.tapTheirs(now)) != debe) return std::string(debe ? "no choco" : "choco de mas");
      if (debe) hayMio = haySuyo = false;
      if (x & 2) {  // uno nuevo
        if (g.seen(++id)) return std::string("un regalo nuevo salia como cogido");
        g.add(id);
        vistos.push_back(id);
      } else if (!vistos.empty()) {
        g.add(vistos.back());  // la copia no ocupa otro sitio
      }
      for (size_t k = 0; k < vistos.size() && k < GIFT_SEEN; k++)
        if (!g.seen(vistos[vistos.size() - 1 - k])) return std::string("olvido un regalo cogido");
    }
    return std::string();
  });
}

TEST(fuzz_trade, los_regalos_ni_se_pierden_ni_se_cobran_dos_veces) {
  fuzz("regalar", 300, 60, [](const FuzzSteps &s) { return corre(s, true); });
}

// ---------- lo que encontraron, con pasos fijos ----------
static int cuantos(uint32_t id) { return (int)gente(0).count(id) + (int)gente(1).count(id); }
static void ofrecen(int16_t da, int16_t db) {  // los dos eligen; falta que digan que si
  usa(0);
  if (fpFi < 0) toca(0, CX, CY);
  toca(0, CX, filaY(FPM_TRADE));
  Mundo::elige(0, da);
  llegaTodo();
  toca(1, SI[0], SI[1]);
  Mundo::elige(1, db);
  llegaTodo();
}
static void dicenQueSi() {
  for (int p = 0; p < 2; p++) toca(p, CAMBIAR[0], CAMBIAR[1]);
}
static void acaba() {
  mockSdFaultAt(0, SDF_FAIL);
  for (int k = 0; k < 9; k++) llegaTodo(), pasa(10000);
}
static void estanTodos(const std::string &donde) {  // con las dos recien encendidas
  for (int p = 0; p < 2; p++) enciende(p);
  for (uint32_t id = 1; id <= nacidos; id++) CHECK_MSG(cuantos(id) >= 1, donde + ": falta el " + std::to_string(id));
}
static void regala() {  // la 0 ofrece un caramelo
  toca(0, CX, CY);
  toca(0, CX, filaY(FPM_GIFT));
  toca(0, FP_GRID_X + 40, FP_GRID_Y + 40);
  toca(0, SI[0], SI[1]);
  CHECK_EQ(aire.size(), (size_t)1);
}

TEST(fuzz_trade, si_la_ficha_no_llega_a_la_tarjeta_no_se_dice_que_esta) {
  int fallos = 0;
  for (int n = 1; n < 20; n++) {  // cada operacion con la tarjeta: una es cerrar el fichero, que falla callado
    empieza(1000, 1000);
    ofrecen(4, 133);
    dicenQueSi();
    mockSdFaultAt(n, SDF_FAIL);
    llegaTodo();
    fallos += mockSdOps() >= n;
    acaba();
    estanTodos("operacion " + std::to_string(n));
  }
  CHECK(fallos > 10);
}

TEST(fuzz_trade, el_mio_que_no_se_pudo_leer_no_se_pisa_con_el_del_amigo) {
  int casos = 0;
  for (int n = 1; n < 40; n++) {
    empieza(1000, 1000);
    con(0, [] { farmPut(*mascota, ficha(133)); });  // otro, de la misma especie que uno de la 1
    mockSdFaultAt(n, SDF_FAIL);                      // la tarjeta falla una vez al encender
    enciende(1);
    mockSdFaultAt(0, SDF_FAIL);
    if (mascota->inFarm(133) || !farmCount()) continue;
    casos++;
    abre(1);
    ofrecen(133, 20);
    dicenQueSi();
    acaba();
    estanTodos("fallo " + std::to_string(n));
  }
  CHECK(casos > 0);
}

TEST(fuzz_trade, un_corte_al_recibir_y_otra_vez_no_pierde_a_nadie) {
  for (int f = SDF_CUT_BEFORE; f <= SDF_CUT_SHARED; f++) {
    if (f != SDF_CUT_BEFORE && f != SDF_CUT_AFTER && f != SDF_CUT_SHARED) continue;
    for (int n = 1; n < 20; n++) {
      empieza(1000, 1000);
      ofrecen(4, 133);
      dicenQueSi();
      mockSdFaultAt(n, (MockSdFault)f);
      llega(0);  // el si de la 0: la 1 guarda y se le va la luz
      aire.clear();
      mockSdFaultAt(0, SDF_FAIL);
      abre(1);
      acaba();
      ofrecen(4, 20);
      dicenQueSi();
      acaba();
      estanTodos("corte " + std::to_string(f) + " en " + std::to_string(n));
    }
  }
}

TEST(fuzz_trade, un_regalo_sin_respuesta_no_se_pierde_al_apagar) {
  empieza(1000, 1000);
  regala();
  con(0, [] { mascota->flushSave(); });  // la pantalla se atenua, o se acaba la bateria
  enciende(0);
  llegaTodo();
  toca(1, NO[0], NO[1]);
  acaba();
  CHECK_EQ(objetos(), 12);
}

TEST(fuzz_trade, un_regalo_cogido_se_guarda_antes_de_contestar) {
  for (int corte = 0; corte < 3; corte++) {
    empieza(1000, 1000);
    regala();
    llegaTodo();
    corteGuardar = corte;
    toca(1, SI[0], SI[1]);
    acaba();
    CHECK(objetos() >= 12);  // con un corte puede haber uno de mas, nunca de menos
    if (!corte) CHECK_EQ(objetos(), 12);
  }
}

TEST(fuzz_trade, un_regalo_repetido_no_se_cobra_dos_veces) {
  empieza(1000, 1000);
  regala();
  const Paquete copia = aire[0];
  llegaTodo();
  toca(1, SI[0], SI[1]);
  acaba();
  aire.push_back(copia);
  llegaTodo();
  toca(1, SI[0], SI[1]);
  acaba();
  CHECK_EQ(objetos(), 12);
}

TEST(fuzz_trade, un_si_en_el_ultimo_momento_no_da_dos_regalos) {
  empieza(1000, 1000);
  regala();
  pasa(500);  // tarda en llegar
  llegaTodo();
  pasa(FRIEND_ASK_MS - 200);
  toca(1, SI[0], SI[1]);
  acaba();
  CHECK_EQ(objetos(), 12);
}
