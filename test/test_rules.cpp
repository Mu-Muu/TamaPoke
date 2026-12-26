#include <fstream>
// Reglas del firmware que nadie mas mira (las que se ven en el codigo fuente, en test_rules.py)
#include "framework.h"
#include "fuzz.h"
#include "trip_fixture.h"
#include "shim/Preferences.h"
#include "shim/nvs_flash.h"
#include <HTTPClient.h>
#include <SD_MMC.h>
#include <WiFiClientSecure.h>
#include <map>
#include "../backup.h"
#include "../voicemsg.h"
#include "../blit.h"
#include "../blobsafe.h"
#include "../chess.h"
#include "../config.h"
#include "../friendmsg.h"
#include "../guest.h"
#include "../link.h"
#define nvsReadBlob fuera_nvsReadBlob  // aqui, la de correo::
#include "../mailbox.h"
#undef nvsReadBlob
#include "../pet.h"
#include "../sdmon.h"
#include "../tripsave.h"

// ---------- lo que se guarda tal cual ----------
// la ficha de la granja: si cambia, PET_REC_VER sube, readRec (farm.cpp) aprende el largo de antes y esto se pone al dia
static_assert(PET_REC_VER == 5 && sizeof(PetRec) == 64, "otra ficha: hace falta otra version");
static_assert(PET_REC_V1_SIZE == 48 && PET_REC_V2_SIZE == 52 && PET_REC_V3_SIZE == 56 && PET_REC_V4_SIZE == 60,
              "las fichas de antes ya no se leerian");
static_assert(sizeof(PetRec) <= F_TRADE_REC_MAX, "no cabe en un intercambio");

// numeros que estan en las partidas: los nuevos, siempre al final
#define FIJO(nombre, n) static_assert(nombre == n, #nombre " ya esta guardado con otro numero")
FIJO(ITEM_CANDY, 0); FIJO(ITEM_MEDICINE, 1); FIJO(ITEM_POTION_STR, 2); FIJO(ITEM_POTION_SPD, 3);
FIJO(ITEM_SHINY_CHARM, 4); FIJO(ITEM_EGG_COMMON, 5); FIJO(ITEM_EGG_RARE, 6); FIJO(ITEM_EGG_LEGEND, 7);
FIJO(ITEM_POTION_HATCH, 8); FIJO(ITEM_MEGA_STONE, 9); FIJO(ITEM_FRUIT_STA, 10); FIJO(ITEM_FRUIT_RES, 11);
FIJO(ITEM_FRUIT_VIT, 12); FIJO(ITEM_FRUIT_GOLD, 13); FIJO(ITEM_FISH, 14); FIJO(ITEM_PEARL, 15);
FIJO(ITEM_MEGA_SHARD, 16); FIJO(ITEM_EGG_WATER, 17); FIJO(ITEM_EGG_FOSSIL, 18); FIJO(ITEM_POTION_END, 19);
FIJO(ITEM_MINT, 20); FIJO(ITEM_SHINY_CANDY, 21);
FIJO(ACC_BOW, 0); FIJO(ACC_FLOWER, 1); FIJO(ACC_CAP, 2); FIJO(ACC_WITCH, 3); FIJO(ACC_TOPHAT, 4); FIJO(ACC_CROWN, 5);
FIJO(NAT_EASY, 0); FIJO(NAT_GLUTTON, 1); FIJO(NAT_PLAYFUL, 2); FIJO(NAT_TIDY, 3); FIJO(NAT_LAZY, 4);
FIJO(MED_LV10, 1 << 0); FIJO(MED_LV20, 1 << 1); FIJO(MED_LV30, 1 << 2); FIJO(MED_RETIRED, 1 << 3);
FIJO(MED_STREAK7, 1 << 4); FIJO(MED_BOND, 1 << 5); FIJO(MED_FINAL, 1 << 6); FIJO(MED_FIT, 1 << 7);
FIJO(MED_CURED, 1 << 8); FIJO(MED_SHINY, 1 << 9); FIJO(MED_LEGEND, 1 << 10); FIJO(MED_STRONG, 1 << 11);
FIJO(MED_SWIFT, 1 << 12); FIJO(MED_STREAK30, 1 << 13); FIJO(MED_CHESS, 1 << 14); FIJO(MED_RECORD, 1 << 15);

