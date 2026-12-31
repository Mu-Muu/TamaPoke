// La tarjeta que se cae en marcha: cardwait.cpp solo, y luego todo junto con la tarjeta de mentira: travel_ui.ino, mapbook_ui.ino
// y text.ino de verdad sobre tripdata.cpp, places.cpp y sdmon.cpp. Esperar, volver a montarla, releer, cambiar la tabla y avisar
#include "framework.h"
#include "trip_card.h"
#include <algorithm>
#include <math.h>
#include <set>
#include "shim/Preferences.h"
#include "shim/WiFi.h"
#include "../audio.h"
#include "../blobsafe.h"
#include "../cardwait.h"
#include "../cyrfont.h"
#include "../eggspot.h"
#include "../holiday.h"
#include "../i18n.h"
#include "../mailbox.h"
#include "../mapbook.h"
#include "../persona.h"
#include "../pet.h"
#include "../power.h"
#include "../regions.h"
#include "../sdmon.h"
#include "../travel.h"
#include "../tripdata.h"
#include "../tripsave.h"
#include "../weather.h"
#include "../zhfont.h"

// ---------- cardwait.cpp solo ----------
// a los cuantos segundos de `desde` toca, mirando cada segundo; -1: en un dia, nunca
static int tocaA(const CardWait &c, uint32_t desde, bool quiet = false) {
  for (int s = 0; s <= 86400; s++)
    if (c.due(desde + s * 1000u, quiet)) return s;
  return -1;
}

TEST(cardwait, los_plazos_30_60_120_240_300) {
  for (uint32_t t : { 5000u, 0xFFFFF000u })  // y cuando millis() da la vuelta
    for (bool memoria : { false, true }) {
      CardWait c;
      c.boot(true);
      CHECK_EQ(tocaA(c, t), -1);
      for (int s : { 30, 60, 120, 240, 300, 300, 300 }) {
        if (memoria) c.noMem(t);
        else if (s == 30) c.lost(t, CARD_ALL);
        else c.mounted(t, CM_NO, 10);  // sigue sin montar
        CHECK_EQ(tocaA(c, t), s);
        CHECK(!c.due(t + s * 1000u - 1, true) && c.due(t + s * 1000u, false));
        t += s * 1000u;
      }
      if (!memoria) {  // monta, pero al releerla falla otra cosa: la cuenta sigue
        c.mounted(t, CM_SAME, 10);
        c.lost(t, 7);
        CHECK_EQ(tocaA(c, t), 300);
      }
      c.read();  // releida: empieza de cero
      CHECK(c.st == CARD_OK && tocaA(c, t) == -1);
      c.lost(t, 8);
      CHECK_EQ(tocaA(c, t), 30);
    }
}

TEST(cardwait, si_montarla_tarda_solo_cuando_nadie_mira) {
  CardWait c;
  c.boot(true);
  c.lost(0, CARD_ALL);
  CHECK_EQ(tocaA(c, 0), 30);  // la primera no se sabe lo que tarda
  c.mounted(30000, CM_NO, 200);
  CHECK_EQ(tocaA(c, 30000), 60);
  c.mounted(90000, CM_NO, 201);
  CHECK(tocaA(c, 90000) == -1 && tocaA(c, 90000, true) == 120);
  c.noMem(90000);  // releer sin montar no espera a nadie
  CHECK(tocaA(c, 90000) > 0);
}

TEST(cardwait, con_otra_o_sin_ella_al_arrancar_no_se_intenta_mas) {
  for (bool otra : { true, false }) {
    CardWait c;
    c.boot(otra);
    if (otra) {
      c.lost(0, 3);
      c.mounted(30000, CM_OTHER, 10);
    }
    const uint8_t st = otra ? CARD_OTHER : CARD_ABSENT;
    CHECK(c.st == st && tocaA(c, 30000, true) == -1);
    c.lost(40000, 4);
    c.noMem(40000);
    CHECK(c.st == st && tocaA(c, 40000, true) == -1);
  }
}

TEST(cardwait, el_trozo_que_falla_dos_veces) {
  CardWait c;
  c.boot(true);
  std::set<int> vistos;
  for (int z = 0; z <= TRIP_ZONES_MAX; z++)
    for (int r = 0; r < 2; r++) vistos.insert(CARD_FILE(z, r));
  CHECK(vistos.size() == 22 && *vistos.begin() == TRAVEL_MAX && *vistos.rbegin() == CARD_SPOTS - 1);
  for (int16_t s : { 0, 1103, (int)CARD_FILE(0, 0), (int)CARD_FILE(10, 1) }) {
    CHECK(!c.again(s) && !c.skipped(s));
    c.lost(0, s);
    CHECK(c.again(s) && !c.skipped(s) && !c.again(s + 1));
    c.fine(s);
    CHECK(!c.again(s));
    c.skip(s);
    CHECK(c.skipped(s));
  }
  CHECK_EQ(c.skips(), 4);
  c.lost(0, CARD_ALL);  // la tarjeta entera no es un trozo
  CHECK(!c.again(CARD_ALL) && !c.again(CARD_NOFAIL) && !c.skipped(CARD_ALL));
  c.read();
  CHECK_EQ(c.skips(), 4);  // hasta apagar, o hasta que llegue un fichero nuevo
  c.forget();
  CHECK_EQ(c.skips(), 0);
  c.skip(5);
  c.boot(true);
  CHECK_EQ(c.skips(), 0);
}

TEST(cardwait, el_aviso_al_momento_y_luego_cada_5_minutos) {
  CardWait c;
  CHECK(!c.say(1000, -1, true) && !c.say(1000, 7, false));  // con la pantalla apagada, no
  CHECK(c.say(2000, 7, true) && !c.say(2001, 7, true) && !c.say(301999, 7, true));
  CHECK(!c.say(302000, 7, false) && c.say(400000, 7, true) && !c.say(699999, 7, true));
  CHECK(c.say(700000, 7, true));
  CHECK(c.say(700001, 8, true) && !c.say(700002, 8, true));  // otro distinto, al momento
  c.say(700003, -1, true);
  CHECK(c.say(700004, 8, true));  // se arreglo, y ha vuelto a pasar
  c.said(800000, 8);  // dicho aparte (al salir): cuenta desde ahi
  CHECK(!c.say(1099999, 8, true) && c.say(1100000, 8, true));
}

