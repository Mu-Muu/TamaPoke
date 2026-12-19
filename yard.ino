// El patio: la principal vista desde arriba (ajustes: 风景 / 院子). El mapa, los botones con su anillo, la
// hora y las monedas. El compañero, las visitas y los gestos son los de siempre (pet_anim, scene, touch).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

static uint16_t *yardPx = nullptr;  // el mapa ya montado y con su luz (PSRAM)
static uint32_t yardKey = 0xFFFFFFFF;
static uint8_t yardLight = PH_DAY, yardSeason = SEASON_SUMMER;
static bool yardGrey = false;  // nublado: algo mas apagado
static uint32_t yardInfoUntil = 0;

// el huevo, la evolucion y las despedidas siguen con el paisaje
bool yardOn() {
  if (!yardView || !pmd.loaded || pet.isEgg() || pet.vacant || pet.ceremony || pet.evolving()) return false;
  if (!yardPx) yardPx = (uint16_t *)ps_malloc(YARD_N * YARD_N * 2);
  return yardPx;
}

int petGround() { return yardOn() ? (int)beh.y : PET_GROUND; }
int visitorGround(int up) { return yardOn() ? YARD_LANE : PET_GROUND - up; }  // up: cuanto mas arriba en el paisaje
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
  else if (yardGrey) { r = r * 80 / 100; g = g * 84 / 100; b = b * 90 / 100; }
  r += (r0 - r) * warm / 255;
  g += (g0 - g) * warm / 255;
  b += (b0 - b) * warm / 255;
  return C565(min(r, 255), min(g, 255), min(b, 255));
}

static int yardWarm(int x, int y) {
  if (yardLight != PH_NIGHT) return 0;
  int d = (x - 118) * (x - 118) + (y - 86) * (y - 86);
  return d <= 12 * 12 ? 140 : d <= 21 * 21 ? 90 : d <= 30 * 30 ? 50 : 0;
}

static bool yardHas(const YardItem &it) {
  return !((it.flags & YF_WINTER) && yardSeason != SEASON_WINTER) &&
         !((it.flags & YF_NOT_WINTER) && yardSeason == SEASON_WINTER) &&
         !((it.flags & YF_NIGHT) && yardLight != PH_NIGHT);
}

// monta el mapa: solo cuando cambia la luz, la estacion o el cielo
static void yardCompose() {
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
          p = lerp565(p, yardLight == PH_NIGHT ? C565(0x0c, 0x18, 0x30) : C565(0x30, 0x60, 0x40), 1, 2);
        }
      }
    }
    if (it.id == YP_TALLGRASS) continue;  // se mueve: en cada fotograma
    yardEach(it, [&](int x, int y, uint8_t v) {
      yardPx[y * YARD_N + x] = yardColor(v, false, it.flags & YF_LEAF, yardWarm(x, y));
    });
  }
}

void drawYard() {
  yardLight = gNight ? (uint8_t)PH_NIGHT : gPhase;
  yardSeason = todaySeason();
  yardGrey = gWxView.valid && gWxView.kind != WX_CLEAR && gWxView.kind != WX_UNKNOWN;
  uint32_t k = yardLight | yardSeason << 4 | yardGrey << 8;
  if (k != yardKey) {
    yardKey = k;
    yardCompose();
  }
  static uint16_t line[2 * 2 * YARD_N];
  for (int y = 0; y < YARD_N; y++) {
    const uint16_t *p = yardPx + y * YARD_N;
    for (int x = 0; x < YARD_N; x++) line[2 * x] = line[2 * x + 1] = p[x];
    memcpy(line + 2 * YARD_N, line, 2 * YARD_N * 2);
    gfx->draw16bitRGBBitmap(0, 2 * y, line, 2 * YARD_N, 2);
  }
}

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
}

// arriba: la hora y las monedas; un rato despues de tocar al compañero, la cabecera de siempre
void drawYardHud(const char *name, uint16_t nameColor) {
  if (timeLeft(yardInfoUntil)) {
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
  // la bateria, solo si se carga o le queda poca (el resto, al tocar al compañero)
  int pc = batPercent();
  bool bat = pc >= 0 && (batCharging() || pc < 20);
  char n[12];
  snprintf(n, sizeof(n), "%ld", (long)pet.points);
  int wp = 18 + textW(n, 2), px = CX - (wp + (bat ? 38 : 0)) / 2, py = 66;
  if (bat) {
    gfx->fillRoundRect(px - 2, py - 1, 32, 17, 4, gNight ? UI_INK : UI_WHITE);
    drawBattery(px, py + 2);
    px += 38;
  }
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
    if (!off) drawMap(buttons[i].icon, 16, cx - 16, cy - 16, 2, false);
  }
}

// ---------- uno de la granja, siempre por el patio ----------
// En el patio son tres como mucho: el compañero, este y la visita de un amigo. Este es el que cede: se
// aparta de los otros dos y, si viene un mensajero, se va (yardFarmLeave) y vuelve cuando acaba.
static PmdMon farmPmd;
enum { YR_IN, YR_STAY, YR_LEAVE, YR_OUT };  // llega, se queda, va hacia el lado, sale
static struct {
  int16_t dex = 0;  // 0: no hay nadie
  uint8_t phase = YR_IN, act = PMD_IDLE;
  int8_t side = 1;
  float x = 0, y = 0, gx = 0, gy = 0;
  int topY = 0;
  uint32_t last = 0, wander = 0, change = 0, nameUntil = 0;
} yf;
static uint32_t yfNext = 0;
static int16_t yfBefore = 0;

