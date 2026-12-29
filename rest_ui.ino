// Descanso de los padres (playtimer.h): candado en ajustes, teclado de codigo, pagina de los padres y pantalla de descanso.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

enum : uint8_t { PIN_NONE = 0, PIN_SET1, PIN_SET2, PIN_ENTER, PIN_UNLOCK, PIN_CHG1, PIN_CHG2 };

static const uint16_t PT_PLAY_OPTS[] = { 0, 5, 10, 15, 20, 30, 45, 60, 90, 120, 180, 240 };
static const uint16_t PT_REST_OPTS[] = { 5, 10, 15, 30, 45, 60, 90, 120, 240, 480, 720 };
#define PT_PLAY_N (int)(sizeof(PT_PLAY_OPTS) / sizeof(PT_PLAY_OPTS[0]))
#define PT_REST_N (int)(sizeof(PT_REST_OPTS) / sizeof(PT_REST_OPTS[0]))

// candado en los ajustes (screens.ino) y abajo en la pantalla de descanso
#define PT_SET_LOCK_X 318
#define PT_SET_LOCK_Y 42
#define PT_SET_LOCK_W 36
#define PT_SET_LOCK_H 32
#define PT_REST_LOCK_X 207
#define PT_REST_LOCK_Y 368
#define PT_REST_LOCK_W 52
#define PT_REST_LOCK_H 40

// teclado numerico (3 x 4)
#define PT_PIN_X0 105
#define PT_PIN_Y0 146
#define PT_PIN_SX 88
#define PT_PIN_SY 58
#define PT_PIN_KW 80
#define PT_PIN_KH 50

// pagina de los padres
#define PT_ROW1_Y 120
#define PT_ROW2_Y 202
#define PT_ROW_H 48
#define PT_MINUS_X 76
#define PT_PLUS_X 326
#define PT_PM_W 64
#define PT_ACT_Y 272
#define PT_ACT_H 52
#define PT_START1_X 113
#define PT_START1_W 240
#define PT_START2_X 80
#define PT_STOP2_X 238
#define PT_ACT2_W 148
#define PT_CHG_X 103
#define PT_CHG_Y 340
#define PT_CHG_W 260
#define PT_CHG_H 44

static uint8_t ptPinMode = PIN_NONE;
static char ptPinBuf[5] = "";
static char ptPinFirst[5] = "";
static uint8_t ptPinLen = 0;
static StrId ptPinMsg = STR_COUNT;
static uint32_t ptPinAt = 0;

static bool ptParentOpen = false;
static uint8_t ptPlayIdx = 5;  // 30 min
static uint8_t ptRestIdx = 3;  // 30 min
static uint32_t ptParentAt = 0;

bool restActive() { return playTimerPhase() == PT_REST && !pet.awaitingStarter(); }
bool pinPadOpen() { return ptPinMode != PIN_NONE; }
bool restUiOpen() { return ptParentOpen || ptPinMode != PIN_NONE; }

static void ptOpenPin(uint8_t mode, StrId msg = STR_COUNT) {
  ptPinMode = mode;
  ptPinLen = 0;
  ptPinBuf[0] = '\0';
  ptPinMsg = msg;
  ptPinAt = millis();
  screenKeyValid = false;
}

static void ptOpenParent() {
  ptPinMode = PIN_NONE;
  clockOpen = statsOpen = false;
  ptParentOpen = true;
  ptParentAt = millis();
  screenKeyValid = false;
}

void restOpenFromSettings() {
  ptPinFirst[0] = '\0';
  ptOpenPin(playPinSet() ? PIN_ENTER : PIN_SET1);
}

void restOnStopped() {
  if (ptPinMode == PIN_UNLOCK) ptPinMode = PIN_NONE;
  screenKeyValid = false;
  pet.setGuardian(usbPresent() && idleSince(millis(), lastUserAt) > 10UL * 60 * 1000);
}

void restOnCleared() {
  ptPinMode = PIN_NONE;
  ptParentOpen = false;
  screenKeyValid = false;
  pet.setGuardian(usbPresent() && idleSince(millis(), lastUserAt) > 10UL * 60 * 1000);
}