// ---------- todo junto ----------
namespace tarjeta {
enum { LCD_WIDTH = 466, CX = 233, CY = 233, BTN_HIT = 34 };
enum : uint16_t { UI_INK = 1, UI_WHITE, UI_TRACK, UI_HINT, UI_BAR_OK, UI_BAR_BAD, UI_BG_DAY, RGB565_BLACK };
#define C565(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
struct Letrero { Raw s; int x, y; };
struct Papel {
  std::vector<Letrero> dice;
  int x = 0, y = 0, size = 1;
  uint16_t fb[LCD_WIDTH * LCD_WIDTH];
  uint16_t *getFramebuffer() { return fb; }
  void fillScreen(int) { dice.clear(); }
  template <class... A> void fillCircle(A...) {}
  template <class... A> void drawCircle(A...) {}
  template <class... A> void fillRect(A...) {}
  template <class... A> void fillRoundRect(A...) {}
  template <class... A> void drawRoundRect(A...) {}
  template <class... A> void drawFastVLine(A...) {}
  template <class... A> void drawFastHLine(A...) {}
  template <class... A> void drawLine(A...) {}
  template <class... A> void fillTriangle(A...) {}
  void setTextColor(int) {}
  void flush() {}
  void setTextSize(int n) { size = n; }
  void setNarrow(int, bool = true) {}
  void setFont(const uint8_t * = nullptr) {}
  void setUTF8Print(bool) {}
  void setCursor(int a, int b) { x = a, y = b; }
  int getCursorX() { return x; }
  int getCursorY() { return y; }
  void print(char) {}
  void print(const char *s) { dice.push_back({ s, x, y }); }
  void getTextBounds(const char *s, int, int, int16_t *x1, int16_t *y1, uint16_t *w, uint16_t *h) {
    *x1 = 0;
    *y1 = -10;
    *w = 0;
    for (; *s; s++) *w += (*s & 0xC0) == 0x80 ? 0 : *s & 0x80 ? 12 : 6;  // en la de 12 px
    *w *= size;
    *h = 12 * size;
  }
};
static Papel papel, *gfx = &papel;
struct Compa : Pet {
  uint8_t unlockedRegions() const { return REGION_COUNT; }
};
static Compa pet;
enum { ACT_IDLE, ACT_HABIT };
static struct { uint8_t activity = ACT_IDLE; } beh;
static struct { bool loaded = true; } pmd;
static struct { const uint8_t *get(int) { return nullptr; } } thumbs;
static Weather gWxView;
static int gWxForce = -1;
static uint8_t gPhase = PH_DAY, gHoliday = HOL_NONE, gBdayM = 0, gBdayD = 0;
static bool clockUnsure = false, wasPressed = false, reportPending = false, gNight = false, screenOff = false;
static uint32_t toastUntil = 0, lastInteract = 0, sdEpoch = 0;
static const char *const *SPR_ICON_FOOTPRINTS, *const *SPR_ICON_GO_HOME, *const *SPR_ICON_DEPART;
bool gCjkFont = false, gCyrFont = false;
uint8_t gTextSize = 1, gReqSize = 1;
int gFontAscent = 0, gAsc16 = 0, gAsc12 = 0, gAlt16 = 0, gAlt12 = 0, gAscCyr = 0;
#define CJK_FONT_ZH u8g2_font_tp_zh16
#define CJK_FONT_ZH_S u8g2_font_tp_zh12
#define CYR_FONT u8g2_font_tp_cyr
#define CYR_ADV 5
#define NARROW_MIN 8
bool kbOpen, clockOpen, cardOpen, statsOpen;
int pageOn() { return -1; }
bool starterAskRestore, userDim, tempF, clock12, yardView, batAlways, mapbookOpen, mapbookDirty;
uint8_t cardPage, nameLen, backupAsk;
char nameBuf[12];
const char *toastMsg = nullptr;

static const char *dicho = nullptr;
static int avisos = 0;
static void toast(const char *s) { dicho = s, avisos++; }
static void drawToast() {}
static bool timeLeft(uint32_t t) { return (int32_t)(t - millis()) > 0; }
static bool audioEnabled() { return true; }
static uint8_t audioVolume() { return 0; }
static bool yardOn() { return true; }
static bool guestMainVisible() { return !mapbookOpen; }
static bool guestSceneOn() { return false; }
static bool guestReportOn() { return false; }
static bool guestFarewellOn() { return false; }
static bool mailVisitorBusy() { return false; }
static bool bannerOn() { return false; }
static bool duosOn() { return false; }
static bool duosSoon() { return false; }
static bool askTap(int16_t, int16_t) { return true; }
static int sceneHour() { return 12; }
static uint64_t linkSelfId() { return 77; }
static Weather weatherNow() { return Weather(); }
static uint16_t yardColor(uint8_t, bool, bool, int) { return 0; }
static void tapGuard(uint32_t) {}
static void drawAskBox(const char *, const char *) {}
static void stampMark(int, int, uint8_t) {}
template <class... A> static void drawStamp(A...) {}
template <class... A> static void drawMap(A...) {}
template <class... A> static void drawSight(A...) {}
template <class... A> static void drawWxIcon(A...) {}
template <class... A> static void drawThumbIn(A...) {}

static uint16_t *yardPx = nullptr;  // yard.ino
static bool yardHasBuf() { return yardPx != nullptr; }
static uint16_t *yardShareBuf() {
  if (!yardPx) yardPx = (uint16_t *)ps_malloc(PLACE_CELLS * 2);
  return yardPx;
}
static void yardFreeBuf() { free(yardPx), yardPx = nullptr; }
static int fotos = 0;
static void yardBlit2x(const uint16_t *) { papel.fillScreen(0), fotos++; }

static bool placesBegin() { return false; }  // sin paquete en la placa

// los prototipos que pone Arduino
void setSize(uint8_t n);
static void tripOpen(uint8_t ask);
void tripLost();
void tripRepaint();
uint32_t tripFilesKey();
static bool restActive() { return false; }
static bool restUiOpen() { return false; }
static uint32_t restScreenKey() { return 0; }
#include "../playtimer.h"
bool tripOn();
int16_t tripMap();
int16_t tripToday();
const TravelBook &tripBookRef();
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
static void printOutlined(const char *s, int, int, uint16_t, uint16_t, int);
#include "../text.ino"
#include "../mapbook_ui.ino"
#include "../travel_ui.ino"
static void printOutlined(const char *s, int, int, uint16_t, uint16_t, int) { printT(s); }
#pragma GCC diagnostic pop
}  // namespace tarjeta
using namespace tarjeta;

