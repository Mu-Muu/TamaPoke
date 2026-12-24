// Visitas en la principal y juegos cortos con el invitado. Las animaciones viven en RAM.

static struct {
  int16_t dex = 0;
  bool shiny = false, drawn = false, right = false;
  float x = 0, goal = 0;
  int drawnX = 0;
  uint32_t invite = 0, since = 0, last = 0, wander = 0, helloUntil = 0, waitUntil = 0;
  uint8_t act = PMD_IDLE;
  bool leaving = false;
  uint32_t byeAt = 0;
} gv;

static struct {
  bool on = false, lamp = true, shot = false;
  uint8_t mode = GS_STAY;
  uint32_t start = 0, shotAt = 0, sparkleAt = 0, hopAt = 0;
  int ballX = 0, ballY = 0, kickX = 0, kickY = 0, extra = 0, row = -1;
} gs;

static GuestReport gvDemoReport, gvPlayingReport;
static bool gvDemoPlaying = false;
static uint32_t gvReportAt = 0;
static int gvReportStop = 0;
static bool gvReportRead = false;

bool guestSceneOn() { return gs.on; }
bool guestFarewellOn() { return gv.leaving; }
bool guestReportOn() { return gvPlayingReport.on; }

// se dibuja y pasea: tambien con la principal atenuada o con un menu encima. Con un huevo o sin
// compañero, no (la principal es otra: el huevo y sus filas). Con el mensajero de una invitacion
// tambien: antes se escondia y parecia que el invitado se habia ido (cada uno se aparta del otro)
static bool gvCanShow() {
  return !vis.on && !pet.isEgg() && !pet.vacant && guestMainDrawn();
}

// donde va el invitado, para que el mensajero no se le ponga encima (mvKeepClear)
bool guestSpot(float &x) {
  if (!gv.dex || gv.leaving || gs.on || guestReportOn() || !guestHost().on || !gvCanShow()) return false;
  x = gv.goal;
  return true;
}

// saludar, despedirse, contar la vuelta, jugar: solo con la principal a la vista
static bool gvCanStart() { return gvCanShow() && guestMainVisible(); }

// un toque encima del invitado no es para el compañero (pulsacion larga, caricia)
bool guestTouchAt(int16_t x, int16_t y) {
  if (!gv.drawn || !gvCanShow() || mailPanelOpen() || abs(x - gv.drawnX) >= 60 || y <= 120 || y >= visitorGround(0) + 10)
    return false;
  int mx;  // el mensajero va delante: si esta mas cerca, el toque es para el (abrir la carta)
  if (mailVisitorHit(x, y, mx) && abs(x - mx) <= abs(x - gv.drawnX)) return false;
  // el compañero va delante: si pasa por detras, lo que queda mas cerca del compañero es suyo
  return gvAlone() || abs(x - (int)beh.x) > abs(x - gv.drawnX);
}

// los botones grandes del compañero (evolucionar, despedida, escapada) van encima del invitado
static bool gvOnCta(int16_t x, int16_t y) {
  if (!ctaOn()) return false;
  if (pet.wantEvolveButton())
    return x >= EVO_BTN_X && x <= EVO_BTN_X + EVO_BTN_W && y >= EVO_BTN_Y && y <= EVO_BTN_Y + EVO_BTN_H;
  if (pet.canRunawayNow() || pet.wantFarewellButton())
    return x >= FAR_BTN_X && x <= FAR_BTN_X + FAR_BTN_W && y >= FAR_BTN_Y && y <= FAR_BTN_Y + FAR_BTN_H;
  return false;
}

// quieto y lejos del centro: no tapa la escena de los de casa (duos.ino), o no hay nadie
bool guestAside() {
  float x;
  return !guestSpot(x) || (fabsf(gv.x - x) < 2 && fabsf(x - DUO_CX) > 140);
}

static bool gvAlone() { return pet.isEgg() || pet.vacant || pet.questAway(); }

