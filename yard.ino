// El patio: la principal vista desde arriba (ajustes: 风景 / 院子). El mapa, los botones con su anillo, la
// hora y las monedas. El compañero, las visitas y los gestos son los de siempre (pet_anim, scene, touch).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

static uint16_t *yardPx = nullptr;  // el mapa ya montado y con su luz (PSRAM)
static uint32_t yardKey = 0xFFFFFFFF;
static uint8_t yardLight = PH_DAY, yardSeason = SEASON_SUMMER;
static bool yardGrey = false;  // nublado: algo mas apagado
static uint32_t yardInfoUntil = 0;
static bool yardLive = true;       // el agua que se mueve y la casa encendida (false: el patio quieto de antes)
static uint8_t yardWet[YARD_POND];  // del estanque, lo que se ve de agua (yardShore)

bool yardHasBuf() { return yardPx != nullptr; }
uint16_t *yardShareBuf() {  // comparte el bufer con otras pantallas (mapbook): al volver se repinta el patio
  if (!yardPx) yardPx = (uint16_t *)ps_malloc(YARD_N * YARD_N * 2);
  yardKey = 0xFFFFFFFF;
  return yardPx;
}
void yardFreeBuf() {
  free(yardPx);
  yardPx = nullptr;
  yardKey = 0xFFFFFFFF;
}

// el huevo y el hueco sin compañero siguen con el paisaje
// (con huevos puestos, siempre el patio: eggsHome; de viaje, siempre el mapa de alli)
bool yardOn() {
  if (!(yardView || eggsHome() || tripOn()) || !pmd.loaded || pet.isEgg() || pet.vacant) return false;
  if (!yardPx) yardPx = (uint16_t *)ps_malloc(YARD_N * YARD_N * 2);
  return yardPx;
}

// los botones grandes del compañero (evolucionar, despedida, escapada): en casa y sin un aviso, que lo tapaban. En
// el patio salen arriba (EVO_BTN_Y), y ahi van antes el correo, el saludo del invitado, el sello, los avisos
// y la pregunta que abren: quien iba a tocar la carta pulsaba "escapada"
bool ctaOn() {
  if (pet.questAway() || guestCompanionAbroad() || bannerOn()) return false;
  if (!yardOn()) return true;
  const uint32_t t = millis() - mv.t0;
  if (mv.on && (mv.phase < MV_STAY ? mv.phase == MV_OPEN || t < 60000 : mv.m.type == MT_VISIT && t < 8000)) return false;
  return !(millis() - gvSayAt < 300 || tripStampAt || timeLeft(toastUntil) || choiceKind || actionUntil || confirmUntil ||
           reportPending || eggsAsking() || tripAsking());
}
// si al mensajero no le hacen caso, salen abajo, sin tapar su carta
bool ctaHigh() { return yardOn() && !(mv.on && mv.phase == MV_WAIT); }

int petGround() { return yardOn() ? (int)beh.y : PET_GROUND; }
int visitorGround(int up) { return !yardOn() ? PET_GROUND - up : tripOn() ? 2 * placeMap->lane : YARD_LANE; }  // up: cuanto mas arriba en el paisaje
// en el patio, todos a 3x (asi se ve quien es grande y quien pequeño) salvo los enormes, que a 3x taparian la hora
uint8_t yardScale(const PmdMon &m) { return m.idleH <= 34 ? 3 : 2; }
uint8_t visitorScale(const PmdMon &m) { return yardOn() ? yardScale(m) : 3; }

// al tocar al compañero: su nombre, como esta, el tiempo y la bateria durante un rato
void yardInfo() { yardInfoUntil = millis() + 4000; }

// color de un pixel del dibujo con la estacion y la luz de ahora (warm 0-255: lo que le llega del farol)
static uint16_t yardColor(uint8_t v, bool ground, bool leaf, int warm) {
  const uint8_t *p = YARD_PAL[v & ~YARD_SNOW];
  int r = p[0], g = p[1], b = p[2];
  bool green = g > r && g > b;
  if (yardSeason == SEASON_WINTER && (v & YARD_SNOW)) { r = 242; g = 247; b = 252; }
  else if (yardSeason == SEASON_WINTER && ground) {
    if (green) { r = g + 30; b = g + 48; g += 36; }  // la hierba, nieve con las mismas sombras
    else { r = (r + 232) / 2; g = (g + 238) / 2; b = (b + 246) / 2; }
  } else if (yardSeason == SEASON_AUTUMN && leaf && green) { r = g * 5 / 4; b = g / 5; g = g * 5 / 8; }
  int r0 = r, g0 = g, b0 = b;
  bool nieve = yardSeason == SEASON_WINTER && ground;  // de noche, menos azul: es casi todo el mapa
  if (yardLight == PH_NIGHT) { r = r * (nieve ? 36 : 46) / 100 + 4; g = g * (nieve ? 42 : 50) / 100 + 6; b = b * (nieve ? 58 : 78) / 100 + 30; }
  else if (yardLight == PH_TWILIGHT) { r = r * 98 / 100 + 8; g = g * 84 / 100; b = b * 80 / 100; }
  if (yardGrey) { r = r * 80 / 100; g = g * 84 / 100; b = b * 90 / 100; }
  r += (r0 - r) * warm / 255;
  g += (g0 - g) * warm / 255;
  b += (b0 - b) * warm / 255;
  return C565(min(r, 255), min(g, 255), min(b, 255));
}