typedef std::vector<uint8_t> Bytes;
static Bytes nvs(const char *k) {
  Preferences p;
  p.begin("tamapoke", true);
  Bytes v(p.getBytesLength(k));
  if (!v.empty()) p.getBytes(k, v.data(), v.size());
  return v;
}
static int mapaDe() { return placeMap ? placeMap->pal[0][0] : -1; }  // de que sitio es el cargado (trip_card.h)
// una señal en el mapa cargado: si se carga otra vez, desaparece (la direccion puede ser la misma)
static void senala() { const_cast<PlaceMap *>(placeMap)->pal[0][9] = 0xBEEF; }
static bool elMismo() { return placeMap && placeMap->pal[0][9] == 0xBEEF; }
static const uint32_t MEDIODIA = 1799650800u + 5 * 3600;  // 11-1-2027 a las 12:00

static void dibuja() {  // lo que se pinta en cada vuelta, y lo que se pregunta del viaje
  const uint32_t ahora = millis();
  tripWeather();
  tripSeasons();
  if (tripView()) {
    tripCompose(yardShareBuf(), 0);
    tripFront(0, 466, yardPx);
  }
  drawTripBack(ahora);
  drawTripStamp(ahora);
  drawTripButton();
  drawTripAsk();
  drawTripFiles();
  tripFilesKey();
  tripEggAt();
  tripHabit(HB_NAP);
  tripToday();
  tripWx();
  tripInfo();
  if (mapbookOpen) mapbookDirty = true, renderMapbook();
}
static void vuelta(uint32_t s) {  // loop(), s segundos despues
  mockAdvanceMillis(s * 1000);
  pet.lastSeenEpoch += s;
  tripTick(millis());
  dibuja();
}
static void apaga() {
  placeUnload();
  tripNow = tripTest = TRAVEL_HOME;
  tripAsk = TA_NONE;
  tripSight = SCN_NONE;
  tripStampAt = 0;
  tripPend = tripBackSay = tripWait = false;
  tripTries = 0;
  closeMapbook();
}
static void enciende() {
  apaga();
  blobRepair();
  sdBegin();
  tripBegin();
  vuelta(30);
  mockSdFaultAt(0, SDF_FAIL);  // a contar desde aqui
  dicho = nullptr;
}

struct Mesa {  // la placa, con esa tarjeta. Al acabar, todo como en los demas tests
  const Lang antes = gLang;
  explicit Mesa(const Juego *j, uint8_t mode = TRIP_AWAY, int16_t place = 150) {
    mockSdReset();
    mockNvsReset();
    mockNvsCap(0);
    mockNvsCutAt(0);
    screenOff = false;
    gLang = LANG_ZH;
    applyLangFont();
    lastInteract = millis();
    pet.lastSeenEpoch = MEDIODIA;
    TravelState s;
    s.mode = mode;
    s.place = place;
    s.day = s.last = travelDayOf(MEDIODIA);
    Bytes uno(97), dos(319);
    uno[0] = dos[0] = TRAVEL_VER;
    for (int g = 0; g < 3; g++) uno[1 + g * 32] = 1 << 7, dos[1 + g * 106 + (300 - 256) / 8] = 1 << (300 & 7);
    Preferences p;
    p.begin("tamapoke");
    p.putBytes("trip", &s, sizeof s);
    p.putBytes("tripbook", uno.data(), uno.size());
    p.putBytes("tripbook2", dos.data(), dos.size());
    if (j) j->pon();
    enciende();
  }
  ~Mesa() {
    mockPsFailAt(0);
    apaga();
    yardFreeBuf();
    tripClose();
    CHECK_EQ(mockSdOpen(), 0);
    CHECK_EQ(mockSdMisuse(), 0);
    mockSdReset();
    mockNvsReset();
    sdReady = sdDirty = false;
    sdTripsIn = nullptr;
    gCard = CardWait();
    tripReload(true, nullptr);
    gLang = antes;
  }
};

static Raw manda(const Raw &path, const Raw &data, uint32_t crc) {  // PUT, como send_sd.py
  char l[64];
  snprintf(l, sizeof l, "PUT %s %u:%08x", path.c_str(), (unsigned)data.size(), (unsigned)crc);
  mockSerialInput(data);
  mockSerialCapture(true);
  CHECK(sdSerialCommand(l));
  const Raw out = mockSerialOutput();
  mockSerialCapture(false);
  return out;
}
static Raw manda(const Raw &path, const Raw &data) { return manda(path, data, crcRaw(data)); }
static Raw bien(const Raw &data) {
  Raw s = "OK\n";
  for (size_t i = 0; i < data.size(); i += 2048) s += "#\n";
  char c[24];
  snprintf(c, sizeof c, "! crc %08x\nDONE\n", (unsigned)crcRaw(data));
  return s + c;
}
static bool sello(int i) { return travelBit(tripBook.stamp, i); }
static bool toca() { return tripMarkTap(200, 300); }  // lo que distingue al sitio (mapaRaw)
static bool enCasa() { return !tripOn() && !placeMap && tripPlace() < 0; }
static Raw linea(int max = 1000) {
  const char *s = tripFilesLine(max);
  return s ? s : "(nada)";
}
static void montar(std::vector<int> &a, int segundos) {  // vueltas de 1 s: en cuales se intenta montar
  for (int s = 1; s <= segundos; s++) {
    const MockSdMounts m = mockSdMounts();
    vuelta(1);
    CHECK(mockSdMounts().begins - m.begins == mockSdMounts().ends - m.ends);  // siempre se desmonta antes
    if (mockSdMounts().begins > m.begins) a.push_back(s);
  }
}

