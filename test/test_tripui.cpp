// travel_ui.ino de verdad, con la pantalla de mentira: el toque del sello, los botones y cuando se guarda.
// Un corte, la NVS llena, un bloque que no se lee y la tarea del correo escribiendo a la vez.
#include "framework.h"
#include <algorithm>
#include <math.h>
#include <random>
#include <vector>
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/WiFi.h"
#include "../audio.h"
#include "../blobsafe.h"
#include "../eggspot.h"
#include "../holiday.h"
#include "../i18n.h"
#include "../mailbox.h"
#include "../persona.h"
#include "../pet.h"
#include "../places.h"
#include "../power.h"
#include "../regions.h"
#include "../sdmon.h"
#include "../travel.h"
#include "../tripdata.h"
#include "../tripsave.h"
#include "../weather.h"

namespace pantalla {
// ---------- lo que travel_ui.ino usa de las otras pestañas ----------
enum { LCD_WIDTH = 466, CX = 233, CY = 233, BTN_HIT = 34 };
enum : uint16_t { UI_INK, UI_WHITE, UI_TRACK, UI_BAR_OK, RGB565_BLACK };
#define C565(r, g, b) (uint16_t)((r) << 8 | (g) << 3 | (b) >> 3)
struct Lienzo {
  uint16_t *getFramebuffer() { return nullptr; }
  template <class... A> void fillRect(A...) {}
  template <class... A> void fillCircle(A...) {}
  template <class... A> void fillRoundRect(A...) {}
  template <class... A> void drawRoundRect(A...) {}
  template <class... A> void setTextColor(A...) {}
};
static Lienzo lienzo, *gfx = &lienzo;
static Pet pet;
enum { ACT_IDLE, ACT_HABIT };
static struct { uint8_t activity = ACT_IDLE; } beh;
static struct { bool loaded = true; } pmd;
static struct { const uint8_t *get(int) { return nullptr; } } thumbs;
static Weather gWxView;
static int gWxForce = -1;
static uint8_t gPhase = PH_DAY, gHoliday = HOL_NONE, gBdayM = 0, gBdayD = 0;
static bool gCjkFont = false, screenOff = false;
static uint32_t lastInteract = 0;
static bool clockUnsure = false, mapbookOpen = false, wasPressed = false, reportPending = false, gNight = false;
static uint32_t toastUntil = 0;
static const char *const *SPR_ICON_FOOTPRINTS, *const *SPR_ICON_GO_HOME, *const *SPR_ICON_DEPART;

static const char *dicho = nullptr;
static void toast(const char *s) { dicho = s; }
static bool timeLeft(uint32_t t) { return (int32_t)(t - millis()) > 0; }
static bool yardOn() { return true; }
static bool guestMainVisible() { return true; }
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
static int textW(const char *, int) { return 0; }
static int centerX(const char *, int) { return 0; }
static void setSize(int) {}
static void setCur(int, int) {}
static void printT(const char *) {}
static void tapGuard(uint32_t) {}
static void drawAskBox(const char *, const char *) {}
template <class... A> static void drawStamp(A...) {}
template <class... A> static void drawMap(A...) {}
template <class... A> static void drawSight(A...) {}
template <class... A> static void drawWxIcon(A...) {}
template <class... A> static void drawThumbIn(A...) {}

static void nameFont(const TripName *) {}

// los mapas (tripdata.cpp los lee de la tarjeta o de la flash): estan todos, y lo que distingue al sitio va de (10, 10) a (20, 20)
static PlaceMap mapa;
static const PlaceMap *placeMap = nullptr;
static const PlaceSpan *placeFront = nullptr;
static int placeFronts = 0, placeRings = 0;
static uint16_t placeRing[2];
static bool placeSnowy = false;
static bool placesBegin() { return true; }
static PlaceGet carga = PLG_OK;  // como sale cargar uno
static bool unaVez = false;      // y el siguiente, ya bien
static std::vector<int> cargados;  // los que se han pedido
static std::vector<bool> rotos;
static bool tripHas(int16_t i) { return travelPlace(i) && !(i < (int)rotos.size() && rotos[i]); }
static PlaceGet tripMapLoad(int16_t i) {
  cargados.push_back(i);
  const PlaceGet r = carga;
  if (r == PLG_OK) placeMap = &mapa;
  if (r == PLG_BAD) rotos.resize(TRAVEL_MAX), rotos[i] = true;
  if (unaVez) carga = PLG_OK;
  return r;
}
static uint8_t tripReload(bool, void (*)()) { return TF_OK; }
static void tripDataInfo() {}
// lo de la tarjeta que se cae, en test_tripwait.cpp
static int16_t tripFail() { return CARD_NOFAIL; }
static bool tripFilesOld() { return false; }
static int tripZonesOk(int &zones, int &bad) { return zones = bad = 0; }
static void closeMapbook() {}
static TripName tripName(int16_t i, Lang) { return { travelPlace(i)->en, nullptr, nullptr }; }  // sin sitio, revienta
static void placeUnload() { placeMap = nullptr; }
static void placeBase(uint8_t, uint16_t *) {}
static void placeFrame(uint8_t, int, uint16_t *) {}

static void tripOpen(uint8_t ask);  // el prototipo que pone Arduino
void drawTripFiles();
uint32_t tripFilesKey();
#include "../travel_ui.ino"
}  // namespace pantalla
using namespace pantalla;