// quien elige se rinde antes que quien lo propuso: si no, uno cambia y el otro ya no esta
static_assert(FRIEND_TRADE_PICK_MS < FRIEND_TRADE_MS, "el que elige tiene que rendirse antes");

// ---------- el correo de verdad, con un buzon de mentira ----------
struct CartaTarde { uint32_t hora; std::string texto; };
static std::vector<CartaTarde> gBuzon;

namespace correo {
struct WiFiClient {
  std::string s;
  size_t en = 0;
  int available() { return s.size() - en; }
  bool connected() { return false; }
  int read(uint8_t *d, int n) { memcpy(d, s.data() + en, n); en += n; return n; }
};
struct WiFiClientSecure : WiFiClient { void setInsecure() {} };
struct HTTPClient {  // como el buzon: da lo que tiene desde "since", esa hora incluida
  WiFiClient st;
  void setTimeout(int) {}
  void setUserAgent(const char *) {}
  void useHTTP10(bool) {}
  void addHeader(const char *, const char *) {}
  bool begin(WiFiClient &, const String &url) {
    const size_t k = url.find("since=");
    const uint32_t desde = k == String::npos ? 0 : strtoul(url.c_str() + k + 6, nullptr, 10);  // "all": 0
    for (const CartaTarde &c : gBuzon)
      if (c.hora >= desde)
        st.s += "{\"time\":" + std::to_string(c.hora) + ",\"event\":\"message\",\"message\":\"" + c.texto + "\"}\n";
    return true;
  }
  int POST(const String &) { return 200; }
  int GET() { return 200; }
  int sendRequest(const char *, uint8_t *, size_t) { return 500; }
  int getSize() { return st.s.size(); }
  WiFiClient *getStreamPtr() { return &st; }
  void end() {}
};
static struct { int status() { return WL_CONNECTED; } } WiFi;
static LinkFriend amigos[LINK_FRIENDS];
static void linkFriendsLoad() {}
static uint8_t linkFriendCount() { return LINK_FRIENDS; }
static bool linkFriendRam(uint8_t) { return false; }
static const LinkFriend &linkFriendAt(uint8_t i) { return amigos[i]; }
void mailRefreshFriends();  // se usa antes de definirla: sin esto, seria la del otro test
#define mailMyBox miBuzon  // con un MailBox delante, valdrian las dos
#include "../mailbox.cpp"
#undef mailMyBox

static void empieza() {  // con todos los amigos, y su buzon
  Preferences p;
  p.begin("link");
  p.putULong64("pid", 0x99);
  p.end();
  for (int i = 0; i < LINK_FRIENDS; i++) {
    amigos[i] = LinkFriend();
    amigos[i].pid = 0x1000 + i;
    memset(amigos[i].key, 7 + i, LINK_KEY);
  }
  frN = 0;
  self = 0;
  myBox[0] = 0;
  mailBegin();
  MailBox b;
  miBuzon(b);
  for (auto &a : amigos) correo::mailSetFriendBox(a.pid, b);
}
static std::string carta(uint32_t id) {  // una visita del primer amigo: no se reenvia nunca
  MailMsg m;
  m.type = MT_VISIT;
  m.id = id;
  m.from = amigos[0].pid;
  m.species = 25;
  uint8_t claro[MAIL_MSG_LEN], nonce[MAIL_NONCE] = { (uint8_t)id }, cerrado[MAIL_SEALED_MAX];
  mailEncode(claro, m);
  char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
  b64Encode(cerrado, mailSeal(amigos[0].key, nonce, claro, sizeof(claro), cerrado), b64, sizeof(b64));
  return b64;
}
}  // namespace correo

