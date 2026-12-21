// De viaje (travel.h las cuentas, places.h los mapas): el mapa de alli en lugar del patio, el boton de ir y volver,
// la tarjeta de llegada y el sello. Lo demas (comer, bañarse, visitas, correo...) es lo de siempre, pisando ese mapa.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

static TravelState trip;
static TravelBook tripBook;
static uint8_t tripBad[(TRAVEL_MAX + 7) / 8];  // los mapas que no se dejaron cargar: como si no estuvieran
static bool tripCan = false;                   // hay algun sitio adonde ir
static int16_t tripNow = TRAVEL_HOME;          // el del mapa cargado
static int16_t tripTest = TRAVEL_HOME;         // consola TRIPTEST: solo la imagen
static uint32_t tripKey = 0;                   // con que luz, tiempo y fiesta se monto el mapa
enum : uint8_t { TA_NONE, TA_GO, TA_HOME, TA_BACK, TA_CARD };  // salir?, a casa?, ya de vuelta, la tarjeta de llegada
static uint8_t tripAsk = TA_NONE;
static uint32_t tripAskUntil = 0, tripStampAt = 0;
static const char *tripStampSay = nullptr;  // el aviso, cuando el sello ya se ha visto: antes lo taparia
static bool tripBackSay = false;      // ya en casa: se dice cuando haya quien lo lea (a las 7 la pantalla suele estar apagada)
static uint8_t tripSight = SCN_NONE;  // lo que se esta viendo
static uint32_t tripSightAt = 0;

bool tripOn() { return placeMap; }  // hay mapa de alli que enseñar
bool tripView() { return tripOn() && yardOn(); }  // y se ve (el huevo, la evolucion y las despedidas van con el paisaje)
bool tripAway() { return trip.mode != TRIP_HOME && tripOn(); }  // de viaje de verdad, no TRIPTEST
bool tripAsking() { return tripAsk; }
bool tripSeeing() { return tripSight != SCN_NONE; }
int16_t tripMap() { return tripOn() ? tripNow : TRAVEL_HOME; }  // de que sitio es el mapa que hay
const TravelBook &tripBookRef() { return tripBook; }

static bool tripArt(int16_t i) { return !travelBit(tripBad, i) && placesHas(travelPlace(i)->id); }

// donde esta de viaje hoy (sin depender de que placeMap siga cargado)
int16_t tripToday() {
  return trip.mode != TRIP_HOME && tripTest < 0 && trip.place >= 0 && tripArt(trip.place) ? trip.place : TRAVEL_HOME;
}

// otra pantalla (mapbook) uso placeMap: al volver se recarga el de ahora
void tripDropMap() {
  tripNow = TRAVEL_HOME;
  tripKey = 0xFFFFFFFF;
}

static TravelEnv tripEnv() {
  TravelEnv e;
  uint64_t id = linkSelfId();
  e.local = clockUnsure ? 0 : pet.lastSeenEpoch;
  e.seed = (uint32_t)(id ^ id >> 32);
  e.open = pet.unlockedRegions();
  e.art = tripArt;
  e.bdayM = gBdayM;
  e.bdayD = gBdayD;
  return e;
}

// donde esta (travelPlace; en casa, o sin su mapa, TRAVEL_HOME) y que tiempo hace alli (en casa, el de verdad)
int16_t tripPlace() { return tripOn() && tripTest < 0 ? tripNow : TRAVEL_HOME; }
uint8_t tripWx() {
  if (tripOn()) return travelWeather(tripNow, pet.lastSeenEpoch);
  Weather w = weatherNow();
  return w.valid ? w.kind : (uint8_t)WX_UNKNOWN;
}

static void tripSave(bool book) {  // el estado antes que el libro (travel.h)
  if (pet.frozen) return;
  Preferences p;
  p.begin("tamapoke", false);
  blobPut(p, "trip", &trip, sizeof(trip));
  if (book) blobPut(p, "tripbook", &tripBook, sizeof(tripBook));
  p.end();
}

// el mapa que toca, cargado. Mientras, en la pantalla sigue lo de antes. false: estaba roto
static bool tripLoad() {
  int16_t want = tripTest >= 0 ? tripTest : travelAt(trip, tripEnv());
  if (want == tripNow) return true;
  tripNow = want;
  tripKey = 0xFFFFFFFF;
  tripSight = SCN_NONE;
  tripStampAt = 0;
  tripAsk = TA_NONE;
  if (beh.activity == ACT_HABIT) beh.activity = ACT_IDLE;  // lo que hacia era con las cosas del otro sitio
  if (want < 0) { placeUnload(); return true; }
  if (placeLoad(travelPlace(want)->id)) return true;
  Serial.printf("viaje: el mapa %s esta roto\n", travelPlace(want)->id);
  tripBad[want >> 3] |= 1 << (want & 7);
  tripNow = tripTest = TRAVEL_HOME;
  return false;
}

