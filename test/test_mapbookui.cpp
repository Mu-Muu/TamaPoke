// mapbook_ui.ino y text.ino de verdad, con la pantalla de mentira: las paginas del mapa de viajes con los sitios de la
// tarjeta (mas zonas y mas postales que en la placa), y con que letras sale cada nombre
#include "framework.h"
#include "trip_fixture.h"
#include "../audio.h"
#include "../cyrfont.h"
#include "../i18n.h"
#include "../mapbook.h"
#include "../pet.h"
#include "../places.h"
#include "../regions.h"
#include "../sdmon.h"
#include "../travel.h"
#include "../tripdata.h"
#include "../weather.h"
#include "../zhfont.h"
#include <SD_MMC.h>
#include <set>

namespace libro {
// ---------- lo que usan de las otras pestañas ----------
enum { CX = 233, CY = 233 };
enum : uint16_t { UI_INK = 1, UI_WHITE, UI_TRACK, UI_HINT, UI_BAR_BAD, UI_BG_DAY, RGB565_BLACK };
#define C565(r, g, b) (uint16_t)((((r) & 0xF8) << 8) | (((g) & 0xFC) << 3) | ((b) >> 3))
struct Letrero { Raw s; const uint8_t *font; int size; };
struct Papel {  // apunta lo que se pinta
  std::vector<Letrero> dice;
  std::set<int> tierra;  // los colores de la isla
  int nubes = 0, puntos = 0, volcados = 0, x = 0, y = 0, size = 1;
  const uint8_t *font = nullptr;
  void fillScreen(int) { dice.clear(), tierra.clear(), nubes = puntos = 0; }
  void fillCircle(int, int, int r, int) { nubes += r == 28, puntos += r == 3 || r == 5; }
  void drawCircle(int, int, int, int) {}
  void fillRect(int, int, int, int, int) {}
  void fillRoundRect(int, int, int, int, int, int) {}
  void drawRoundRect(int, int, int, int, int, int) {}
  void drawFastVLine(int, int, int, int) {}
  void drawFastHLine(int, int, int, int) {}
  void drawLine(int, int, int, int, int) {}
  void fillTriangle(int ax, int ay, int, int, int, int, int c) {
    if (ax == MAPBOOK_CX && ay == MAPBOOK_CY) tierra.insert(c);
  }
  void setTextColor(int) {}
  void flush() { volcados++; }
  void setTextSize(int n) { size = n; }
  void setNarrow(int, bool = true) {}
  void setFont(const uint8_t *f = nullptr) { font = f; }
  void setUTF8Print(bool) {}
  void setCursor(int a, int b) { x = a, y = b; }
  int getCursorX() { return x; }
  int getCursorY() { return y; }
  void print(char) {}
  void print(const char *s) { dice.push_back({ s, font, size }); }
  void getTextBounds(const char *s, int, int, int16_t *x1, int16_t *y1, uint16_t *w, uint16_t *h) {
    *x1 = 0;
    *y1 = -10;
    *w = strlen(s) * 5 * size;
    *h = 12 * size;
  }
};
static Papel papel, *gfx = &papel;
struct Compa : Pet {
  uint8_t regiones = REGION_COUNT;
  uint8_t unlockedRegions() const { return regiones; }
};
static Compa pet;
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
uint32_t sdEpoch, toastUntil;
const char *toastMsg = nullptr;
static bool audioEnabled() { return true; }
static uint8_t audioVolume() { return 0; }
static bool timeLeft(uint32_t t) { return (int32_t)(t - millis()) > 0; }
static const char *dicho = nullptr;
static void toast(const char *s) { dicho = s; }
static void drawToast() {}
static void tapGuard(uint32_t) {}
static void stampMark(int, int, uint8_t) {}
static uint16_t patio[4];
static bool hayPatio = false;
static bool yardHasBuf() { return hayPatio; }
static uint16_t *yardShareBuf() { hayPatio = true; return patio; }
static void yardFreeBuf() { hayPatio = false; }
static int fotos = 0;
static void yardBlit2x(const uint16_t *) { papel.fillScreen(0); fotos++; }

static TravelBook viajes;
static int16_t hoyEn = TRAVEL_HOME;
static const TravelBook &tripBookRef() { return viajes; }
static int16_t tripToday() { return hoyEn; }
static bool tripOn() { return false; }
static int16_t tripMap() { return TRAVEL_HOME; }
static int perdidas = 0, repintar = 0;
static void tripLost() { perdidas++; }
static void tripRepaint() { repintar++; }
static uint32_t tripFilesKey() { return 0; }
static bool restActive() { return false; }
static bool restUiOpen() { return false; }
static uint32_t restScreenKey() { return 0; }
#include "../playtimer.h"
static bool tripHas(int16_t) { return true; }
static PlaceGet carga = PLG_BAD;  // como sale cargar un mapa
// siempre aparte (out): el mapa de viaje no se toca
static PlaceGet deMentira(int16_t, PlaceMap **out) {
  if (carga == PLG_OK) *out = (PlaceMap *)ps_malloc(sizeof(PlaceMap));
  return carga;
}
static int montados = 0;
static void monta(uint8_t, uint16_t *, const PlaceMap *p = nullptr) { montados += p != nullptr; }

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
void setSize(uint8_t n);  // el prototipo que pone Arduino
#include "../text.ino"
static void printOutlined(const char *s, int, int, uint16_t, uint16_t, int) { printT(s); }
#define tripMapLoad deMentira  // con su nombre, por PlaceMap, encontraria tambien los de verdad
#define placeBase monta
#include "../mapbook_ui.ino"
#undef tripMapLoad
#undef placeBase
#pragma GCC diagnostic pop

static const Letrero *letrero(const Raw &s) {
  for (const Letrero &l : papel.dice)
    if (l.s == s) return &l;
  return nullptr;
}
static void pinta() {
  mapbookDirty = true;
  renderMapbook();
}
}  // namespace libro
using namespace libro;

