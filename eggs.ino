// Los huevos del nido: en el suelo del patio, ponerlos, la pocion, abrirlos y la tarjeta de cada dia.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)
// Donde caen y por donde se anda entre ellos, en eggspot.h; los dias, el sorteo y lo que se guarda, en pet.cpp.

// ---------- el dibujo ----------

static const char *const EGG_ART[EGG_H] = {  // k contorno, h luz, m color, s sombra, d mancha
  ".....kkkkk.....",
  "....khhmmmk....",
  "...khhmmmmmk...",
  "...khhmmddmk...",
  "..khhmmmddmmk..",
  "..khmmmmmmmsk..",
  ".khhmmmmmmmmsk.",
  ".khmmddmmmmmsk.",
  ".khmddddmmmssk.",
  "khhmmddmmmmmssk",
  "khmmmmmmmmmmssk",
  "khmmmmmmmddmssk",
  "kmmmmmmmddddssk",
  "kmmddmmmmddsssk",
  ".kmddmmmmmsssk.",
  ".kmmmmmmmssssk.",
  "..kmmmmmssssk..",
  "...kkmsssskk...",
  ".....kkkkk.....",
};
// luz, color, sombra y mancha: comun, raro, legendario, de agua, fosil y el de region
static const uint8_t EGG_PAL[EGG_KINDS + 1][4][3] = {
  { { 252, 246, 226 }, { 246, 232, 196 }, { 214, 184, 146 }, { 120, 176, 96 } },
  { { 226, 242, 255 }, { 168, 212, 244 }, { 110, 158, 214 }, { 252, 246, 226 } },
  { { 255, 244, 184 }, { 250, 212, 100 }, { 218, 158, 56 }, { 222, 92, 84 } },
  { { 216, 250, 250 }, { 130, 220, 224 }, { 70, 168, 190 }, { 44, 110, 176 } },
  { { 232, 218, 198 }, { 196, 172, 144 }, { 150, 124, 100 }, { 110, 84, 68 } },
  { { 255, 246, 255 }, { 232, 204, 250 }, { 184, 148, 222 }, { 250, 204, 72 } },
};

static uint16_t eggInk(char c, uint8_t kind) {
  if (c == 'k') return C565(43, 29, 32);
  const uint8_t *p = EGG_PAL[kind][c == 'h' ? 0 : c == 'm' ? 1 : c == 's' ? 2 : 3];
  return C565(p[0], p[1], p[2]);
}

// con la esquina en (x, y) a escala s. luz (0-16): hacia el blanco; noche: los colores del patio a oscuras;
// ladeo: cuanto se inclina arriba, en pixeles
static void eggArt(uint8_t kind, int x, int y, int s, int luz, bool patio, int ladeo) {
  if (kind > EGG_KINDS) kind = EGG_COMMON;
  auto tono = [&](char c) {
    uint16_t v = eggInk(c, kind);
    if (luz) v = lerp565(v, C565(0xff, 0xf8, 0xe0), luz, 16);
    if (patio && gNight) v = lerp565(v, C565(0x18, 0x28, 0x58), 2, 5);  // algo mas claros que el suelo: que se encuentren
    else if (patio && gPhase == PH_TWILIGHT) v = lerp565(v, C565(0xe0, 0x80, 0x40), 1, 7);
    return v;
  };
  for (int r = 0; r < EGG_H; r++) {
    const char *f = EGG_ART[r];
    int dx = ladeo * (EGG_H - r) / EGG_H;
    forRuns(EGG_W, [&](int c) { return f[c] == '.' ? -1 : (int)f[c]; },
            [&](int c0, int len, int k) { gfx->fillRect(x + c0 * s + dx, y + r * s, len * s, s, tono((char)k)); });
  }
}

// una luna por dia que falta, en filas de cuatro como mucho; (cx, y) es el centro de arriba. Devuelve el alto
static int eggMoons(int cx, int y, int n, int r, uint16_t fondo) {
  const int paso = 2 * r + 4, filas = n > 4 ? 2 : 1;
  for (int i = 0; i < n; i++) {
    int f = filas == 2 && i >= (n + 1) / 2, enFila = filas == 1 ? n : f ? n / 2 : (n + 1) / 2, c = f ? i - (n + 1) / 2 : i;
    int x = cx - (enFila - 1) * paso / 2 + c * paso, my = y + r + f * paso;
    gfx->fillCircle(x, my, r, C565(0xff, 0xdc, 0x70));
    gfx->fillCircle(x + r / 2 + 1, my - r / 3, r - 1, fondo);
  }
  return filas * paso - 4;
}

// ---------- en el suelo del patio ----------

static EggMap *eggMap = nullptr;  // PSRAM: se monta al llegar a cada sitio
static int16_t eggMapOf = -2;       // de que sitio es (TRAVEL_HOME: el patio)
static uint32_t eggMapCrc = 0;      // y de que mapa: al recibir otro paquete puede ser el mismo sitio con otro
static EggSpot eggAt[NEST_MAX], eggLast;
static uint32_t eggKey[NEST_MAX] = {};  // de que huevo es eggAt (0: hueco libre)
static uint32_t eggDrop[NEST_MAX] = {}, eggTapped[NEST_MAX] = {};  // cuando cayo y cuando lo tocaron

static void eggForget() {
  for (int i = 0; i < NEST_MAX; i++) {
    eggKey[i] = 0;
    eggAt[i] = EggSpot();
  }
}