static int yardWarm(int x, int y) {
  if (yardLight != PH_NIGHT) return 0;
  int d = (x - 118) * (x - 118) + (y - 86) * (y - 86);
  return max(d <= 12 * 12 ? 140 : d <= 21 * 21 ? 90 : d <= 30 * 30 ? 50 : 0, yardLive ? yardDoorLight(x, y) : 0);
}

static bool yardHas(const YardItem &it) {
  if (tripOn()) return it.id == YP_TALLGRASS;  // de viaje solo queda la mata del premio
  return !((it.flags & YF_WINTER) && yardSeason != SEASON_WINTER) &&
         !((it.flags & YF_NOT_WINTER) && yardSeason == SEASON_WINTER) &&
         !((it.flags & YF_NIGHT) && yardLight != PH_NIGHT) && (!it.hol || it.hol == gHoliday);
}

// monta el mapa: solo cuando cambia la luz, la estacion, el cielo o la fiesta
static void yardCompose() {
  yardShore(yardWet);
  for (int y = 0; y < YARD_N; y++)
    for (int x = 0; x < YARD_N; x++)
      yardPx[y * YARD_N + x] = yardColor(YARD_GROUND[y * YARD_N + x], true, false, yardWarm(x, y));
  for (const YardItem &it : YARD_ITEMS) {
    if (!yardHas(it)) continue;
    if (it.flags & YF_SHADOW) {
      float rx = YARD_SPRITES[it.id].w * 0.46f;
      for (int y = it.base - 3; y <= it.base + 2; y++) {
        float k = (y - it.base + 0.5f) / 3.0f;
        int w = (int)(rx * sqrtf(1.0f - k * k));
        for (int x = max(it.x - w, 0); x <= it.x + w && x < YARD_N; x++) {
          uint16_t &p = yardPx[y * YARD_N + x];
          bool puerta = yardLive && yardLight == PH_NIGHT && yardDoorLight(x, y) > 0;  // donde da la luz de la casa, casi sin sombra
          p = lerp565(p, yardLight == PH_NIGHT ? C565(0x0c, 0x18, 0x30) : C565(0x30, 0x60, 0x40), 1, puerta ? 8 : 2);
        }
      }
    }
    if (it.id == YP_TALLGRASS) continue;  // se mueve: en cada fotograma
    const YardSprite &s = YARD_SPRITES[it.id];
    bool casa = yardLive && yardLight == PH_NIGHT && it.id == YP_HOUSE;
    yardEach(it, [&](int x, int y, uint8_t v) {
      uint16_t &p = yardPx[y * YARD_N + x];
      p = yardColor(v, false, it.flags & YF_LEAF, it.flags & YF_GLOW ? 220 : it.hol ? 90 : yardWarm(x, y));  // los de fiesta, que se vean de noche
      int c = x - it.x + s.w / 2, r = y - it.base + s.h;
      if (casa && yardWindow(c, r, v)) p = lerp565(C565(0xff, 0xd8, 0x80), C565(0xe0, 0x90, 0x40), max(r - 20, 0), 12);  // mas clara arriba
      if (it.id == YP_H_BOAT) yardWet[(y - YARD_POND_Y) * YARD_SPRITES[YP_POND].w + x - YARD_POND_X] = 0;  // la barca tapa el agua
    });
  }
}

// el agua, en el mapa ya montado: unos 290 pixeles del dibujo, y solo cuando toca paso
static void yardWaterTick(uint32_t now, bool ya) {
  static const uint8_t TONO[3][AGUA_TONOS][3] = {  // de dia, al atardecer y de noche (el 0 no se usa: es el del mapa)
    { {}, { 48, 120, 182 }, { 130, 200, 236 }, { 184, 228, 246 }, { 240, 250, 255 }, { 226, 240, 250 }, { 180, 216, 236 } },
    { {}, { 58, 104, 146 }, { 206, 148, 122 }, { 252, 190, 104 }, { 255, 234, 168 }, { 236, 206, 206 }, { 186, 180, 200 } },
    { {}, { 26, 64, 160 }, { 80, 124, 214 }, { 150, 178, 232 }, { 226, 238, 255 }, { 112, 130, 182 }, { 84, 110, 176 } },
  };
  static uint32_t paso = 0;
  if (now / YARD_HALF_MS == paso && !ya) return;
  paso = now / YARD_HALF_MS;
  uint16_t tono[AGUA_TONOS];
  tono[0] = yardColor(YARD_WATER, false, false, 0);
  for (int i = 1; i < AGUA_TONOS; i++) {
    const uint8_t *p = TONO[yardLight][i];
    tono[i] = lerp565(C565(p[0], p[1], p[2]), tono[0], yardGrey, 3);  // nublado, menos brillo
  }
  bool lluvia = gWxView.valid && (gWxView.kind == WX_RAIN || gWxView.kind == WX_STORM);
  const int w = YARD_SPRITES[YP_POND].w;
  for (int i = 0; i < YARD_POND; i++)
    if (yardWet[i]) yardPx[(YARD_POND_Y + i / w) * YARD_N + YARD_POND_X + i % w] = tono[yardWater(i % w, i / w, yardWet[i], yardLight, lluvia, yardSeason == SEASON_WINTER, now)];
}

