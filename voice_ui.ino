// Mensajes de voz (voicemsg.h): la pagina "语音" de un amigo (mantener pulsado para hablar, oirlo y mandarlo), lo que
// trae el mensajero cuando es una voz, y el paso de la voz entre la tarjeta y la red (mailbox.h).
// (pestaña de TamaPoke.ino: Arduino la une al final del principal, detras de mail_ui.ino)

#define VZ_X CX
#define VZ_Y 218
#define VZ_R 78
#define VZ_MIN_N (VOICE_RATE / 2)  // menos de medio segundo: un toque suelto
#define VZ_BTN_Y 334
#define VZ_BTN_H 48

enum : uint8_t { VZ_READY = 0, VZ_REC, VZ_REVIEW };
static uint8_t vzSt = VZ_READY;
static int16_t *vzPcm = nullptr;  // lo que se graba (de la tarea de audio mientras micOn())
static uint8_t *vzVox = nullptr;  // lo grabado, ya comprimido
static uint32_t vzBytes = 0, vzGesto = 0;
static int vzNivel = 0;
static uint8_t *mvVox = nullptr;  // la que se esta oyendo, mientras el panel del mensajero esta abierto
static bool vzHayUltimo = false;  // hay uno suyo que volver a oir

// ---------- la tarjeta ----------

static void vzCarpetas() {
  for (const char *c : { "/voice", "/voice/in", "/voice/out" })
    if (!SD_MMC.exists(c)) SD_MMC.mkdir(c);
}

// sin renombrar: un corte a mitad de un renombrado deja en la FAT dos nombres para los mismos datos. Uno a medias
// no vale (voxOk mira el largo), y hasta aqui nadie cuenta con el
static bool voxGuarda(const char *path, const uint8_t *d, uint32_t n) {
  File f = SD_MMC.open(path, FILE_WRITE);
  if (!f) {  // otra tarjeta, sin las carpetas
    vzCarpetas();
    f = SD_MMC.open(path, FILE_WRITE);
  }
  if (!f) return false;
  bool ok = f.write(d, n) == n;
  f.close();
  if (ok) {  // cerrar tambien escribe, y no dice si fallo
    f = SD_MMC.open(path, FILE_READ);
    ok = f && f.size() == n;
    if (f) f.close();
  }
  if (!ok) SD_MMC.remove(path);
  return ok;
}

// en PSRAM, con `antes` bytes libres delante y `detras` detras; nullptr si no se pudo. id 0: el que sea
// mala: se leyo entera y no vale (si no, puede que otra vez si se deje)
static uint8_t *voxLee(const char *path, uint32_t id, uint32_t &n, bool &mala, uint32_t antes = 0, uint32_t detras = 0) {
  n = 0;
  mala = false;
  if (!sdReady || !SD_MMC.exists(path)) return nullptr;
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return nullptr;
  uint32_t b = (uint32_t)f.size();
  mala = b <= VOX_HEAD || b > VOX_MAX;
  uint8_t *p = mala ? nullptr : (uint8_t *)ps_malloc(antes + b + detras);
  if (p && (f.read(p + antes, b) != b || (mala = !voxOk(p + antes, b, id ? id : linkGet32(p + antes + 4))))) {
    free(p);
    p = nullptr;
  }
  f.close();
  if (p) n = b;
  return p;
}

// seguro que no esta: exists tambien dice que no si la tarjeta falla
static bool voxFalta(const char *path, const char *carpeta) {
  return sdReady && !SD_MMC.exists(path) && SD_MMC.exists(carpeta) && !SD_MMC.exists(path);
}

// lo que quedo suelto por un corte (grabado y no mandado, o abierto): fuera
static void voxBarre(const char *carpeta, bool (*sirve)(uint32_t)) {
  for (int vez = 0; vez < 16; vez++) {  // de uno en uno: borrar con la carpeta abierta se salta ficheros
    File d = SD_MMC.open(carpeta);
    if (!d || !d.isDirectory()) return;
    char sobra[40] = "";
    for (File f = d.openNextFile(); f && !sobra[0]; f = d.openNextFile()) {
      const char *nom = strrchr(f.name(), '/');
      nom = nom ? nom + 1 : f.name();
      if (!sirve((uint32_t)strtoul(nom, nullptr, 16))) snprintf(sobra, sizeof(sobra), "%s/%s", carpeta, nom);
      f.close();
    }
    d.close();
    if (!sobra[0] || !SD_MMC.remove(sobra)) return;
  }
}

// ---------- oir ----------