// el mapa de donde esta ahora. En otro, cada huevo tiene otro sitio (K11)
static bool eggMapHere() {
  int16_t sitio = tripMap();
  const uint32_t crc = sitio == TRAVEL_HOME ? 0 : placeCrc;
  if (sitio == eggMapOf && crc == eggMapCrc) return true;
  if (!eggMap) eggMap = (EggMap *)ps_malloc(sizeof(EggMap));
  if (!eggMap) return false;
  eggMapHome(*eggMap);  // tambien de viaje: los botones son los mismos
  if (sitio != TRAVEL_HOME) {
    for (int c = 0; c < PLACE_CELLS; c++) {
      if (placeMap->flags[c] & PLF_WALK) eggMap->suelo[c >> 3] |= 1 << (c & 7);
      else eggMap->suelo[c >> 3] &= ~(1 << (c & 7));
      eggMap->tapa[c] = placeMap->occ[c];
    }
    for (int i = 0; i < 2; i++) eggMap->hueco[i] = { placeMap->slot[i][0], placeMap->slot[i][1] };
  }
  eggMapJoin(*eggMap);
  eggMapOf = sitio;
  eggMapCrc = crc;
  eggLast = EggSpot();
  eggForget();
  return true;
}

static const EggSpot *eggSpots() {
  if (!eggsDown()) eggForget();
  else if (!eggMapHere()) return eggAt;
  for (int i = 0; i < NEST_MAX; i++) {
    const NestEgg &e = pet.nest[i];
    uint32_t k = e.ready ? e.seed + 1u : 0;
    if (k == eggKey[i]) continue;
    eggAt[i] = EggSpot();
    if (k) eggAt[i] = eggSpotClear(*eggMap, e.seed + eggTurn(eggMapOf - TRAVEL_HOME), eggAt, NEST_MAX);
    eggKey[i] = k;
  }
  return eggAt;
}

// el azar de uno nuevo (Pet::seedFn): el que lo deja lejos de los otros, del ultimo y del compañero
uint16_t eggNewSeed(const Pet &) {
  auto azar = [] { return (uint16_t)random(65536); };
  if (!eggMapHere()) return azar();
  uint16_t s = eggSeed(*eggMap, eggSpots(), NEST_MAX, eggLast, azar, [](EggSpot p) {
    return eggStand(&p, 1, beh.x, beh.y) && eggStand(&p, 1, yardFarmX(), yardFarmY());
  });
  eggLast = eggSpot(*eggMap, s);
  return s - eggTurn(eggMapOf - TRAVEL_HOME);
}

bool eggsDown() {  // ¿hay alguno puesto?
  for (const NestEgg &e : pet.nest)
    if (e.ready) return true;
  return false;
}

// el patio sale aunque el jugador tenga elegido el paisaje: los huevos, el que nace y el que lo recibe
bool eggsHome() { return eggsDown() || hatchOn() || duosMeeting(); }

bool eggsStandOk(float x, float y) { return eggStand(eggSpots(), NEST_MAX, x, y); }
void eggsStand(float &x, float &y) { eggStandNear(eggSpots(), NEST_MAX, x, y); }
void eggsWay(float x, float y, float &tx, float &ty) { eggWay(eggSpots(), NEST_MAX, x, y, tx, ty); }

// un paso hacia la linea libre del centro (la pelota): -1 o 1, hacia donde anda; 0, ya esta en ella
int eggsToLine(float paso) {
  float tx = constrain(beh.x, (float)EGG_LX0, (float)EGG_LX1), ty = EGG_LINE;
  if (fabsf(beh.x - tx) < 1 && fabsf(beh.y - ty) < 1) { beh.y = ty; return 0; }
  eggsWay(beh.x, beh.y, tx, ty);
  float dx = tx - beh.x, dy = ty - beh.y, k = min(paso / hypotf(dx, dy), 1.0f);
  beh.x += dx * k;
  beh.y += dy * k;
  return dx < 0 ? -1 : 1;
}

// el compañero no se queda encima ni delante de un huevo: va a un sitio libre (en drawPetPMD, cada fotograma)
void eggsMakeRoom() {
  if (!eggsDown()) return;
  if (beh.mode == 1) { eggsStand(beh.targetX, beh.targetY); return; }
  if (ball.on || eggsStandOk(beh.x, beh.y)) return;
  if (pet.sleeping) { eggsStand(beh.x, beh.y); return; }
  beh.activity = ACT_WALK;
  beh.mode = 1;
  beh.targetX = beh.x;
  beh.targetY = beh.y;
  eggsStand(beh.targetX, beh.targetY);
  beh.until = millis() + 15000;
}

// una caca que caeria encima de un huevo, a un hueco libre de la linea de arriba
void eggsPoop(int i, int &x, int &y) {
  const EggSpot *e = eggSpots();
  auto toca = [&](int x0, int x1, int y0, int y1) {
    for (int k = 0; k < NEST_MAX; k++)
      if (e[k].b && x0 - 2 < 2 * e[k].x + 15 && x1 + 2 > 2 * e[k].x - 15 && 2 * e[k].b > y0 && 2 * e[k].b - 38 < y1) return true;
    return false;
  };
  int libre = 0;
  for (int k = 0; k <= i; k++) {  // la misma cuenta para todas: cada una se lleva un hueco distinto
    x = 136 + k * 42;
    y = 304;
    if (!toca(x + 8, x + 25, 312, 334)) continue;
    while (libre < 7 && toca(132 + 24 * libre, 148 + 24 * libre, 280, 303)) libre++;
    x = 124 + 24 * libre++;
    y = 273;
  }
}

static uint32_t eggNow(int i, uint32_t now) { return now + i * 530; }  // que no se muevan todos a la vez