static void gvSprite(PmdMon &sprite, int16_t dex, uint8_t act, int x, int floorY, uint32_t t, uint8_t scale) {
  uint8_t use = fpCan(sprite, act);
  if (sprite.loaded && sprite.has(use)) {
    drawPmdActM(sprite, use, x, floorY, t, true, false, scale);
    return;
  }
  // Sin dibujo en la SD, una bola con el nombre de la especie.
  int cy = floorY - 35;
  gfx->fillCircle(x, cy, 15, UI_INK);
  gfx->fillCircle(x, cy, 13, UI_WHITE);
  static const uint8_t red[13] = {13, 13, 13, 12, 12, 12, 11, 10, 9, 8, 7, 5, 3};
  for (int i = 0; i < 13; i++) gfx->drawFastHLine(x - red[i], cy - i, 2 * red[i] + 1, UI_BAR_BAD);
  gfx->fillRect(x - 13, cy - 1, 27, 3, UI_INK);
  gfx->fillCircle(x, cy, 5, UI_INK);
  gfx->fillCircle(x, cy, 3, UI_WHITE);
  const char *name = dexName(dex);
  int w = textW(name, 1);
  gfx->fillRoundRect(x - w / 2 - 4, cy + 16, w + 8, 18, 4, UI_WHITE);
  gfx->setTextColor(UI_INK);
  setSize(1);
  setCur(x - w / 2, cy + 18);
  printT(name);
  gPmdTopX = x;
  gPmdTopY = cy - 15;
}

static void gvBubble(const char *s, int cx, int top) {
  // Parte por la palabra mas centrada si la frase es larga.
  char first[128];
  const char *second = nullptr;
  if (textW(s, 2) > 360) {
    snprintf(first, sizeof(first), "%s", s);
    int mid = strlen(first) / 2, best = -1;
    for (int i = 1; first[i]; i++)
      if (first[i] == ' ' && (best < 0 || abs(i - mid) < abs(best - mid))) best = i;
    if (best > 0) {
      first[best] = 0;
      second = first + best + 1;
      s = first;
    }
  }
  int sz = textW(s, 2) <= 360 && (!second || textW(second, 2) <= 360) ? 2 : 1;
  int w = textW(s, sz) + 18;
  if (second) w = max(w, (int)textW(second, sz) + 18);
  int h = (sz == 1 ? 24 : 32) + (second ? 20 : 0);
  int x = constrain(cx - w / 2, 42, 424 - w);
  int y = constrain(top - h - 12, 117, 240);
  int tip = constrain(cx, x + 10, x + w - 10);
  gfx->fillTriangle(tip - 7, y + h - 1, tip + 7, y + h - 1, tip, y + h + 8, UI_INK);
  gfx->fillRoundRect(x, y, w, h, 9, UI_WHITE);
  gfx->drawRoundRect(x, y, w, h, 9, UI_INK);
  gfx->fillTriangle(tip - 5, y + h - 2, tip + 5, y + h - 2, tip, y + h + 5, UI_WHITE);
  gfx->setTextColor(UI_INK);
  setSize(sz);
  setCur(x + 9, y + 6);
  printT(s);
  if (second) {
    setCur(x + 9, y + 26);
    printT(second);
  }
}

static void gvForget() {
  if (gv.dex) guestPmd.unload();
  gv = {};
}

static void gvLoad(uint32_t now) {
  const GuestHere &h = guestHost();
  if (gv.dex == h.dex && gv.shiny == (h.shiny != 0) && gv.invite == h.inviteId && gv.since == h.since) return;
  gvForget();
  gv.dex = h.dex;
  gv.shiny = h.shiny;
  gv.invite = h.inviteId;
  gv.since = h.since;
  guestPmd.load(gv.dex, gv.shiny);
  duosGuest();
  gv.right = beh.x < CX;
  gv.goal = constrain(beh.x + (gv.right ? 135 : -135), 57.0f, 409.0f);
  gv.x = h.greeted ? gv.goal : (gv.right ? 495 : -29);
  gv.last = now;
  gv.wander = now + 5500;
}