static bool vzSuena(const uint8_t *vox) {
  if (!audioEnabled()) { toast(T(S_VZ_MUTE)); return false; }
  uint32_t n = voxSamples(vox);
  int16_t *pcm = (int16_t *)ps_malloc(n * 2);
  if (!pcm) return false;
  voxUnpack(vox, pcm);
  voiceStop();  // la de antes, si aun sonaba
  if (voicePlay(pcm, n, true)) return true;
  free(pcm);
  return false;
}

static bool vzSuenaFichero(const char *path, uint32_t id) {
  uint32_t n;
  bool mala;
  uint8_t *v = voxLee(path, id, n, mala);
  if (!v) toast(T(S_TRIP_CHECK_SD));
  bool ok = v && vzSuena(v);
  free(v);
  return ok;
}

// ---------- entre la tarjeta y la red (cada poco, este donde este) ----------

static void vzCartero(uint32_t now) {
  static uint32_t ult = 0, cada = 250, barre = 10000;
  if (now - ult < cada || !sdReady) return;
  ult = now;
  cada = 250;
  char path[40];
  if ((int32_t)(now - barre) >= 0) {
    barre = now + 3600000;
    vzCarpetas();
    voxBarre("/voice/out", mailOutHas);
    voxBarre("/voice/in", mailInHas);
  }
  uint32_t n, id = mailVoiceWanted();
  if (id) {
    voxPath(path, sizeof(path), true, id);
    bool mala;
    uint8_t *b = voxLee(path, id, n, mala, VOX_PRE + MAIL_NONCE, MAIL_TAG);
    if (b) mailVoiceGive(id, b, n);
    else if (mala || voxFalta(path, "/voice/out")) {  // no hay que mandar: se dice
      if (mailOutCancel(id)) toast(T(S_TRIP_CHECK_SD));
      else cada = 10000;
    } else cada = 10000;  // no se dejo leer: otra vez, con calma
  }
  uint8_t *b;
  if (mailVoiceTake(id, b, n)) {
    voxPath(path, sizeof(path), false, id);
    if (voxGuarda(path, b + VOX_PRE + MAIL_NONCE, n)) mailVoiceSaved(id);
    else {
      mailVoiceLost(id);
      toast(T(S_TRIP_CHECK_SD));
    }
    free(b);
  }
}

// ---------- la pagina ----------

static void vzSuelta() {  // lo grabado, fuera
  free(vzVox);
  vzVox = nullptr;
  vzBytes = 0;
  if (!micOn()) {  // si la tarea de audio aun lo tiene, se libera en vozTick
    free(vzPcm);
    vzPcm = nullptr;
  }
  vzSt = VZ_READY;
}

static bool vozGrabando() { return vzSt == VZ_REC; }
bool vozBusy() { return vzSt == VZ_REC || mvVox != nullptr; }
static bool vzPagina() { return pageSeen(friendsOpen) && muStage == MU_VOICE; }

static void vzAbre() {
  muStage = MU_VOICE;
  vzSuelta();
  char path[40];
  voxLastPath(path, sizeof(path), muPid());
  vzHayUltimo = SD_MMC.exists(path);
  tapGuard(400);
}

static bool vzEnBoton(int16_t x, int16_t y) {
  int dx = x - VZ_X, dy = y - VZ_Y;
  return dx * dx + dy * dy <= (VZ_R + 12) * (VZ_R + 12);
}

static void vzAcaba() {  // solto el dedo (o se lleno)
  micStop();
  uint32_t n = micCount();
  if (micOn()) { vzSt = VZ_READY; return; }  // la tarea no contesta: la memoria es suya
  if (n < VZ_MIN_N) {
    vzSuelta();
    toast(T(S_VZ_SHORT));
    return;
  }
  vzVox = (uint8_t *)ps_malloc(VOX_BYTES(n));
  vzBytes = vzVox ? voxPack(vzPcm, n, 1, vzVox) : 0;
  free(vzPcm);
  vzPcm = nullptr;
  if (!vzBytes) { vzSuelta(); toast(T(S_VZ_NOMIC)); return; }
  Serial.printf("voz: grabados %lu ms, %lu B\n", (unsigned long)(n / (VOICE_RATE / 1000)), (unsigned long)vzBytes);
  vzSt = VZ_REVIEW;
  tapGuard(500);  // los botones salen cerca del dedo
  vzSuena(vzVox);
}