typedef std::vector<uint8_t> Bytes;
static Bytes lee(const char *k) {
  Preferences p;
  p.begin("tamapoke", true);
  Bytes v(p.getBytesLength(k));
  if (!v.empty()) p.getBytes(k, v.data(), v.size());
  return v;
}
static void marca(uint8_t *bits, int i) { bits[i >> 3] |= 1 << (i & 7); }
static bool sello(int i) { return travelBit(tripBook.stamp, i); }
static bool toca() { return tripMarkTap(30, 30); }

static const uint32_t MEDIODIA = 1799650800u + 5 * 3600;  // 11-1-2027 a las 12:00

static void vuelta(uint32_t pasan) {  // loop()
  mockAdvanceMillis(pasan * 1000);
  pet.lastSeenEpoch += pasan;
  tripTick(millis());
}
static void enciende(int corte = 0) {  // solo queda lo que hay en la NVS. corte: otro, despues de blobRepair
  mockNvsCutAt(0);
  blobRepair();
  mockNvsCutAt(corte);
  pantalla::placeUnload();
  tripNow =tripTest = TRAVEL_HOME;
  tripAsk = TA_NONE;
  tripSight = SCN_NONE;
  tripStampAt = 0;
  tripStampSay = nullptr;
  tripPend = tripBackSay = false;
  tripTries = 0;
  tripBegin();
  vuelta(30);
}
static void limpia() {
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockNvsFailOnce(nullptr);
}
static void empieza(uint8_t mode, int16_t place) {  // con sello en el 7 y en el 300
  limpia();
  mapa.landmark[0] = mapa.landmark[1] = 10;
  mapa.landmark[2] = mapa.landmark[3] = 20;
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
  enciende();
}

// lo guardado tal cual, sin arrancar
static bool tocado() {
  TravelState s;
  const Bytes v = lee("trip");
  if (v.size() == sizeof s) memcpy((void *)&s, v.data(), sizeof s);
  return s.inked;
}
static bool guardado(int i) {  // el sello
  const Bytes v = lee(i < 256 ? "tripbook" : "tripbook2");
  const int n = i < 256 ? 32 : 106;
  return (int)v.size() == 1 + 3 * n && travelBit(v.data() + 1 + n, i < 256 ? i : i - 256);
}

TEST(tripui, un_corte_al_poner_el_sello_se_arregla_con_otro_toque) {
  int cortes = 0, aMedias = 0;
  bool cortado = true;
  for (int corte = 1; cortado; corte++) {
    empieza(TRIP_AWAY, 12);
    CHECK(tripPlace() == 12 && !sello(12) && !trip.inked);
    cortado = false;
    mockNvsCutAt(corte);
    try { CHECK(toca()); } catch (MockCut &) { cortado = true; }
    cortes += cortado;
    mockNvsCutAt(0);
    blobRepair();
    const bool medias = tocado() && !guardado(12);
    aMedias += medias;
    enciende();
    const bool falta = !sello(12);
    CHECK(!(trip.inked && falta));  // guardado el toque, el sello lo pone el arranque
    if (medias) CHECK(guardado(12) && !tripPend);
    CHECK(toca());
    CHECK(tripStampSay == T(falta ? S_STAMP_NEW : S_STAMP_HAD));
    enciende();
    CHECK(sello(12) && trip.inked && sello(7) && sello(300));
  }
  CHECK(cortes >= 8);   // cambiar un bloque son 4 escrituras: el estado y el libro
  CHECK(aMedias >= 2);  // guardado el toque y no el sello: si no pasa, esto no prueba nada
}