// el bucle toma millis() antes de los toques: lo que empezo despues va "por delante" y, sin signo,
// la resta daba la vuelta
static float gvDt(uint32_t now, uint32_t last) {
  int32_t ms = (int32_t)(now - last);
  return ms > 0 ? fminf(ms * 0.001f, 0.25f) : 0;
}

// encima del de la granja o del compañero, o habria que cruzar por detras de este
static bool gvCrowds(float x, bool alone) {
  return (yf.dex && fabsf(x - yf.x) < duosApartGuest(yf.y)) || (!alone && (fabsf(x - beh.x) < 110 || (x > beh.x) != (gv.x > beh.x)));
}

static void gvWander(uint32_t now) {
  float dt = gvDt(now, gv.last);
  gv.last = now;
  bool alone = gvAlone();
  if (alone || !pet.sleeping) {
    if ((int32_t)(now - gv.wander) >= 0) {
      gv.wander = now + 4200 + random(5000);
      for (int k = 0; k < 6 && (!k || gvCrowds(gv.goal, alone)); k++) gv.goal = 56 + random(355);
    }
  }
  float mx;
  bool mail = mailVisitorSpot(mx);
  if (!alone && duosWant()) gv.goal = gv.x < CX ? 57 : 409;  // los de casa van a hacer una escena en el centro
  else if ((!alone && (pet.sleeping || fabsf(gv.goal - beh.x) < 110)) || (mail && fabsf(gv.goal - mx) < 100)) {
    // como el mensajero (mvKeepClear): a un lado del compañero o del mensajero, lo mas cerca que quede
    // libre de los dos; andando, sin saltar
    float cand[6] = {beh.x - 120, beh.x + 120, mail ? mx - 120 : -1000, mail ? mx + 120 : -1000, 57, 409};
    float best = gv.goal, bestD = 1e9f;
    bool found = false;
    for (float c : cand) {
      if (c < 57 || c > 409) continue;
      if (!alone && fabsf(c - beh.x) < 110) continue;
      if (mail && fabsf(c - mx) < 100) continue;
      float d = fabsf(c - gv.x) + (gvCrowds(c, alone) ? 400 : 0);
      if (d < bestD) { bestD = d; best = c; found = true; }
    }
    if (!found) {  // no cabe lejos de los dos: lejos del compañero, que es el que se toca
      bool right = gv.x >= beh.x;
      if (right && beh.x + 120 > 409) right = false;
      else if (!right && beh.x - 120 < 57) right = true;
      best = alone ? gv.goal : constrain(beh.x + (right ? 120 : -120), 57.0f, 409.0f);
    }
    gv.goal = best;
  }
  float delta = gv.goal - gv.x;
  float step = fminf(fabsf(delta), dt * 48);
  gv.act = fabsf(delta) <= 1 ? PMD_IDLE : (delta > 0 ? PMD_WALKR : PMD_WALKL);
  gv.x += delta > 0 ? step : -step;
  if (!alone && pet.sleeping && gv.act == PMD_IDLE) gv.act = PMD_SLEEP;
}

// el juego se acaba (tiempo, un toque): lo que vuelve debajo del dedo no recoge el toque siguiente
void guestStopScene() {
  if (gs.on) tapGuard(1200);
  gs.on = false;
}

bool guestStartScene(uint8_t scene) {
  if (scene > GS_WORK || !guestHost().on || gvAlone() || !gvCanStart() || guestReportOn() || gv.leaving ||
      pet.evolving()) return false;
  gvLoad(millis());
  gs = {};
  gs.on = true;
  gs.mode = scene;
  gs.start = millis();
  gv.drawn = false;
  guestRewardPlay();
  return true;
}