// candado dibujado con rectangulos y circulos (ajustes y pantalla de descanso)
void drawPadlock(int x, int y, int w, int h, uint16_t fill, uint16_t border, uint16_t fg) {
  gfx->fillRoundRect(x, y, w, h, 8, fill);
  gfx->drawRoundRect(x, y, w, h, 8, border);
  int cx = x + w / 2, cy = y + h / 2;
  gfx->drawCircle(cx, cy - 4, 5, fg);
  gfx->drawCircle(cx, cy - 4, 4, fg);
  gfx->fillRoundRect(cx - 7, cy - 3, 14, 11, 2, fg);
  gfx->fillCircle(cx, cy + 2, 2, fill);
}

// lo que esta a medias y conviene dejar acabar antes de poner el descanso (hasta PT_GRACE_S)
static bool playTimerBusy() {
  // fpWaitHost: tambien mientras ayudo en su gimnasio, hasta que acaba
  return fpTr.active() || fpIn != FPI_NONE || fpWaitHost >= 0 || fpGift.on || (fpFi >= 0 && fpStage == FP_PLAY) ||
         (linkActive() && (linkPairing().busy() || linkSending())) ||
         micOn() || vozBusy() || audioBusy() ||
         sportsBusy() ||
         (gymsOpen && (gyStage == GY_WAIT || (gyFriend >= 0 && gyStage == GY_TEAM) ||
                       (gyStage == GY_ORDER && (gyFriend >= 0 || (gyLeague && lgMember > 0))))) ||
         funHalfDone() ||
         hatchOn() || pet.evolving() || pet.ceremony != CER_NONE;
}

// al entrar en descanso: cierra toda pagina, dialogo, teclado, radio y portal con sus propias funciones
static void restCloseEverything() {
  if (wifiPortalActive()) wifiPortalStop();
  // lo que se corta a medias no le cuesta nada: antes de cerrar, que luego ya no se sabe
  funGiveBack();
  gymsGiveBack();
  friendOverlaySwipe();  // al amigo, con la radio aun encendida: un no a lo que pregunta, o que ya no le ayudo
  if (shopOpen) closeShop();
  if (farmOpen) closeFarm();
  if (chOpen) sportsSwipe(1);  // si espera a que un amigo conteste, se lo dice
  if (chOpen) closeSports();
  if (gymsOpen) closeGyms();  // si el amigo espera mi equipo, se lo dice
  if (linkOpen || linkActive()) closeLink();
  if (mapbookOpen) closeMapbook();
  if (funOpen) closeFun();
  if (friendsOpen) closeFriends();
  hubOpen = false;
  if (galleryOpen) {
    galleryOpen = false;
    galleryDetail = 0;
    galleryPmd.unload();
  }
  if (guestSceneOn()) guestStopScene();
  if (eggsAsking()) eggsCancel();
  if (tripAsking()) tripCancelAsk();
  if (mailPanelOpen()) {
    if (mv.invite) {
      muDeclineAsk = false;
      mv.phase = MV_WAIT;
      mv.t0 = millis();
    } else {
      mv.until = millis();
      mv.phase = MV_STAY;
    }
  }
  cardOpen = false;
  kbOpen = false;
  clockOpen = false;
  statsOpen = false;
  backupAsk = BK_NONE;
  feedMenuUntil = 0;
  actionUntil = 0;
  confirmUntil = 0;
  choiceKind = 0;
  reportPending = false;
  ptParentOpen = false;
  ptPinMode = PIN_NONE;
  screenKeyValid = false;
  tapGuard(600);
}