// y si no se enciende hasta otro dia, pasadas las 7: el sello se guarda antes de cambiar de sitio
TEST(tripui, un_corte_al_poner_el_sello_y_se_enciende_otro_dia) {
  for (uint8_t mode : { TRIP_AWAY, TRIP_BACK }) {
    int aMedias = 0;
    bool cortado = true;
    for (int corte = 1; cortado; corte++)
      for (int otro = 0; otro <= 14; otro++) {  // y otro corte en ese arranque
        empieza(mode, 12);
        cortado = false;
        mockNvsCutAt(corte);
        try { toca(); } catch (MockCut &) { cortado = true; }
        mockNvsCutAt(0);
        blobRepair();
        const bool puesto = tocado();
        aMedias += puesto && !guardado(12);
        pet.lastSeenEpoch += 20 * 3600;  // las 8
        try { enciende(otro); } catch (MockCut &) {}
        enciende();
        CHECK(mode == TRIP_BACK ? trip.mode == TRIP_HOME : trip.mode == TRIP_AWAY && trip.place != 12);
        CHECK(sello(12) == puesto && guardado(12) == puesto && sello(7) && sello(300));
      }
    CHECK(aMedias >= 2 * 15);
  }
}

TEST(tripui, otro_toque_el_mismo_dia_no_escribe) {
  empieza(TRIP_AWAY, 12);
  toca();
  mockNvsCutAt(0);
  toca();
  CHECK_EQ(mockNvsWrites(), 0);
}

TEST(tripui, si_no_cabe_se_guarda_cuando_haya_sitio) {
  // 0: no cabe nada; 1: cabe el estado y no el libro; 2: no se abre
  for (int caso = 0; caso < 3; caso++) {
    empieza(TRIP_AWAY, 12);
    const Bytes libro = lee("tripbook"), dos = lee("tripbook2");
    if (caso == 2) mockNvsFailOnce("tamapoke");
    else mockNvsCap(mockNvsUsed() + (caso ? 3 : 0));
    CHECK(toca() && sello(12) && tripPend);
    CHECK(caso == 2 || mockNvsRefused() > 0);
    CHECK(lee("tripbook") == libro);
    if (caso < 2) {
      vuelta(30);
      CHECK(lee("tripbook") == libro && tripPend);  // sigue sin caber
      tripSave(false);  // con el estado solo no se da el libro por guardado
      CHECK(tripPend);
    }
    mockNvsCap(0);
    vuelta(30);
    CHECK(!tripPend && lee("tripbook2") == dos);
    mockNvsCutAt(0);
    vuelta(30);
    CHECK_EQ(mockNvsWrites(), 0);  // y ya no insiste
    enciende();
    CHECK(sello(12) && trip.inked && sello(7) && sello(300));
  }
}

static bool intenta() {  // en esta vuelta se intenta guardar (y no cabe)?
  const int van = mockNvsRefused();
  tripSight = SCN_NONE;  // sin escenas a medias, que tambien guardan
  vuelta(30);
  return mockNvsRefused() > van;
}
static int seguidos() {  // cuantas vueltas seguidas lo intenta (50: no para)
  int n = 0;
  while (n < 50 && intenta()) n++;
  return n;
}

TEST(tripui, si_sigue_sin_caber_se_intenta_cada_vez_menos) {
  empieza(TRIP_AWAY, 12);
  mockNvsCap(mockNvsUsed());
  CHECK(toca() && tripPend);
  CHECK_EQ(seguidos(), 5);
  for (int k = 0; k < 3; k++) {  // y luego cada 10 minutos, 20 vueltas (la primera que no, ya la ha dado seguidos)
    for (int i = k ? 1 : 2; i < 20; i++) CHECK(!intenta());
    CHECK(intenta());
  }
  // lo que no es un viaje ni un sello se guarda al momento, pero la cuenta sigue
  const int van = mockNvsRefused();
  tripAsk = TA_CARD;
  tripAskTap(0, 0);
  CHECK(mockNvsRefused() > van && tripPend && !intenta());
  // guardado de verdad, empieza otra vez
  mockNvsCap(0);
  for (int i = 0; i < 20 && tripPend; i++) vuelta(30);
  CHECK(!tripPend && sello(12));
  mockNvsCap(mockNvsUsed());
  trip.card ^= 1;
  tripPut(false);
  CHECK(tripPend);
  CHECK_EQ(seguidos(), 5);
  limpia();
}

TEST(tripui, un_viaje_o_un_sello_empieza_la_cuenta_otra_vez) {
  enum { SELLO, OTRO_TOQUE, A_CASA, SIGUE, LLEGA, EN_CASA, SALE, CUANTOS };
  for (int que = 0; que < CUANTOS; que++) {
    empieza(que == SIGUE || que == EN_CASA ? TRIP_BACK : que == SALE ? TRIP_HOME : TRIP_AWAY, que == SALE ? TRAVEL_HOME : 12);
    mockNvsCap(mockNvsUsed());
    trip.card ^= 1;  // algo que guardar
    tripPut(false);
    CHECK(tripPend);
    CHECK_EQ(seguidos(), 5);
    CHECK(!intenta() && !intenta());
    const int van = mockNvsRefused();
    tripAsk = TA_NONE;
    switch (que) {
      case SELLO: CHECK(toca() && trip.inked); break;
      case OTRO_TOQUE: trip.inked = 1; CHECK(toca() && sello(12)); break;  // guardado el toque y no el sello
      case A_CASA: tripAsk = TA_HOME; tripAskTap(100, 270); CHECK_EQ(trip.mode, (uint8_t)TRIP_BACK); break;
      case SIGUE: tripAsk = TA_BACK; tripAskTap(250, 270); CHECK_EQ(trip.mode, (uint8_t)TRIP_AWAY); break;
      case LLEGA: vuelta(86400); CHECK(trip.mode == TRIP_AWAY && trip.place != 12); break;
      case EN_CASA: vuelta(86400); CHECK_EQ(trip.mode, (uint8_t)TRIP_HOME); break;
      case SALE: tripDepart(); CHECK_EQ(trip.mode, (uint8_t)TRIP_AWAY); break;
    }
    CHECK(mockNvsRefused() > van && tripPend);
    CHECK_EQ(seguidos(), 5);
  }
  limpia();
}