// 8.3, 3 y 4: se saca la tarjeta y a las 7 toca otro sitio
TEST(tripwait, se_saca_la_tarjeta_y_se_espera_sin_tocarla) {
  Mesa m(&nuevo());
  CHECK(tripPlace() == 150 && mapaDe() == 150 && gCard.st == CARD_OK && !dicho);
  const TravelState s0 = trip;
  const TravelBook b0 = tripBook;
  const Bytes uno = nvs("tripbook"), dos = nvs("tripbook2"), estado = nvs("trip");
  senala();
  mockSdCard(false);
  const int montadas = mockSdMounts().begins;
  tripSight = SCN_NONE;  // sin escenas a medias, que tambien se apuntan
  vuelta(86400);
  CHECK(mockSdOps() > 0);  // se ha intentado leer, y ahi se para
  CHECK(!sdReady && gCard.st == CARD_WAIT && mockSdOpen() == 0 && tripBadCount() == 0 && gCard.skips() == 0);
  CHECK(!memcmp((void *)&trip, (void *)&s0, sizeof s0) && !memcmp(&tripBook, &b0, sizeof b0));
  CHECK(nvs("tripbook") == uno && nvs("tripbook2") == dos && nvs("trip") == estado);
  CHECK(elMismo() && mapaDe() == 150 && tripPlace() == 150 && travelPlaces() == 201);
  tripTick(millis());  // en la vuelta siguiente
  CHECK(dicho == T(S_TRIP_CHECK_SD) && mockSdMounts().begins == montadas);

  // esperando no se toca: ni el mapa de cada dia, ni las postales, ni los ficheros
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(toca() && sello(150) && trip.inked);
  tripStampAt = 0;
  CHECK(travelBit(nvs("tripbook").data() + 1 + 32, 150));
  memset(tripBook.been, 0xFF, 25);
  openMapbook();
  mapbookTap(200, 200);
  CHECK(mbStage == MB_CARD && mbCardN > 10);
  for (int i = 0; i < 10; i++) {
    dibuja();
    mapbookSwipe(-1);
  }
  closeMapbook();
  CHECK_EQ(linea(), Raw("(nada)"));
  // los plazos, y siempre desmontando antes. La primera, a los 30 s
  std::vector<int> a;
  montar(a, 1200);
  CHECK((a == std::vector<int>{ 30, 90, 210, 450, 750, 1050 }));
  CHECK_EQ(mockSdOps(), 0);
  CHECK(!sdReady && mapaDe() == 150 && trip.place == 150);

  // a casa, y se guarda
  tripAsk = TA_NONE;
  CHECK(tripButtonTap(380, 352));
  tripAskTap(100, 270);
  CHECK(trip.mode == TRIP_BACK && mockSdOps() == 0);
  TravelState g;
  memcpy((void *)&g, nvs("trip").data(), sizeof g);
  CHECK(g.mode == TRIP_BACK && g.place == 150 && g.inked);

  // vuelve la misma: se relee, y en la misma vuelta esta el mapa. De los sprites se encarga ensureMon()
  mockSdCard(true);
  CHECK(!sdDirty);
  a.clear();
  montar(a, 300);
  CHECK((a == std::vector<int>{ 150 }));
  CHECK(sdReady && sdDirty && gCard.st == CARD_OK && tripPlace() == 150 && mapaDe() == 150 && !elMismo());
  CHECK_EQ(linea(), Raw("旅行地图 6/6"));
  enciende();
  CHECK(trip.mode == TRIP_BACK && sello(150) && sello(7) && sello(300));
}

// apagando mientras se espera: lo del sello y lo de volver a casa sigue ahi, aunque no haya tarjeta
TEST(tripwait, lo_hecho_mientras_se_espera_sobrevive_a_un_reinicio) {
  for (bool vuelve : { true, false }) {
    Mesa m(&nuevo());
    mockSdCard(false);
    vuelta(86400);
    CHECK(gCard.st == CARD_WAIT && toca());
    tripStampAt = 0;
    tripAsk = TA_NONE;
    CHECK(tripButtonTap(380, 352));
    tripAskTap(100, 270);
    mockSdCard(vuelve);
    enciende();
    CHECK(trip.mode == TRIP_BACK && trip.place == 150 && sello(150) && sello(7) && sello(300));
    CHECK(vuelve ? tripPlace() == 150 : enCasa());
    vuelta(86400);
    CHECK(trip.mode == TRIP_HOME);
    enciende();
    CHECK(trip.mode == TRIP_HOME && sello(150));
  }
}

// 8.3, 5: vuelve la misma, y sigue con lo suyo
TEST(tripwait, vuelve_la_misma_y_se_cambia_de_sitio) {
  Mesa m(&nuevo());
  mockSdCard(false);
  vuelta(86400);
  mockSdCard(true);
  vuelta(30);
  CHECK(sdReady && gCard.st == CARD_OK && trip.place != 150 && tripPlace() == trip.place && mapaDe() == trip.place);
  CHECK(travelBit(tripBook.been, trip.place) && tripBadCount() == 0);
  const int van = mockSdMounts().begins;
  for (int i = 0; i < 100; i++) vuelta(30);
  CHECK_EQ(mockSdMounts().begins, van);
}

TEST(tripwait, otra_tarjeta_no_se_usa) {
  Mesa m(&nuevo());
  mockSdCard(false);
  vuelta(86400);
  mockSdCard(true, 0x9999);
  const size_t ficheros = mockSdCount();
  mockSdFaultAt(0, SDF_FAIL);
  const int van = mockSdMounts().begins, sueltas = mockSdMounts().ends;
  vuelta(30);
  CHECK(!sdReady && !sdDirty && gCard.st == CARD_OTHER && dicho == T(S_TRIP_RESTART));
  CHECK(mockSdMounts().begins == van + 1 && mockSdMounts().ends == sueltas + 2);  // y se suelta
  for (int i = 0; i < 500; i++) vuelta(30);
  CHECK(!sdReady && mockSdMounts().begins == van + 1 && mockSdOps() == 0 && mockSdCount() == ficheros);
  CHECK(tripPlace() == 150 && mapaDe() == 150);
}