void restTimerTick(uint32_t now) {
  // tiempos muertos del teclado (30 s) y de la pagina de los padres (60 s)
  if (ptPinMode != PIN_NONE && (int32_t)(now - ptPinAt) >= 30000) {
    ptPinMode = PIN_NONE;
    screenKeyValid = false;
  }
  if (ptParentOpen && ptPinMode == PIN_NONE && (int32_t)(now - ptParentAt) >= 60000) {
    ptParentOpen = false;
    screenKeyValid = false;
  }

  // apagada tambien se llama: si al acabar no se pudo borrar, playTimerTick lo repite
  static uint32_t lastTick = 0;
  if (now - lastTick < 1000 && !(playTimerPhase() == PT_PLAY && playTimerLeft() == 0)) return;
  lastTick = now;

  const bool on = playTimerPhase() != PT_OFF;
  PlayEvent ev = playTimerTick(now, on ? rtcEpoch() : 0, on && playTimerBusy());
  if (ev == PTE_WARN5) {
    toast(T(S_PT_WARN5));
    if (!screenOff) sfxPlay(SFX_TAP);
  } else if (ev == PTE_WARN1) {
    toast(T(S_PT_WARN1));
    if (!screenOff) sfxPlay(SFX_TAP);
  } else if (ev == PTE_REST) {
    restCloseEverything();
    pet.setGuardian(true, true);
    if (!screenOff) wakeScreen(now);
  } else if (ev == PTE_FREE) {
    restOnStopped();
    if (!screenOff) {
      toast(T(S_PT_DONE));
      sfxPlay(SFX_HEART);
    }
  }
}

// ---------- formato de tiempos ----------

static void ptFmtDur(char *out, size_t n, uint16_t mins) {
  if (mins == 0) snprintf(out, n, "%s", T(S_PT_NOW));
  else if (mins < 60) snprintf(out, n, T(S_MINS_FMT), (unsigned)mins);
  else if (mins % 60 == 0) snprintf(out, n, T(S_HOURS_FMT), (unsigned)(mins / 60));
  else snprintf(out, n, T(S_PT_HM_FMT), (unsigned)(mins / 60), (unsigned)(mins % 60));
}

static void ptFmtBack(char *out, size_t n, uint32_t secs) {
  uint32_t mins = (secs + 59u) / 60u;
  if (mins < 1u) mins = 1u;
  if (mins <= 60u) snprintf(out, n, T(S_PT_BACK_M_FMT), (unsigned)mins);
  else if (mins % 60u == 0u) snprintf(out, n, T(S_PT_BACK_H_FMT), (unsigned)(mins / 60u));
  else snprintf(out, n, T(S_PT_BACK_HM_FMT), (unsigned)(mins / 60u), (unsigned)(mins % 60u));
}

// ---------- pantalla: teclado numerico ----------

static void renderPinPad() {
  pageBlank();
  StrId titleId = (ptPinMode == PIN_SET1 || ptPinMode == PIN_CHG1) ? S_PT_CHOOSE
                  : (ptPinMode == PIN_SET2 || ptPinMode == PIN_CHG2) ? S_PT_AGAIN
                                                                     : S_PT_CODE;
  gfx->setTextColor(UI_INK);
  fitText(T(titleId), CX, 44, roomAt(44, 14), 2);

  // cifras escritas como puntos (nunca en claro)
  for (int i = 0; i < 4; i++) {
    int dx = CX - 45 + i * 30;
    if (i < ptPinLen) gfx->fillCircle(dx, 84, 8, UI_INK);
    else gfx->drawCircle(dx, 84, 8, UI_INK);
  }

  if (ptPinMsg != STR_COUNT) {
    gfx->setTextColor(UI_BAR_BAD);
    fitText(T(ptPinMsg), CX, 112, roomAt(112, 14), 2);
  }

  static const char *const KEYS[12] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "<-", "0", "OK" };
  for (int i = 0; i < 12; i++) {
    int x = PT_PIN_X0 + (i % 3) * PT_PIN_SX;
    int y = PT_PIN_Y0 + (i / 3) * PT_PIN_SY;
    bool sp = (i == 9 || i == 11);
    gfx->fillRoundRect(x, y, PT_PIN_KW, PT_PIN_KH, 10, sp ? UI_BAR_WARN : UI_WHITE);
    gfx->drawRoundRect(x, y, PT_PIN_KW, PT_PIN_KH, 10, UI_INK);
    gfx->setTextColor(UI_INK);
    uint8_t z = sp ? 2 : 3;
    setSize(z);
    setCur(x + (PT_PIN_KW - textW(KEYS[i], z)) / 2, y + (PT_PIN_KH - 7 * z) / 2);
    printT(KEYS[i]);
  }

  gfx->flush();
}