void yardBlit2x(const uint16_t *px) {
  static uint16_t line[2 * 2 * YARD_N];
  for (int y = 0; y < YARD_N; y++) {
    const uint16_t *p = px + y * YARD_N;
    for (int x = 0; x < YARD_N; x++) line[2 * x] = line[2 * x + 1] = p[x];
    memcpy(line + 2 * YARD_N, line, 2 * YARD_N * 2);
    gfx->draw16bitRGBBitmap(0, 2 * y, line, 2 * YARD_N, 2);
  }
}

void drawYard() {
  yardLight = gNight ? (uint8_t)PH_NIGHT : gPhase;
  yardSeason = gWxView.valid && gWxView.kind == WX_SNOW ? (uint8_t)SEASON_WINTER : todaySeason();  // si nieva, cuaja
  yardGrey = gWxView.valid && gWxView.kind != WX_CLEAR && gWxView.kind != WX_UNKNOWN;
  uint32_t k = yardLight | yardSeason << 4 | yardGrey << 8 | gHoliday << 12 | yardLive << 20;
  bool nuevo = k != yardKey;
  if (tripOn()) {  // de viaje, el mapa de alli; al volver, el patio se monta otra vez
    uint8_t look = placeLook(placeSnowy, todaySeason() == SEASON_WINTER, yardLight, gWxView.kind);
    yardSeason = look >= LOOK_WINTER ? SEASON_WINTER : SEASON_SUMMER;
    yardGrey = look == LOOK_RAIN;
    yardKey = 0xFFFFFFFF;
    tripCompose(yardPx, look);
  } else if (nuevo) {
    yardKey = k;
    yardCompose();
  }
  if (yardLive && !tripOn()) yardWaterTick(millis(), nuevo);
  yardBlit2x(yardPx);
}

uint16_t yardAt(int x, int y) { return yardPx[y * YARD_N + x]; }  // el color del suelo, ya con su luz

uint8_t yardSeasonNow() { return yardSeason; }  // la que se ve (si nieva, invierno)

// un objeto suelto, con sus colores de dia
void drawYardSprite(uint8_t id, int cx, int ground) {
  const YardSprite &s = YARD_SPRITES[id];
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++) {
      uint8_t v = s.px[r * s.w + c];
      if (v == YARD_CLEAR) continue;
      const uint8_t *p = YARD_PAL[v & ~YARD_SNOW];
      gfx->fillRect(cx - s.w + 2 * c, ground - 2 * (s.h - r), 2, 2, C565(p[0], p[1], p[2]));
    }
}

static void yardPineLights(uint32_t now) {  // Navidad: luces en el pino y la estrella arriba
  static const int8_t AT[8][2] = { { -4, -58 }, { 8, -48 }, { -10, -42 }, { 2, -36 }, { 14, -28 }, { -16, -24 }, { -2, -20 }, { 18, -16 } };
  static const uint16_t COL[4] = { C565(0xff, 0x40, 0x40), C565(0xff, 0xd0, 0x40), C565(0x50, 0xa0, 0xff), C565(0xff, 0x80, 0xc0) };
  for (int i = 0; i < 8; i++)
    if (((now / 500) + i) % 3) gfx->fillRect(YARD_PINE_X + AT[i][0], YARD_PINE_Y + AT[i][1], 4, 4, COL[i % 4]);
  gfx->fillRect(YARD_PINE_X - 2, YARD_PINE_Y - 84, 4, 12, C_GOLD);
  gfx->fillRect(YARD_PINE_X - 6, YARD_PINE_Y - 80, 12, 4, C_GOLD);
}