void tripBegin() {
  placesBegin();
  uint8_t s[sizeof(trip)], b[sizeof(tripBook)];
  Preferences p;
  p.begin("tamapoke", true);
  size_t ns = p.getBytes("trip", s, sizeof(s)), nb = p.getBytes("tripbook", b, sizeof(b));
  p.end();
  travelLoad(trip, tripBook, s, ns, b, nb);
}

// en cada vuelta de loop(): a las 7 se mueve, y la tarjeta sale cuando no hay otra cosa delante
void tripTick(uint32_t now) {
  static uint32_t seen = 0xFFFFFFFF;
  if (pet.lastSeenEpoch != seen) {  // cada 30 s
    TravelEnv e = tripEnv();
    tripCan = false;
    for (int16_t i = 0; i < travelPlaces() && !tripCan; i++) tripCan = travelPlace(i)->region < e.open && tripArt(i);
    const TravelState s0 = trip;
    const TravelBook b0 = tripBook;
    uint8_t ev;
    while ((ev = travelTick(trip, tripBook, e)) == TV_PLACE && tripTest < 0 && !tripLoad()) {  // roto: a otro sitio
      trip = s0;
      tripBook = b0;
    }
    seen = pet.lastSeenEpoch;
    if (ev) tripSave(ev == TV_PLACE);
    if (ev == TV_HOME) tripBackSay = true;
  }
  if (!mapbookOpen) tripLoad();
  if (tripStampAt && (int32_t)(now - tripStampAt) > 2600) {
    tripStampAt = 0;
    toast(tripStampSay);
  }
  if (tripAsk && tripAsk != TA_CARD && !timeLeft(tripAskUntil)) tripAsk = TA_NONE;
  if (tripBackSay && guestMainVisible() && !timeLeft(toastUntil)) {
    tripBackSay = false;
    toast(T(S_TRIP_BACK));
  }
  bool libre = tripPlace() >= 0 && yardOn() && guestMainVisible() && !guestSceneOn();
  if (libre && trip.card && !wasPressed && !bannerOn() && !guestReportOn() && !guestFarewellOn() && !mailVisitorBusy()) tripOpen(TA_CARD);
  static uint32_t lastSight = 0;  // lo que se ve hoy: se mira una vez por segundo, y si algo lo tapa, otra vez sera
  if (tripSight != SCN_NONE) {
    if (!libre) tripSight = SCN_NONE;
    else if (now - tripSightAt >= travelSceneSecs(tripSight) * 1000u) {
      travelSceneDone(trip, tripSight);
      tripSight = SCN_NONE;
      tripSave(false);
    }
  } else if (libre && now - lastSight > 1000 && !bannerOn() && !duosOn() && !duosSoon()) {  // primero acaban lo suyo los dos de casa (duos.ino)
    lastSight = now;
    tripSight = travelScene(trip, tripEnv(), gPhase);
    tripSightAt = now;
  }
}

// ---------- el mapa ----------
// de viaje, el tiempo de alli: solo para dibujar (el compañero, el reloj y el correo siguen con el de verdad)
void tripWeather() {
  if (!tripView() || gWxForce >= 0) return;
  gWxView.valid = true;
  gWxView.kind = tripWx();
}

// en una cueva no llueve, y donde no hay invierno no caen petalos ni hojas
bool tripIndoor() { return tripView() && travelPlace(tripNow)->climate == CLI_INDOOR; }
bool tripSeasons() { return !tripView() || (placeSnowy && !tripIndoor()); }

// uno de los adornos de la fiesta, en su sitio del mapa. Los que en casa van delante del todo, no
static bool tripItem(const YardItem &h, YardItem &it) {
  if (!h.hol || h.hol != gHoliday || h.base > 180) return false;
  const uint8_t *s = placeMap->slot[h.x > 100];
  it = h;
  it.x = s[0] + (h.id == YP_H_EGG ? h.x - 166 : 0);
  it.base = s[1];
  return true;
}