TEST(rules, una_carta_que_el_buzon_ensena_tarde_llega_igual) {
  mockNvsReset();
  correo::empieza();
  gBuzon = { { 50000, correo::carta(1) } };
  correo::mailNetSync();
  CHECK_EQ(correo::inN, 1);
  CHECK_EQ(correo::cursor, 50000u);
  gBuzon.insert(gBuzon.begin(), { 49940, correo::carta(2) });  // es de un minuto antes, y no salia
  for (int i = 0; i < 2; i++) {  // y ninguna se repite
    correo::mailNetSync();
    CHECK_EQ(correo::inN, 2);
    CHECK_EQ(correo::inq[1].id, 2u);
  }
}

// ---------- la copia de seguridad ----------
namespace copia {
static bool sdReady = true;
// en la NVS de mentira el tipo no se guarda: aqui, por el nombre y lo que mide
static esp_err_t conTipo(nvs_iterator_t it, nvs_entry_info_t *o) {
  esp_err_t e = nvs_entry_info(it, o);
  nvs_handle_t h;
  size_t n = 0;
  nvs_open(o->namespace_name, NVS_READONLY, &h);
  nvs_get_blob(h, o->key, nullptr, &n);
  nvs_close(h);
  o->type = n == 1 ? NVS_TYPE_U8 : n == 2 ? NVS_TYPE_U16 : n == 4 ? NVS_TYPE_U32 : n == 8 ? NVS_TYPE_U64 : NVS_TYPE_BLOB;
  for (const char *k : { "nick", "user", "own", "box" })
    if (!strcmp(o->key, k)) o->type = NVS_TYPE_STR;
  return e;
}
#define nvs_entry_info conTipo
#include "../backup.cpp"
#undef nvs_entry_info
}  // namespace copia

typedef std::map<std::string, std::string> Nvs;  // "espacio/clave" y lo que tiene
static Nvs todo() {
  Nvs out;
  for (const char *ns : copia::NS) {
    nvs_handle_t h;
    if (nvs_open(ns, NVS_READONLY, &h) != ESP_OK) continue;
    nvs_iterator_t it = nullptr;
    for (esp_err_t e = nvs_entry_find("nvs", ns, NVS_TYPE_ANY, &it); e == ESP_OK; e = nvs_entry_next(&it)) {
      nvs_entry_info_t i;
      nvs_entry_info(it, &i);
      size_t n = 0;
      nvs_get_blob(h, i.key, nullptr, &n);
      std::string v(n, 0);
      nvs_get_blob(h, i.key, &v[0], &n);
      out[std::string(ns) + "/" + i.key] = v;
    }
    nvs_release_iterator(it);
    nvs_close(h);
  }
  return out;
}

static std::string distintas(const Nvs &hay, const Nvs &debe) {  // las claves que faltan, sobran o han cambiado
  std::string out;
  for (auto &e : debe)
    if (!hay.count(e.first) || hay.at(e.first) != e.second) out += e.first + " ";
  for (auto &e : hay)
    if (!debe.count(e.first)) out += e.first + " ";
  return out;
}

static void pon(const char *ns, const char *k, size_t n) {  // n bytes que no son 0
  Preferences p;
  p.begin(ns);
  p.putBytes(k, std::string(n, 0x5A).data(), n);
}