// lo que queda por delante de quien pisa en y0 y, si no es lo ultimo, por detras de quien pisa en y1
void yardFront(int y0, int y1) {
  uint32_t now = millis();
  if (tripOn()) tripFront(y0, y1, yardPx);
  for (const YardItem &it : YARD_ITEMS) {
    int base = it.base * 2;
    if (base <= y0 || base > y1 || (it.flags & YF_FLAT) || !yardHas(it)) continue;
    if (it.id == YP_TALLGRASS) {  // con premio, se agita de vez en cuando: las puntas a un lado y a otro
      int dx = grassShown() && now % 1600 < 700 ? ((now / 110) % 2 ? 2 : -2) : 0;
      yardEach(it, [&](int x, int y, uint8_t v) {
        gfx->fillRect(2 * x + (y < it.base - 6 ? dx : 0), 2 * y, 2, 2, yardColor(v, false, false, 0));
      });
    } else {
      yardEach(it, [&](int x, int y, uint8_t) { gfx->fillRect(2 * x, 2 * y, 2, 2, yardPx[y * YARD_N + x]); });
    }
    if (it.id == YP_PINE && gHoliday == HOL_CHRISTMAS) yardPineLights(now);
  }
  duosGround(y0, y1);
  if (y1 == LCD_HEIGHT) duosFront(y0, y1);  // lo que tienen entre los dos, por detras de los huevos de delante
  eggsDraw(y0, y1);
  if (y1 != LCD_HEIGHT) duosFront(y0, y1);
}

// arriba: la hora y las monedas; un rato despues de tocar al compañero, la cabecera de siempre
void drawYardHud(const char *name, uint16_t nameColor) {
  if (timeLeft(yardInfoUntil) || pet.evolving()) {
    drawHeader(name, nameColor, statusMsg());
    return;
  }
  char t[8];
  const char *ap = clockHHMM(shownClock(pet.lastSeenEpoch ? pet.lastSeenEpoch : rtcEpoch()), clock12, t, sizeof(t));
  const int b = 5, y = 20;
  int w = bigTextW(t, b), x = CX - (w + (*ap ? 6 + textW(ap, 2) : 0)) / 2;
  for (int dy = -3; dy <= 3; dy += 3)
    for (int dx = -3; dx <= 3; dx += 3)
      if (dx || dy) drawBigText(t, x + dx, y + dy, b, UI_INK);
  drawBigText(t, x, y, b, UI_WHITE);
  setSize(2);
  if (*ap) printOutlined(ap, x + w + 6, y + 21, UI_WHITE, UI_INK, 2);
  // la bateria: siempre su numero (batAlways) o solo si se carga o le queda poca (el resto, al tocar al compañero)
  int pc = batPercent();
  bool carga = batCharging();
  char n[12], pct[8];
  snprintf(pct, sizeof(pct), "%d%%", pc);
  snprintf(n, sizeof(n), "%ld", (long)pet.points);
  int wp = 18 + textW(n, 2), wb = hudBatW(batAlways, pc, carga, textW(pct, 2)), px = hudRowX(wb, wp), py = 66;
  if (wb && batAlways) {
    printOutlined(pct, px, py, batPcColor(pc, carga), UI_INK, 2);
  } else if (wb) {
    gfx->fillRoundRect(px - 2, py - 1, 32, 17, 4, gNight ? UI_INK : UI_WHITE);
    drawBattery(px, py + 2);
  }
  px += wb;
  gfx->fillCircle(px + 7, py + 7, 8, UI_INK);
  gfx->fillCircle(px + 7, py + 7, 6, UI_BAR_WARN);
  printOutlined(n, px + 18, py, UI_WHITE, UI_INK, 2);
  gPtsX0 = px;
  gPtsX1 = px + wp;
  gPtsY0 = py - 12;
  gPtsY1 = py + 26;
}

// los cuatro botones de siempre, redondos; el anillo es la barra de cada uno
void drawYardButtons() {
  const uint8_t val[4] = { pet.fullness, pet.joy, pet.energy, pet.hygiene };
  for (int i = 0; i < 4; i++) {
    int cx = buttons[i].cx, cy = buttons[i].cy;
    bool off = buttonOff(i);
    gfx->fillCircle(cx, cy, 30, UI_INK);
    gfx->fillCircle(cx, cy, 28, UI_TRACK);
    if (val[i]) gfx->fillArc(cx, cy, 28, 22, -90, -90 + 3.6f * val[i], barColor(val[i]));
    gfx->fillCircle(cx, cy, 22, off ? UI_TRACK : UI_WHITE);
    if (off) drawMapDim(buttons[i].icon, 16, cx - 16, cy - 16, 2);  // apagado: en grises
    else drawMap(buttons[i].icon, 16, cx - 16, cy - 16, 2, false);
  }
}

// ---------- uno de la granja, siempre por el patio ----------
// En el patio son tres como mucho: el compañero, este y la visita de un amigo. Este es el que cede: se
// aparta de los otros dos y, si viene un mensajero, se va (yardFarmLeave) y vuelve cuando acaba.
static void yfEnd(uint32_t now) {
  yfBefore = yf.dex;
  farmPmd.unload();
  yfNext = now + 8000;
  yf = {};
}