static void ptPinSubmit() {
  if (ptPinLen != 4) return;
  ptPinBuf[4] = '\0';
  if (ptPinMode == PIN_SET1 || ptPinMode == PIN_CHG1) {
    char pasos[8];
    snprintf(pasos, sizeof(pasos), "%04u", phoneStepsCode());
    if (!strcmp(ptPinBuf, pasos)) {  // ese lo ven los niños en las estadisticas
      ptOpenPin(ptPinMode, S_PT_OTHER);
      sfxPlay(SFX_DENY);
      return;
    }
    memcpy(ptPinFirst, ptPinBuf, 5);
    ptOpenPin(ptPinMode == PIN_SET1 ? PIN_SET2 : PIN_CHG2);
    return;
  }
  if (ptPinMode == PIN_SET2 || ptPinMode == PIN_CHG2) {
    if (memcmp(ptPinBuf, ptPinFirst, 4) != 0) {
      ptPinFirst[0] = '\0';
      ptOpenPin(ptPinMode == PIN_SET2 ? PIN_SET1 : PIN_CHG1, S_PT_MISMATCH);
      sfxPlay(SFX_DENY);
      return;
    }
    bool chg = ptPinMode == PIN_CHG2;
    if (!playPinPut(ptPinBuf)) {
      toast(T(S_NAME_FAIL));
      sfxPlay(SFX_DENY);
      ptOpenPin(chg ? PIN_CHG1 : PIN_SET1);
      return;
    }
    sfxPlay(SFX_TAP);
    if (chg) {
      ptPinMode = PIN_NONE;
      ptParentAt = millis();
      toast(T(S_PT_CODE_OK));
      screenKeyValid = false;
    } else {
      ptOpenParent();
    }
    return;
  }
  PinResult r = playPinTry(ptPinBuf, millis());
  if (r == PIN_OK) {
    if (ptPinMode == PIN_UNLOCK && !playTimerStop()) {  // sin guardarlo, al reiniciar volveria: sigue el teclado
      toast(T(S_NAME_FAIL));
      sfxPlay(SFX_DENY);
      ptOpenPin(PIN_UNLOCK);
      return;
    }
    sfxPlay(SFX_TAP);
    if (ptPinMode == PIN_UNLOCK) {
      restOnStopped();
    } else {
      ptOpenParent();
    }
  } else {
    sfxPlay(SFX_DENY);
    ptPinLen = 0;
    ptPinBuf[0] = '\0';
    ptPinMsg = (r == PIN_WAIT) ? S_PT_WAIT : S_PT_WRONG;
    screenKeyValid = false;
  }
}

static void ptPinTap(int16_t x, int16_t y) {
  ptPinAt = millis();
  if (x < PT_PIN_X0 || y < PT_PIN_Y0) return;
  int col = (x - PT_PIN_X0) / PT_PIN_SX;
  int row = (y - PT_PIN_Y0) / PT_PIN_SY;
  if (col < 0 || col >= 3 || row < 0 || row >= 4) return;
  if (x >= PT_PIN_X0 + col * PT_PIN_SX + PT_PIN_KW || y >= PT_PIN_Y0 + row * PT_PIN_SY + PT_PIN_KH) return;
  int idx = row * 3 + col;
  if (idx == 9) {  // <-
    if (ptPinLen > 0) {
      ptPinBuf[--ptPinLen] = '\0';
      ptPinMsg = STR_COUNT;
      screenKeyValid = false;
    }
    sfxPlay(SFX_TAP);
  } else if (idx == 11) {  // OK
    ptPinSubmit();
  } else {
    char d = (idx == 10) ? '0' : (char)('1' + idx);
    if (ptPinLen < 4) {
      ptPinBuf[ptPinLen++] = d;
      ptPinBuf[ptPinLen] = '\0';
      ptPinMsg = STR_COUNT;
      screenKeyValid = false;
    }
    sfxPlay(SFX_TAP);
  }
}