// el mapa en px (PLACE_N x PLACE_N); entero solo si cambia la luz, el tiempo o la fiesta. Si no, cada 200 ms, lo que se mueve
void tripCompose(uint16_t *px, uint8_t look) {
  static uint8_t beat = 0;
  uint32_t k = look | gHoliday << 8;
  uint8_t n = millis() / PLACE_FRAME_MS % PLACE_FRAMES;
  if (k == tripKey && n == beat) return;
  if (k != tripKey) placeBase(look, px);
  placeFrame(look, n, px);
  for (const YardItem &h : YARD_ITEMS) {
    YardItem it;
    if (!tripItem(h, it)) continue;
    yardEach(it, [&](int x, int y, uint8_t v) {
      int c = y * PLACE_N + x;
      if (placeMap->occ[c] <= it.base) px[c] = yardColor(v, false, false, it.flags & YF_GLOW ? 220 : 90);
    });
  }
  tripKey = k;
  beat = n;
}

// lo del mapa que queda por delante de quien pisa en y0 y por detras de quien pisa en y1 (yardFront)
void tripFront(int y0, int y1, const uint16_t *px) {
  uint16_t *fb = gfx->getFramebuffer();
  for (int i = 0; i < placeFronts; i++) {
    const PlaceSpan &s = placeFront[i];
    if (2 * s.base <= y0 || 2 * s.base > y1) continue;
    const uint16_t *from = px + s.y * PLACE_N + s.x;
    uint16_t *to = fb + 2 * s.y * LCD_WIDTH + 2 * s.x;
    for (int c = 0; c < s.n; c++, to += 2) to[0] = to[1] = to[LCD_WIDTH] = to[LCD_WIDTH + 1] = from[c];
  }
  for (const YardItem &h : YARD_ITEMS) {
    YardItem it;
    if (tripItem(h, it) && 2 * it.base > y0 && 2 * it.base <= y1)
      yardEach(it, [&](int x, int y, uint8_t) { gfx->fillRect(2 * x, 2 * y, 2, 2, px[y * PLACE_N + x]); });
  }
}

// los aros de la lluvia en el agua, como en travel-plan/mapkit/stage.py: cinco pasos de 200 ms y tres de descanso
static void tripRings(uint32_t now) {
  static const char *const ARO[5][6] = { { "#", "o" }, { ".##.", "#..#", ".##." }, { "..###..", "#.....#", "#.....#", "..###.." },
                                         { "...####...", ".#......#.", "#........#", ".#......#.", "...####..." },
                                         { "....+++....", ".+.......+.", "+.........+", "...........", ".+.......+.", "...+++....." } };
  static const uint8_t ALTO[5] = { 2, 3, 4, 5, 6 };
  const uint16_t claro = gNight ? C565(0x96, 0xb2, 0xe8) : C565(0xde, 0xea, 0xf2), medio = gNight ? C565(0x56, 0x7a, 0xc4) : C565(0xa4, 0xc4, 0xd6);
  for (int q = 0; q < placeRings; q++) {
    uint32_t t = now / PLACE_FRAME_MS + q * 5;
    int k = t % 8, at = placeRing[2 * q + (t / 8 & 1)];
    for (int j = 0; k < 5 && j < ALTO[k]; j++)
      for (int i = 0; ARO[k][j][i]; i++) {
        int c = at + (j - ALTO[k] / 2) * PLACE_N + i - (int)strlen(ARO[k][j]) / 2;
        if (ARO[k][j][i] != '.' && c >= 0 && c < PLACE_CELLS && (placeMap->flags[c] & PLF_RINGS))
          gfx->fillRect(c % PLACE_N * 2, c / PLACE_N * 2, 2, 2, ARO[k][j][i] == '+' ? medio : claro);
      }
  }
}

void drawTripBack(uint32_t now) {  // sobre el mapa y detras de todos
  if (!tripView()) return;
  if ((gWxView.kind == WX_RAIN || gWxView.kind == WX_STORM) && !tripIndoor()) tripRings(now);
  if (tripSight != SCN_NONE) drawSight(tripSight, now - tripSightAt);
}

// las costumbres que usan cosas del patio (estanque, flores, arboles, buzon, hierba), por otras que no
uint8_t tripHabit(uint8_t h) {
  if (!tripOn()) return h;
  switch (h) {
    case HB_SOAK: return HB_STILL;
    case HB_NAP: return HB_GAZE;
    case HB_HIDE: return HB_SNEAK;
    case HB_SNIFF:
    case HB_LETTER: return HB_GREET;
  }
  return h;
}

// ---------- el boton ----------
static bool tripButton(int &x, int &y) {  // false: no hay (en casa y sin mapas). De viaje siempre: aunque el mapa falte, se puede volver
  bool yard = yardOn();
  x = yard ? 380 : 410;
  y = yard ? 352 : 140;
  return pmd.loaded && !pet.evolving() && (tripTest >= 0 || trip.mode != TRIP_HOME || tripCan);
}