void guestBeginFarewell(uint32_t now) {
  guestStopScene();
  if (!guestHost().on || !gvCanStart() || guestReportOn()) {
    gvForget();
    return;
  }
  gvLoad(now);
  gv.drawn = false;
  gv.leaving = true;
  gv.byeAt = gv.last = now;
  gv.x = constrain(gv.x, 60.0f, 406.0f);
  gv.act = PMD_IDLE;
}

void guestDebugBack(int16_t dex) {
  if (dex < 1 || dex > PET_DEX_MAX) return;
  gvDemoReport = {};
  gvDemoReport.on = true;
  gvDemoReport.dex = dex;
  gvDemoReport.mode = GS_STAY;
  gvDemoReport.met = 1;  // la vuelta entera (con lo que hizo alli)
  gvDemoReport.end = guestNow();
  gvDemoReport.start = gvDemoReport.end >= 7200 ? gvDemoReport.end - 7200 : 0;
}

static void gvReportTick(uint32_t now, bool visible, bool shown) {
  if (!guestReportOn()) {
    // el mensajero usa el mismo sprite (mailPmd): con el en pantalla, la vuelta espera
    if (!visible || gs.on || gv.leaving || mailVisitorOn() || duosMeeting() || pet.evolving() || (!gst.report.on && !gvDemoReport.on))
      return;
    gvDemoPlaying = !gst.report.on;
    gvPlayingReport = gvDemoPlaying ? gvDemoReport : gst.report;
    gvReportAt = now;
    gvReportRead = false;
    gvReportStop = beh.x < CX ? 352 : 114;
    mailPmd.load(gvPlayingReport.dex, gvPlayingReport.shiny);
    return;
  }
  if (shown && (int32_t)(now - gvReportAt) < 11800) return;
  GuestReport &pending = gvDemoPlaying ? gvDemoReport : gst.report;
  if (gvReportRead && pending.dex == gvPlayingReport.dex && pending.start == gvPlayingReport.start &&
      pending.end == gvPlayingReport.end) {
    pending = {};
    if (!gvDemoPlaying) guestSave();
  }
  gvPlayingReport = {};
  mailPmd.unload();
}

void guestVisualTick(uint32_t now) {
  if (!gv.dex && !guestHost().on && !gst.report.on && !gvDemoReport.on && !guestReportOn()) return;
  bool shown = gvCanShow(), visible = shown && guestMainVisible();
  if (gs.on && (!visible || !guestHost().on || gvAlone() || (int32_t)(now - gs.start) >= 15000)) guestStopScene();
  gvReportTick(now, visible, shown);
  if (gv.leaving) {
    if (!shown || gv.x < -50 || gv.x > 516) { gvForget(); return; }
    if ((int32_t)(now - gv.byeAt) >= 1700) {
      int dir = gv.x < CX ? -1 : 1;
      gv.x += dir * gvDt(now, gv.last) * 92;
      gv.act = dir < 0 ? PMD_WALKL : PMD_WALKR;
    }
    gv.last = now;
  } else if (!guestHost().on) {
    if (gv.dex) gvForget();
  } else if (shown && !gs.on && !guestReportOn()) {
    gvLoad(now);
    gvWander(now);
  } else {
    gv.drawn = false;
    gv.last = now;
  }
}

// El invitado va detras del compañero, pero lo que dice va delante (si no, el corazon del saludo o el
// bocadillo del compañero lo tapaban): se apunta al dibujarlo y se pinta despues (drawGuestBubble)
static char gvSay[128];
static int gvSayX = 0, gvSayTop = 0;
static uint32_t gvSayAt = 0;  // cuando hablo por ultima vez

static void gvSayLater(const char *s, int x, int top) {
  snprintf(gvSay, sizeof(gvSay), "%s", s);
  gvSayX = x;
  gvSayTop = top;
  gvSayAt = millis();
}

void drawGuestBubble() {
  if (!gvSay[0]) return;
  gvBubble(gvSay, gvSayX, gvSayTop);
  gvSay[0] = 0;
}