void vozTick(uint32_t now) {
  vzCartero(now);
  if (mvVox && !mailPanelOpen()) {  // se cerro el panel: calla
    voiceStop();
    free(mvVox);
    mvVox = nullptr;
  }
  if (vzSt != VZ_REC && vzPcm && !micOn()) {  // la que se quedo la tarea de audio
    free(vzPcm);
    vzPcm = nullptr;
  }
  if (!vzPagina() || screenOff) {
    if (vzSt == VZ_REC) micStop();
    if (vzSt != VZ_READY) { voiceStop(); vzSuelta(); }
    return;
  }
  if (vzSt == VZ_REC) {
    if (!wasPressed || !micOn()) vzAcaba();
    return;
  }
  // el dedo acaba de apoyarse en el boton: a grabar ya, sin esperar a que lo levante
  if (vzSt != VZ_READY || !wasPressed || tStart == vzGesto) return;
  if (tapGuarded()) return;  // si sigue puesto cuando acabe, vale
  vzGesto = tStart;
  if (swallowGesture || !vzEnBoton(tX0, tY0) || vzPcm) return;
  vzPcm = (int16_t *)ps_malloc(VOX_MAX_N * 2);
  if (!vzPcm || !micStart(vzPcm, VOX_MAX_N)) {
    vzSuelta();
    toast(T(S_VZ_NOMIC));
    return;
  }
  vzNivel = 0;
  vzSt = VZ_REC;
}

static void vzBoton(const char *t, int cx, int w, uint16_t c) {
  gfx->fillRoundRect(cx - w / 2, VZ_BTN_Y, w, VZ_BTN_H, 16, c);
  gfx->setTextColor(UI_WHITE);
  fitText(t, cx, VZ_BTN_Y + 12, w - 20, 3);
}

static void vzPlay(int cx, int cy, int r) {  // triangulo de "oir", un poco a la derecha: se ve mas centrado
  gfx->fillTriangle(cx - r * 2 / 5, cy - r * 3 / 5, cx - r * 2 / 5, cy + r * 3 / 5, cx + r * 7 / 10, cy, UI_WHITE);
}

static void renderVoice() {
  muTitle(guestFriendName(muPid()));
  char t[48];
  uint16_t c = vzSt == VZ_REC ? C565(0xe8, 0x40, 0x40) : vzSt == VZ_REVIEW ? C565(0x38, 0x90, 0xe0) : UI_BAR_OK;
  if (vzSt == VZ_REC) {  // un cerco que crece con la voz
    int p = micPeak() / 110;
    vzNivel = max(min(p, 22), vzNivel - 5);
    gfx->fillCircle(VZ_X, VZ_Y, VZ_R + vzNivel, C565(0xf8, 0xc0, 0xb8));
  }
  gfx->fillCircle(VZ_X, VZ_Y, VZ_R, c);
  if (vzSt == VZ_REVIEW) vzPlay(VZ_X, VZ_Y, 44);
  else {  // un microfono
    gfx->fillRoundRect(VZ_X - 15, VZ_Y - 46, 30, 56, 15, UI_WHITE);
    gfx->fillArc(VZ_X, VZ_Y - 6, 29, 24, 0, 180, UI_WHITE);
    gfx->fillRect(VZ_X - 2, VZ_Y + 22, 5, 16, UI_WHITE);
    gfx->fillRoundRect(VZ_X - 18, VZ_Y + 38, 37, 6, 3, UI_WHITE);
  }
  gfx->setTextColor(UI_INK);
  if (vzSt == VZ_REC) {
    uint32_t ds = micCount() / (VOICE_RATE / 10);
    snprintf(t, sizeof(t), "%lu.%lu / %d", (unsigned long)(ds / 10), (unsigned long)(ds % 10), VOX_MAX_S);
    fitText(t, CX, 84, 200, 3);
    fitText(T(S_VZ_REC), CX, VZ_BTN_Y + 12, 300, 3);
  } else if (vzSt == VZ_REVIEW) {
    fitText(T(S_VZ_TAP), CX, 94, 320, 3);
    vzBoton(T(S_VZ_AGAIN), 150, 150, UI_HINT);
    vzBoton(T(S_VZ_SEND), 316, 150, UI_BAR_OK);
  } else {
    fitText(T(S_VZ_HOLD), CX, 94, 320, 3);
    if (vzHayUltimo) vzBoton(T(S_VZ_LAST), CX, 220, UI_HINT);
  }
}