// ---------- los reintentos van con millis() ----------
static int pasa(int n, uint32_t ms, uint32_t reloj) {  // n vueltas: en cuantas intenta guardar, y no cabe
  int veces = 0;
  while (n--) {
    const int van = mockNvsRefused();
    tripSight = SCN_NONE;
    mockAdvanceMillis(ms);
    pet.lastSeenEpoch += reloj;
    tripTick(millis());
    veces += mockNvsRefused() > van;
  }
  return veces;
}

TEST(tripui, con_el_reloj_parado_tambien_se_reintenta) {
  for (uint32_t reloj : { 0, 1 }) {  // parado, o de segundo en segundo: da igual
    empieza(TRIP_AWAY, 12);
    mockNvsCap(mockNvsUsed());
    CHECK(toca() && tripPend);
    for (int k = 0; k < 5; k++) {
      CHECK_EQ(pasa(29, 1000, reloj), 0);
      CHECK_EQ(pasa(1, 1000, reloj), 1);
    }
    for (int k = 0; k < 3; k++) {
      CHECK_EQ(pasa(599, 1000, reloj), 0);
      CHECK_EQ(pasa(1, 1000, reloj), 1);
    }
    mockNvsCap(0);
    pasa(599, 1000, reloj);
    CHECK(tripPend && !guardado(12));
    pasa(1, 1000, reloj);
    CHECK(!tripPend && guardado(12) && guardado(7) && guardado(300));
  }
  limpia();
}

TEST(tripui, poner_en_hora_no_lo_repite_seguido) {
  empieza(TRIP_AWAY, 12);
  mockNvsCap(mockNvsUsed());
  CHECK(toca() && tripPend);
  CHECK_EQ(pasa(100, 10, 60), 0);  // en un segundo el reloj cambia 100 veces
  CHECK_EQ(pasa(28, 1000, 60), 0);
  CHECK_EQ(pasa(1, 1000, 60), 1);
  CHECK_EQ(pasa(100, 10, 60), 0);
  limpia();
}

// ---------- con la tarea de red guardando el correo ----------
static int correos = 0;
static void correo() {  // la cola de salida cambia y se guarda, si el cerrojo esta libre
  if (gMockTaken) return;
  static uint32_t id = 0;
  correos++;
  if (mailOutHas(id)) mailOutCancel(id);
  else mailSend(5, MailMsg(), &id);
}

TEST(tripui, cien_veces_con_la_nvs_casi_llena_y_el_correo_a_la_vez) {
  empieza(TRIP_AWAY, 12);
  mockSetMillis(100000);
  mailBegin();
  correo();
  Preferences m, p;
  m.begin("mail", true);
  CHECK_EQ(m.getBytesLength("out"), (size_t)512);  // con lo suyo, 18 entradas
  // el peor caso del plan: 451, con el viaje entero
  const Bytes resto((451 - 2 - mockNvsUsed()) * 32, 0xA5);
  p.begin("tamapoke");
  p.putBytes("resto", resto.data(), resto.size());
  CHECK_EQ(mockNvsUsed(), 451);
  mockNvsCap(469);
  std::mt19937 g(3);
  correos = 0;
  mockNvsOther(correo);
  for (int k = 0; k < 100; k++) {
    const int16_t i = g() % travelPlaces();
    trip.place = i;
    trip.day++;
    if (k % 25 == 24) memset(tripBook.lap, 0, sizeof tripBook.lap);
    for (int j : { (int)i, (int)(g() % TRAVEL_MAX) }) marca(tripBook.been, j), marca(tripBook.stamp, j), marca(tripBook.lap, j);
    tripSave(true);
    correo();
    CHECK(!tripPend && !gMockTaken);
    TravelState s;
    TravelBook b;
    tripFetch(s, b);
    CHECK(!memcmp(&s, &trip, sizeof s) && !memcmp(&b, &tripBook, sizeof b));
    CHECK_EQ(mockNvsUsed(), 451);
  }
  mockNvsOther(nullptr);
  CHECK(correos >= 100);
  CHECK_EQ(mockNvsRefused(), 0);
  CHECK_EQ(mockNvsPeak(), 469);  // la copia del correo; con la del libro, 463. Las dos a la vez, 481
  limpia();
}