// ---------- pantalla: pagina de los padres ----------

static void ptStepRow(int y, const char *label, const char *val) {
  gfx->setTextColor(UI_INK);
  fitText(label, CX, y - 22, 300, 2);
  const int xs[2] = { PT_MINUS_X, PT_PLUS_X };
  const char *sg[2] = { "-", "+" };
  for (int i = 0; i < 2; i++) {
    gfx->fillRoundRect(xs[i], y, PT_PM_W, PT_ROW_H, 12, UI_WHITE);
    gfx->drawRoundRect(xs[i], y, PT_PM_W, PT_ROW_H, 12, UI_INK);
    gfx->setTextColor(UI_INK);
    setSize(3);
    setCur(xs[i] + (PT_PM_W - textW(sg[i], 3)) / 2, y + (PT_ROW_H - 21) / 2);
    printT(sg[i]);
  }
  gfx->setTextColor(UI_INK);
  fitText(val, CX, y + 13, 174, 3);
}

static void renderParent() {
  pageBlank();
  gfx->setTextColor(UI_INK);
  fitText(T(S_PT_TITLE), CX, 38, roomAt(38, 21), 3);

  PlayPhase ph = playTimerPhase();
  if (ph != PT_OFF) {
    char dur[32], line[48];
    uint32_t mins = (playTimerLeft() + 59u) / 60u;
    if (mins < 1u) mins = 1u;
    ptFmtDur(dur, sizeof(dur), (uint16_t)mins);
    snprintf(line, sizeof(line), "%s: %s", T(ph == PT_PLAY ? S_PT_PLAY : S_PT_REST), dur);
    gfx->setTextColor(UI_BAR_OK);
    fitText(line, CX, 70, roomAt(70, 14), 2);
  }

  char v1[32], v2[32];
  ptFmtDur(v1, sizeof(v1), PT_PLAY_OPTS[ptPlayIdx]);
  ptFmtDur(v2, sizeof(v2), PT_REST_OPTS[ptRestIdx]);
  ptStepRow(PT_ROW1_Y, T(S_PT_PLAY), v1);
  ptStepRow(PT_ROW2_Y, T(S_PT_REST), v2);

  if (ph == PT_OFF) {
    gfx->fillRoundRect(PT_START1_X, PT_ACT_Y, PT_START1_W, PT_ACT_H, 14, UI_BAR_OK);
    gfx->drawRoundRect(PT_START1_X, PT_ACT_Y, PT_START1_W, PT_ACT_H, 14, UI_INK);
    gfx->setTextColor(UI_WHITE);
    fitText(T(S_PT_START), CX, PT_ACT_Y + 15, PT_START1_W - 16, 3);
  } else {
    gfx->fillRoundRect(PT_START2_X, PT_ACT_Y, PT_ACT2_W, PT_ACT_H, 14, UI_BAR_OK);
    gfx->drawRoundRect(PT_START2_X, PT_ACT_Y, PT_ACT2_W, PT_ACT_H, 14, UI_INK);
    gfx->setTextColor(UI_WHITE);
    fitText(T(S_PT_START), PT_START2_X + PT_ACT2_W / 2, PT_ACT_Y + 15, PT_ACT2_W - 14, 3);

    gfx->fillRoundRect(PT_STOP2_X, PT_ACT_Y, PT_ACT2_W, PT_ACT_H, 14, UI_BAR_BAD);
    gfx->drawRoundRect(PT_STOP2_X, PT_ACT_Y, PT_ACT2_W, PT_ACT_H, 14, UI_INK);
    gfx->setTextColor(UI_WHITE);
    fitText(T(S_PT_STOP), PT_STOP2_X + PT_ACT2_W / 2, PT_ACT_Y + 15, PT_ACT2_W - 14, 3);
  }

  gfx->fillRoundRect(PT_CHG_X, PT_CHG_Y, PT_CHG_W, PT_CHG_H, 12, UI_WHITE);
  gfx->drawRoundRect(PT_CHG_X, PT_CHG_Y, PT_CHG_W, PT_CHG_H, 12, UI_INK);
  gfx->setTextColor(UI_INK);
  fitText(T(S_PT_CHG), CX, PT_CHG_Y + 15, PT_CHG_W - 16, 2);

  gfx->flush();
}