// la sombra, pegada al suelo: antes que nadie (drawYard)
void eggsShadow() {
  const EggSpot *e = eggSpots();
  for (int i = 0; i < NEST_MAX; i++) {
    if (!e[i].b) continue;
    static const uint8_t MEDIO[4] = { 7, 8, 8, 6 };
    for (int r = 0; r < 4; r++)
      for (int x = e[i].x - MEDIO[r]; x <= e[i].x + MEDIO[r]; x++)
        gfx->fillRect(2 * x, 2 * (e[i].b - 2 + r), 2, 2, lerp565(yardAt(x, e[i].b - 2 + r), gNight ? C565(0x0c, 0x18, 0x30) : C565(0x30, 0x60, 0x40), 1, 2));
  }
}

// los que se apoyan entre y0 y y1 (yardFront): asi pasan por delante o por detras de quien anda
void eggsDraw(int y0, int y1) {
  const EggSpot *e = eggSpots();
  uint32_t now = millis();
  for (int i = 0; i < NEST_MAX; i++) {
    int base = 2 * e[i].b;
    if (!base || base <= y0 || base > y1) continue;
    int alto = 0, ladeo = 0, dias = pet.eggDaysLeft(i);
    uint32_t cae = now - eggDrop[i], t = eggNow(i, now);
    if (eggDrop[i] && cae < 700) {  // recien puesto: cae y bota una vez
      float f = cae < 350 ? cae / 350.0f : (cae - 350) / 350.0f;
      alto = cae < 350 ? (int)(90 * (1 - f * f)) : (int)(40 * f * (1 - f));
    } else if (!dias) {  // listo: salta
      uint32_t k = t % 1500;
      if (k < 480) alto = (int)(14 * sinf(k * PI / 480));
    } else if ((eggTapped[i] && now - eggTapped[i] < 900) || t % 5200 < 440) {
      ladeo = (now / 110) & 1 ? 4 : -4;
    }
    eggArt(pet.nest[i].kind, 2 * e[i].x - 2 * EGG_HX, base - 2 * EGG_H - alto, 2, 0, true, ladeo);
    if (dias && !(eggDrop[i] && cae < 700) && !(eggTapped[i] && now - eggTapped[i] < 2600) && !(e[i].b > 158 && duosOn())) {  // las lunas que le quedan; delante de una escena, no
      int r = dias > 4 ? 4 : 5, w = 8 + (2 * r + 4) * (dias > 4 ? (dias + 1) / 2 : dias), h = dias > 4 ? 28 : 18, y = base - 2 * EGG_H - 3 - h;
      gfx->fillRoundRect(2 * e[i].x - w / 2, y, w, h, 8, UI_INK);
      eggMoons(2 * e[i].x, y + 4, dias, r, UI_INK);
    }
  }
}

// un bocadillo con la punta en (cx, abajo), sin salirse del circulo
static void eggSay(const char *s, int cx, int abajo, uint16_t fondo) {
  int w = textW(s, 2) + 16, h = 26, y = abajo - 7 - h;
  int lejos = max(abs(y - CY), abs(y + h - CY)), medio = (int)sqrtf(224 * 224 - lejos * lejos) - w / 2;
  int x = constrain(cx, CX - max(medio, 0), CX + max(medio, 0)) - w / 2;
  gfx->fillTriangle(cx - 8, y + h - 2, cx + 8, y + h - 2, cx, y + h + 7, UI_INK);
  gfx->fillRoundRect(x, y, w, h, 9, fondo);
  gfx->drawRoundRect(x, y, w, h, 9, UI_INK);
  gfx->fillTriangle(cx - 6, y + h - 3, cx + 6, y + h - 3, cx, y + h + 4, fondo);
  gfx->setTextColor(UI_INK);
  setSize(2);
  setCur(x + 8, y + 5);
  printT(s);
}

// lo que dicen, por delante de todos: los dias al tocarlo, o "tocame" (de uno en uno, que no se tapen)
void eggsTalk() {
  if (bubbleUntil) return;  // habla el compañero: los bocadillos se tapaban
  const EggSpot *e = eggSpots();
  uint32_t now = millis();
  int listos = 0, turno = 0;
  for (int i = 0; i < NEST_MAX; i++) listos += e[i].b && pet.eggReady(i);
  if (listos) turno = now / 2000 % listos;
  for (int i = 0; i < NEST_MAX; i++) {
    if (!e[i].b || (eggDrop[i] && now - eggDrop[i] < 700)) continue;
    int arriba = 2 * e[i].b - 2 * EGG_H - 2;
    if (pet.eggReady(i)) {
      if (turno-- == 0 && !duosOn()) eggSay(T(S_NEST_TAP), 2 * e[i].x, arriba - 14, C565(0xff, 0xe8, 0x90));
    } else if (eggTapped[i] && now - eggTapped[i] < 2600) {
      char l[40];
      snprintf(l, sizeof(l), T(S_NEST_DAYS_FMT), pet.eggDaysLeft(i));
      eggSay(l, 2 * e[i].x, arriba, UI_WHITE);
    }
  }
}

// ¿el dedo cae en un huevo, y no mas cerca de alguien? Su numero, o -1
int eggsTouchAt(int16_t x, int16_t y) {
  if (!eggsDown() || !yardOn() || pet.evolving() || !mainScreenFree() || mailPanelOpen() || gvOnCta(x, y) || grassHitAt(x, y)) return -1;
  for (const auto &b : buttons)
    if (hypotf(x - b.cx, y - b.cy) <= BTN_HIT) return -1;
  const EggSpot *e = eggSpots();
  float mejor = EGG_TAP + 0.5f;
  int cual = -1;
  for (int i = 0; i < NEST_MAX; i++) {
    float d = hypotf(x - 2 * e[i].x, y - (2 * e[i].b - 2 * EGG_CY));
    if (e[i].b && d < mejor) { mejor = d; cual = i; }
  }
  if (cual < 0) return -1;
  if (!pet.questAway() && hypotf(x - beh.x, y - (beh.y + gPmdTopY) / 2) < mejor) return -1;
  if (yardFarmDist(x, y) < mejor) return -1;
  // el invitado y el mensajero andan por detras: solo si el dedo esta en el huevo
  if ((guestTouchAt(x, y) || mailHoldsTouch(x, y)) && (abs(x - 2 * e[cual].x) > 16 || y < 2 * (e[cual].b - EGG_H))) return -1;
  return cual;
}