// ---------- lo que no se pudo leer ----------
// aqui la tabla es la corta: el 300 queda fuera. test_tripbook2.cpp arranca con la de 1104: modo, sitio y sellos
std::vector<int> arrancaConLaTablaLarga();

TEST(tripui, sin_la_tabla_de_sitios_volver_a_casa_se_guarda) {
  for (int fin = 0; fin < 3; fin++) {  // se apaga volviendo; ya en casa; o se arrepiente y sigue alli
    empieza(TRIP_AWAY, 300);
    const Bytes uno = lee("tripbook"), dos = lee("tripbook2");
    CHECK(!travelKnown(trip) && trip.mode == TRIP_AWAY && tripPlace() < 0);
    CHECK(tripButtonTap(380, 352));
    tripAskTap(100, 270);  // a casa
    CHECK_EQ(trip.mode, (uint8_t)TRIP_BACK);
    enciende();
    CHECK(trip.mode == TRIP_BACK && trip.place == 300);
    if (fin == 1) {
      vuelta(86400);
      CHECK_EQ(trip.mode, (uint8_t)TRIP_HOME);
      enciende();
    } else if (fin == 2) {
      CHECK(tripButtonTap(380, 352));
      tripAskTap(250, 270);
      enciende();
    }
    const uint8_t modo = fin == 0 ? TRIP_BACK : fin == 1 ? TRIP_HOME : TRIP_AWAY;
    CHECK(trip.mode == modo && trip.place == 300 && !tripPend);
    CHECK(lee("tripbook") == uno && lee("tripbook2") == dos);
    const std::vector<int> debe = { modo, 300, 7, 300 };
    CHECK(arrancaConLaTablaLarga() == debe);
  }
}

TEST(tripui, un_bloque_que_no_se_pudo_leer_no_se_pisa) {
  static const char *const K[] = { "trip", "tripbook", "tripbook2" };
  for (const char *que : { "trip", "tripbook", "tripbook2", "tamapoke" }) {  // el ultimo: no se abre
    empieza(TRIP_AWAY, 12);
    Bytes antes[3];
    for (int i = 0; i < 3; i++) antes[i] = lee(K[i]);
    mockNvsFail(que, 1000);  // y sigue sin leerse
    tripBegin();
    vuelta(30);
    if (trip.mode == TRIP_HOME) tripDepart();
    const bool nada = !strcmp(que, "trip") || !strcmp(que, "tamapoke");  // no se leyo el estado: ni sale
    CHECK(toca() == !nada && (trip.mode == TRIP_HOME) == nada);
    CHECK(sello(12) == !strcmp(que, "tripbook2"));  // con su trozo leido, el sello si
    for (int i : { 20, 700 }) marca(tripBook.been, i), marca(tripBook.stamp, i);
    tripSave(true);
    vuelta(86400);
    CHECK(tripPend);
    mockNvsFailOnce(nullptr);
    for (int i = 0; i < 3; i++) {
      const bool malo = !strcmp(que, K[i]) || !strcmp(que, "tamapoke");
      CHECK((lee(K[i]) == antes[i]) == malo);  // los otros se guardan
    }
    enciende();
    CHECK(sello(7) && sello(300) && !tripPend);
  }
}

// un corte al guardar y, al encender, un bloque o su copia que no se lee (una vez, o ninguna hasta apagar): se toca el
// sello, se apaga y se enciende otra vez. Ni un sello menos
TEST(tripui, un_corte_y_un_fallo_al_leer_no_pierden_ningun_sello) {
  static const char *const K[] = { "trip", "tripbook", "tripbook2" };
  for (int k = 0; k < 3; k++)
    for (int copia = 0; copia < 2; copia++)
      for (int largo = 0; largo < 2; largo++)  // falla al preguntar cuanto ocupa
        for (int veces : { 1, 1000 }) {
          const std::string clave = std::string(copia ? "~" : "") + K[k];
          int solas = 0, fallos = 0;
          bool cortado = true;
          for (int corte = 1; cortado; corte++) {
            empieza(TRIP_AWAY, 12);
            marca(tripBook.been, 700);  // para que cambien los tres
            cortado = false;
            mockNvsCutAt(corte);
            try { toca(); } catch (MockCut &) { cortado = true; }
            mockNvsCutAt(0);
            solas += lee(K[k]).empty() && !lee(clave.c_str()).empty();
            mockNvsFail(clave.c_str(), veces, largo);
            enciende();
            fallos += mockNvsFails() > 0;
            if (trip.mode == TRIP_HOME) tripDepart();
            toca();
            tripSave(true);
            mockNvsFailOnce(nullptr);
            enciende();
            CHECK(trip.mode == TRIP_AWAY && trip.place == 12);
            CHECK(sello(7) && sello(300) && (veces > 1 || (trip.inked && sello(12))));
            CHECK(guardado(7) && guardado(300) && lee(("~" + std::string(K[k])).c_str()).empty());
          }
          CHECK(fallos >= 1);
          if (copia) CHECK(solas >= 1);  // si no quedaba solo la copia, esto no prueba nada
        }
  limpia();
}