// que se vaya andando; true mientras siga por ahi
bool yardFarmLeave() {
  if (!yf.dex) return false;
  if (duosHold()) return true;  // ahora no: haciendo las paces o con el bebe (duos.ino)
  if (yf.phase == YR_IN) yf.phase = YR_OUT;
  if (yf.phase == YR_STAY) {
    yf.phase = YR_LEAVE;
    yf.side = yf.x < beh.x ? -1 : 1;  // sin pasar por el compañero
    yf.plan = 0;
  }
  return true;
}

void yardFarmNow() {  // consola VISIT: otro, ya
  yardFarmLeave();
  yfNext = millis();
}

// cuanto sitio le dejan los demas ahi (de los que andan, cuenta adonde van)
static float yfRoom(float x, float y) {
  if (!eggsStandOk(x, y)) return 0;
  float room = 9, ox = beh.mode == 1 ? beh.targetX : beh.x, oy = beh.mode == 1 ? beh.targetY : beh.y;
  yardClamp(ox, oy);
  if (!pet.questAway()) room = fabsf(x - ox) < duosApart(oy, y) ? 0 : yardGap(x, y, ox, oy);
  else if (y < 306) return 0;  // de expedicion: delante del cartel
  return fminf(room, yfGuest(x, y));
}

static bool yfVisitor(float &gx) {  // donde esta el invitado, o el que vuelve y lo cuenta
  if (!guestReportOn()) return guestSpot(gx);
  gx = gvReportStop;
  return true;
}
static float yfGuest(float x, float y) {
  float gx;
  if (!yfVisitor(gx)) return 9;
  return fabsf(x - gx) < duosApartGuest(y) ? 0 : yardGap(x, y, gx, visitorGround(0));
}

// ---------- el compañero va por donde quiere; el de la granja le deja paso ----------

static bool yardStep(float &x, float &y, float gx, float gy, float paso) {  // rodeando los huevos; true: ya ha llegado
  if (hypotf(gx - x, gy - y) <= paso) {
    x = gx;
    y = gy;
    return true;
  }
  eggsWay(x, y, gx, gy);
  const float dx = gx - x, dy = gy - y, k = min(paso / hypotf(dx, dy), 1.0f);
  x += dx * k;
  y += dy * k;
  return false;
}

float yfHurry() {  // para quitarse de en medio; si ya se tapan, corriendo
  return fabsf(beh.x - yf.x) < duosApart(beh.y, yf.y) ? 90 : constrain(petSpeed() * 1.3f, 35.0f, 90.0f);
}

// lo mal que se taparian si fuera alli mientras el compañero sigue a lo suyo (0: nada). Deja de contar al llegar a tope
float yfMeet(float gx, float gy, float vel, float tope) {
  if (pet.questAway()) return 0;
  const bool anda = beh.mode == 1 && !pet.sleeping;
  const float paso = anda ? petSpeed() * 0.3f : 0, tx = anda ? beh.targetX : beh.x, ty = anda ? beh.targetY : beh.y;
  float x = yf.x, y = yf.y, px = beh.x, py = beh.y, inv;
  const bool hay = yfVisitor(inv);  // y el invitado, en su sitio
  auto falta = [&](float cx, float cy, float ax, float ay, float mas) {
    return max(max(duosApart(cy, ay, mas) - fabsf(cx - ax), hay ? duosApartGuest(ay) - fabsf(inv - ax) : 0) - 2, 0.0f);
  };
  float f = falta(tx, ty, gx, gy, 0), mal = f * f * 0.3f;  // alli se quedan
  for (int k = 0; k < 24 && mal < tope; k++) {       // y por el camino, cada 0,3 s: cruzarse del todo es peor que quedarse rozando
    const bool el = yardStep(x, y, gx, gy, vel * 0.3f), tu = yardStep(px, py, tx, ty, paso);
    if (el && tu) break;
    f = falta(px, py, x, y, 0.04f);
    mal += f * f * 0.03f;
  }
  return mal;
}

// a donde puede apartarse si queria ir a (ax, ...); false: ahi no se puede parar
static bool yfAside(int i, float ax, float &x, float &y) {
  x = ax;
  y = yf.y;                                     // dando un rodeo: primero de lado...
  if (i == -3 && fabsf(x - yf.x) < 8) return false;
  if (i == -2) { x = yf.sx; y = yf.sy; }        // ...adonde iba...
  else if (i == -1) x = yf.x;                   // ...quedarse...
  else if (i >= 0) yardSpot(i, x, y);           // ...u otro
  if (fabsf(y - visitorGround(0)) > 2) yardClamp(x, y);
  return eggsStandOk(x, y) && yfGuest(x, y) >= 1.1f;
}