// ---------- preguntas y avisos ----------

// una cosa cada vez, por encima de la principal o de la mochila: poner uno, a cual echarle la pocion, si se
// despierta al compañero, que se queda el ultimo que se abra, y lo que trajo el dia
enum : uint8_t { EU_NONE, EU_LAY, EU_POTION, EU_WAKE, EU_LAST, EU_CARD };
static uint8_t eggUi = EU_NONE, eggUiArg = 0, eggHeads = 0;
static int16_t eggHead[3];  // lo que puede salir del que se va a poner
static uint32_t eggUiUntil = 0;

bool eggsAsking() {
  if (eggUi && !timeLeft(eggUiUntil)) {
    eggUi = EU_NONE;
    shopDirty = true;
  }
  return eggUi;
}

static void eggAsk(uint8_t que, uint8_t arg, uint32_t ms) {
  eggUi = que;
  eggUiArg = arg;
  eggUiUntil = millis() + ms;
  shopDirty = true;
  tapGuard(600);  // sale bajo el dedo: un doble toque contestaba sin verla
}

void eggsCancel() {
  if (eggUi == EU_CARD) pet.giftSeen();
  eggUi = EU_NONE;
  shopDirty = true;
}

static const char *eggMsg(uint8_t r) {
  return T(r == NEST_FULL ? S_NEST_FULL : r == NEST_NO_ITEM ? S_NONE_LEFT : r == NEST_LOCKED ? S_NEST_LOCKED
           : r == NEST_NO_CLOCK ? S_TIME_UNSET : r == NEST_READY ? S_NEST_READY : r == NEST_TODAY ? S_NEST_TODAY : S_CANT_USE);
}

static const char *eggName(uint8_t kind) { return T(kind == EGG_REGION ? S_ITEM_EGG_REGION : ITEM_NAME[eggItem(kind)]); }

static void eggLay(uint8_t kind) {
  int i = 0;
  while (i < NEST_MAX && pet.nest[i].ready) i++;
  uint8_t r = kind == EGG_REGION ? pet.layRegionEgg() : pet.layEgg(kind, tripEggAt());
  if (r != NEST_OK && r != NEST_TAPS) { toast(eggMsg(r)); return; }
  if (r == NEST_OK && i < NEST_MAX) {  // a la principal, a verlo caer
    eggDrop[i] = millis();
    eggTapped[i] = eggDrop[i] + 700;  // y dice cuanto falta
    bubbleUntil = 0;
    sfxPlay(SFX_TAP);
  }
  closeShop();
}

// tocar uno de la mochila: si se puede poner, la pregunta con sus dias
void eggAskLay(uint8_t kind) {
  if (pet.eggAtOnce()) { eggLay(kind); return; }  // sin nadie: el de siempre, el de tres toques
  bool lleno = true;
  for (const NestEgg &e : pet.nest) lleno = lleno && e.ready;
  if (!farmReady()) toast(T(S_NEED_SD));  // sin tarjeta no hay patio: ni se le veria ni se podria abrir
  else if (lleno) toast(eggMsg(NEST_FULL));
  else if (!pet.lastSeenEpoch) toast(eggMsg(NEST_NO_CLOCK));
  else if (kind != EGG_REGION && pet.eggLocked(kind)) toast(eggMsg(NEST_LOCKED));
  else {
    eggHeads = pet.eggPreview(kind, tripEggAt(), eggHead);  // una vez: mira la pokedex entera
    eggAsk(EU_LAY, kind, 30000);
  }
}

void eggAskPotion() {
  if (!eggsDown()) toast(T(S_NEST_NONE));
  else eggAsk(EU_POTION, 0, 30000);
}

// los del nido en columnas, para elegir: sus centros
static int eggCols(int8_t slot[NEST_MAX]) {
  int n = 0;
  for (int i = 0; i < NEST_MAX; i++)
    if (pet.nest[i].ready) slot[n++] = i;
  return n;
}
static int eggColX(int k, int n, int paso) { return CX - (n - 1) * paso / 2 + k * paso; }

static void eggPotion(int i) {
  uint8_t r = pet.useHatchPotion(i);
  if (r == NEST_OK) sfxPlay(SFX_HEART);
  toast(r == NEST_OK && !pet.eggReady(i) ? T(S_NEST_POTION) : eggMsg(r == NEST_OK ? (uint8_t)NEST_READY : r));
}

#define EU_Y 252  // los dos botones: hacerlo (verde) y no (rojo)
#define EU_H 52
#define EU_ABAJO 40  // en la de poner uno, mas abajo: encima van las caras
#define EU_SI_X 84
#define EU_SI_W 170
#define EU_NO_X 268
#define EU_NO_W 114

void eggsAskTap(int16_t x, int16_t y) {
  uint8_t que = eggUi;
  if (que == EU_LAY) y -= EU_ABAJO;
  bool si = x >= EU_SI_X && x <= EU_SI_X + EU_SI_W && y >= EU_Y && y <= EU_Y + EU_H;
  eggsCancel();
  if (que == EU_LAY && si) eggLay(eggUiArg);
  if ((que == EU_LAST || que == EU_WAKE) && si) eggOpen(eggUiArg, que);
  if (que == EU_POTION && y > 130 && y < 320) {
    int8_t slot[NEST_MAX];
    int n = eggCols(slot);
    for (int k = 0; k < n; k++)
      if (abs(x - eggColX(k, n, 104)) < 50) eggPotion(slot[k]);
  }
}