TEST(tripui, si_el_libro_no_se_lee_no_se_pone_el_sello_y_se_dice) {
  for (int largo = 0; largo < 2; largo++) {
    empieza(TRIP_AWAY, 12);
    mockNvsFail("tripbook", 1000, largo);
    enciende();
    const TravelState s0 = trip;
    mockNvsCutAt(0);
    dicho = nullptr;
    CHECK(toca());
    CHECK(dicho == T(S_LINK_FAIL) && !tripStampAt);
    CHECK(!sello(12) && !memcmp((void *)&trip, (void *)&s0, sizeof trip));
    CHECK_EQ(mockNvsWrites(), 0);
    mockNvsFailOnce(nullptr);  // ya se lee
    CHECK(toca() && tripStampSay == T(S_STAMP_NEW) && tripStampAt);
    CHECK(sello(12) && sello(7) && !tripPend);
    enciende();
    CHECK(trip.inked && sello(12) && sello(7) && sello(300));
  }
}

TEST(tripui, si_el_viaje_no_se_lee_no_sale_a_otro) {
  empieza(TRIP_AWAY, 12);
  mockNvsFail("trip", 1000);
  enciende();
  mockNvsCutAt(0);
  dicho = nullptr;
  tripDepart();
  CHECK(trip.mode == TRIP_HOME && dicho == T(S_LINK_FAIL));
  CHECK_EQ(mockNvsWrites(), 0);
  mockNvsFailOnce(nullptr);
  dicho = nullptr;
  tripDepart();  // ya se lee: sigue en el que estaba
  CHECK(trip.mode == TRIP_AWAY && trip.place == 12 && !dicho && !tripPend);
}

// cambia de sitio con el libro sin leer: se vuelve a leer cuando toca reintentar, no en cada vuelta, y se suman los dos
TEST(tripui, lo_que_no_se_leyo_se_suma_al_leerse) {
  empieza(TRIP_AWAY, 12);
  mockNvsFail("tripbook", 1000);
  enciende();
  vuelta(2 * 86400);
  const int16_t otro = trip.place;
  CHECK(trip.mode == TRIP_AWAY && otro != 12 && otro != 7 && tripPend);
  marca(tripBook.stamp, 20);
  int van = mockNvsFails();
  for (int k = 0; k < 5; k++) {
    pasa(29, 1000, 1);
    CHECK_EQ(mockNvsFails(), van);
    pasa(1, 1000, 1);
    CHECK_EQ(mockNvsFails(), ++van);
  }
  pasa(599, 1000, 1);
  CHECK_EQ(mockNvsFails(), van);
  mockNvsFailOnce(nullptr);
  pasa(1, 1000, 1);
  CHECK(!tripPend);
  for (int vez = 0; vez < 2; vez++) {
    CHECK(sello(7) && sello(20) && sello(300));
    for (int i : { 7, 12, (int)otro }) CHECK(travelBit(tripBook.been, i) && travelBit(tripBook.lap, i));
    enciende();
  }
}

// en cuanto se lee otra vez, se guarda y no queda nada pendiente
TEST(tripui, lo_que_no_se_pudo_leer_no_queda_pendiente) {
  for (const char *que : { "trip", "tripbook", "tripbook2", "tamapoke" }) {  // el ultimo: no se abre
    const bool nada = !strcmp(que, "tamapoke");
    empieza(TRIP_AWAY, 12);
    mockNvsFailOnce(que);
    tripBegin();
    vuelta(30);
    if (trip.mode == TRIP_HOME) tripDepart();
    CHECK(toca());
    marca(tripBook.been, 700);
    marca(tripBook.stamp, 700);
    tripSave(true);
    CHECK(!tripPend);
    if (nada) {  // y si ahora no se abre, se repite: ya estaba todo leido
      mockNvsFailOnce(que);
      tripSave(true);
      CHECK(tripPend);
    }
    trip.card ^= 1;
    for (int i : { 20, 701 }) marca(tripBook.been, i), marca(tripBook.stamp, i);
    mockNvsCap(mockNvsUsed());
    tripSave(true);
    CHECK(tripPend);  // no han cabido
    mockNvsCap(0);
    vuelta(30);
    CHECK(!tripPend);
  }
  limpia();
}