static void llena() {  // todo lo que el juego puede llegar a guardar, y lo mas largo que puede ser
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockSetMillis(1000);
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.setClock(1800000000);
  p.rename("ABCDEFGHIJK");
  p.markDirty();
  p.flushSave();
  // de los .ino, a mano: clave y lo que mide
  struct { const char *k; size_t n; } SUELTAS[] = { { "giftc", 1 }, { "lang2", 1 }, { "snd", 1 }, { "vol", 1 }, { "tempf", 1 },
    { "h12", 1 }, { "yard", 1 }, { "batpc", 1 }, { "bri", 1 }, { "duowed", 4 }, { "duogard", 4 }, { "duoman", 4 }, { "duoonce", 8 } };
  for (auto &s : SUELTAS) pon("tamapoke", s.k, s.n);
  TravelState s;
  TravelBook b;
  tripFetch(s, b);
  memset(b.been, 0xFF, sizeof(b.been));
  CHECK(tripStore(s, b, true));
  ChessState c;
  memset(c.owner, 'a', CHESS_USER_MAX);
  chessSaveUser(c.owner);
  chessSave(c);
  chessSaveReport(ChessReport(), 1);
  pon("chess", "sday", 4);
  pon("fest", "bm", 1);
  pon("fest", "bd", 1);
  for (int i = 0; i < LINK_FRIENDS; i++) pon("link", ("f" + std::to_string(i)).c_str(), sizeof(LinkFriend));
  pon("link", "name", sizeof(LinkTag));
  for (int i = 0; i < LINK_FRIENDS; i++) pon("link", ("n00000000000" + std::to_string(i)).c_str(), LINK_NAME + 1), pon("link", ("v00000000000" + std::to_string(i)).c_str(), 4);
  correo::empieza();
  memset((void *)correo::outq, 0x5A, sizeof(correo::outq));
  memset((void *)correo::inq, 0x5A, sizeof(correo::inq));
  correo::inN = MAIL_INQ;
  correo::cursor = 7;
  for (int i = 0; i < MAIL_FRIENDS; i++) pon("mail", ("b00000000000" + std::to_string(i)).c_str(), sizeof(MailBox));
  correo::saveOut();
  correo::saveIn();
  correo::saveCursor();
  pon("mail", "gst", sizeof(GuestState));
}

static bool guardaCopia(uint32_t ahora) {
  SD_MMC.mkdir("");  // la tarjeta de mentira no tiene raiz
  return copia::backupSave(ahora);
}

static bool esCorreoDeAhora(const std::string &k) {  // "ns/clave"
  const size_t b = k.find('/');
  for (uint8_t i = 0; i < NS_COUNT; i++)
    if (k.substr(0, b) == copia::NS[i]) return copia::mailKeepKey(i, k.c_str() + b + 1);
  return false;
}

// Al restaurar hay topes (Lote, y 1024 bytes por clave) y al guardar nadie los mira. Tiene que sobrar bastante: lo que guardan los .ino no se ve desde aqui
TEST(rules, con_todo_lleno_la_copia_se_puede_restaurar) {
  mockSdReset();
  llena();
  const Nvs lleno = todo();
  size_t bytes = 0, mayor = 0, quedan = 0, quedanBytes = 0;
  std::string cual;
  for (auto &e : lleno) {
    bytes += e.second.size();
    if (e.second.size() > mayor) mayor = e.second.size(), cual = e.first;
    if (esCorreoDeAhora(e.first)) quedan++, quedanBytes += e.second.size();
  }
  const std::string cuanto = std::to_string(lleno.size()) + " claves, " + std::to_string(bytes) + " bytes, la mayor " + cual +
                             " (" + std::to_string(mayor) + "); correo de ahora: " + std::to_string(quedan) + " y " +
                             std::to_string(quedanBytes) + " bytes";
  if (getenv("RULES_INFO")) printf("    %s\n", cuanto.c_str());
  CHECK_MSG(lleno.size() > 120 && quedan == 8, cuanto);  // de verdad esta lleno
  CHECK_MSG(lleno.size() <= 192 && bytes <= 6144 && mayor <= 768 && quedanBytes <= 1536, cuanto);

  // cada bloque lleva su copia apuntada en mias (blobsafe.cpp): el que no quepa, tras un corte no se pone
  int bloques = 0;
  for (auto &e : lleno) bloques += e.second.size() != 1 && e.second.size() != 2 && e.second.size() != 4 && e.second.size() != 8;
  // el tope, del propio blobsafe.cpp
  std::ifstream bs("../blobsafe.cpp");
  const std::string src((std::istreambuf_iterator<char>(bs)), {});
  const size_t at = src.find("static char mias[");
  const int tope = at == std::string::npos ? 0 : atoi(src.c_str() + at + 17);
  CHECK_MSG(bloques > 20 && bloques <= tope, std::to_string(bloques) + " bloques");

  CHECK(guardaCopia(1800000000));
  mockNvsReset();  // en una placa nueva
  CHECK(copia::backupRestore());
  CHECK_EQ(distintas(todo(), lleno), std::string());

  // en la misma, con todo cambiado: vuelve lo de la copia, menos el correo, que es el de ahora
  for (auto &e : lleno) {
    const size_t k = e.first.find('/');
    if (e.first == "mail/box") continue;
    Preferences p;
    p.begin(e.first.substr(0, k).c_str());
    p.putBytes(e.first.c_str() + k + 1, std::string(e.second.size(), 0x33).data(), e.second.size());
  }
  CHECK(copia::backupRestore());
  Nvs debe = lleno;
  for (auto &e : debe)
    if (esCorreoDeAhora(e.first)) e.second.assign(e.second.size(), 0x33);
  CHECK_EQ(distintas(todo(), debe), std::string());
}