static void gvDrawReport(uint32_t now) {
  const GuestReport &r = gvPlayingReport;
  uint32_t t = now - gvReportAt;
  int dir = gvReportStop < CX ? 1 : -1;
  int x = gvReportStop;
  uint8_t act = PMD_IDLE;
  if (t < 1850) {
    x -= dir * (int)(154 * (1850 - t) / 1850);
    act = dir > 0 ? PMD_WALKR : PMD_WALKL;
  } else if (t > 9400) {
    x -= dir * (int)((t - 9400) * 154 / 2200);
    act = dir > 0 ? PMD_WALKL : PMD_WALKR;
  }
  gvSprite(mailPmd, r.dex, act, x, visitorGround(4), t, visitorScale(mailPmd));
  if (t >= 1000 && t < 4500) gvSayLater(T(S_GS_BACK), x, gPmdTopY);
  else if (t >= 4500 && t <= 9400 && !r.met) gvReportRead = true;  // no llego a entrar: solo "我回来了"
  else if (t >= 4500 && t <= 9400) {
    char line[96];
    unsigned n = guestReportNumber(r.mode, r.start, r.end);
    const char *s = T(S_GS_BEDS);
    if (r.mode == GS_WORK) {
      snprintf(line, sizeof(line), T(S_GS_BRICKS), n);
      s = line;
    } else if (r.mode == GS_STAY) {
      snprintf(line, sizeof(line), T(S_GS_GOALS), n);
      s = line;
    }
    gvSayLater(s, x, gPmdTopY);
    gvReportRead = true;
  }
}

void drawGuestVisitor(uint32_t now) {
  gv.drawn = false;
  gvSay[0] = 0;
  int oldX = gPmdTopX, oldY = gPmdTopY;
  if (pet.ceremony) {  // en una despedida en el patio, quieto, mirando
    if (gv.dex && !gv.leaving) gvSprite(guestPmd, gv.dex, PMD_IDLE, (int)gv.x, visitorGround(4), now, visitorScale(guestPmd));
    gPmdTopX = oldX;
    gPmdTopY = oldY;
    return;
  }
  if ((!gv.dex && !guestReportOn()) || gs.on || !gvCanShow()) return;
  if (guestReportOn()) {
    gvDrawReport(now);
  } else if (gv.dex && (gv.leaving || guestHost().on)) {
    int x = (int)gv.x;
    gvSprite(guestPmd, gv.dex, gv.act, x, visitorGround(4), now, visitorScale(guestPmd));
    bool inside = x > 44 && x < 422;
    if (inside && !gv.leaving && !guestHost().greeted && guestMainVisible()) {
      gv.helloUntil = now + 8000;
      guestMarkGreeted();
      if (!gvAlone()) showEmote(EMO_HEART, 3200);
    }
    if (gv.leaving && inside) gvSayLater(T(S_GS_BYE), x, gPmdTopY);
    else if (inside && (int32_t)(gv.waitUntil - now) > 0 && gv.waitUntil) gvSayLater(T(S_GS_WAIT), x, gPmdTopY);
    else if (inside && (int32_t)(gv.helloUntil - now) > 0 && gv.helloUntil) {
      char line[128];
      snprintf(line, sizeof(line), T(S_GS_WELCOME), guestFriendName(guestHost().from), dexName(gv.dex));
      gvSayLater(line, x, gPmdTopY);
    }
    gv.drawn = !gv.leaving && inside;
    gv.drawnX = x;
  }
  gPmdTopX = oldX;
  gPmdTopY = oldY;
}