// el mejor: cerca de (gx, gy) y que por el camino no se tapen
static void yfYield(float &gx, float &gy, float vel) {
  const float ax = gx, ay = gy;
  float mejor = yfMeet(gx, gy, vel, 1e9f) * 100;
  for (int i = -3; i < YARD_SPOTS && mejor > 0; i++) {
    float x, y;
    if (!yfAside(i, ax, x, y)) continue;
    float d = i == -3 ? 0 : hypotf(x - ax, y - ay) + (i == -2 ? -40 : 20);  // no cambia de idea por poco
    if (d < mejor) d += 100 * yfMeet(x, y, vel, (mejor - d) / 100);
    if (d >= mejor) continue;
    mejor = d;
    gx = x;
    gy = y;
  }
}

// si el compañero va a (beh.targetX, beh.targetY), ¿le puede dejar paso?
bool yardFarmYields() {
  if (!yf.dex || !yardOn()) return true;
  const float vel = yfHurry();
  float x, y;
  for (int i = -2; i < (yf.phase == YR_STAY ? YARD_SPOTS : -1); i++)
    if ((i == -2 || yfAside(i, 0, x, y)) && yfMeet(i == -2 ? yf.sx : x, i == -2 ? yf.sy : y, vel, 1) < 1) return true;
  return false;
}

// y si no puede, el paseo se queda en lo que pueda
void petShorten() {
  yardClamp(beh.targetX, beh.targetY);
  eggsStand(beh.targetX, beh.targetY);
  for (int k = 5; k >= 0 && !yardFarmYields(); k--) {
    beh.targetX = beh.x + (beh.targetX - beh.x) * k / (k + 1);
    beh.targetY = beh.y + (beh.targetY - beh.y) * k / (k + 1);
    eggsStand(beh.targetX, beh.targetY);
  }
}

// otro sitio libre: el mas cercano si le han quitado el suyo, o uno cualquiera para pasear
static void yfPick(bool nearest) {
  float best = 1e9f, sx, sy;
  int n = 0;
  yardPlace(personaOf(yf.dex).spot, sx, sy);  // la mitad de las veces, a su sitio
  if (!nearest && random(2) && yfRoom(sx, sy) >= 1.1f) {
    yf.gx = sx;
    yf.gy = sy;
    return;
  }
  for (int i = 0; i < YARD_SPOTS; i++) {
    float x, y;
    yardSpot(i, x, y);
    if (yfRoom(x, y) < 1.1f) continue;
    float d = hypotf(x - yf.x, y - yf.y);
    if (nearest ? d >= best : random(++n) != 0) continue;
    best = d;
    yf.gx = x;
    yf.gy = y;
  }
}

static bool yfArrive(uint32_t now) {
  if ((int32_t)(now - yfNext) < 0 || dimStage || vis.on || !farmReady() || !farmHomeCount()) return false;
  if (gst.report.on || guestReportOn()) return false;  // el que vuelve de casa de un amigo lo cuenta primero: no saldria dos veces
  int k = duosNext(yfBefore);  // uno de los tres de hoy (duos.ino)
  if (k < 0) return false;
  const FarmEntry &e = farmAt(k);
  if (!farmPmd.load(e.speciesId, e.shiny)) { yfNext = now + 10000; return false; }
  yf.dex = e.speciesId;
  yf.side = pet.questAway() ? (random(2) ? 1 : -1) : (beh.mode == 1 ? beh.targetX : beh.x) < YARD_CX ? 1 : -1;  // por donde no este el compañero
  yf.x = yf.side < 0 ? -50 : 516;
  yf.y = visitorGround(0);
  yf.last = now;
  Serial.printf("patio: #%d llega\n", yf.dex);
  return true;
}