static void vzManda() {
  if (!wifiHasCreds()) { toast(T(S_ML_NO_WIFI)); return; }
  if (!sdReady) { toast(T(S_NEED_SD)); return; }
  int idx = -1;
  if (!muRoster(MU_MESSENGER, 0, &idx, 1)) { toast(T(S_NO_PARTNER)); return; }
  MailMsg m;
  m.type = MT_VOICE;
  m.id = mailNewId();
  muCandidate(idx, m.species, m.shiny, m.level);  // la lleva el compañero, o el primero de la granja
  m.qty = (uint8_t)((voxSamples(vzVox) + VOICE_RATE - 1) / VOICE_RATE);
  char path[40];
  voxPath(path, sizeof(path), true, m.id);
  voxSetId(vzVox, m.id);
  // primero la tarjeta y luego la cola: un corte en medio deja un fichero suelto (voxBarre), no una carta sin voz
  if (!voxGuarda(path, vzVox, vzBytes)) { toast(T(S_TRIP_CHECK_SD)); return; }
  if (!mailSend(muPid(), m)) {
    SD_MMC.remove(path);
    toast(T(S_ML_FULL));
    return;
  }
  voiceStop();
  vzSuelta();
  sfxPlay(SFX_MEDAL);
  toast(T(S_ML_SENT));
  muStage = MU_FRIEND;
  tapGuard(600);
}

static void vzTap(int16_t x, int16_t y) {
  bool fila = y >= VZ_BTN_Y - 4 && y < VZ_BTN_Y + VZ_BTN_H + 8;
  if (vzSt == VZ_READY && vzHayUltimo && fila && abs(x - CX) < 110) {
    char path[40];
    voxLastPath(path, sizeof(path), muPid());
    vzSuenaFichero(path, 0);
  } else if (vzSt == VZ_REVIEW) {
    if (vzEnBoton(x, y)) vzSuena(vzVox);
    else if (fila && abs(x - 150) < 78) {
      voiceStop();
      vzSuelta();
      tapGuard(400);
    } else if (fila && abs(x - 316) < 78) vzManda();
  }
}

// ---------- el mensajero trae una voz ----------

static uint32_t vozAparte = 0, vozAparteAt = 0;  // la que la tarjeta no dejo leer: vuelve al rato, sin tapar a las demas

// aun no se puede enseñar (se esta bajando) o ya no se puede oir (otra tarjeta): esa, fuera de la bandeja
static bool vozEspera(const MailMsg &m) {
  if (m.type != MT_VOICE) return false;
  if (m.sticker != MAIL_VOICE_READY || !sdReady || (m.id == vozAparte && millis() - vozAparteAt < 600000)) return true;
  char path[40];
  voxPath(path, sizeof(path), false, m.id);
  if (!voxFalta(path, "/voice/in")) return false;
  mailPopArrivalId(m.id);
  return true;
}

static uint8_t mvSegundos(const MailMsg &m) { return m.qty > VOX_MAX_S ? VOX_MAX_S : m.qty; }
static uint32_t mvVozMs(const MailMsg &m) { return mvSegundos(m) * 1000UL + 8000; }


// se abre: suena, y pasa a ser la ultima de ese amigo (la que se puede volver a oir en su pagina). false: la tarjeta
// no la deja leer, y el mensajero se va y vuelve al rato (a la tercera que se lee y no vale, se da por perdida)
static bool vozAbre(const MailMsg &m) {
  static uint8_t malas = 0;
  char path[40];
  uint32_t n;
  voxPath(path, sizeof(path), false, m.id);
  free(mvVox);
  bool mala;
  mvVox = voxLee(path, m.id, n, mala);
  if (!mvVox) {
    toast(T(S_TRIP_CHECK_SD));
    vozAparte = m.id;
    vozAparteAt = millis();
    if (mala && ++malas >= 3) {
      malas = 0;
      mailPopArrivalId(m.id);
    }
    return false;
  }
  malas = 0;
  char ult[40];
  voxLastPath(ult, sizeof(ult), m.from);
  *strrchr(ult, '/') = 0;
  SD_MMC.mkdir(ult);
  voxLastPath(ult, sizeof(ult), m.from);
  if (!voxGuarda(ult, mvVox, n)) Serial.println("voz: no se pudo guardar la ultima");
  vzSuena(mvVox);
  return true;
}

static void vozAbierta(const MailMsg &m) {  // ya fuera de la bandeja
  char path[40];
  voxPath(path, sizeof(path), false, m.id);
  SD_MMC.remove(path);
}

static bool mvVozOtra(int16_t x, int16_t y) {  // un toque en el boton de oir del panel
  if (mv.m.type != MT_VOICE || !mvVox || abs(x - CX) > 56 || abs(y - 222) > 50) return false;
  vzSuena(mvVox);
  mv.until = millis() + mvVozMs(mv.m);
  return true;
}

static void drawVozPanel() {
  gfx->fillCircle(CX, 222, 42, C565(0x38, 0x90, 0xe0));
  vzPlay(CX, 222, 26);
  char t[48];
  snprintf(t, sizeof(t), "%u\"  %s", (unsigned)mvSegundos(mv.m), T(S_VZ_TAP));
  gfx->setTextColor(UI_INK);
  fitText(t, CX, 282, 330, 2);
}