TEST(tripwait, si_no_se_sabe_que_tarjeta_es) {
  // sin saber cual era la del arranque, no se sabe si es la misma: como si fuera otra
  Mesa m(&nuevo());
  mockSdNoSerial(true);
  enciende();
  CHECK(sdReady && gCard.st == CARD_OK && tripPlace() == 150);
  mockSdNoSerial(false);
  mockSdFaultAt(1, SDF_FAIL, 4);
  vuelta(86400);
  vuelta(30);
  CHECK(!sdReady && gCard.st == CARD_OTHER);
  // y si es ahora cuando no se deja leer, no ha montado bien: a la siguiente
  enciende();
  mockSdFaultAt(1, SDF_FAIL, 4);
  vuelta(86400);
  mockSdFaultAt(0, SDF_FAIL);
  mockSdNoSerial(true);
  vuelta(30);
  CHECK(!sdReady && gCard.st == CARD_WAIT);
  mockSdNoSerial(false);
  vuelta(60);
  CHECK(sdReady && gCard.st == CARD_OK);
}

// 8.3, 5: la tarjeta esta bien y un mapa no se deja leer. No se desmonta mas por el
static size_t dondeEsta(const Juego &j, int i) {  // los datos del mapa, en su paquete
  const Raw id(&j.trips[j.fila(i)]), &p = j.paq[(int)j.trips[j.fila(i) + 24]];
  for (int k = 0; k < (int)get16(p, 6); k++)
    if (id == &p[16 + 36 * k]) return get32(p, 16 + 36 * k + 20);
  return 0;
}
TEST(tripwait, un_mapa_que_no_se_deja_leer_dos_veces_es_como_si_no_estuviera) {
  const Juego &j = nuevo();
  const int z = j.trips[j.fila(150) + 24];
  Mesa m(&j, TRIP_HOME, TRAVEL_HOME);
  const size_t at = dondeEsta(j, 150);
  CHECK(at > 0);
  mockSdBad("/mons" + Juego::nombre(z), at, at + 4);
  tripShow(150);
  CHECK(!sdReady && gCard.st == CARD_WAIT && tripHas(150) && gCard.skips() == 0);
  trip.mode = TRIP_AWAY, trip.place = 150;
  vuelta(30);  // se monta, se relee, y en la misma vuelta el mapa falla otra vez
  CHECK(sdReady && gCard.st == CARD_OK && !tripHas(150) && tripBadCount() == 0 && gCard.skips() == 1);
  vuelta(30);
  CHECK(enCasa() && trip.mode == TRIP_AWAY && trip.place == 150);  // sigue de viaje, y puede volver
  int x, y;
  CHECK(tripButton(x, y));
  const int van = mockSdMounts().begins;
  for (int i = 0; i < 300; i++) vuelta(30);
  CHECK(mockSdMounts().begins == van && sdReady);
  for (int i = 0; i < 201; i++) CHECK(tripHas(i) == (i != 150));  // lo demas, igual
  tripSync();  // ni al releer
  CHECK(!tripHas(150) && gCard.st == CARD_OK);
  // con un paquete nuevo, otra oportunidad
  CHECK_EQ(manda("mons" + Juego::nombre(1), j.paq[1]), bien(j.paq[1]));
  CHECK(tripHas(150));
}

TEST(tripwait, un_fichero_que_no_se_deja_leer_dos_veces_es_como_si_no_estuviera) {
  for (int z : { 0, 2 }) {
    Mesa m(&nuevo(), TRIP_HOME, TRAVEL_HOME);
    mockSdBad(z ? "/mons" + Juego::nombre(z) : "/mons/trips.bin", 20, 21);
    tripSync();
    CHECK(!sdReady && gCard.st == CARD_WAIT && travelPlaces() == 201 && tripHas(76));
    const int van = mockSdMounts().begins;
    vuelta(30);
    CHECK(sdReady && gCard.st == CARD_OK && mockSdMounts().begins == van + 1 && gCard.skips() == 1 && tripBadCount() == 0);
    CHECK_EQ((int)tripFileInfo(z).st, (int)TF_NONE);
    CHECK_EQ(travelPlaces(), z ? 201 : 76);
    CHECK_EQ(linea(), Raw(z ? "旅行地图 5/6, 缺 trip02.bin" : "缺 trips.bin"));
    for (int i = 0; i < 300; i++) vuelta(30);
    CHECK_EQ(mockSdMounts().begins, van + 1);
    tripDepart();
    CHECK(trip.mode == TRIP_AWAY && tripOn());
    // y al reves: falla una vez y luego se lee
    enciende();
  }
}

TEST(tripwait, un_fallo_suelto_se_arregla_al_montarla_otra_vez) {
  Mesa m(&nuevo());
  for (int vez = 0; vez < 3; vez++) {  // otra vez, otro dia: no es "dos veces"
    mockSdFaultAt(1, SDF_FAIL, 4);
    vuelta(86400);
    CHECK(gCard.st == CARD_WAIT && !sdReady);
    mockSdFaultAt(0, SDF_FAIL);
    vuelta(30);
    CHECK(gCard.st == CARD_OK && sdReady && gCard.skips() == 0 && tripBadCount() == 0 && mapaDe() == trip.place);
  }
}

TEST(tripwait, si_montarla_tarda_espera_a_que_nadie_mire) {
  Mesa m(&nuevo());
  mockSdCard(false);
  mockSdMountMs(250);
  vuelta(86400);
  int van = mockSdMounts().begins;
  lastInteract = millis() + 30000;
  vuelta(30);
  CHECK_EQ(mockSdMounts().begins, van + 1);  // la primera, para saber lo que tarda
  for (int i = 0; i < 20; i++) {
    lastInteract = millis() + 30000;
    vuelta(30);
  }
  CHECK_EQ(mockSdMounts().begins, van + 1);
  vuelta(30);
  CHECK_EQ(mockSdMounts().begins, van + 1);
  vuelta(30);  // un minuto sin tocar
  CHECK_EQ(mockSdMounts().begins, van + 2);
  for (int i = 0; i < 20; i++) {
    lastInteract = millis() + 30000;
    vuelta(30);
  }
  CHECK_EQ(mockSdMounts().begins, van + 2);
  screenOff = true;
  vuelta(1);
  CHECK_EQ(mockSdMounts().begins, van + 3);
}