// de la copia se puede sacar al compañero de entonces: con todo lo suyo, tambien lo que se añada a la ficha
TEST(rules, el_companero_vuelve_entero_de_la_copia) {
  mockSdReset();
  mockNvsReset();
  const uint32_t ahora = 1800000000;
  Pet p;
  p.begin();
  p.chooseStarter(4);
  p.setClock(ahora);
  PetRec r;
  for (size_t i = 0; i < sizeof(r); i++) ((uint8_t *)&r)[i] = i + 1;  // nada a 0 ni igual que lo de al lado
  const size_t hueco = offsetof(PetRec, evoDeclinedLv) + sizeof(r.evoDeclinedLv);  // no es de ningun campo
  memset((uint8_t *)&r + hueco, 0, offsetof(PetRec, ageMinutes) - hueco);
  r.ver = PET_REC_VER;
  r.speciesId = 6;  // con megaevolucion
  r.shiny = r.sick = r.evoBoost = 1;
  r.nature = NAT_LAZY;
  r.medals &= ~MED_RETIRED;
  strcpy(r.nick, "ABCDEFGHIJK");
  r.farmEpoch = ahora;
  r.megaUntil = ahora + 1000;
  r.fruitCnt = r.fruitDay8 = 0;  // solo en la granja
  p.importRec(r);
  PetRec sale, vuelve;
  p.exportRec(sale);
  CHECK(!memcmp(&sale, &r, sizeof(r)));
  CHECK(guardaCopia(ahora));
  CHECK(copia::backupPetRec(vuelve, ahora));
  // esto cambia a proposito: no se vuelve a ofrecer la despedida en un dia, y la evolucion si
  CHECK_EQ(vuelve.farDeclinedAge, r.ageMinutes + 1440);
  vuelve.farDeclinedAge = r.farDeclinedAge;
  vuelve.evoDeclinedLv = r.evoDeclinedLv;
  for (size_t i = 0; i < sizeof(r); i++)
    CHECK_MSG(((uint8_t *)&vuelve)[i] == ((uint8_t *)&r)[i], "falta en backupPetRec: byte " + std::to_string(i) + " de PetRec");
}

// ---------- dibujos estropeados en la tarjeta ----------
enum { D_PMD, D_VIEJO, D_MINI, D_FONDO, D_CUANTOS };
static const char *const RUTA[D_CUANTOS] = { "/mons/p001.bin", "/mons/001.bin", "/mons/thumbs.bin", "/mons/bg2.bin" };

