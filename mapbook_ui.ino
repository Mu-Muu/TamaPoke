// Mapa de viajes (mapbook.h las cuentas, mapbook_data.h contornos y puntos):
// pagina 1: isla de cada zona con puntos y sellos; pagina 2: postales de los sitios visitados.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)
#include "mapbook.h"
#include "places.h"

static const char *const SPR_ICON_MAPBOOK[16] = {  // 16x16 mapa plegado
  "................",
  ".....kkkkk......",
  "..kkkkbbbkkkkk..",
  ".kyyykbbbkbbbyk.",
  ".kyggkggbkbbgyk.",
  ".kyggkgggkgggyk.",
  ".kyygkgrrkgggyk.",
  ".kybgkgrrkggbyk.",
  ".kbbgkgggkggbyk.",
  ".kbbbkggbkbbbyk.",
  ".kbbbkbbbkbbbyk.",
  ".kyyykbbbkbbbyk.",
  ".kyYYkYYYkYYyyk.",
  "..kkkk...kkkkk..",
  ".....kkkkk......",
  "................",
};

const char *const *mapbookIcon() { return SPR_ICON_MAPBOOK; }

enum : uint8_t { MB_MAP = 0, MB_CARD };
static uint8_t mbStage = MB_MAP;
static int mbZone = 0;
static int16_t *mbCards = nullptr;  // los visitados de la zona: TRAVEL_MAX, en PSRAM, desde la primera vez
static int mbCardN = 0, mbCard = 0;
static int16_t mbLoaded = TRAVEL_HOME;
static bool mbHasArt = false;
static bool mbOwnBuf = false;  // true si reservo yardPx: al cerrar se libera

static const char *mapbookZoneTitle(int page) {
  const MapZone *z = mapbookZone(page);
  if (!z) return "";
  if (z->zone == 5) return T(S_MAP_ZONE5);
  return T((StrId)(S_REGION_1 + (z->region < REGION_COUNT ? z->region : 0)));
}

void openMapbook() {
  if (pet.ceremony) return;
  mapbookOpen = true;
  mbStage = MB_MAP;
  mbLoaded = TRAVEL_HOME;
  mbHasArt = false;
  mbOwnBuf = false;
  int16_t cur = tripToday();
  mbZone = cur >= 0 ? mapbookPageOfZone(travelPlace(cur)->zone) : 0;
  mapbookDirty = true;
}

static void closeMapbook() {
  mapbookOpen = false;
  mbStage = MB_MAP;
  mbLoaded = TRAVEL_HOME;
  mbHasArt = false;
  if (mbOwnBuf) {
    yardFreeBuf();
    mbOwnBuf = false;
  }
}

// ---------- pagina 1: mapa de la zona ----------

static uint16_t mapZoneLand(uint8_t zone) {
  static const uint16_t LAND[TRIP_ZONES_MAX] = {
    C565(0xd4, 0xe8, 0xc4),  // costa
    C565(0xc8, 0xe4, 0xb4),  // colinas
    C565(0xc0, 0xe0, 0xc8),  // valle
    C565(0xe8, 0xd4, 0xb4),  // montañas
    C565(0xdc, 0xec, 0xf8),  // nieve
    C565(0xf0, 0xdc, 0xb0),  // arena
    C565(0xa8, 0xd4, 0xb0),  // bosque de lluvia
    C565(0xdc, 0xd8, 0xf0),  // meseta de nubes
    C565(0xc4, 0xe8, 0xdc),  // islas
    C565(0xf4, 0xe8, 0xa8),  // llanura de luces
  };
  return zone >= 1 && zone <= TRIP_ZONES_MAX ? LAND[zone - 1] : LAND[0];
}

static void drawIsland(const MapZone &z, uint16_t fill, uint16_t edge) {
  const uint16_t agua = C565(0xb8, 0xd4, 0xe0);
  for (int i = 0; i < MAPBOOK_VERTS; i++) {
    const MapPoint &a = z.poly[i], &b = z.poly[(i + 1) % MAPBOOK_VERTS];
    gfx->fillTriangle(MAPBOOK_CX + 2, MAPBOOK_CY + 4, a.x + 2, a.y + 4, b.x + 2, b.y + 4, agua);
  }
  for (int i = 0; i < MAPBOOK_VERTS; i++) {
    const MapPoint &a = z.poly[i], &b = z.poly[(i + 1) % MAPBOOK_VERTS];
    gfx->fillTriangle(MAPBOOK_CX, MAPBOOK_CY, a.x, a.y, b.x, b.y, fill);
  }
  for (int i = 0; i < MAPBOOK_VERTS; i++) {
    const MapPoint &a = z.poly[i], &b = z.poly[(i + 1) % MAPBOOK_VERTS];
    gfx->drawLine(a.x, a.y, b.x, b.y, edge);
  }
}