bool guestVisitorTap(int16_t x, int16_t y) {
  // empezo sobre el invitado (touchOnGuest): cuenta aunque al soltar ya haya andado un poco
  if (!gv.drawn || !gvCanStart() || gs.on || guestReportOn() || !guestHost().on || gvOnCta(x, y) ||
      pet.evolving() || mailPanelOpen() || grassHitAt(x, y) || !(touchOnGuest || (!touchOnMail && guestTouchAt(x, y))))
    return false;  // empezo en el mensajero: aunque el invitado se acerque, el toque es del mensajero
  if (gvAlone()) gv.waitUntil = millis() + 3500;
  else if (mailVisitorBusy()) gv.helloUntil = millis() + 3000;  // con correo ya abierto, solo saluda (un juego lo cortaria)
  else {
    uint8_t mode = guestHost().mode;
    if (pet.sleeping) mode = GS_NIGHT;
    else if (mode == GS_NIGHT && guestNow() / 3600 % 24 < 19) mode = GS_STAY;
    guestStartScene(mode);
  }
  return true;
}

static void gsKick(int x, int y, uint32_t t) {
  gs.shot = true;
  gs.shotAt = t;
  gs.kickX = x;
  gs.kickY = y;
}

static void gsBallGame(uint32_t t) {
  drawBackground();
  uint16_t grass = C565(0x74, 0xb6, 0x74), chalk = C565(0xd8, 0xeb, 0xbc);
  gfx->fillRect(0, 297, 466, 169, grass);
  gfx->drawLine(37, 357, 429, 357, chalk);
  gfx->drawEllipse(232, 334, 46, 16, chalk);
  // La red queda detras de los postes y de la pelota.
  uint16_t net = C565(0xb5, 0xcc, 0xcc);
  for (int x = 365; x <= 422; x += 9) gfx->drawLine(x, 238, x - 6, 297, net);
  for (int y = 245; y < 297; y += 9) gfx->drawFastHLine(359, y, 64, net);
  gfx->fillRect(356, 234, 5, 65, UI_WHITE);
  gfx->fillRect(419, 234, 5, 65, UI_WHITE);
  gfx->fillRect(356, 234, 68, 5, UI_WHITE);

  const int left = 106, right = 265;
  if (!gs.shot && t >= 8750) gsKick(right, 265, 8750);
  bool goal = gs.shot && t - gs.shotAt >= 1150;
  uint8_t action = goal ? PMD_HOP : PMD_IDLE;
  int bounce = goal ? (int)(9 * fabsf(sinf((t - gs.shotAt) / 170.0f))) : 0;
  gvSprite(pmd, pet.speciesId, action, left, 320 - bounce, t, 3);
  gvSprite(guestPmd, guestHost().dex, action, right, 316 - bounce, t, 3);

  if (gs.shot) {
    float f = fminf((t - gs.shotAt) / 1150.0f, 1.0f);
    gs.ballX = gs.kickX + (int)((395 - gs.kickX) * f);
    gs.ballY = gs.kickY + (int)((278 - gs.kickY) * f - 70 * sinf(f * PI));
  } else {
    float f = (t % 1750) / 1750.0f;
    if ((t / 1750) % 2) f = 1 - f;
    gs.ballX = left + (int)((right - left) * f);
    gs.ballY = 265 - (int)(82 * fabsf(sinf(f * PI)));
  }
  drawMap(SPR_ICON_PLAY, 16, gs.ballX - 16, gs.ballY - 16, 2, false);
  if (goal) fpFireworks(361, 190, (t - gs.shotAt - 1150) % 2100);
}

static void gsBrick(int x, int y, int w, int h) {
  gfx->fillRect(x, y, w, h, C565(0x87, 0x45, 0x37));
  gfx->fillRect(x + 1, y + 1, w - 2, h - 3, C565(0xc9, 0x74, 0x50));
  gfx->drawFastHLine(x + 2, y + 1, w - 4, C565(0xe2, 0x99, 0x69));
}

static void gsHardHat(int x, int y) {
  // La parte plana y la visera tapan el borde inferior del casco.
  uint16_t yellow = C565(0xff, 0xc4, 0x3d);
  gfx->fillRoundRect(x - 16, y - 14, 32, 19, 10, yellow);
  gfx->fillRect(x - 16, y - 5, 32, 9, yellow);
  gfx->fillRect(x - 3, y - 15, 6, 12, C565(0xff, 0xe3, 0x75));
  gfx->fillRoundRect(x - 21, y, 42, 5, 2, C565(0xe9, 0x90, 0x24));
}