void yardFarmTick(uint32_t now) {
  if (!yardOn()) { if (yf.dex) yfEnd(now); return; }
  if (!guestMainDrawn() || guestSceneOn()) { yf.last = now; return; }  // con otra pantalla encima, espera
  if (mailVisitorOn()) yfNext = now + 8000;  // y un rato despues: puede haber otra carta
  if (!yf.dex && !yfArrive(now)) return;
  if (!pet.inFarm(yf.dex)) { yfEnd(now); return; }  // ya no esta en la granja (cambio, regalo)
  if (guestAbroad(yf.dex)) yardFarmLeave();  // se va de visita a casa de un amigo
  if (duosOn()) { yf.last = now; return; }   // los dos en una escena: los lleva duos.ino
  float dt = gvDt(now, yf.last);
  yf.last = now;
  int lado = yf.side < 0 ? 170 : 278;  // por donde entra y sale: de ahi al borde, en linea recta
  if (yf.phase == YR_LEAVE && (yf.x - lado) * yf.side > 0) lado = yf.x;  // ya esta mas afuera
  bool pelota = (ball.on || habitRoams()) && !pet.sleeping && !pet.questAway(), cruza = false;
  float tx = yf.phase == YR_OUT ? (yf.side < 0 ? -60 : 526) : lado, ty = visitorGround(0), vel = pelota || (yf.phase >= YR_LEAVE && !yf.slow) ? 70 : 35;
  for (int k = 0; k < 20 && yf.phase == YR_LEAVE && !eggsStandOk(tx, ty); k++) tx -= yf.side * 8;  // por donde no haya un huevo
  if (yf.phase == YR_LEAVE) {  // ya lo eligio; solo cambia si se le pone delante el compañero
    if (!yf.plan) { yf.change = now; yf.gx = tx; }
    if (now - yf.change > 12000) yf.phase = YR_OUT;
    if (!yf.plan || now - yf.plan >= 1500) {
      yf.plan = now;
      if (yfMeet(yf.gx, ty, vel, 1) < 1) tx = yf.gx;
      else for (int k = 0; k < 10 && (yfMeet(tx, ty, vel, 1) >= 1 || !eggsStandOk(tx, ty)); k++) tx += yf.side * 9;
      yf.gx = tx;
    }
    tx = yf.gx;
  }
  for (int k = 0; k < 10 && yf.phase == YR_IN && yfMeet(tx, ty, vel, 1) >= 1; k++) tx += yf.side * 9;  // ni este el compañero
  if (yf.phase == YR_STAY) {
    if ((int32_t)(now - yf.change) >= 0 && farmHomeCount() > 1 && !pet.sleeping) {
      yardFarmLeave();
      if (yf.phase != YR_STAY) return;  // por donde se va lo elige en el proximo fotograma
    }
    float inv;
    if (!pelota || !yfVisitor(inv)) yf.esq = 0;
    if (pelota) {  // el compañero corre por el centro detras de la pelota: a mirarlo desde un lado, donde no este el invitado
      float gx;
      bool izq = yf.esq ? yf.esq < 0 : yf.x < beh.x;
      if (yfVisitor(gx)) {  // elige una esquina y, si tiene que cruzar, cruza una vez
        const float aqui = fabsf(gx - (izq ? 84 : 372));
        if (aqui < max(84.0f, duosApartGuest(visitorGround(0))) && aqui < fabsf(gx - (izq ? 372 : 84))) izq = !izq;
        yf.esq = izq ? -1 : 1;
        cruza = (yf.x - beh.x) * yf.esq < duosApart(beh.y, yf.y);
      }
      yf.gx = izq ? 84 : 372;
      yf.gy = visitorGround(0);
      eggsStand(yf.gx, yf.gy);
    } else if (duosGoal(now, yf.gx, yf.gy, vel)) {  // segun lo amigos que sean
      eggsStand(yf.gx, yf.gy);
    } else if (yfRoom(yf.gx, yf.gy) < 1) yfPick(true);
    else if ((int32_t)(now - yf.wander) >= 0 && !pet.sleeping) {
      yfPick(false);
      if (duosGoal(now, yf.gx, yf.gy, vel) && fabsf(yf.gx - yf.x) < 8) {  // el que no lo conoce, lejos; si ya lo esta, unos pasos
        yf.gx += (yf.gx < beh.x ? 1 : -1) * (14 + random(30));
        if (yfRoom(yf.gx, yf.gy) < 1) yf.gx = yf.x;
      }
      yf.wander = now + 7000 + random(8000);
    }
    tx = yf.gx;
    ty = yf.gy;
    if (now - yf.plan >= 250 || (!yf.aside && hypotf(tx - yf.sx, ty - yf.sy) > 20)) {  // ¿se taparian por el camino? Entonces, a un lado
      yf.plan = now;
      if (yfMeet(tx, ty, vel, 1) >= 1 && !duosBed(tx, ty) && !cruza) {
        if (!yf.aside || yfMeet(yf.sx, yf.sy, yfHurry(), 1) >= 1) {  // donde se aparto sigue valiendo: no cambia
          float x = tx, y = ty;
          yfYield(x, y, yfHurry());
          yf.sx = x;
          yf.sy = y;
        }
        yf.aside = now + 2000;  // y no vuelve en cuanto el otro se para
      } else if (!timeLeft(yf.aside) || yfMeet(yf.sx, yf.sy, yfHurry(), 1) >= 1) yf.aside = 0;
    }
    if ((cruza || duosBed(tx, ty)) && fabsf(beh.x - yf.x) < duosApart(beh.y, yf.y)) vel = 90;
    if (yf.aside) { tx = yf.sx; ty = yf.sy; vel = yfHurry(); }
    else if (now - yf.still > 300 && hypotf(tx - yf.x, ty - yf.y) < 6 && eggsStandOk(yf.x, yf.y) && fabsf(beh.x - yf.x) >= duosApart(beh.y, yf.y)) { tx = yf.x; ty = yf.y; }  // por dos pasos no se mueve
  }
  yf.sx = tx;
  yf.sy = ty;
  const float x = yf.x;
  if (!yardStep(yf.x, yf.y, tx, ty, dt * vel)) {
    yf.act = yf.x > x ? PMD_WALKR : PMD_WALKL;
    yf.still = now;
    return;
  }
  // al llegar hace un momento lo suyo (dormir, todo el rato)
  static const uint8_t SUYO[HB_COUNT] = { PMD_NOD, PMD_SIT, PMD_NOD, PMD_SLEEP, PMD_HOP, PMD_ATTACK, PMD_POSE, PMD_IDLE, PMD_SIT, PMD_ATTACK, PMD_HOP,
                                          PMD_IDLE, PMD_HOP, PMD_HOP, PMD_NOD, PMD_BREATH };
  uint8_t suyo = SUYO[personaOf(yf.dex).habit];
  uint32_t quieto = now - yf.still;
  yf.act = pet.sleeping || (suyo == PMD_SLEEP && quieto > 1500) ? PMD_SLEEP : quieto > 800 && quieto < 3200 && suyo != PMD_SLEEP && !yf.aside ? suyo : (uint8_t)PMD_IDLE;
  if (yf.phase == YR_IN) {
    yf.phase = YR_STAY;
    yf.gx = tx;
    yf.gy = ty;
    yf.wander = now;
    yf.change = now + 600000 + random(900000);  // cada 10-25 min, otro
  } else if (yf.phase == YR_LEAVE) yf.phase = YR_OUT;
  else if (yf.phase == YR_OUT) yfEnd(now);
}