static void yfEnd(uint32_t now) {
  yfBefore = yf.dex;
  farmPmd.unload();
  yf = {};
  yfNext = now + 8000;
}

// que se vaya andando; true mientras siga por ahi
bool yardFarmLeave() {
  if (!yf.dex) return false;
  if (yf.phase == YR_IN) yf.phase = YR_OUT;
  if (yf.phase == YR_STAY) {
    yf.phase = YR_LEAVE;
    yf.side = yf.x < YARD_CX ? -1 : 1;
  }
  return true;
}

void yardFarmNow() {  // consola VISIT: otro, ya
  yardFarmLeave();
  yfNext = millis();
}

// cuanto sitio le dejan los demas ahi (de los que andan, cuenta adonde van)
static float yfRoom(float x, float y) {
  float room = 9, ox = beh.mode == 1 ? beh.targetX : beh.x, oy = beh.mode == 1 ? beh.targetY : beh.y;
  yardClamp(ox, oy);
  if (!pet.questAway()) room = yardGap(x, y, ox, oy);
  else if (y < 306) return 0;  // de expedicion: delante del cartel
  bool guest = guestSpot(ox);
  if (guestReportOn()) { guest = true; ox = gvReportStop; }
  return guest ? fminf(room, yardGap(x, y, ox, YARD_LANE)) : room;
}

// otro sitio libre: el mas cercano si le han quitado el suyo, o uno cualquiera para pasear
static void yfPick(bool nearest) {
  float best = 1e9f;
  int n = 0;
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
  const FarmEntry &e = farmAt(farmHomeAt(random(farmHomeCount())));
  if (e.speciesId == yfBefore && farmHomeCount() > 1) return false;  // el de antes no: se prueba otro
  if (!farmPmd.load(e.speciesId, e.shiny)) { yfNext = now + 10000; return false; }
  yf.dex = e.speciesId;
  yf.side = random(2) ? 1 : -1;
  yf.x = yf.side < 0 ? -50 : 516;
  yf.y = YARD_LANE;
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
  float dt = gvDt(now, yf.last);
  yf.last = now;
  int lado = yf.side < 0 ? 170 : 278;  // por donde entra y sale: de ahi al borde, en linea recta
  bool pelota = ball.on && !pet.sleeping && !pet.questAway();
  float tx = yf.phase == YR_OUT ? (yf.side < 0 ? -60 : 526) : lado, ty = YARD_LANE;
  if (yf.phase == YR_STAY) {
    if ((int32_t)(now - yf.change) >= 0 && farmHomeCount() > 1 && !pet.sleeping) yardFarmLeave();
    if (pelota) {  // el compañero corre por el centro detras de la pelota: a mirarlo desde un lado, donde no este el invitado
      float gx;
      bool izq = yf.x < YARD_CX;
      if (guestSpot(gx) && fabsf(gx - (izq ? 84 : 372)) < 84) izq = !izq;
      yf.gx = izq ? 84 : 372;
      yf.gy = YARD_LANE;
    } else if (yfRoom(yf.gx, yf.gy) < 1) yfPick(true);
    else if ((int32_t)(now - yf.wander) >= 0 && !pet.sleeping) {
      yfPick(false);
      yf.wander = now + 7000 + random(8000);
    }
    tx = yf.gx;
    ty = yf.gy;
  }
  float dx = tx - yf.x, dy = ty - yf.y, d = hypotf(dx, dy), step = dt * (yf.phase >= YR_LEAVE || pelota ? 70 : 35);
  if (d > step) {
    yf.x += dx * step / d;
    yf.y += dy * step / d;
    yf.act = dx > 0 ? PMD_WALKR : PMD_WALKL;
    return;
  }
  yf.x = tx;
  yf.y = ty;
  yf.act = pet.sleeping ? PMD_SLEEP : PMD_IDLE;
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

void drawYardFarm(uint32_t now) {
  int oldX = gPmdTopX, oldY = gPmdTopY;
  drawPmdActM(farmPmd, farmPmd.has(yf.act) ? yf.act : PMD_IDLE, (int)yf.x, (int)yf.y, now, true, false, yardScale(farmPmd));
  yf.topY = gPmdTopY;
  gPmdTopX = oldX;
  gPmdTopY = oldY;
}

void drawYardFarmName() {  // al tocarlo, quien es
  if (!yf.dex || !timeLeft(yf.nameUntil)) return;
  const char *name = dexName(yf.dex);
  for (int i = 0; i < farmCount(); i++)
    if (farmAt(i).speciesId == yf.dex && farmAt(i).nick[0]) name = farmAt(i).nick;
  gvBubble(name, (int)yf.x, yf.topY);
}

// el dedo cae sobre el, y no mas cerca del compañero o del invitado
bool yardFarmAt(int16_t x, int16_t y) {
  if (!yf.dex || !yardOn() || !mainScreenFree() || mailPanelOpen() || gvOnCta(x, y) || grassHitAt(x, y)) return false;
  int w = constrain(farmPmd.acts[PMD_IDLE].w * yardScale(farmPmd) / 2, 45, 80);
  if (abs(x - (int)yf.x) > w || y <= 120 || y < min(yf.topY - 12, (int)yf.y - 78) || y > yf.y + 12) return false;
  float d = hypotf(x - yf.x, y - (yf.y + yf.topY) / 2);
  if (!pet.questAway() && hypotf(x - beh.x, y - (beh.y + gPmdTopY) / 2) < d) return false;
  return !guestTouchAt(x, y) || hypotf(x - gv.drawnX, y - (YARD_LANE - 35)) >= d;
}

void yardFarmTap() {
  yf.nameUntil = millis() + 2500;
  sfxPlay(SFX_TAP);
}