struct ConTabla {  // esos sitios en la tarjeta; al acabar, todo como en los demas tests
  const Lang antes = gLang;
  ConTabla(const TripsSpec &t) {
    pon(t);
    viajes = TravelBook();
    pet.regiones = REGION_COUNT;
    carga = PLG_BAD;
    hoyEn = TRAVEL_HOME;
    idioma(LANG_ES);
    openMapbook();
  }
  ~ConTabla() {
    closeMapbook();
    idioma(antes);
    tripClose();
    mockSdReset();
    sdReady = false;
    ::tripReload(true, nullptr);
  }
  static void pon(const TripsSpec &t) {
    mockSdReset();
    sdReady = true;
    mockSdPut("/mons/trips.bin", makeTrips(t));
    CHECK_EQ((int)::tripReload(false, nullptr), (int)TF_OK);
    CHECK_EQ(travelPlaces(), t.places);
  }
  static void idioma(Lang l) {
    gLang = l;
    applyLangFont();
  }
};
static TripsSpec tabla(int places, int zones) {
  TripsSpec t;
  t.places = places;
  t.zones = zones;
  return t;
}

// 10c: una tarjeta de mas adelante, con 365 sitios y 10 zonas
TEST(mapbookui, diez_zonas_cada_una_con_su_color_y_su_titulo) {
  ConTabla ct(tabla(365, 10));
  for (int abiertas : { REGION_COUNT, 5 }) {
    pet.regiones = abiertas;
    openMapbook();
    std::set<int> colores;
    std::set<Raw> titulos;
    for (int z = 0; z < 10; z++) {
      if (z) mapbookSwipe(-1);
      CHECK(mapbookOpen && mapbookDirty);
      renderMapbook();
      const MapZone &m = *mapbookZone(z);
      const Raw titulo = z == 4 ? T(S_MAP_ZONE5) : T((StrId)(S_REGION_1 + m.region));
      CHECK_MSG(!papel.dice.empty() && papel.dice[0].s == titulo && !titulo.empty(), titulo);
      titulos.insert(titulo);
      CHECK_EQ((int)papel.tierra.size(), 1);
      const bool abierta = m.region < abiertas;
      CHECK_EQ(papel.nubes > 0, !abierta);
      CHECK_EQ(letrero(T(S_MAP_LOCKED)) != nullptr, !abierta);
      CHECK_EQ(papel.puntos, abierta ? (int)m.count : 0);
      char cuenta[40];
      snprintf(cuenta, sizeof cuenta, T(S_MAP_STAMPS_FMT), 0u, (unsigned)m.count);
      CHECK(letrero(cuenta));
      if (abierta) colores.insert(*papel.tierra.begin());
      else CHECK_EQ(*papel.tierra.begin(), (int)UI_TRACK);
      dicho = nullptr;
      mapbookTap(200, 200);  // sin haber ido a ninguno
      CHECK(dicho == T(abierta ? S_MAP_NO_CARDS : S_MAP_LOCKED));
    }
    CHECK_EQ((int)titulos.size(), 10);
    CHECK_EQ((int)colores.size(), abiertas == REGION_COUNT ? 10 : 6);
    mapbookSwipe(-1);  // no hay mas
    CHECK_EQ(mbZone, 9);
    for (int z = 0; z < 10; z++) mapbookSwipe(1);
    CHECK(!mapbookOpen);
  }
  hoyEn = 364;  // se abre por donde esta
  openMapbook();
  CHECK_EQ(mbZone, mapbookPageOfZone(travelPlace(364)->zone));
  // la tabla encoge con el mapa abierto: se cierra antes de cambiarla, y nada se sale
  mbZone = 9;
  mockSdPut("/mons/trips.bin", makeTrips(tabla(76, 6)));
  CHECK_EQ((int)::tripReload(false, closeMapbook), (int)TF_OK);
  CHECK(!mapbookOpen && travelPlaces() == 76);
  pinta();  // si aun se pintara una vez, vacia
  hoyEn = TRAVEL_HOME;
  openMapbook();
  pinta();
  CHECK(mbZone == 0 && papel.puntos == 12);
}