static void ptParentTap(int16_t x, int16_t y) {
  ptParentAt = millis();
  if (y >= PT_ROW1_Y && y < PT_ROW1_Y + PT_ROW_H) {
    if (x >= PT_MINUS_X && x < PT_MINUS_X + PT_PM_W && ptPlayIdx > 0) {
      ptPlayIdx--;
      sfxPlay(SFX_TAP);
      screenKeyValid = false;
    } else if (x >= PT_PLUS_X && x < PT_PLUS_X + PT_PM_W && ptPlayIdx < PT_PLAY_N - 1) {
      ptPlayIdx++;
      sfxPlay(SFX_TAP);
      screenKeyValid = false;
    }
    return;
  }
  if (y >= PT_ROW2_Y && y < PT_ROW2_Y + PT_ROW_H) {
    if (x >= PT_MINUS_X && x < PT_MINUS_X + PT_PM_W && ptRestIdx > 0) {
      ptRestIdx--;
      sfxPlay(SFX_TAP);
      screenKeyValid = false;
    } else if (x >= PT_PLUS_X && x < PT_PLUS_X + PT_PM_W && ptRestIdx < PT_REST_N - 1) {
      ptRestIdx++;
      sfxPlay(SFX_TAP);
      screenKeyValid = false;
    }
    return;
  }
  if (y >= PT_ACT_Y && y < PT_ACT_Y + PT_ACT_H) {
    bool running = playTimerPhase() != PT_OFF;
    bool hitStart = running ? (x >= PT_START2_X && x < PT_START2_X + PT_ACT2_W)
                            : (x >= PT_START1_X && x < PT_START1_X + PT_START1_W);
    bool hitStop = running && (x >= PT_STOP2_X && x < PT_STOP2_X + PT_ACT2_W);
    if (hitStart) {
      if (playTimerStart(PT_PLAY_OPTS[ptPlayIdx], PT_REST_OPTS[ptRestIdx], millis(), rtcEpoch())) {
        ptParentOpen = false;
        screenKeyValid = false;
        toast(T(S_PT_STARTED));
        sfxPlay(SFX_TAP);
      } else {
        toast(T(S_NAME_FAIL));
        sfxPlay(SFX_DENY);
      }
    } else if (hitStop) {
      if (playTimerStop()) {
        restOnStopped();
        tapGuard(600);  // "EMPEZAR" ocupa su sitio: un doble toque la volvia a poner en marcha
        toast(T(S_PT_STOPPED));
        sfxPlay(SFX_TAP);
      } else {
        toast(T(S_NAME_FAIL));
        sfxPlay(SFX_DENY);
      }
    }
    return;
  }
  if (y >= PT_CHG_Y && y < PT_CHG_Y + PT_CHG_H && x >= PT_CHG_X && x < PT_CHG_X + PT_CHG_W) {
    ptPinFirst[0] = '\0';
    ptOpenPin(PIN_CHG1);
    sfxPlay(SFX_TAP);
  }
}

// ---------- pantalla: descanso ----------