static void eggLine(const char *s, int y, uint16_t col) {  // centrado; a la mitad si no cabe
  int z = textW(s, 2) <= 316 ? 2 : 1;
  gfx->setTextColor(col);
  setSize(z);
  setCur(centerX(s, z), y);
  printT(s);
}

static void eggButton(int x, int w, uint16_t col, const char *s) {
  const int by = eggUi == EU_LAY ? EU_Y + EU_ABAJO : EU_Y;
  gfx->fillRoundRect(x, by, w, EU_H, 12, col);
  int z = textW(s, 2) <= w - 8 ? 2 : 1;
  gfx->setTextColor(UI_WHITE);
  setSize(z);
  setCur(x + (w - textW(s, z)) / 2, by + 18);
  printT(s);
}

void drawEggAsk() {
  if (!eggsAsking()) return;
  const int top = eggUi == EU_LAY ? 94 : 130, alto = eggUi == EU_LAY ? 266 : 190;
  gfx->fillRoundRect(64, top, 338, alto, 16, UI_WHITE);
  gfx->drawRoundRect(64, top, 338, alto, 16, UI_INK);
  char l[40];
  if (eggUi == EU_CARD) {
    int y = 234;
    if (eggUiArg & DAY_UPDATE) {
      for (int k = -1; k <= 1; k++) eggArt(EGG_COMMON, CX - 22 + k * 70, 144, 3, 0, false, 0);
      y = eggUiArg & DAY_FOUND ? 214 : 224;
      eggLine(T(S_NEST_GIFT), y, UI_INK);
      y += 30;
    } else eggArt(EGG_COMMON, CX - 30, 146, 4, 0, false, 0);
    if (eggUiArg & DAY_FOUND) { eggLine(T(S_NEST_FOUND), y, UI_INK); y += 30; }
    eggLine(T(S_NEST_BAG), y + 4, UI_HINT);
    return;
  }
  if (eggUi == EU_POTION) {
    eggLine(T(S_NEST_WHICH), 144, UI_INK);
    int8_t slot[NEST_MAX];
    int n = eggCols(slot);
    for (int k = 0; k < n; k++) {
      int x = eggColX(k, n, 104), dias = pet.eggDaysLeft(slot[k]);
      gfx->fillRoundRect(x - 48, 172, 96, 132, 12, UI_BG_DAY);
      gfx->drawRoundRect(x - 48, 172, 96, 132, 12, UI_INK);
      eggArt(pet.nest[slot[k]].kind, x - 22, 180, 3, 0, false, 0);
      if (dias) {
        gfx->fillRoundRect(x - 38, 246, 76, dias > 4 ? 40 : 26, 10, UI_INK);
        eggMoons(x, 252, dias, dias > 4 ? 6 : 7, UI_INK);
      } else drawMap(SPR_ICON_STAR, 16, x - 16, 248, 2, false);
    }
    return;
  }
  if (eggUi == EU_LAY) {
    int dias = EGG_DAYS[eggUiArg];
    snprintf(l, sizeof(l), T(S_NEST_DAYS_FMT), dias);
    eggArt(eggUiArg, 92, 114, 4, 0, false, 0);
    int cx = 276, z = textW(eggName(eggUiArg), 2) <= 226 ? 2 : 1, w = 14 + 22 * (dias > 4 ? (dias + 1) / 2 : dias);
    gfx->setTextColor(UI_INK);
    setSize(z);
    setCur(cx - textW(eggName(eggUiArg), z) / 2, 108);
    printT(eggName(eggUiArg));
    gfx->fillRoundRect(cx - w / 2, 130, w, dias > 4 ? 50 : 28, 12, UI_INK);
    eggMoons(cx, 135, dias, 9, UI_INK);
    z = textW(l, 2) <= 226 ? 2 : 1;
    setSize(z);
    gfx->setTextColor(UI_INK);
    setCur(cx - textW(l, z) / 2, 188);
    printT(l);
    drawEggHeads(eggHead, eggHeads, CX, 216);
    eggButton(EU_SI_X, EU_SI_W, UI_BAR_OK, T(S_NEST_PUT));
  } else {
    eggArt(pet.nest[eggUiArg].kind, CX - 22, 137, 3, 0, false, 0);
    eggLine(T(eggUi == EU_WAKE ? S_ASLEEP : S_NEST_LAST), 202, UI_INK);
    eggLine(T(eggUi == EU_WAKE ? S_NEST_WAKE : S_NEST_OPEN), 227, UI_INK);
    eggButton(EU_SI_X, EU_SI_W, UI_BAR_OK, T(S_YES));
  }
  eggButton(EU_NO_X, EU_NO_W, UI_BAR_BAD, T(S_NO));
}

// ---------- abrir uno ----------

#define HS_LUZ 600  // lo que tarda en subir la luz, y en bajar
static struct {
  bool on = false, corto = false, nuevo = false, granja = false, soltado = false;
  uint32_t t0 = 0;  // 0: aun no se ha dibujado
  uint8_t kind = 0, paso = 0;
  int16_t dex = 0, otro = 0;  // el que nace y el que ya tenia (el que lo recibe; 0: nadie)
  bool shiny = false, otroShiny = false;
} hs;
static PmdMon hatchPmd;
static int16_t hatchOld = 0, hatchBaby = 0;  // abriendo varios seguidos: el compañero de antes del primero, y el bebe de ahora
static bool hatchOldShiny = false;
static uint32_t hatchAt = 0;