static void gsCarrier(PmdMon &m, int16_t dex, uint32_t phase, uint32_t t, int ground, bool hop, int load) {
  uint32_t step = phase % 4400;
  bool loaded = step < 2200;
  float f = loaded ? step / 2200.0f : (4400 - step) / 2200.0f;
  int x = 108 + (int)(238 * f);
  if (hop) ground -= (int)(12 * fabsf(sinf((t - gs.hopAt) / 145.0f)));
  uint8_t act = hop ? PMD_HOP : (loaded ? PMD_WALKR : PMD_WALKL);
  gvSprite(m, dex, act, x, ground, t, 3);
  int topX = gPmdTopX, topY = gPmdTopY;
  gsHardHat(topX, topY);
  if (loaded) {
    gsBrick(topX - 16, topY - 22, 16, 8);
    gsBrick(topX, topY - 22, 16, 8);
    if (load == 3) gsBrick(topX - 8, topY - 30, 16, 8);
  }
}

static void gsBuilding(uint32_t t) {
  drawBackground();
  gfx->fillRect(0, 307, 466, 159, C565(0xce, 0xb4, 0x8b));
  for (int row = 0; row < 4; row++)
    for (int col = 0; col < 4 - row; col++) gsBrick(32 + col * 17 + row * 8, 316 - row * 10, 17, 10);

  uint32_t wall = guestNow();
  const GuestHere &h = guestHost();
  int progress = guestWorkProgress(h.since, guestHourToWall(h.end, wall), wall);
  int deliveries = t / 2200;
  int bricks = progress * 48 / 1000 + deliveries * 2 + deliveries / 2 + gs.extra;
  // Las hileras de la estancia siguen creciendo aunque la pantalla se apague.
  gfx->fillRect(327, 305, 113, 7, C565(0x95, 0x90, 0x82));
  int rows = bricks / 6;
  if (gs.row >= 0 && gs.row != rows) gs.hopAt = t;
  gs.row = rows;
  for (int i = 0; i < bricks && i < 90; i++) {
    int row = i / 6;
    gsBrick(332 + (i % 6) * 16 + (row & 1) * 6, 296 - row * 9, 16, 9);
  }
  bool hop = gs.hopAt && t - gs.hopAt < 940;
  gsCarrier(pmd, pet.speciesId, t, t, 306, hop, 2);
  gsCarrier(guestPmd, h.dex, t + 2200, t, 340, hop, 3);
  if (gs.sparkleAt && t - gs.sparkleAt < 700)
    fpFireworks(76, 268, (t - gs.sparkleAt) / 2);
}

static void gsBed(int x, uint16_t wood, uint16_t linen) {
  gfx->fillRoundRect(x - 66, 230, 132, 76, 10, wood);
  gfx->fillRoundRect(x - 62, 244, 124, 72, 10, linen);
  gfx->fillRoundRect(x - 39, 246, 78, 28, 10, UI_WHITE);
  gfx->fillRect(x - 60, 306, 9, 27, wood);
  gfx->fillRect(x + 51, 306, 9, 27, wood);
}

static void gsBlanket(int x, uint16_t cover, uint16_t trim, uint16_t wood) {
  gfx->fillRoundRect(x - 61, 282, 122, 35, 8, cover);
  gfx->drawFastHLine(x - 55, 286, 110, trim);
  for (int col = -36; col <= 36; col += 24) gfx->fillRect(x + col, 299, 4, 4, trim);
  gfx->fillRoundRect(x - 66, 313, 132, 10, 4, wood);
}