static Raw puntos(int n) {
  Raw s;
  for (int i = 0; i < n; i++) s += w8(i % 4 == 3 ? 0xFF : i % 4);
  return s;
}
static Raw dibujo(int que) {  // uno que vale, pequeño
  const Raw pal = w16(0x1111) + w16(0x2222) + w16(0x3333);
  if (que == D_PMD) {
    Raw s = "TPK2" + w8(3) + w16(3) + pal;
    s += w8(PMD_IDLE) + w8(1) + w8(1) + w8(24);  // los mas que puede tener, y tan pequeños que alguno mas cabria
    for (int i = 0; i < 24; i++) s += w16(i * 10);
    s += puntos(24) + w8(PMD_SLEEP) + w8(6) + w8(5) + w8(2) + w16(300) + w16(0) + puntos(60);
    return s + w8(PMD_NACTS - 1) + w8(5) + w8(3) + w8(3) + w16(50) + w16(60) + w16(70) + puntos(45);
  }
  // con mas de 512 bytes detras de la paleta: una de mas de 256 colores se leeria entera
  if (que == D_VIEJO) return "TPK1" + w16(30) + w16(20) + w16(2) + w16(80) + w16(3) + pal + puntos(1200);
  if (que == D_FONDO) return "TPBG" + w16(8) + w16(6) + puntos(96);
  Raw off, s;
  for (int i = 0; i < 4; i++) {  // la tercera no tiene
    off += w32(i == 2 ? 0 : 6 + 16 + s.size());
    if (i != 2) s += w8(4 + i) + w8(3) + w8(3) + pal + puntos((4 + i) * 3);
  }
  return "TPTH" + w16(4) + off + s;
}

static volatile uint32_t gPintado;
template <class Pal> static void fila(const uint8_t *row, int w, Pal pal) {  // como los .ino
  forRuns(w, [&](int c) { return indexedKey(row[c], false); }, [&](int, int len, int k) { gPintado = gPintado + len + pal(k); });
}
static bool dentro(const uint8_t *p, size_t n, const uint8_t *base, size_t size) {
  return p >= base && p <= base + size && n <= size_t(base + size - p);
}

// los dibuja enteros, como el juego. "" o que ha salido mal
static std::string pintaPmd(const Raw &f) {  // drawPmdActM
  PmdMon m;
  std::string mal;
  m.load(1);
  for (const PmdAct &a : m.acts) {
    if (!a.frames) continue;
    if (a.frames > sizeof(a.ms) / sizeof(a.ms[0])) mal = "mas fotogramas de los que caben";
    else if (!m.loaded || !dentro(a.data, (size_t)a.w * a.h * a.frames, m.blob, f.size())) mal = "un fotograma fuera del fichero";
    for (int i = 0; i < a.frames && mal.empty(); i++) {
      if (!a.ms[i]) mal = "un fotograma de 0 ms";
      for (int r = 0; r < a.h; r++) fila(a.data + (i * a.h + r) * a.w, a.w, [&](int k) { return m.pal[k]; });
    }
  }
  m.unload();
  return mal;
}
static std::string pintaViejo(const Raw &f) {  // drawPetSD
  SdMon m;
  std::string mal;
  if (m.load(1)) {
    const size_t n = (size_t)m.w * m.h * m.frames;
    if (!n || 14 + m.palCount * 2 + n > f.size()) mal = "se dibuja lo que no se leyo";
    for (int r = 0; r < m.h * m.frames && mal.empty(); r++) fila(m.data + r * m.w, m.w, [&](int k) { return m.pal[k]; });
  }
  m.unload();
  return mal;
}
static std::string pintaMini(const Raw &) {  // drawThumbIn
  std::string mal;
  thumbs.load();
  for (int dex = 0; dex <= thumbs.count + 1 && mal.empty(); dex++) {
    const uint8_t *b = thumbs.get(dex);
    if (!b) continue;
    if (!dentro(b, 3, thumbs.data, thumbs.size) || !dentro(b, 3 + b[2] * 2 + b[0] * b[1], thumbs.data, thumbs.size)) {
      mal = "una miniatura fuera del fichero";
      break;
    }
    const uint8_t *pal = b + 3;
    for (int r = 0; r < b[1]; r++)  // un color que no tiene: ver la prueba de abajo
      fila(pal + b[2] * 2 + r * b[0], b[0], [&](int k) { return k < b[2] ? pal[k * 2] | pal[k * 2 + 1] << 8 : 0; });
  }
  thumbs.unload();
  return mal;
}
static std::string pintaFondo(const Raw &) {  // drawBackground y bgIsSky: miran bg aunque load falle
  std::string mal;
  if (!mockSdHas("/mons/bg1.bin")) mockSdPut("/mons/bg1.bin", "TPBG" + w16(30) + w16(20) + Raw(1200, 'a'));
  for (int region : { 0, 1, 0 }) {
    bg.load(region, region ? BG_NIGHT : BG_TWILIGHT);
    if ((size_t)bg.w * bg.h > bg.cap || (bg.w && !bg.px)) mal = "un fondo mas grande que su memoria";
    for (int i = 0; i < bg.w * bg.h && mal.empty(); i++) gPintado = gPintado + bg.px[i];
  }
  free(bg.px);
  bg = SdBg();
  return mal;
}
static std::string pinta(int que, const Raw &f) {
  mockSdPut(RUTA[que], f);
  return que == D_PMD ? pintaPmd(f) : que == D_VIEJO ? pintaViejo(f) : que == D_MINI ? pintaMini(f) : pintaFondo(f);
}