// ---------- con mas sitios que la placa (tripdata.h), y mapas que no salen ----------
struct TablaLarga {  // 201 sitios. Al acabar, los de la placa y todos los mapas bien
  std::vector<TravelPlace> v;
  std::vector<std::string> id;
  TablaLarga() {
    int n;
    const TravelPlace *p = travelBoard(n);
    v.assign(p, p + n);
    for (int i = n; i < 201; i++) id.push_back("nuevo_" + std::string(1, 'a' + i % 26) + (char)('a' + i / 26));
    for (int i = n; i < 201; i++) {
      v.push_back(p[i % n]);
      v.back().id = id[i - n].c_str();
    }
    travelUse(v.data(), 201);
  }
  ~TablaLarga() {
    corta();
    carga = PLG_OK;
    unaVez = false;
    rotos.clear();
    limpia();
  }
  static void corta() { travelUse(nullptr, 0); }
  static void sale(PlaceGet r, bool una = false) { carga = r, unaVez = una, cargados.clear(), rotos.clear(); }
};
static void dibuja() {  // lo que se pinta en cada vuelta, y lo que se pregunta del viaje
  static uint16_t px[PLACE_CELLS];
  const uint32_t ahora = millis();
  tripWeather();
  tripSeasons();
  if (tripView()) tripCompose(px, 0);
  drawTripBack(ahora);
  drawTripStamp(ahora);
  drawTripButton();
  drawTripAsk();
  tripEggAt();
  tripHabit(HB_NAP);
  tripToday();
  tripWx();
  tripInfo();
}

TEST(tripui, si_a_las_7_no_se_lee_el_mapa_se_queda_donde_esta) {
  for (PlaceGet r : { PLG_READ, PLG_MEM }) {
    TablaLarga larga;
    empieza(TRIP_AWAY, 150);
    CHECK(tripPlace() == 150 && tripOn());
    const Bytes uno = lee("tripbook"), dos = lee("tripbook2");
    const TravelState s0 = trip;
    const TravelBook b0 = tripBook;
    TablaLarga::sale(r);
    vuelta(86400);
    CHECK_EQ((int)cargados.size(), 1);  // no se prueba con otro
    for (int k = 0; k < 3; k++) {
      CHECK(cargados[k] != 150 && rotos.empty());
      CHECK(tripPlace() == 150 && pantalla::placeMap == &mapa && trip.mode == TRIP_AWAY && trip.place == 150);
      CHECK(trip.day == s0.day && trip.last == s0.last && !memcmp(&tripBook, &b0, sizeof b0));
      CHECK(lee("tripbook") == uno && lee("tripbook2") == dos && !tripPend);
      dibuja();
      const int van = cargados.size();
      mockAdvanceMillis(1000);
      tripTick(millis());  // en la misma media hora no insiste
      CHECK_EQ((int)cargados.size(), van);
      vuelta(30);  // cada 30 s, uno
      CHECK_EQ((int)cargados.size(), van + 1);
    }
    // mientras, el sello se pone y se guarda
    CHECK(toca() && sello(150) && guardado(150));
    enciende();
    CHECK(sello(150) && sello(7) && sello(300) && trip.place == 150);
    TablaLarga::sale(PLG_OK);
    vuelta(30);
    CHECK(trip.place != 150 && tripPlace() == trip.place && travelBit(tripBook.been, trip.place) && sello(150));
  }
}

// ya de viaje, el mapa del sitio no se lee al encender: en casa, y otra vez a los 30 s
TEST(tripui, si_no_se_lee_el_mapa_de_donde_esta_se_espera) {
  for (PlaceGet r : { PLG_READ, PLG_MEM }) {
    TablaLarga larga;
    empieza(TRIP_AWAY, 150);
    TablaLarga::sale(r);
    enciende();
    CHECK(cargados == std::vector<int>{ 150 } && !tripOn() && tripPlace() < 0 && trip.place == 150 && rotos.empty());
    dibuja();
    pasa(29, 1000, 0);
    CHECK_EQ((int)cargados.size(), 1);
    pasa(1, 1000, 0);
    CHECK_EQ((int)cargados.size(), 2);
    TablaLarga::sale(PLG_OK);
    pasa(30, 1000, 0);
    CHECK(tripPlace() == 150 && cargados.size() == 1);
  }
}

