// Estancias entre amigos. Solo el bucle principal cambia esta ficha.
static bool guestSavePending = false;
static uint32_t guestRetryAt = 0;

// la hora de pared para las estancias: 0 mientras no se sabe (el reloj perdio la hora y aun no hablo con el
// NTP: la sembrada puede ir horas atras y una invitacion se leia como caducada o se contestaba con otra hora)
uint32_t guestClock() { return clockUnsure ? 0 : pet.lastSeenEpoch; }

uint32_t guestNow() {
  uint32_t real = guestClock();
  if (!real) return 0;
  int64_t wall = (int64_t)real + guestTimeOffset;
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
  static uint8_t blob[sizeof(GuestState)];
  size_t n = 0;
  mailLock();
  Preferences p;
  if (p.begin("mail", true)) {
    size_t len = p.getBytesLength("gst");
    if (len && len <= sizeof(blob) && p.getBytes("gst", blob, len) == len) n = len;
  }
  p.end();
  mailUnlock();
  GuestState saved;
  bool ok = guestLoadBlob(saved, blob, n);
  if (ok) {
    if (saved.here.on && (saved.here.dex < 1 || saved.here.dex > DEX_COUNT || saved.here.mode > GS_WORK)) ok = false;
    if (saved.abroad.on && (saved.abroad.dex < 1 || saved.abroad.dex > DEX_COUNT || saved.abroad.mode > GS_WORK)) ok = false;
    if (saved.report.on && (saved.report.dex < 1 || saved.report.dex > DEX_COUNT || saved.report.mode > GS_WORK)) ok = false;
    if (saved.dropped.mode > GS_WORK) saved.dropped = GuestPending();
  }
  gst = ok ? saved : GuestState();
  if (ok && n != sizeof(GuestState)) guestSave();  // la de la version 1, ya en la 2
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
  gst.lastGuestMsg = a.msgId;
  // el informe es del que vuelve a la granja. Si no llego a salir de casa (el cambio de compañero fallo) no
  // vuelve nadie: el compañero ya esta ahi
  if (pet.inFarm(a.dex)) {
    gst.report = GuestReport();
    gst.report.on = 1;
    gst.report.dex = a.dex;
    gst.report.shiny = a.shiny;
    gst.report.mode = a.mode;
    gst.report.start = a.start;
    gst.report.end = endWall;
    gst.report.met = a.arrived;  // sin acuse del amigo no se sabe que hizo alli: solo "ya estoy"
  }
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

// remember: se da por perdida sin saber nada (el plazo): su "voy" aun se recibe si llega tarde
static void guestDropInvite(bool remember) {
  mailOutCancel(gst.pending.id);
  if (remember) gst.dropped = gst.pending;
  gst.pending = GuestPending();
  gst.lastInviteAt = 0;  // no hubo estancia: se puede volver a invitar
  guestSave();
}

// La hora de pared con la que se mando: el plazo esta a unas horas de ella (las horas de 16 bits dan la vuelta)
static uint32_t guestInviteBase(uint32_t wall) { return gst.lastInviteAt ? gst.lastInviteAt : wall; }

uint16_t guestPendingGrace(uint32_t wall) {
  return guestGraceEnd(gst.pending.mode, gst.pending.deadline, guestInviteBase(wall));
}

// Un "voy" que aqui no se puede recibir (llego tarde, ya hay otro, ya no hay invitacion) se devuelve: un
// "下次吧" con su id. Alli el viaje se acaba sin cuento; si no, alli contaban una visita que no hubo.
// Nunca sale como postal. false: la cola de salida esta llena, se queda y se reintenta
static bool guestBounce(const MailMsg &g) {
  if (!mailFriendReady(g.from)) {  // sin su buzon (o ya no es amigo): no hay a quien avisar
    mailPopArrivalId(g.id);
    return true;
  }
  MailMsg d;
  d.type = MT_CARD;
  d.gx = guestGx(GX_DECLINE, guestMode(g.gx));
  d.ackOf = g.id;
  d.phrase = 3;
  d.species = g.species;  // vuelve el mismo que venia
  d.shiny = g.shiny;
  d.level = g.level;
  if (!mailSend(g.from, d, nullptr, true)) return false;
  Serial.printf("estancia: no se puede recibir a #%d, se le devuelve\n", g.species);
  mailPopArrivalId(g.id);
  return true;
}

static void guestReplies(uint32_t wall) {
  GuestPending &p = gst.pending;
  uint16_t hour = guestHour(wall);
  // Primero el buzon: lo que el amigo contesto a tiempo vale aunque llegue pasado el plazo
  MailMsg m;
  for (int skip = 0; mailFindArrival(GX_DECLINE, m, skip); skip++) {
    if (p.id && m.from == p.to && m.ackOf == p.id) {
      guestDeclinedPid = p.to;
      guestDropInvite(false);
      return;  // la postal se abre como siempre
    }
    if (gst.dropped.id && m.from == gst.dropped.to && m.ackOf == gst.dropped.id) {
      gst.dropped = GuestPending();  // dijo que no: ya no hay "voy" que esperar
      guestSave();
    }
  }
  // pasado el plazo, antes de mirar los "voy": uno que espero en la bandeja (con la hora sin confirmar) llega
  // tarde aunque sea la primera vuelta, y se queda hasta la hora del amigo, no mas
  if (p.id && !p.late &&
      (guestHourDiff(p.deadline, hour) <= 0 || wall >= guestHourToWall(p.deadline, guestInviteBase(wall)))) {
    p.late = 1;  // el amigo ya no puede aceptar: la invitacion no sale mas
    mailOutCancel(p.id);
    guestSave();
  }
  for (int skip = 0; mailFindArrival(GX_GUEST, m, skip);) {
    if (gst.hereMsg && m.id == gst.hereMsg) {  // el mismo "voy" otra vez (se perdio el acuse): ya se recibio
      mailPopArrivalId(m.id);
      continue;
    }
    uint16_t end = (uint16_t)m.item | ((uint16_t)m.qty << 8);
    int16_t left = guestHourDiff(end, hour);
    bool mine = p.id && m.from == p.to && m.ackOf == p.id;
    bool lost = !mine && gst.dropped.id && m.from == gst.dropped.to && m.ackOf == gst.dropped.id;
    if ((mine || lost) && !gst.here.on && left > 0) {
      const GuestPending &inv = mine ? p : gst.dropped;
      bool late = !mine || p.late;
      GuestHere &h = gst.here;
      h.on = 1;
      h.from = m.from;
      h.inviteId = inv.id;
      h.dex = m.species;
      h.shiny = m.shiny;
      h.level = m.level;
      h.mode = inv.mode;
      h.since = wall;
      // a tiempo, al menos una hora (por si los relojes no cuadran); llegada tarde, no mas alla de
      // la hora a la que el amigo lo da por vuelto
      h.end = !late ? guestClampEnd(end, wall) : left > 26 ? (uint16_t)(hour + 26) : end;
      h.greeted = 0;
      gst.hereMsg = m.id;
      if (mine) {
        mailOutCancel(p.id);
        p = GuestPending();
      } else {
        gst.dropped = GuestPending();
      }
      guestSave();
      mailPopArrivalId(m.id);
      return;
    }
    if (!guestBounce(m)) {
      skip++;
      continue;
    }
    if (mine) guestDropInvite(false);  // contesto, pero no se pudo recibir: se puede volver a invitar
    else if (lost) {
      gst.dropped = GuestPending();
      guestSave();
    }
  }
  if (!p.id) return;
  uint16_t grace = guestPendingGrace(wall);
  if (guestHourDiff(grace, hour) <= 0 || wall >= guestHourToWall(grace, guestInviteBase(wall))) {
    guestDropInvite(true);
    return;
  }
}

// El amigo no pudo recibir al que mande (su rechazo con el id de mi "voy"): vuelve ya, sin cuento.
// El de un viaje que ya acabo, se tira (no es una postal)
static void guestBounced() {
  MailMsg m;
  for (int skip = 0; mailFindArrival(GX_DECLINE, m, skip);) {
    const GuestAbroad &a = gst.abroad;
    if (a.on && m.from == a.host && m.ackOf == a.msgId) {
      Serial.printf("estancia: el amigo no pudo recibir a #%d, vuelve\n", a.dex);
      mailOutCancel(a.msgId);
      gst.lastGuestMsg = a.msgId;
      gst.abroad = GuestAbroad();
      farmDirty = true;
      guestSave();
      mailPopArrivalId(m.id);
      continue;
    }
    if (gst.lastGuestMsg && m.ackOf == gst.lastGuestMsg) {
      // devuelto, pero llego cuando ya habia vuelto: alli no estuvo (el acuse solo dice que llego el correo)
      if (gst.report.on && gst.report.met) {
        gst.report.met = 0;
        guestSave();
      }
      mailPopArrivalId(m.id);
      continue;
    }
    skip++;
  }
}

void guestTick(uint32_t now) {
  uint32_t wall = guestNow(), real = guestClock();  // GUEST TIME solo mueve lo de prueba
  if (guestSavePending && (int32_t)(now - guestRetryAt) >= 0) guestSave();
  // acabar una estancia no habla con el amigo: con la hora sin confirmar (sembrada con la ultima vista,
  // nunca por delante) puede acabar tarde, nunca antes. Sin NTP (sin Wi-Fi) no se quedaba de viaje para siempre
  uint32_t seeded = pet.lastSeenEpoch;
  if (seeded) guestEndStays(now, wall ? wall : seeded, real ? real : seeded, false);
  if (wall && real) {  // lo que se contesta o se cuenta al amigo, solo con la hora de verdad
    if (guestFixCooldown(gst.lastInviteAt, real)) guestSave();
    guestBounced();
    guestReplies(real);
  }
  guestSwapTick();  // el cambio de compañero pendiente no espera a la hora
  guestVisualTick(now);
}