TEST(mapbookui, sin_tabla_en_la_tarjeta_las_seis_de_siempre) {
  static const int COLOR[6] = { C565(0xd4, 0xe8, 0xc4), C565(0xc8, 0xe4, 0xb4), C565(0xc0, 0xe0, 0xc8), C565(0xe8, 0xd4, 0xb4), C565(0xdc, 0xec, 0xf8), C565(0xf0, 0xdc, 0xb0) };
  ConTabla ct(tabla(76, 6));
  for (bool tarjeta : { true, false }) {
    if (!tarjeta) {
      mockSdReset();
      CHECK_EQ((int)::tripReload(true, nullptr), (int)TF_OK);
    }
    openMapbook();
    for (int z = 0; z < 6; z++) {
      if (z) mapbookSwipe(-1);
      pinta();
      CHECK(papel.tierra == std::set<int>{ COLOR[z] } && papel.puntos == MAPBOOK_ZONE[z].count);
    }
    mapbookSwipe(-1);
    CHECK_EQ(mbZone, 5);
  }
}

// mas postales en una zona que sitios tiene la placa entera
TEST(mapbookui, todas_las_postales_de_una_zona_grande) {
  ConTabla ct(tabla(1104, 10));
  memset(viajes.been, 0xFF, sizeof viajes.been);
  int z = 0;
  for (int k = 0; k < 10; k++)
    if (mapbookZone(k)->count > mapbookZone(z)->count) z = k;
  const int n = mapbookZone(z)->count;
  CHECK(n > 103);
  mbZone = z;
  mapbookTap(200, 200);
  CHECK(mbStage == MB_CARD && mbCardN == n);
  std::set<int> vistas;
  for (int c = 0; c < n; c++) {
    if (c) mapbookSwipe(-1);
    carga = c % 4 == 0 ? PLG_OK : c % 4 == 1 ? PLG_BAD : c % 4 == 2 ? PLG_READ : PLG_MEM;
    const int van = fotos, montan = montados, pierden = perdidas, repintan = repintar;
    renderMapbook();
    CHECK(fotos - van == (carga == PLG_OK) && montados - montan == (carga == PLG_OK));
    CHECK(perdidas - pierden == (carga == PLG_READ) && repintar - repintan == 1);  // el bufer es el del patio
    char pg[16];
    snprintf(pg, sizeof pg, "%d/%d", c + 1, n);
    CHECK_MSG(letrero(pg) && letrero(travelPlace(mbCards[c])->en), pg);
    CHECK_EQ((int)travelPlace(mbCards[c])->zone, (int)mapbookZone(z)->zone);
    vistas.insert(mbCards[c]);
  }
  CHECK_EQ((int)vistas.size(), n);
  mapbookSwipe(-1);  // era la ultima
  CHECK_EQ(mbCard, n - 1);
  // con la tabla ya mas corta, una postal de un sitio que no existe: al mapa
  ConTabla::pon(tabla(76, 6));
  pinta();
  CHECK(mbStage == MB_MAP);
}