// 8.1, 1 y 8.3, 6
TEST(tripwait, al_arrancar_tres_intentos_y_luego_ninguno) {
  for (int fallan = 0; fallan < 5; fallan++) {
    for (int16_t place : { 150, 12 }) {
      Mesa m(&nuevo(), TRIP_AWAY, place);
      const int van = mockSdMounts().begins, sueltas = mockSdMounts().ends;
      const uint32_t espera = gMockDelay;
      mockSdMountFails(fallan);
      enciende();
      const int veces = std::min(fallan + 1, 3);
      CHECK(mockSdMounts().begins == van + veces && mockSdMounts().ends == sueltas + veces - 1);
      CHECK_EQ(gMockDelay - espera, 300u * (veces - 1));
      CHECK_EQ(sdReady, fallan < 3);
      CHECK_EQ((int)gCard.st, (int)(fallan < 3 ? CARD_OK : CARD_ABSENT));
      if (fallan < 3) continue;
      mockSdMountFails(0);  // ahora montaria: pero no se prueba
      avisos = 0;
      for (int i = 0; i < 500; i++) vuelta(30);
      CHECK(mockSdMounts().begins == van + veces && !sdReady && mockSdOps() == 0);
      CHECK_EQ(linea(), Raw("(nada)"));
      CHECK(trip.mode == TRIP_AWAY);
      // solo se dice si hace falta para saber donde esta
      if (place == 150) CHECK(avisos == 1500 / 30 && dicho == T(S_TRIP_RESTART) && trip.place == 150 && enCasa());
      else CHECK(avisos == 0);
    }
  }
}

// ---------- releer (8.2) ----------
TEST(tripwait, sin_memoria_al_releer_se_repite_sin_montarla) {
  Mesa m(&nuevo());
  // cambia el paquete de la zona 1 y falta memoria al releer: un mapa de ese paquete no esta roto (12, 8)
  Lista v = nuevo().lista[1];
  std::reverse(v.begin(), v.end());
  const Raw p = paquete(v);
  senala();
  void (*const entra)() = sdTripsIn;
  sdTripsIn = [] { mockPsFailAt(1), tripFileIn(); };
  CHECK_EQ(manda("mons/trip01.bin", p), bien(p));
  sdTripsIn = entra;
  CHECK(gCard.st == CARD_MEM && sdReady && elMismo() && travelPlaces() == 201);
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(tripMapLoad(0) == PLG_READ && tripBadCount() == 0 && mockSdOps() == 0 && tripFail() == CARD_NOFAIL && elMismo());
  const int van = mockSdMounts().begins;
  std::vector<int> cuando;
  for (int s = 1; s <= 460; s++) {
    if (gCard.due(millis() + 1000, false)) mockPsFailAt(1), cuando.push_back(s);
    vuelta(1);
  }
  CHECK((cuando == std::vector<int>{ 30, 90, 210, 450 }));
  CHECK(gCard.st == CARD_MEM && elMismo() && dicho == nullptr);  // de esto no se dice nada
  for (int s = 0; s < 300; s++) vuelta(1);
  CHECK(gCard.st == CARD_OK && !elMismo() && mapaDe() == 150 && mockSdMounts().begins == van);
  CHECK(tripMapLoad(0) == PLG_OK && mapaDe() == 0 && tripBadCount() == 0);
}

// 12, 8b: en pantalla un mapa del 76 para arriba
TEST(tripwait, releer_sin_exito_no_cambia_la_pantalla_y_con_una_tabla_corta_a_casa) {
  Mesa m(&nuevo());
  std::vector<uint16_t> antes(yardPx, yardPx + PLACE_CELLS);
  senala();
  openMapbook();
  for (int k = 1; k < 40; k += 3) {
    mockSdFaultAt(k, SDF_FAIL, 1 << 30);  // se saca a mitad de releer
    tripSync();
    CHECK(gCard.st == CARD_WAIT && !sdReady && elMismo() && mapaDe() == 150 && tripPlace() == 150 && mapbookOpen);
    CHECK(travelPlaces() == 201 && mapbookZones() == 6);
    dibuja();
    tripRepaint();
    tripCompose(yardPx, 0);
    CHECK(!memcmp(antes.data(), yardPx, PLACE_CELLS * 2));
    mockSdFaultAt(0, SDF_FAIL);
    sdReady = true;
    gCard.boot(true);
  }
  // una tabla de 76: el mapa de viajes se cierra, y en casa
  mapbookTap(200, 200);
  const Raw corta = viejo().trips;
  CHECK_EQ(manda("mons/trips.bin", corta), bien(corta));
  CHECK(travelPlaces() == 76 && !mapbookOpen && enCasa() && tripBadCount() == 0);
  dibuja();
  CHECK(trip.mode == TRIP_AWAY && trip.place == 150);
  vuelta(1);
  CHECK(enCasa() && dicho == T(S_TRIP_OLD_MAPS));
}

// 12, 8c
TEST(tripwait, con_la_tabla_corta_no_se_pierde_donde_estaba) {
  for (int que = 0; que < 3; que++) {  // se deja; a casa; a casa y pasan las 7
    Mesa m(&viejo());
    const Bytes uno = nvs("tripbook"), dos = nvs("tripbook2");
    CHECK(enCasa() && trip.mode == TRIP_AWAY && trip.place == 150);
    vuelta(que ? 30 : 86400);
    enciende();
    CHECK(trip.mode == TRIP_AWAY && trip.place == 150 && enCasa());
    if (que) {
      CHECK(tripButtonTap(380, 352));
      tripAskTap(100, 270);
      if (que == 2) vuelta(86400);
      enciende();
      CHECK_EQ((int)trip.mode, que == 1 ? (int)TRIP_BACK : (int)TRIP_HOME);
    }
    CHECK(nvs("tripbook") == uno && nvs("tripbook2") == dos);
    // con la larga otra vez, sigue alli
    nuevo().pon();
    enciende();
    CHECK(que == 2 ? enCasa() : tripOn() && mapaDe() == trip.place && (trip.place == 150) == (que == 1));  // si pasaron las 7, sigue el viaje
  }
}

