// Estancias entre amigos. Solo el bucle principal cambia esta ficha.
static bool guestSavePending = false;
static uint32_t guestRetryAt = 0;

uint32_t guestNow() {
  if (!pet.lastSeenEpoch) return 0;
  int64_t wall = (int64_t)pet.lastSeenEpoch + guestTimeOffset;
  if (wall < 1) return 1;
  return wall > UINT32_MAX ? UINT32_MAX : (uint32_t)wall;
}

GuestHere &guestHost() { return guestFake.on ? guestFake : gst.here; }

const char *guestFriendName(uint64_t pid) {
  for (uint8_t i = 0; i < linkFriendCount(); i++)
    if (linkFriendAt(i).pid == pid) return shownName(linkFriendAt(i).name);
  return T(S_LINK_FRIEND);
}

bool guestAbroad(int16_t dex) { return gst.abroad.on && gst.abroad.dex == dex; }  // los de la granja
bool guestCompanionAbroad() { return guestAbroad(pet.speciesId) && !gst.abroad.fromFarm; }

// GUEST TIME solo es para ver las escenas: con la hora corrida no se manda ni se guarda nada
bool guestClockShifted() {
  if (!guestTimeOffset) return false;
  Serial.println("estancia: GUEST TIME activo, no se manda ni se guarda (GUEST TIME 0)");
  toast("GUEST TIME");
  return true;
}

const char *guestAbroadText(int16_t dex) {
  static char msg[128];
  snprintf(msg, sizeof(msg), T(S_G_AWAY_FMT), dexName(dex), guestFriendName(gst.abroad.host));
  return msg;
}

// Indices de la granja sin el que esta de viaje. El indice de la SD sigue siendo el original.
int farmHomeCount() {
  return farmCount() - (gst.abroad.on && pet.inFarm(gst.abroad.dex) ? 1 : 0);
}

int farmHomeAt(int k) {
  if (k < 0 || k >= farmCount()) return -1;
  if (!gst.abroad.on) return k;
  for (int i = 0; i < farmCount(); i++)
    if (!guestAbroad(farmAt(i).speciesId) && k-- == 0) return i;
  return -1;
}

void guestBegin() {
  GuestState saved;
  mailLock();
  Preferences p;
  bool ok = p.begin("mail", true) && p.getBytesLength("gst") == sizeof(saved) &&
            p.getBytes("gst", &saved, sizeof(saved)) == sizeof(saved) && saved.version == GUEST_VERSION;
  p.end();
  mailUnlock();
  if (ok) {
    if (saved.here.on && (saved.here.dex < 1 || saved.here.dex > DEX_COUNT || saved.here.mode > GS_WORK)) ok = false;
    if (saved.abroad.on && (saved.abroad.dex < 1 || saved.abroad.dex > DEX_COUNT || saved.abroad.mode > GS_WORK)) ok = false;
    if (saved.report.on && (saved.report.dex < 1 || saved.report.dex > DEX_COUNT || saved.report.mode > GS_WORK)) ok = false;
  }
  gst = ok ? saved : GuestState();
}

void guestSave() {
  mailLock();
  Preferences p;
  guestSavePending = !p.begin("mail", false) || p.putBytes("gst", &gst, sizeof(gst)) != sizeof(gst);
  p.end();
  mailUnlock();
  if (guestSavePending) {
    Serial.println("estancia: no se pudo guardar, se reintenta");
    guestRetryAt = millis() + 5000;
  }
}

void guestMarkGreeted() {
  GuestHere &h = guestHost();
  if (h.greeted) return;
  h.greeted = 1;
  if (!guestFake.on) guestSave();
}

void guestRewardPlay() {
  uint32_t wall = guestNow();
  if (!wall || guestFake.on || guestTimeOffset || pet.isEgg() || pet.vacant || pet.questAway() || pet.ceremony) return;
  if (guestTakePlayDay(gst, (uint16_t)(wall / 86400))) {
    guestSave();
    pet.friendPlay();
    pet.flushSave();
  }
}

static void guestEndAbroad(uint32_t endWall) {
  const GuestAbroad &a = gst.abroad;
  mailOutCancel(a.msgId);
  gst.report.on = 1;
  gst.report.dex = a.dex;
  gst.report.shiny = a.shiny;
  gst.report.mode = a.mode;
  gst.report.start = a.start;
  gst.report.end = endWall;
  gst.abroad = GuestAbroad();
  farmDirty = true;
}