bool hatchOn() { return hs.on; }

// los tiempos (ms): primera grieta, segunda, luz, nace, se acaba. Si quedan mas por abrir, mas corta
static uint32_t hatchT(int k) {
  static const uint16_t T5[2][5] = { { 1100, 2000, 2600, 3200, 5600 }, { 500, 900, 1300, 1900, 3600 } };
  return T5[hs.corto][k];
}

static void hatchEnd() {
  hs.on = false;
  hatchPmd.unload();
  tapGuard(500);
  if (hs.corto) return;
  if (hs.granja) duosHandover(hs.dex, hs.shiny);  // se conocen en el patio; el bebe se va a la granja...
  else if (hatchOld && pet.inFarm(hatchOld)) duosHandover(hatchOld, hatchOldShiny);  // ...o se va el que estaba
  hatchOld = 0;
}

// abrir el huevo i; `dicho`: la pregunta que ya ha contestado. El orden es el de hatchNest (pet.h): la granja,
// luego la partida y al final la animacion
void eggOpen(int i, uint8_t dicho) {
  static char aviso[96];
  if (guestCompanionAbroad()) { toast(guestAbroadText(pet.speciesId)); return; }
  if (pet.questAway()) { toast(T(S_AWAY)); return; }
  if (farmReady() && !farmSettled(pet)) { toast(T(S_NEED_SD)); return; }
  PetRec bebe, antes, f;
  uint8_t r = pet.hatchNest(i, bebe, antes);
  if (r == NEST_WAIT) {
    snprintf(aviso, sizeof(aviso), T(S_NEST_DAYS_FMT), pet.eggDaysLeft(i));
    toast(aviso);
    return;
  }
  if (r != NEST_OK) { toast(eggMsg(r)); return; }
  bool hay = antes.speciesId >= 1, cambia = true;
  if (!farmReady()) { toast(T(S_NEED_SD)); return; }  // sin tarjeta tampoco se le veria nacer
  if (hay && pet.inFarm(antes.speciesId)) cambia = farmPeek(antes.speciesId, f) && sameMon(f, antes);
  int listos = 0;
  for (int k = 0; k < NEST_MAX; k++) listos += pet.eggReady(k);
  if (listos > 1 && cambia && dicho == EU_NONE) { eggAsk(EU_LAST, i, 20000); return; }
  if (pet.sleeping && dicho != EU_WAKE) { eggAsk(EU_WAKE, i, 20000); return; }
  if (pet.sleeping) {
    pet.toggleLight();
    pet.hatchNest(i, bebe, antes);  // la ficha del compañero, ya despierto
  }
  if (hay && !farmPut(pet, cambia ? antes : bebe)) { toast(T(S_NEED_SD)); return; }
  hs = {};
  hs.kind = pet.nest[i].kind;
  hs.nuevo = !pet.isRegistered(bebe.speciesId);
  hs.corto = listos > 1;
  hs.granja = !cambia;
  hs.dex = bebe.speciesId;
  hs.shiny = bebe.shiny;
  hs.otro = hay ? antes.speciesId : 0;
  if (!hatchOld || millis() - hatchAt > 120000 || hatchBaby != antes.speciesId) {  // el primero de la tanda
    hatchOld = hay ? antes.speciesId : 0;
    hatchOldShiny = antes.shiny;
  }
  hatchBaby = cambia ? bebe.speciesId : antes.speciesId;
  hatchAt = millis();
  duosBorn(antes, bebe);             // hereda sus amigos
  pet.commitHatch(i, bebe, cambia);  // ya esta guardado: ahora la animacion
  pet.delayBanners(hatchT(4));
  hatchPmd.load(bebe.speciesId, bebe.shiny);
  bubbleUntil = 0;
  hs.on = true;
  tapGuard(1200);  // que el doble toque que lo abrio no se salte el huevo
  Serial.printf("nido: nace #%d%s, %s\n", hs.dex, hs.shiny ? " shiny" : "", cambia ? "companero" : "a la granja");
}

// tocarlo en el patio (o en la pantalla de sin compañero)
void eggsTap(int i) {
  if (pet.eggReady(i)) { eggOpen(i, EU_NONE); return; }
  eggTapped[i] = millis();
  bubbleUntil = 0;
  sfxPlay(SFX_TAP);
}

void hatchTap() {  // un toque, a ver quien es; otro, se acaba
  if (!hs.t0) return;
  uint32_t t = millis() - hs.t0;
  if (t < hatchT(3)) {
    hs.t0 = millis() - hatchT(3);
    tapGuard(700);
  } else hatchEnd();
}

// luz de verdad, mezclada con lo que hay debajo: mas fuerte en el centro. fuerza 0-16
static void hatchGlow(int cx, int cy, int r, int fuerza) {
  uint16_t *fb = gfx->getFramebuffer();
  if (!fb || r < 4) return;
  const uint16_t luz = C565(0xff, 0xf4, 0xd0);
  for (int y = max(0, (cy - r) & ~1); y < min(LCD_HEIGHT, cy + r); y += 2) {
    int medio = (int)sqrtf((float)max(r * r - (y - cy) * (y - cy), 0));
    for (int x = max(0, (cx - medio) & ~1); x < min(LCD_WIDTH, cx + medio); x += 2) {
      int d2 = (x - cx) * (x - cx) + (y - cy) * (y - cy), k = fuerza * 4 * (r * r - d2) / (r * r);  // 0-64
      uint16_t *p = fb + y * LCD_WIDTH + x, v = lerp565(*p, luz, min(k * 2, 48), 64);
      p[0] = p[1] = p[LCD_WIDTH] = p[LCD_WIDTH + 1] = v;
    }
  }
}