// los nombres de chino, japones y coreano, con las letras de la tarjeta; lo demas, con las de la placa
TEST(mapbookui, cada_nombre_con_sus_letras) {
  TripsSpec t;
  std::vector<Raw> ja(76), ko(76), ru(76), de(76);
  ja[0] = "一";            // esta en las dos fuentes de miniFont
  ko[0] = Raw("\xE4\xBF\xA3");  // la letra 69 (0x4FE3): solo en la de 16
  ru[0] = "Парусная";
  de[0] = "Stra\341e";
  t.names = { { LANG_JA, nameBlock(ja) }, { LANG_KO, nameBlock(ko) }, { LANG_RU, nameBlock(ru) }, { LANG_DE, nameBlock(de) } };
  ConTabla ct(t);
  viajes.been[0] = 3;  // el 0, con nombre en esos idiomas; el 1, solo en ingles y en chino
  for (int l = 0; l < LANG_COUNT; l++)
    for (PlaceGet foto : { PLG_OK, PLG_BAD }) {
      ConTabla::idioma((Lang)l);
      carga = foto;
      openMapbook();
      mapbookTap(200, 200);
      for (int c = 0; c < 2; c++) {
        if (c) mapbookSwipe(-1);
        pinta();
        const TripName n = tripName(c, (uint8_t)l);
        const bool cjk = LANG_IS_CJK(l), suyas = l == LANG_ZH || (!c && cjk);
        CHECK_EQ(n.f16 != nullptr, suyas);
        const Letrero *p = letrero(n.s), *pg = letrero(c ? "2/2" : "1/2");
        CHECK(p && pg);
        if (!p || !pg) continue;
        // el tamaño 3 pide unos 21 px: 12x2 mejor que 16, si la de 12 tiene todas las letras
        if (suyas) CHECK(p->font && p->font == (n.f12 ? n.f12 : n.f16) && p->size == (n.f12 ? 2 : 1));
        if (suyas) CHECK_EQ((n.f12 != nullptr), (l == LANG_JA));  // en miniFont no estan las chinas
        if (!cjk) CHECK(p->font == (l == LANG_RU ? CYR_FONT : nullptr));
        if (cjk && !suyas) CHECK(p->font == CJK_FONT_ZH || p->font == CJK_FONT_ZH_S);
        if (cjk) CHECK(pg->font == CJK_FONT_ZH || pg->font == CJK_FONT_ZH_S);
      }
      CHECK(!gName16 && !gName12);  // y se dejan como estaban
      if (LANG_IS_CJK(l)) CHECK(papel.font == CJK_FONT_ZH || papel.font == CJK_FONT_ZH_S);
    }
}