void renderRest() {
  if (ptPinMode != PIN_NONE) {
    renderPinPad();
    return;
  }
  const uint16_t bg = C565(0x10, 0x18, 0x28);
  const uint16_t fg = C565(0xd4, 0xdf, 0xf2);
  const uint16_t sub = C565(0x8c, 0xa0, 0xc2);
  gfx->fillScreen(RGB565_BLACK);
  gfx->fillCircle(CX, CY, 231, bg);

  // estrellas quietas para una pantalla de noche barata de dibujar
  for (auto &s : STARS) gfx->fillCircle(s[0], s[1], 2, C565(0x3a, 0x4c, 0x6e));

  gfx->setTextColor(fg);
  fitText(T(S_PT_REST_TITLE), CX, 52, roomAt(52, 21), 3);

  // el compañero dormido (fotograma 0: estatico, no repinta cada frame)
  if (!pet.vacant) {
    if (pet.isEgg()) {
      drawMap(SPR_EGG, SPRITE_H, CX - 48, 138, 3, false);
    } else if (pmd.loaded) {
      drawPmdAct(pmd.has(PMD_SLEEP) ? PMD_SLEEP : PMD_IDLE, CX, 250, 0, true, false, 4);
    } else if (const uint8_t *th = thumbs.get(pet.speciesId)) {
      drawThumbIn(th, CX - 48, 146, 2, false, 96);
    } else if (int fi = flashIdxForDex(pet.speciesId); fi >= 0) {  // sin tarjeta: el de la flash, como en casa
      const Species &sp = SPECIES[fi];
      drawMap(sp.sprite, SPRITE_H, CX - 48, 146, 3, false);
      overlayEye(sp, CX - 48, 146, 3, sp.eyeColL);
      overlayEye(sp, CX - 48, 146, 3, sp.eyeColR);
    }
  }

  char back[48];
  ptFmtBack(back, sizeof(back), playTimerLeft());
  gfx->setTextColor(sub);
  fitText(back, CX, 298, roomAt(298, 14), 2);

  drawPadlock(PT_REST_LOCK_X, PT_REST_LOCK_Y, PT_REST_LOCK_W, PT_REST_LOCK_H,
              C565(0x1e, 0x2a, 0x40), C565(0x52, 0x66, 0x86), C565(0x9a, 0xb0, 0xd0));

  gfx->flush();
}

void renderRestUi() {
  if (ptPinMode != PIN_NONE) renderPinPad();
  else if (ptParentOpen) renderParent();
}

void restTap(int16_t x, int16_t y) {
  if (ptPinMode != PIN_NONE) {
    ptPinTap(x, y);
    return;
  }
  // durante el descanso solo funciona el candado inferior
  if (x >= PT_REST_LOCK_X - 22 && x < PT_REST_LOCK_X + PT_REST_LOCK_W + 22 &&
      y >= PT_REST_LOCK_Y - 14 && y < PT_REST_LOCK_Y + PT_REST_LOCK_H + 20) {
    if (playPinSet()) {
      ptOpenPin(PIN_UNLOCK);
      sfxPlay(SFX_TAP);
    }
  }
}

void restUiTap(int16_t x, int16_t y) {
  if (ptPinMode != PIN_NONE) ptPinTap(x, y);
  else if (ptParentOpen) ptParentTap(x, y);
}

void restSwipe(int dir) {
  (void)dir;
  if (ptPinMode != PIN_NONE) {
    ptPinMode = PIN_NONE;
    screenKeyValid = false;
  } else if (ptParentOpen) {
    ptParentOpen = false;
    screenKeyValid = false;
  }
}

uint32_t restScreenKey() {
  auto mix = [](uint32_t h, uint32_t v) { return (h ^ v) * 16777619u; };
  uint32_t h = 2166136261u;
  h = mix(h, restActive() ? 1 : 0);
  h = mix(h, ptPinMode);
  h = mix(h, ptParentOpen ? 1 : 0);
  h = mix(h, gLang);
  h = mix(h, toastMsg && timeLeft(toastUntil) ? (uint32_t)(uintptr_t)toastMsg : 0);
  if (ptPinMode != PIN_NONE) {
    h = mix(h, ptPinLen);
    h = mix(h, (uint32_t)ptPinMsg);
  } else if (restActive()) {
    h = mix(h, (playTimerLeft() + 59u) / 60u);
    h = mix(h, (uint32_t)pet.speciesId);
    h = mix(h, pet.isEgg() ? 1 : 0);
  } else if (ptParentOpen) {
    h = mix(h, ptPlayIdx);
    h = mix(h, ptRestIdx);
    h = mix(h, (uint32_t)playTimerPhase());
    h = mix(h, (playTimerLeft() + 59u) / 60u);
  }
  return h;
}