// encima de todos y debajo de la hora
void drawTripStamp(uint32_t now) {
  if (!tripStampAt || !tripView()) return;
  const uint8_t *m = placeMap->landmark;
  drawStamp(m[0] + m[2], m[1] + m[3], travelPlace(tripNow)->kind, now - tripStampAt);
}

void drawTripButton() {
  int x, y;
  if (tripButton(x, y)) {
    gfx->fillCircle(x, y, 30, UI_INK);
    gfx->fillCircle(x, y, 28, UI_TRACK);
    gfx->fillCircle(x, y, 22, UI_WHITE);
    drawMap(trip.mode == TRIP_BACK ? SPR_ICON_FOOTPRINTS : tripOn() || trip.mode == TRIP_AWAY ? SPR_ICON_GO_HOME : SPR_ICON_DEPART, 16, x - 16, y - 16, 2, false);
  }
}

static void tripOpen(uint8_t ask) {
  if (tripAsk) return;
  tripAsk = ask;
  tripAskUntil = millis() + 12000;
  tapGuard(600);  // sale bajo el dedo
}

bool tripButtonTap(int16_t x, int16_t y) {
  int bx, by;
  if (!tripButton(bx, by) || hypotf(x - bx, y - by) > BTN_HIT) return false;
  if (tripTest >= 0) return true;
  sfxPlay(SFX_TAP);
  if (clockUnsure || !pet.lastSeenEpoch) toast(T(S_TIME_UNSET));
  else tripOpen(trip.mode == TRIP_HOME ? TA_GO : trip.mode == TRIP_AWAY ? TA_HOME : TA_BACK);
  return true;
}

// lo que distingue al sitio: el sello. Cada dia, la primera vez con su animacion; luego solo lo dice
bool tripMarkTap(int16_t x, int16_t y) {
  if (tripPlace() < 0 || !yardOn()) return false;
  const uint8_t *m = placeMap->landmark;
  if (x < 2 * m[0] || x > 2 * m[2] + 1 || y < 2 * m[1] || y > 2 * m[3] + 1) return false;
  bool nuevo = travelStamp(trip, tripBook, tripEnv());
  if (!tripStampAt) tripStampSay = T(nuevo ? S_STAMP_NEW : S_STAMP_HAD);  // aun cae el sello: otro toque no cambia su aviso
  sfxPlay(trip.inked ? SFX_TAP : SFX_MEDAL);
  if (trip.inked) {
    if (!tripStampAt) toast(tripStampSay);
    return true;
  }
  trip.inked = 1;
  tripSave(nuevo);
  tripStampAt = millis();
  return true;
}

// ---------- las preguntas y la tarjeta ----------
static void tripAskButton(int x, const char *s, bool main) {
  gfx->fillRoundRect(x, 252, 144, 52, 12, main ? UI_BAR_OK : UI_TRACK);
  gfx->setTextColor(main ? UI_WHITE : UI_INK);
  setCur(x + (144 - textW(s, 2)) / 2, 270);
  printT(s);
}

static void tripLine(const char *s, int y, uint8_t size) {
  gfx->setTextColor(UI_INK);
  setSize(size);
  setCur(centerX(s, size), y);
  printT(s);
}

void drawTripAsk() {
  if (!tripAsk || reportPending) return;  // el resumen del ajedrez, primero
  if (tripAsk == TA_GO) { drawAskBox(T(S_TRIP_GO_Q), T(S_TRIP_GO_HINT)); return; }
  gfx->fillRoundRect(64, 136, 338, 184, 16, UI_WHITE);
  gfx->drawRoundRect(64, 136, 338, 184, 16, UI_INK);
  if (tripAsk == TA_CARD) {
    const TravelPlace *p = travelPlace(tripNow);
    uint8_t wx = gWxForce > 0 ? (uint8_t)gWxForce : tripWx();
    const char *w = T((StrId)(S_SKY_CLEAR + wx - WX_CLEAR)),
               *l = T(gPhase == PH_TWILIGHT && sceneHour() < 12 ? S_SKY_DAWN : (StrId)(S_SKY_DAY + gPhase));
    tripLine(T(S_TRIP_HERE), 152, 2);
    tripLine(gLang == LANG_ZH ? p->zh : p->en, 180, 3);
    int tw = max(textW(w, 2), textW(l, 2)), x = CX - (92 + 16 + tw) / 2;
    gfx->fillRoundRect(x, 222, 92, 80, 12, RGB565_BLACK);
    drawWxIcon(wx, gPhase == PH_NIGHT, x + 46, 262);
    gfx->setTextColor(UI_INK);
    setSize(2);
    setCur(x + 108, 240);
    printT(w);
    setCur(x + 108, 270);
    printT(l);
    return;
  }
  // hasta las 7 es "hoy"; luego, "mañana"
  StrId cuando = pet.lastSeenEpoch % 86400 < 7 * 3600 ? S_TRIP_TODAY : S_TRIP_TMRW;
  if (tripAsk == TA_HOME) {
    const bool hoy = cuando == S_TRIP_TODAY;
    tripLine(T(S_TRIP_HOME_Q), hoy ? 168 : 154, 2);
    if (!hoy) tripLine(T(S_TRIP_DAY), 184, 2);
    tripLine(T(cuando), hoy ? 200 : 212, 2);
    tripAskButton(84, T(S_TRIP_HOME), true);
    tripAskButton(238, T(S_TRIP_STAY), false);
  } else {
    tripLine(T(S_TRIP_GOING), 168, 2);
    tripLine(T(cuando), 200, 2);
    tripAskButton(84, T(S_TRIP_HOME), true);
    tripAskButton(238, T(S_TRIP_KEEP), false);
  }
}