// wall: con GUEST TIME (solo el invitado de prueba); real: el reloj de verdad, para lo que se guarda
static void guestEndStays(uint32_t ms, uint32_t wall, uint32_t real, bool force) {
  bool dirty = false;
  if (guestFake.on && (force || wall >= guestHourToWall(guestFake.end, guestFake.since))) {
    guestBeginFarewell(ms);
    guestFake = GuestHere();
  }
  if (gst.here.on && (force || real >= guestHourToWall(gst.here.end, gst.here.since))) {
    if (!guestFake.on) guestBeginFarewell(ms);
    gst.here = GuestHere();
    dirty = true;
  }
  if (gst.abroad.on) {
    uint32_t end = guestHourToWall(gst.abroad.end, gst.abroad.start);
    if (force || real >= end) {
      guestEndAbroad(force && real < end ? real : end);
      dirty = true;
    } else if (!gst.abroad.arrived && !mailOutHas(gst.abroad.msgId)) {
      gst.abroad.arrived = 1;
      dirty = true;
    }
  }
  if (dirty) guestSave();
}

static void guestDropInvite() {
  mailOutCancel(gst.pending.id);
  gst.pending = GuestPending();
  gst.lastInviteAt = 0;  // no hubo estancia: se puede volver a invitar
  guestSave();
}

// La hora de pared con la que se mando: el plazo esta a unas horas de ella (las horas de 16 bits dan la vuelta)
static uint32_t guestInviteBase(uint32_t wall) { return gst.lastInviteAt ? gst.lastInviteAt : wall; }

uint16_t guestPendingGrace(uint32_t wall) {
  return guestGraceEnd(gst.pending.mode, gst.pending.deadline, guestInviteBase(wall));
}

static void guestReplies(uint32_t wall) {
  GuestPending &p = gst.pending;
  if (!p.id) return;
  uint16_t hour = guestHour(wall);
  // Primero el buzon: lo que el amigo contesto a tiempo vale aunque llegue pasado el plazo
  MailMsg m;
  for (int skip = 0; mailFindArrival(GX_DECLINE, m, skip); skip++) {
    if (m.from != p.to || m.ackOf != p.id) continue;
    guestDeclinedPid = p.to;
    guestDropInvite();
    return;  // la postal se abre como siempre
  }
  if (!gst.here.on) {
    for (int skip = 0; mailFindArrival(GX_GUEST, m, skip); skip++) {
      uint16_t end = (uint16_t)m.item | ((uint16_t)m.qty << 8);
      if (m.from != p.to || m.ackOf != p.id || guestHourDiff(end, hour) <= 0) continue;
      GuestHere &h = gst.here;
      h.on = 1;
      h.from = m.from;
      h.inviteId = p.id;
      h.dex = m.species;
      h.shiny = m.shiny;
      h.level = m.level;
      h.mode = p.mode;
      h.since = wall;
      // a tiempo, al menos una hora (por si los relojes no cuadran); llegada tarde, no mas alla de
      // la hora a la que el amigo lo da por vuelto
      int16_t left = guestHourDiff(end, hour);
      h.end = !p.late ? guestClampEnd(end, wall) : left > 26 ? (uint16_t)(hour + 26) : end;
      h.greeted = 0;
      mailOutCancel(p.id);
      gst.pending = GuestPending();
      guestSave();
      mailPopArrivalId(m.id);
      return;
    }
  }
  uint16_t grace = guestPendingGrace(wall);
  if (guestHourDiff(grace, hour) <= 0 || wall >= guestHourToWall(grace, guestInviteBase(wall))) {
    guestDropInvite();
    return;
  }
  if (!p.late && (guestHourDiff(p.deadline, hour) <= 0 || wall >= guestHourToWall(p.deadline, guestInviteBase(wall)))) {
    p.late = 1;  // el amigo ya no puede aceptar: la invitacion no sale mas
    mailOutCancel(p.id);
    guestSave();
  }
}

void guestTick(uint32_t now) {
  uint32_t wall = guestNow(), real = pet.lastSeenEpoch;  // GUEST TIME solo mueve lo de prueba
  if (!wall || !real) return;
  if (guestSavePending && (int32_t)(now - guestRetryAt) >= 0) guestSave();
  if (guestFixCooldown(gst.lastInviteAt, real)) guestSave();
  guestEndStays(now, wall, real, false);
  guestReplies(real);
  guestSwapTick();
  guestVisualTick(now);
}