TEST(tripui, un_mapa_roto_y_se_va_a_otro) {
  for (bool enCasa : { false, true }) {
    TablaLarga larga;
    empieza(enCasa ? TRIP_HOME : TRIP_AWAY, enCasa ? TRAVEL_HOME : 150);
    TablaLarga::sale(PLG_BAD, true);
    dicho = nullptr;
    if (enCasa) tripDepart();
    else vuelta(86400);
    CHECK(cargados.size() == 2 && cargados[0] != cargados[1]);
    CHECK(trip.mode == TRIP_AWAY && trip.place == cargados[1] && tripPlace() == trip.place && !dicho);
    CHECK(rotos[cargados[0]] && !travelBit(tripBook.been, cargados[0]) && travelBit(tripBook.been, cargados[1]));
    // y si lo estan todos, se acaba: cada uno se prueba una vez
    TablaLarga::sale(PLG_BAD);
    vuelta(86400);
    std::vector<int> v = cargados;
    std::sort(v.begin(), v.end());
    CHECK(v.size() >= 12 && std::unique(v.begin(), v.end()) == v.end());
    dibuja();
  }
}

TEST(tripui, si_al_salir_no_se_lee_el_mapa_no_se_sale) {
  for (PlaceGet r : { PLG_READ, PLG_MEM, PLG_BAD }) {
    TablaLarga larga;
    empieza(TRIP_HOME, TRAVEL_HOME);
    const Bytes uno = lee("tripbook"), estado = lee("trip");
    TablaLarga::sale(r);
    dicho = nullptr;
    tripDepart();
    CHECK(r == PLG_BAD ? cargados.size() >= 12 : cargados.size() == 1);  // solo esta abierta la primera region
    CHECK(trip.mode == TRIP_HOME && !tripOn() && dicho == T(r == PLG_BAD ? S_TRIP_OLD_MAPS : S_TRIP_NO_MAPS));
    CHECK(lee("tripbook") == uno && lee("trip") == estado);
    TablaLarga::sale(PLG_OK);
    tripDepart();
    CHECK(trip.mode == TRIP_AWAY && tripPlace() == trip.place);
  }
}

// la tabla nueva es mas corta y no trae el sitio donde esta: en pantalla, en casa. Lo guardado no cambia
TEST(tripui, si_la_tabla_encoge_estando_fuera_no_revienta) {
  for (int fin = 0; fin < 3; fin++) {  // se queda fuera; se vuelve a casa; ya estaba volviendo
    TablaLarga larga;
    empieza(fin == 2 ? TRIP_BACK : TRIP_AWAY, 150);
    const Bytes uno = lee("tripbook"), dos = lee("tripbook2");
    tripShow(160);  // con la consola, la imagen de otro
    vuelta(30);
    CHECK(tripMap() == 160);
    tripShow(-1);
    vuelta(30);
    CHECK(tripPlace() == 150);
    tripAsk = TA_CARD;
    tripStampAt = millis();
    tripSight = SCN_BIRDS;
    TablaLarga::corta();  // y aun no se ha soltado el mapa
    CHECK(!tripOn() && !tripView() && !tripAway() && !tripIndoor() && tripPlace() < 0 && tripMap() < 0 && tripToday() < 0);
    dibuja();
    CHECK(tripAsk == TA_NONE && !toca() && tripEggAt().place == TRAVEL_HOME);
    TablaLarga::sale(PLG_READ);
    tripShow(5);  // y el otro no se lee: tampoco se busca el nombre del de antes
    CHECK(tripNow == 150 && tripMap() < 0);
    tripShow(-1);
    TablaLarga::sale(PLG_OK);
    vuelta(30);
    CHECK(!pantalla::placeMap && tripNow == TRAVEL_HOME && cargados.empty());
    dibuja();
    tripShow(150);
    CHECK_EQ(tripTest, (int16_t)TRAVEL_HOME);
    if (fin == 0) {
      const Bytes estado = lee("trip");
      for (int d = 0; d < 3; d++) vuelta(86400);
      CHECK(lee("trip") == estado);
      enciende();
      CHECK(trip.mode == TRIP_AWAY && trip.place == 150);
    } else if (fin == 1) {
      CHECK(tripButtonTap(380, 352));
      dibuja();
      tripAskTap(100, 270);
      enciende();
      CHECK(trip.mode == TRIP_BACK && trip.place == 150);
    }
    if (fin) {
      vuelta(86400);
      CHECK_EQ(trip.mode, (uint8_t)TRIP_HOME);
      enciende();
      CHECK_EQ(trip.mode, (uint8_t)TRIP_HOME);
    }
    CHECK(lee("tripbook") == uno && lee("tripbook2") == dos);
    travelUse(larga.v.data(), 201);  // otra vez la larga: sigue el viaje, y han pasado dias
    vuelta(30);
    if (fin) CHECK(trip.mode == TRIP_HOME && tripPlace() < 0);
    else CHECK(trip.mode == TRIP_AWAY && tripPlace() >= 0 && tripPlace() == trip.place && sello(7) && sello(300));
  }
}