static void tripDepart() {
  const TravelState s0 = trip;
  const TravelBook b0 = tripBook;
  bool rotos = false;
  while (travelDepart(trip, tripBook, tripEnv())) {
    if (tripLoad()) { tripSave(true); return; }
    trip = s0;  // ese mapa esta roto: a otro sitio
    tripBook = b0;
    rotos = true;
  }
  toast(T(rotos ? S_TRIP_OLD_MAPS : S_TRIP_NO_MAPS));
}

void tripAskTap(int16_t x, int16_t y) {
  uint8_t ask = tripAsk;
  tripAsk = TA_NONE;
  bool b1 = x >= 84 && x <= 228 && y >= 252 && y <= 304, b2 = x >= 238 && x <= 382 && y >= 252 && y <= 304;
  if (ask == TA_CARD) {
    trip.card = 0;
    tripSave(false);
  } else if (ask == TA_GO) {
    if (askTap(x, y)) tripDepart();
  } else if (ask == TA_HOME ? b1 && travelGoHome(trip, tripEnv().local) : b2 && travelKeepGoing(trip)) tripSave(false);
  sfxPlay(SFX_TAP);
}

// ---------- los huevos ----------
// donde se pone uno ahora (Pet::layEgg, Pet::eggPreview): el sitio, que tiempo hace y a que hora
EggAt tripEggAt() {
  EggAt a;
  a.place = tripPlace();
  a.wx = tripWx();
  a.hour = personaHour(sceneHour());
  return a;
}

// las n caras de Pet::eggPreview (una vez, al abrir la pregunta), centradas en cx; las que faltan en la pokedex, en sombra
void drawEggHeads(const int16_t *dex, int n, int cx, int y) {
  for (int i = 0; i < n; i++) {
    const uint8_t *t = thumbs.get(dex[i]);
    if (t) drawThumbIn(t, cx - n * 35 + i * 70, y, 2, !pet.isRegistered(dex[i]), 70);
  }
}

// ---------- consola ----------
void tripInfo() {  // TRIP
  static const char *const MODO[3] = { "en casa", "de viaje", "volviendo" };
  const TravelPlace *p = travelPlace(trip.place);
  int been = 0, stamps = 0;
  for (int i = 0; i < TRAVEL_MAX; i++) {
    been += travelBit(tripBook.been, i);
    stamps += travelBit(tripBook.stamp, i);
  }
  Serial.printf("viaje: %s, sitio %d %s, dia %u (movido el %u), tarjeta %u, sello hoy %u, visto %u %u\n", MODO[trip.mode], trip.place,
                p ? p->id : "-", trip.day, trip.last, trip.card, trip.inked, trip.seen[0], trip.seen[1]);
  Serial.printf("mapa %d%s, tiempo %u, se puede salir %d, conoce %d, sellos %d\n", tripNow, tripTest >= 0 ? " (prueba)" : "", tripWx(),
                tripCan, been, stamps);
}

void tripShow(int n) {  // TRIPTEST [n]: ese mapa en pantalla, sin guardar nada; sin numero, lo de antes
  tripTest = travelPlace(n) ? n : TRAVEL_HOME;
  if (tripTest >= 0 && !placesHas(travelPlace(n)->id)) {
    Serial.printf("no hay mapa de %s\n", travelPlace(n)->id);
    tripTest = TRAVEL_HOME;
  }
  if (!mapbookOpen) tripLoad();
  Serial.printf("mapa %d %s\n", tripNow, tripNow < 0 ? "(casa)" : travelPlace(tripNow)->id);
}