// donde pisa (0: no hay nadie), para pintarlo detras o delante del compañero
int yardFarmY() { return yf.dex ? (int)yf.y : 0; }
int yardFarmX() { return yf.dex ? (int)yf.x : 0; }

// lo lejos que cae el dedo de su centro
float yardFarmDist(int16_t x, int16_t y) { return yf.dex ? hypotf(x - yf.x, y - (yf.y + yf.topY) / 2) : 1e9f; }

void drawYardFarm(uint32_t now) {
  int oldX = gPmdTopX, oldY = gPmdTopY;
  const DuoActor *duo = duosActor(1);
  const uint8_t act = duo ? duo->act : pet.ceremony ? (uint8_t)PMD_IDLE : yf.act;  // en una despedida, quieto, mirando
  drawPmdActM(farmPmd, farmPmd.has(act) ? act : PMD_IDLE, (int)yf.x, (int)yf.y - (duo ? duo->lift : 0), duo ? duo->ms : now, true, false, yardScale(farmPmd));
  yf.topY = gPmdTopY;
  gPmdTopX = oldX;
  gPmdTopY = oldY;
}

// lo que va por detras de quien pisa en suelo, con el de la granja si esta mas atras; y lo de delante
void yardBehind(int suelo) {
  const int otro = yardFarmY();
  if (otro && otro <= suelo) { yardFront(visitorGround(0), otro); drawYardFarm(millis()); }
  yardFront(otro && otro <= suelo ? otro : visitorGround(0), suelo);
}
void yardAhead(int suelo) {
  const int otro = yardFarmY();
  if (otro > suelo) { yardFront(suelo, otro); drawYardFarm(millis()); }
  yardFront(max(suelo, otro), LCD_HEIGHT);
  drawGrassPrize();
}

void drawYardFarmName() {  // al tocarlo, quien es
  if (!yf.dex || !timeLeft(yf.nameUntil)) return;
  const char *name = dexName(yf.dex);
  for (int i = 0; i < farmCount(); i++)
    if (farmAt(i).speciesId == yf.dex && farmAt(i).nick[0]) name = farmAt(i).nick;
  if (yf.say) gvBubble(yf.say, (int)yf.x, yf.topY);
  else duosTag(name, (int)yf.x, yf.topY);  // y lo amigos que son
}

// el dedo cae sobre el, y no mas cerca del compañero o del invitado
bool yardFarmAt(int16_t x, int16_t y) {
  if (!yf.dex || !yardOn() || pet.evolving() || !mainScreenFree() || mailPanelOpen() || gvOnCta(x, y) || grassHitAt(x, y)) return false;
  int w = constrain(farmPmd.acts[PMD_IDLE].w * yardScale(farmPmd) / 2, 45, 80);
  if (abs(x - (int)yf.x) > w || y <= 120 || y < min(yf.topY - 12, (int)yf.y - 78) || y > yf.y + 12) return false;
  float d = hypotf(x - yf.x, y - (yf.y + yf.topY) / 2);
  if (!pet.questAway() && hypotf(x - beh.x, y - (beh.y + gPmdTopY) / 2) < d) return false;
  return !guestTouchAt(x, y) || hypotf(x - gv.drawnX, y - (visitorGround(0) - 35)) >= d;
}

void yardFarmTap() {
  duosPetted(1);
  static char buf[96];
  yf.say = timeLeft(yf.nameUntil) ? petChat(yf.dex, buf, sizeof(buf)) : nullptr;  // primero quien es; otra vez, habla
  yf.nameUntil = millis() + (yf.say ? 3500 : 2500);
  bubbleUntil = 0;  // uno detras de otro: los bocadillos se tapaban
  nextBubble = max(nextBubble, yf.nameUntil + 2000);
  sfxPlay(SFX_TAP);
}