static void estropea(Raw &f, uint32_t s) {
  static const uint32_t RAROS[] = { 0, 1, 2, 3, 24, 25, 127, 255, 256, 257, 466, 467, 0x7FFF, 0xFFFF, 0x10000, 0x7FFFFFFF, 0xFFFFFFFD, 0xFFFFFFFF };
  const uint32_t v = s / 8, donde = v % (f.size() + 1);
  switch (s % 8) {
    case 0: f.resize(donde); break;  // cortado
    case 1: f += Raw(1 + v % 64, (char)(v >> 8)); break;  // sobra algo
    case 2: mockSdFaultAt(1 + v % 8, SDF_FAIL); break;  // no se deja leer
    case 3: mockPsFailAt(1 + v % 2); break;
    case 4: case 5: {  // una medida, una cuenta o un sitio: casi todas van al principio
      const uint32_t raro = v % 3 ? RAROS[(v >> 4) % (sizeof(RAROS) / sizeof(RAROS[0]))] : f.size() - (v >> 4) % 12;
      const size_t at = 4 + (v >> 10) % 24, n = 1 << (v >> 16) % 3;
      if (at + n <= f.size()) memcpy(&f[at], &raro, n);
      break;
    }
    default: if (donde < f.size()) f[donde] = (char)(v >> 16);
  }
}

TEST(rules, un_dibujo_estropeado_no_se_sale_de_su_memoria) {
  mockSdReset();
  sdReady = true;
  for (int que = 0; que < D_CUANTOS; que++) {  // los buenos se leen y se dibujan
    gPintado = 0;
    CHECK_EQ(pinta(que, dibujo(que)), std::string());
    CHECK(gPintado);
  }
  fuzz("dibujos", 20000, 6, [](const FuzzSteps &s) {
    mockSdReset();
    const int que = s[0] % D_CUANTOS;
    Raw f = dibujo(que);
    if (que == D_FONDO) mockSdPut("/mons/bg1.bin", "TPBG" + w16(30) + w16(20) + Raw(1200, 'a'));
    for (size_t i = 1; i < s.size(); i++) estropea(f, s[i]);
    if (s.size() == 1) estropea(f, s[0] / D_CUANTOS);
    std::string mal = pinta(que, f);
    mockSdFaultAt(0, SDF_FAIL);
    mockPsFailAt(0);
    if (mal.empty() && mockSdOpen()) mal = "queda un fichero abierto";
    return mal.empty() ? mal : std::string(RUTA[que]) + ": " + mal;
  });
}

// drawThumbIn coge el color sin mirar cuantos hay: con la ultima miniatura, hasta 500 bytes mas alla de la memoria
TEST(rules, una_miniatura_no_pide_colores_que_no_tiene) {
  mockSdReset();
  sdReady = true;
  mockSdPut(RUTA[D_MINI], "TPTH" + w16(1) + w32(10) + w8(1) + w8(1) + w8(1) + w16(0x1111) + w8(200));  // un color, y pide el 200
  CHECK(thumbs.load());
  const uint8_t *b = thumbs.get(1);
  const bool cabe = !b || dentro(b + 3 + 200 * 2, 2, thumbs.data, thumbs.size);
  thumbs.unload();
  CHECK(cabe);
}