// ---------- recibir un fichero (6.2, pasos 3 y 8) ----------
static Raw alEntrar;  // lo contestado hasta que se releen
static int entradas = 0, abiertos = 0;
static void entra() {
  alEntrar = mockSerialOutput();
  entradas++;
  abiertos = mockSdOpen();
  tripFileIn();
}
TEST(tripwait, al_recibir_se_suelta_el_paquete_y_se_relee_antes_de_contestar) {
  Mesa m(&nuevo());
  const int z = nuevo().trips[nuevo().fila(150) + 24];
  const Raw ruta = "mons" + Juego::nombre(z);
  Lista v = nuevo().lista[z];
  std::reverse(v.begin(), v.end());
  const Raw p = paquete(v);
  sdTripsIn = entra;
  entradas = 0;
  CHECK(tripMapLoad(150) == PLG_OK && mockSdOpen() == 1);  // el paquete, abierto
  senala();
  CHECK_EQ(manda(ruta, p), bien(p));
  CHECK(mockSdMisuse() == 0 && mockSdBytes("/" + ruta) == p);  // no se ha tocado con el abierto
  CHECK(entradas == 1 && abiertos == 0 && alEntrar == bien(p).substr(0, bien(p).size() - 5));  // antes del DONE
  CHECK(sdDirty && !elMismo() && mapaDe() == 150 && tripPlace() == 150);
  // sin tocar nada mas, los mapas de ese paquete salen de sus sitios nuevos
  for (auto &e : v)
    for (int i = 0; i < 201; i++)
      if (e.first == travelPlace(i)->id) CHECK(tripMapLoad(i) == PLG_OK && mapaDe() == i);
  // si sale mal, tambien; y con el mapa cargado, sigue
  CHECK(tripMapLoad(150) == PLG_OK && mockSdOpen() == 1);
  senala();
  const Raw malo = manda(ruta, p, 1);
  CHECK(malo.substr(malo.size() - 4) == "ERR\n" && malo == alEntrar + "ERR\n");
  CHECK(entradas == 2 && abiertos == 0 && !elMismo() && mapaDe() == 150 && mockSdMisuse() == 0);
  // lo que se rechaza antes de empezar, y lo que no es de los viajes: como siempre
  senala();
  CHECK_EQ(manda("mons/p001.bin", "hola"), bien("hola"));
  char l[] = "PUT mons/trip01.bin 9999999:00000000";
  CHECK(sdSerialCommand(l));
  CHECK(entradas == 2 && elMismo() && mockSdOpen() == 1);
}

TEST(tripwait, al_recibir_no_se_contesta_nada_de_mas) {
  Mesa m(&nuevo());
  const int z = nuevo().trips[nuevo().fila(150) + 24];
  Juego j = nuevo();  // el mapa de donde esta llega roto
  for (auto &e : j.lista[z])
    if (e.first == &j.trips[j.fila(150)]) e.second.z = Raw(e.second.z.size(), 'x'), e.second.crc = crcRaw(e.second.z), set32(j.trips, j.fila(150) + 40, e.second.crc);
  j.trips = tripsSign(j.trips);
  const Raw p = paquete(j.lista[z]);
  CHECK_EQ(manda("mons/trips.bin", j.trips), bien(j.trips));
  CHECK_EQ(manda("mons" + Juego::nombre(z), p), bien(p));
  CHECK(tripBadCount() == 1 && !tripHas(150));
  vuelta(30);
  CHECK(enCasa() && trip.place == 150);
}

TEST(tripwait, si_al_releer_lo_recibido_se_cae_la_tarjeta_se_espera) {
  Mesa m(&nuevo());
  sdTripsIn = [] { mockSdCard(false), tripFileIn(); };
  const Raw p = nuevo().paq[1];
  CHECK_EQ(manda("mons/trip01.bin", p), bien(p));
  CHECK(gCard.st == CARD_WAIT && !sdReady && !sdDirty && mapaDe() == 150);
  mockSdFaultAt(0, SDF_FAIL);
  const Raw r = manda("mons/trip01.bin", p);  // esperando, ni se empieza
  CHECK(r.find("nocard") != Raw::npos && r.substr(r.size() - 4) == "ERR\n" && mockSdOps() == 0);
  mockSerialInput("");
  mockSerialCapture(true);
  CHECK(sdSerialCommand("LS") && sdSerialCommand("SDINFO"));
  CHECK_EQ(mockSerialOutput(), Raw("DONE\ntotal=0 used=0\nDONE\n"));
  mockSerialCapture(false);
  CHECK_EQ(mockSdOps(), 0);
}

// ---------- los avisos (8.7) ----------
TEST(tripwait, los_avisos_al_momento_cada_5_minutos_y_al_salir) {
  Mesa m(&nuevo(), TRIP_HOME, TRAVEL_HOME);
  mockSdCard(false);
  avisos = 0;
  tripDepart();
  CHECK(trip.mode == TRIP_HOME && avisos == 1 && dicho == T(S_TRIP_CHECK_SD));
  std::vector<int> a;
  for (int s = 1; s <= 700; s++) {
    const int van = avisos;
    vuelta(1);
    if (avisos > van) a.push_back(s);
  }
  CHECK((a == std::vector<int>{ 300, 600 }));
  tripDepart();  // otra vez, porque no se ha podido
  CHECK(avisos == 4 && dicho == T(S_TRIP_CHECK_SD));
  screenOff = true;
  for (int i = 0; i < 100; i++) vuelta(30);
  CHECK_EQ(avisos, 4);
  screenOff = false;
  vuelta(1);
  CHECK_EQ(avisos, 5);
}

TEST(tripwait, el_aviso_no_tapa_el_que_hay) {
  Mesa m(&nuevo(), TRIP_HOME, TRAVEL_HOME);
  gCard.lost(millis(), CARD_ALL);
  sdReady = false;
  toastUntil = millis() + 2500;
  avisos = 0;
  vuelta(1);
  CHECK_EQ(avisos, 0);
  vuelta(2);
  CHECK(avisos == 1 && dicho == T(S_TRIP_CHECK_SD));
  toastUntil = 0;
}