static void hatchText(const char *s, int y, int z, uint16_t col) {
  int lejos = max(CY - y, y + 8 * z - CY);
  if (textW(s, z) > 2 * (int)sqrtf(226 * 226 - lejos * lejos)) z--;  // lo que cabe a esa altura del circulo
  setSize(z);
  printOutlined(s, centerX(s, z), y, col, UI_INK, 2);
}

void renderHatch(uint32_t now) {
  if (!hs.t0) hs.t0 = now ? now : 1;
  uint32_t t = now - hs.t0, nace = hatchT(3);
  static const uint8_t SON[3] = { SFX_TAP, SFX_TAP, SFX_HATCH };
  while (hs.paso < 3 && t >= hatchT(hs.paso == 2 ? 3 : hs.paso)) sfxPlay(SON[hs.paso++]);
  if (yardOn()) drawYard();
  else drawBackground();
  const int s = 6, gx = CX - EGG_W * s / 2, suelo = 306, gy = suelo - EGG_H * s;
  int luz = t < hatchT(2) ? 0 : t < nace ? (int)((t - hatchT(2)) * 16 / (nace - hatchT(2))) : t < nace + HS_LUZ ? 16 - (int)((t - nace) * 16 / HS_LUZ) : 0;
  gfx->fillEllipse(CX, suelo - 4, 62, 13, lerp565(yardOn() ? yardAt(CX / 2, suelo / 2) : C565(0x78, 0xc0, 0x78), C565(0x10, 0x20, 0x38), 1, 3));
  if (luz) hatchGlow(CX, 246, 60 + luz * 6, luz);
  if (t < nace) {
    // se mueve a golpes, cada vez mas seguidos; justo despues de cada grieta, mas fuerte
    uint32_t golpe = t % (t < hatchT(0) ? 550 : 330);
    int ladeo = golpe < 330 ? ((t / 110) & 1 ? 9 : -9) : 0;
    eggArt(hs.kind, gx, gy, s, luz, false, ladeo);
    static const int8_t G1[][2] = { { 7, 2 }, { 7, 3 }, { 6, 4 }, { 7, 5 }, { 8, 6 }, { 7, 7 }, { 7, 8 }, { 6, 8 } };
    static const int8_t G2[][2] = { { 1, 10 }, { 2, 9 }, { 3, 10 }, { 4, 11 }, { 5, 10 }, { 6, 9 }, { 8, 9 }, { 9, 10 }, { 10, 11 }, { 11, 10 }, { 12, 9 }, { 13, 10 },
                                    { 4, 12 }, { 10, 12 }, { 11, 13 } };
    auto raja = [&](const int8_t (*g)[2], int n) {
      for (int k = 0; k < n; k++) gfx->fillRect(gx + g[k][0] * s + ladeo * (EGG_H - g[k][1]) / EGG_H, gy + g[k][1] * s, s, s, lerp565(C565(43, 29, 32), C565(0xff, 0xe8, 0x90), luz, 16));
    };
    if (t >= hatchT(0)) raja(G1, 8);
    if (t >= hatchT(1)) raja(G2, 15);
  } else {
    uint32_t u = t - nace;
    int salto = (int)(26 * fabsf(sinf(u * 0.0075f)));
    if (hatchPmd.loaded) drawPmdActM(hatchPmd, PMD_IDLE, CX, suelo - 6 - salto, u, true, false, 4);
    for (int k = 0; k < 10 && u < 800; k++) {  // los trozos de cascara
      float a = k * 0.6283f + 0.3f, d = 40 + u * 0.16f;
      int px = CX + (int)(cosf(a) * d), py = 240 + (int)(sinf(a) * d * 0.7f + u * u * 0.00012f);
      gfx->fillRect(px, py, 8, 8, eggInk(k & 1 ? 'm' : k & 2 ? 'h' : 's', hs.kind));
    }
    if (hs.shiny) drawSparkles(CX, suelo - 130, u % 900);
    const DexEntry &d = DEX_TBL[hs.dex];
    uint8_t ra = d.rarity;
    hatchText(dexName(hs.dex), 62, 3, UI_WHITE);
    hatchText(T(ra == R_LEGENDARIO ? S_RAR_LEGEND : ra == R_RARO ? S_RAR_RARE : S_RAR_COMMON), 96, 2,
              ra == R_LEGENDARIO ? C_GOLD : ra == R_RARO ? C565(0x90, 0xd0, 0xff) : UI_WHITE);
    int y = 322;
    if (hs.nuevo) { hatchText(T(S_HATCH_NEW), y, 2, C565(0x9c, 0xf0, 0x90)); y += 26; }
    if (hs.shiny) { hatchText(T(S_IS_SHINY), y, 2, C_GOLD); y += 26; }
    if (hs.granja) {  // ya habia en la granja otro como el compañero: se queda el, y el bebe va alli
      char l[64];
      snprintf(l, sizeof(l), T(S_HATCH_WHY_FMT), dexName(hs.otro));
      hatchText(l, y, 2, UI_WHITE);
      hatchText(T(S_HATCH_FARM), y + 26, 2, UI_WHITE);
    }
  }
  gfx->flush();
  if (t >= hatchT(4)) hatchEnd();
}

// ---------- cada dia ----------

// el huevo de hoy (Pet::openDay) y la tarjeta que lo cuenta: con la principal a la vista y sin nada encima
void eggsTick(uint32_t now) {
  static uint32_t ultimo = 0;
  if (now - ultimo < 2000) return;
  ultimo = now;
  if (!guestMainVisible() || guestSceneOn() || duosOn() || wasPressed || mailPanelOpen() || mailVisitorBusy() || timeLeft(toastUntil) || (pet.isEgg() && !pet.vacant) || pet.evolving() || bannerOn())
    return;
  uint8_t trae = pet.openDay(!clockUnsure) | (pet.giftNew ? DAY_UPDATE : 0);
  if (!trae) return;
  eggAsk(EU_CARD, trae, pet.giftNew ? 3600000 : 12000);  // la del regalo, hasta que la toquen (tambien tras un reinicio)
  sfxPlay(SFX_MEDAL);
}