static void drawLockCloud(int cx, int cy) {
  static const int8_t PUFF[4][3] = { { -44, 6, 22 }, { -16, -10, 28 }, { 20, -6, 26 }, { 46, 8, 20 } };
  for (int pass = 0; pass < 2; pass++) {
    uint16_t c = pass ? UI_WHITE : UI_INK;
    int pad = pass ? 0 : 2;
    for (auto &p : PUFF) gfx->fillCircle(cx + p[0], cy + p[1], p[2] + pad, c);
    gfx->fillRect(cx - 44 - pad, cy + 4 - pad, 90 + 2 * pad, 24 + 2 * pad, c);
  }
}

static void drawTodayFlag(int x, int y) {
  gfx->drawFastVLine(x, y - 16, 12, UI_INK);
  gfx->drawFastVLine(x + 1, y - 16, 12, UI_INK);
  gfx->fillTriangle(x + 2, y - 16, x + 13, y - 12, x + 2, y - 8, UI_BAR_BAD);
}

static void renderMapPage() {
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
  const MapZone *z = mapbookZone(mbZone);
  if (!z) { gfx->flush(); return; }
  bool open = mapbookZoneOpen(mbZone, pet.unlockedRegions());
  const char *title = mapbookZoneTitle(mbZone);
  int ts = textW(title, 3) <= 270 ? 3 : 2;
  gfx->setTextColor(open ? UI_INK : UI_HINT);
  setSize(ts);
  setCur(centerX(title, ts), ts == 3 ? 32 : 36);
  printT(title);
  MapZoneCounts c = mapbookZoneCounts(mbZone, tripBookRef());
  char cnt[40];
  snprintf(cnt, sizeof(cnt), T(S_MAP_STAMPS_FMT), (unsigned)c.stamped, (unsigned)c.total);
  setSize(2);
  setCur(centerX(cnt, 2), 66);
  printT(cnt);

  drawIsland(*z, open ? mapZoneLand(z->zone) : UI_TRACK, open ? UI_INK : UI_HINT);
  if (!open) {
    drawLockCloud(CX, 218);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(centerX(T(S_MAP_LOCKED), 2), 268);
    printT(T(S_MAP_LOCKED));
  } else {
    uint16_t n = 0;
    const MapDot *dots = mapbookDots(mbZone, n);
    const TravelBook &bk = tripBookRef();
    int16_t today = tripToday();
    int fx = -1, fy = -1;
    const uint16_t selloCol = C565(0xd8, 0x48, 0x38);
    for (uint16_t k = 0; k < n; k++) {
      int dx = dots[k].x, dy = dots[k].y;
      MapDotState st = mapbookDotState(dots[k].place, bk);
      if (st == MDOT_STAMPED) {
        gfx->fillCircle(dx, dy, 5, selloCol);
        gfx->drawCircle(dx, dy, 5, UI_INK);
      } else if (st == MDOT_BEEN) {
        gfx->fillCircle(dx, dy, 5, UI_WHITE);
        gfx->drawCircle(dx, dy, 5, UI_INK);
        gfx->drawCircle(dx, dy, 4, UI_INK);
      } else {
        gfx->fillCircle(dx, dy, 3, UI_HINT);
      }
      if (dots[k].place == today) { fx = dx; fy = dy; }
    }
    if (fx >= 0) drawTodayFlag(fx, fy);
  }
  gfx->setTextColor(UI_HINT);
  setSize(2);
  const char *pie = T(open ? S_MAP_HINT : S_GYMS_HINT);
  setCur(centerX(pie, 2), 396);
  printT(pie);
  drawToast();
  gfx->flush();
}

// ---------- pagina 2: postales ----------

static uint16_t *mbLoadCardArt(int16_t placeIdx) {
  if (mbLoaded == placeIdx) return mbHasArt ? yardShareBuf() : nullptr;
  mbLoaded = placeIdx;
  mbHasArt = false;
  if (!tripHas(placeIdx)) return nullptr;
  if (!yardHasBuf()) mbOwnBuf = true;
  uint16_t *px = yardShareBuf();
  if (!px) return nullptr;
  tripRepaint();
  uint8_t look = placeLook(false, false, PH_DAY, WX_CLEAR);
  if (tripOn() && tripMap() == placeIdx) {
    placeBase(look, px);
    mbHasArt = true;
    return px;
  }
  PlaceMap *m = nullptr;  // aparte: el del sitio actual no se toca
  const PlaceGet r = tripMapLoad(placeIdx, &m);
  if (r == PLG_OK) {
    placeBase(look, px, m);
    free(m);  // ya pintado, sobra
    mbHasArt = true;
    return px;
  }
  if (r == PLG_READ) tripLost();
  return nullptr;
}