TEST(tripwait, los_ficheros_viejos_se_dicen) {
  // trips.bin que no vale; un paquete de otra version; uno cortado (ese, solo en los ajustes)
  for (int que = 0; que < 3; que++) {
    Juego j = nuevo();
    if (que == 0) j.trips[40] ^= 1;
    if (que == 1) j.paq[3][4] = 2, j.paq[3] = packSign(j.paq[3]);
    if (que == 2) j.paq[3].resize(j.paq[3].size() - 1);
    Mesa m(&j, TRIP_HOME, TRAVEL_HOME);
    avisos = 0;
    for (int i = 0; i < 20; i++) vuelta(30);
    CHECK_EQ(avisos, que == 2 ? 0 : 2);
    if (que < 2) CHECK(dicho == T(S_TRIP_OLD_MAPS));
    CHECK_EQ(linea(), Raw(que ? "旅行地图 5/6, 缺 trip03.bin" : "trips.bin 要更新"));
    CHECK(gCard.st == CARD_OK && tripBadCount() == 0);
  }
}

// ---------- los ajustes (8.7; 12, 10d) ----------
TEST(tripwait, los_ajustes_dicen_que_fichero_falta) {
  Juego j = nuevo();  // la tabla nueva con los paquetes de antes
  for (int z = 1; z <= TRIP_ZONES_MAX; z++) j.paq[z] = viejo().paq[z];
  Mesa m(&j, TRIP_HOME, TRAVEL_HOME);
  CHECK_EQ(linea(), Raw("旅行地图 1/6, trip01.bin 要更新"));
  CHECK_EQ(linea(100), Raw("1/6 trip01.bin"));
  std::set<int> ha;
  tripDepart();
  for (int d = 0; d < 200; d++) {
    vuelta(86400);
    tripAsk = TA_NONE;
    ha.insert(trip.place);
  }
  CHECK(trip.mode == TRIP_AWAY && ha.size() > 40 && *ha.begin() >= 0 && *ha.rbegin() < 76);
  // al llegar los que faltan, uno a uno
  int van = 1;
  for (int z = 1; z <= 6; z++) {
    const uint32_t antes = tripFilesKey();
    const bool cambia = nuevo().paq[z] != j.paq[z];
    CHECK_EQ(manda("mons" + Juego::nombre(z), nuevo().paq[z]), bien(nuevo().paq[z]));
    van += cambia;
    CHECK((tripFilesKey() != antes) == cambia);
    CHECK(linea().find(std::to_string(van) + "/6") != Raw::npos);
  }
  CHECK_EQ(linea(), Raw("旅行地图 6/6"));
}

TEST(tripwait, la_linea_de_los_ajustes_en_cada_idioma) {
  Juego j = nuevo();
  j.paq[3].clear();
  Mesa m(&j, TRIP_HOME, TRAVEL_HOME);
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    applyLangFont();
    char a[64], b[64];
    snprintf(a, sizeof a, T(S_TRIP_PACKS), 5, 6);
    snprintf(b, sizeof b, T(S_TRIP_MISSING), "trip03.bin");
    CHECK_EQ(linea(), Raw(a) + ", " + b);
    CHECK_EQ(linea(90), Raw("5/6 trip03.bin"));
    papel.fillScreen(0);
    drawTripFiles();
    CHECK(!papel.dice.empty());
    const Letrero &t = papel.dice[0];
    const int w = textW(t.s.c_str(), 1), h = l == LANG_KO ? 16 : LANG_IS_CJK(l) ? 12 : 8;
    const int abajo = t.y - gFontAscent + h - CY, dx = std::max(CX - t.x, t.x + w - CX);
    CHECK(dx * dx + abajo * abajo < 231 * 231);  // dentro del circulo
    CHECK(t.y - gFontAscent >= 422 + h);  // y debajo de la version
  }
}

// ---------- las postales (8.6) ----------
TEST(tripwait, las_postales_no_tocan_el_mapa_de_viaje) {
  Mesa m(&nuevo());
  std::vector<uint16_t> antes(yardPx, yardPx + PLACE_CELLS);
  const PlaceMap *mapa = placeMap;
  const PlaceSpan *frente = placeFront;
  memset(tripBook.been, 0xFF, 25);
  openMapbook();
  mapbookTap(200, 200);
  CHECK(mbStage == MB_CARD && mbCardN > 10);
  int van = fotos;
  for (int c = 0; c < mbCardN; c++) {
    if (c) mapbookSwipe(-1);
    dibuja();
    CHECK(fotos == van + c + 1 && placeMap == mapa && placeFront == frente && mapaDe() == 150 && tripPlace() == 150);
  }
  // sin memoria, sin imagen y ya esta
  van = fotos;
  mapbookSwipe(1);
  mockPsFailAt(1);
  mapbookDirty = true;
  renderMapbook();
  mockPsFailAt(0);
  CHECK(fotos == van && gCard.st == CARD_OK && sdReady && placeMap == mapa);
  // si no se lee, sin imagen y a esperar
  mapbookSwipe(1);
  mockSdCard(false);
  mapbookDirty = true;
  renderMapbook();
  CHECK(fotos == van && gCard.st == CARD_WAIT && !sdReady && placeMap == mapa && mockSdOpen() == 0 && tripBadCount() == 0);
  closeMapbook();
  // al cerrar no hay que leer nada, y el mapa se monta otra vez entero: en el bufer hay una postal
  sdReady = true;
  gCard.boot(true);
  mockSdCard(true);
  tripRepaint();
  tripCompose(yardPx, 0);  // lo que habia antes de abrir
  openMapbook();
  mapbookTap(200, 200);
  CHECK(mbCards[0] != 150);
  renderMapbook();
  CHECK(memcmp(antes.data(), yardPx, PLACE_CELLS * 2));
  closeMapbook();
  mockSdFaultAt(0, SDF_FAIL);
  tripTick(millis());
  tripCompose(yardPx, 0);
  CHECK(mockSdOps() == 0 && placeMap == mapa && !memcmp(antes.data(), yardPx, PLACE_CELLS * 2));
}