static void gsBedroom(uint32_t t) {
  uint16_t wall = gs.lamp ? C565(0x27, 0x39, 0x5c) : C565(0x11, 0x1c, 0x35);
  uint16_t wood = gs.lamp ? C565(0x8b, 0x58, 0x40) : C565(0x55, 0x3c, 0x3c);
  uint16_t floor = gs.lamp ? C565(0xad, 0x80, 0x59) : C565(0x64, 0x52, 0x4c);
  gfx->fillScreen(wall);
  gfx->fillRect(0, 292, 466, 174, floor);
  for (int y = 307; y < 466; y += 32) {
    gfx->drawFastHLine(0, y, 466, wood);
    for (int x = ((y - 307) / 32 % 2) * 65; x < 466; x += 130) gfx->drawFastVLine(x, y, 32, wood);
  }
  // Una ventana al cielo de noche.
  gfx->fillRoundRect(147, 68, 172, 97, 7, wood);
  uint16_t sky = C565(0x10, 0x1c, 0x40);
  gfx->fillRect(154, 75, 158, 83, sky);
  gfx->fillCircle(266, 100, 18, C565(0xfb, 0xe9, 0xb2));
  gfx->fillCircle(275, 95, 16, sky);
  uint16_t stars = gs.lamp ? C565(0xb0, 0xbc, 0xce) : UI_WHITE;
  for (int i = 0; i < 9; i++) {
    int x = 165 + i * 31 % 140, y = 85 + i * 19 % 65;
    if (abs(x - 267) > 19 || abs(y - 100) > 19) gfx->fillCircle(x, y, 1 + (i % 3 == 0), stars);
  }
  gfx->fillRect(230, 75, 5, 83, wood);
  gfx->fillRect(154, 119, 158, 4, wood);
  gfx->fillRect(143, 160, 180, 6, wood);
  if (gs.lamp)
    for (int i = 1; i <= 6; i++)
      gfx->fillCircle(CX, 225, 67 - 8 * i, lerp565(wall, C565(0xff, 0xbd, 0x63), i, 13));

  uint16_t linen = lerp565(wood, UI_WHITE, 3, 5);
  gsBed(130, wood, linen);
  gsBed(336, wood, linen);
  gfx->fillRect(210, 278, 46, 40, wood);
  gfx->fillRoundRect(205, 273, 56, 9, 3, lerp565(wood, UI_WHITE, 1, 5));
  gfx->fillRect(CX - 3, 234, 6, 37, linen);
  gfx->fillEllipse(CX, 271, 16, 3, wood);
  gfx->fillTriangle(CX, 195, CX - 23, 241, CX + 23, 241, gs.lamp ? C565(0xff, 0xd4, 0x7a) : wood);

  gvSprite(pmd, pet.speciesId, PMD_SLEEP, 130, 300, t, 2);
  gvSprite(guestPmd, guestHost().dex, PMD_SLEEP, 336, 300, t, 2);
  gsBlanket(130, gs.lamp ? 0x5496 : 0x32af, linen, wood);
  gsBlanket(336, gs.lamp ? 0xa4d7 : 0x62b1, linen, wood);
}

void guestSceneTap(int16_t x, int16_t y) {
  if (!gs.on) return;
  uint32_t t = millis() - gs.start;
  if (gs.mode == GS_STAY && abs(x - gs.ballX) < 36 && abs(y - gs.ballY) < 36) {
    gsKick(gs.ballX, gs.ballY, t);
  } else if (gs.mode == GS_WORK && x >= 22 && x <= 112 && y >= 267 && y <= 340) {
    if (gs.extra < 18) gs.extra++;
    gs.sparkleAt = t;
  } else if (gs.mode == GS_NIGHT && abs(x - CX) <= 33 && y >= 190 && y <= 276) {
    gs.lamp = !gs.lamp;
  }
}

void renderGuestScene(uint32_t now) {
  int oldX = gPmdTopX, oldY = gPmdTopY;
  uint32_t t = now - gs.start;
  if (gs.mode == GS_NIGHT) gsBedroom(t);
  else if (gs.mode == GS_WORK) gsBuilding(t);
  else gsBallGame(t);
  gPmdTopX = oldX;
  gPmdTopY = oldY;
  gfx->flush();
}