static void renderPostcard() {
  if (mbCard < 0 || mbCard >= mbCardN) {
    mbStage = MB_MAP;
    renderMapPage();
    return;
  }
  int16_t placeIdx = mbCards[mbCard];
  const TravelPlace *p = travelPlace(placeIdx);
  if (!p) {
    mbStage = MB_MAP;
    renderMapPage();
    return;
  }
  const uint16_t *px = mbLoadCardArt(placeIdx);
  const TripName tn = tripName(placeIdx, gLang);
  const char *nm = tn.s;
  bool stamped = travelBit(tripBookRef().stamp, placeIdx);
  char pg[16];
  snprintf(pg, sizeof(pg), "%d/%d", mbCard + 1, mbCardN);

  if (px) {
    yardBlit2x(px);
    setSize(2);
    printOutlined(pg, centerX(pg, 2), 26, UI_WHITE, UI_INK, 2);
    nameFont(&tn);
    int ts = textW(nm, 3) <= 280 ? 3 : 2;
    int pw = min(max((int)textW(nm, ts) + 40, 200), 320);
    gfx->fillRoundRect(CX - pw / 2, 342, pw, 50, 14, UI_WHITE);
    gfx->drawRoundRect(CX - pw / 2, 342, pw, 50, 14, UI_INK);
    gfx->setTextColor(UI_INK);
    setSize(ts);
    setCur(centerX(nm, ts), ts == 3 ? 355 : 359);
    printT(nm);
    nameFont(nullptr);
    if (stamped) stampMark(350, 304, p->kind);
  } else {
    gfx->fillScreen(RGB565_BLACK);
    gfx->fillCircle(CX, CY, 231, UI_BG_DAY);
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(pg, 2), 52);
    printT(pg);
    gfx->fillRoundRect(74, 118, 318, 224, 16, UI_WHITE);
    gfx->drawRoundRect(74, 118, 318, 224, 16, UI_INK);
    gfx->drawFastHLine(104, 272, 258, UI_TRACK);
    gfx->drawFastHLine(104, 300, 200, UI_TRACK);
    nameFont(&tn);
    int ts = textW(nm, 3) <= 276 ? 3 : 2;
    gfx->setTextColor(UI_INK);
    setSize(ts);
    setCur(centerX(nm, ts), 204);
    printT(nm);
    nameFont(nullptr);
    if (stamped) stampMark(332, 174, p->kind);
    gfx->setTextColor(UI_HINT);
    setSize(2);
    setCur(centerX(T(S_SWIPE_R_BACK), 2), 392);
    printT(T(S_SWIPE_R_BACK));
  }
  drawToast();
  gfx->flush();
}

// ---------- pantalla, toques y deslizar ----------

void renderMapbook() {
  bool avisando = toastMsg && timeLeft(toastUntil);
  if (!mapbookDirty && !avisando) return;
  mapbookDirty = avisando;
  if (mbStage == MB_CARD) renderPostcard();
  else renderMapPage();
}

void mapbookTap(int16_t x, int16_t y) {
  (void)x;
  if (mbStage == MB_CARD) {
    if (y < 80) {  // cabecera: volver al mapa
      mbStage = MB_MAP;
      mapbookDirty = true;
      sfxPlay(SFX_TAP);
    }
    return;
  }
  if (!mapbookZoneOpen(mbZone, pet.unlockedRegions())) {
    toast(T(S_MAP_LOCKED));
    sfxPlay(SFX_DENY);
    return;
  }
  if (!mbCards) mbCards = (int16_t *)ps_malloc(TRAVEL_MAX * sizeof(*mbCards));
  mbCardN = mapbookPostcards(mbZone, tripBookRef(), mbCards, TRAVEL_MAX);
  if (!mbCardN) {
    toast(T(S_MAP_NO_CARDS));
    sfxPlay(SFX_TAP);
    return;
  }
  mbStage = MB_CARD;
  mbCard = 0;
  mbLoaded = TRAVEL_HOME;
  mbHasArt = false;
  mapbookDirty = true;
  sfxPlay(SFX_TAP);
  tapGuard(400);
}

void mapbookSwipe(int dir) {
  if (mbStage == MB_CARD) {
    int c = mbCard + (dir > 0 ? -1 : 1);
    if (c < 0) {
      mbStage = MB_MAP;
      mapbookDirty = true;
      return;
    }
    if (c < mbCardN) {
      mbCard = c;
      mapbookDirty = true;
    }
    return;
  }
  int z = mbZone + (dir > 0 ? -1 : 1);
  if (z < 0) {
    closeMapbook();
    return;
  }
  if (z < mapbookZones()) {
    mbZone = z;
    mapbookDirty = true;
  }
}