// ---------- sin compañero ----------

// la fila de los que esperan en el suelo, en la pantalla de elegir huevo (shop.ino)
void eggsRow(int x, int y, int w, int h) {
  int8_t slot[NEST_MAX];
  int n = eggCols(slot);
  uint32_t now = millis();
  gfx->fillRoundRect(x, y, w, h, 12, C565(0xcf, 0xe8, 0xb8));
  gfx->drawRoundRect(x, y, w, h, 12, inkColor());
  for (int k = 0; k < n; k++) {
    int cx = x + w * (2 * k + 1) / (2 * n), dias = pet.eggDaysLeft(slot[k]);
    uint32_t t = eggNow(slot[k], now) % 1500;
    int salto = !dias && t < 480 ? (int)(8 * sinf(t * PI / 480)) : 0;
    int lw = dias ? 8 + 12 * (dias > 4 ? (dias + 1) / 2 : dias) : textW(T(S_NEST_TAP), 2) + 10;
    bool cabe = dias || lw + 34 <= w / n;
    if (!cabe) lw = 16;  // con tres, en algunos idiomas: la estrella
    int x0 = cx - (30 + 4 + lw) / 2;
    eggArt(pet.nest[slot[k]].kind, x0, y + h / 2 - 19 - salto, 2, 0, false, eggTapped[slot[k]] && now - eggTapped[slot[k]] < 900 ? ((now / 110) & 1 ? 4 : -4) : 0);
    if (!cabe) { drawMap(SPR_ICON_STAR, 16, x0 + 34, y + h / 2 - 8, 1, false); continue; }
    if (!dias) {  // listo: lo dice donde los demas tienen las lunas
      gfx->fillRoundRect(x0 + 34, y + h / 2 - 12, lw, 24, 8, C565(0xff, 0xe8, 0x90));
      gfx->drawRoundRect(x0 + 34, y + h / 2 - 12, lw, 24, 8, UI_INK);
      gfx->setTextColor(UI_INK);
      setSize(2);
      setCur(x0 + 39, y + h / 2 - 8);
      printT(T(S_NEST_TAP));
      continue;
    }
    gfx->fillRoundRect(x0 + 34, y + h / 2 - (dias > 4 ? 16 : 9), lw, dias > 4 ? 30 : 17, 8, UI_INK);
    eggMoons(x0 + 34 + lw / 2, y + h / 2 - (dias > 4 ? 12 : 5), dias, 4, UI_INK);
  }
}

void eggsRowTap(int dx, int w) {
  int8_t slot[NEST_MAX];
  int n = eggCols(slot);
  if (!n) return;
  int i = slot[constrain(dx * n / w, 0, n - 1)];
  eggsTap(i);
  if (!pet.eggReady(i) && !hatchOn()) eggOpen(i, EU_NONE);  // dice los dias que faltan
}

// ---------- consola ----------

void eggsPrint() {  // NEST
  const EggSpot *e = eggSpots();
  Serial.printf("nido: hoy %u, pociones %u%s\n", travelDay(pet.lastSeenEpoch), pet.bag[ITEM_POTION_HATCH], pet.frozen ? " (PRUEBA: no se guarda nada)" : "");
  for (int i = 0; i < NEST_MAX; i++) {
    const NestEgg &n = pet.nest[i];
    if (!n.ready) Serial.printf("  %d: libre\n", i);
    else Serial.printf("  %d: tipo %u rareza %u shiny %u region %u, puesto %u listo %u (faltan %u) pocion %u, azar %u en (%d, %d)\n", i, n.kind, n.tier,
                       n.shiny, n.region, n.laid, n.ready, pet.eggDaysLeft(i), n.potion, n.seed, e[i].x, e[i].b);
  }
}

// NESTTEST 1: tres de prueba (a 3 dias, a 1 dia y listo) y pociones, solo en la RAM: desde aqui no se guarda
// nada. NESTTEST 0: reinicia, y vuelve la partida como estaba
void eggsTest(bool on) {
  if (!on) {
    if (!pet.frozen) return;
    Serial.println("reiniciando...");
    Serial.flush();
    ESP.restart();
    return;
  }
  if (!pet.lastSeenEpoch) { Serial.println("sin hora: no se puede"); return; }
  if (!pet.frozen) pet.flushSave();  // lo de antes de la prueba, guardado
  pet.frozen = true;
  uint16_t hoy = travelDay(pet.lastSeenEpoch);
  static const uint8_t KIND[NEST_MAX] = { EGG_LEGEND, EGG_COMMON, EGG_RARE }, TIER[NEST_MAX] = { R_LEGENDARIO, R_COMUN, R_RARO }, DIAS[NEST_MAX] = { 3, 1, 0 };
  for (NestEgg &n : pet.nest) n = NestEgg();
  for (int i = 0; i < NEST_MAX; i++) {
    NestEgg n = {};
    n.kind = KIND[i];
    n.tier = TIER[i];
    n.shiny = i == 2;
    n.laid = hoy + DIAS[i] - EGG_DAYS[KIND[i]];
    n.seed = eggNewSeed(pet);
    n.ready = hoy + DIAS[i];
    pet.nest[i] = n;
  }
  if (pet.bag[ITEM_POTION_HATCH] < 5) pet.bag[ITEM_POTION_HATCH] = 5;
  eggsPrint();
}
