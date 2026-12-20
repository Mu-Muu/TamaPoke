// La personalidad en pantalla (persona.h): lo que dice y, en el patio, la costumbre de cada especie. Va a su
// sitio y hace lo suyo con las animaciones que ya tiene, mas unos dibujitos. No da puntos ni toca las barras.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)

enum : uint8_t { HA_LOOK = 0x40, HA_FACE, HA_DANCE, HA_BALL, HA_HOP };  // poses hechas con las de siempre (PMD_*)
static struct {
  uint8_t id = HB_STILL, step = 0, act = PMD_IDLE;
  int8_t side = 1;                        // a que lado le queda lo que mira
  float a = 0, fx = 0, fy = 0, gx = 0, gy = 0;  // la vuelta; la mariposa y adonde va
  uint32_t t0 = 0, next = 0;
} hab;
static int8_t habForce = -1;

// ---------- lo que dice ----------
// en chino y en ingles, a su manera; los demas idiomas ya tienen esa frase traducida
const char *petSay(uint8_t situation, StrId id) {
  return gLang == LANG_ZH || gLang == LANG_EN ? personaSay(pet.speciesId, situation) : T(id);
}

// el tiempo de ahora como en la ficha (WX_* - 1); de noche no hay sol ni nubes de que hablar, y de viaje no lo comenta
static uint8_t skyNow() {
  if (tripOn() || !gWxView.valid || gWxView.kind == WX_UNKNOWN || (gNight && gWxView.kind <= WX_CLOUDY)) return 255;
  return gWxView.kind - 1;
}

// charlar: una frase propia, algo de su caracter o de sus gustos que venga a cuento
const char *petChat(int16_t dex, char *buf, size_t n) {
  static const char *last = nullptr;
  const Persona &p = personaOf(dex);
  const char *s = nullptr;
  for (int k = 0; k < 4 && (!s || s == last); k++) {
    int r = random(10);
    s = r < 4 ? personaOwn(dex, random(2)) : nullptr;
    if (!s && r < 7) s = personaSay(dex, PS_CHAT1 + random(3));
    if (s) continue;
    uint8_t t[6], c = 0;
    t[c++] = PK_PLAY;
    if (yardOn() && !tripOn()) { t[c++] = PK_SPOT; t[c++] = PK_HABIT; }
    if (skyNow() == p.wx) t[c++] = PK_WX;
    if (skyNow() == p.wxNo) t[c++] = PK_WXNO;
    if (personaHour(sceneHour()) == p.hour) t[c++] = PK_TIME;
    s = personaLike(dex, t[random(c)]);
  }
  last = s;
  if (random(2)) return s;
  const char *tone = personaLike(dex, PK_TONE);  // con su muletilla, si cabe
  snprintf(buf, n, "%s%s", tone, s);
  if (s[0] >= 'A' && s[0] <= 'Z' && s[0] != 'I') buf[strlen(tone)] += 'a' - 'A';  // en ingles: "Oh, do stars..."
  setSize(2);
  return textW(buf, 2) <= 362 ? buf : s;
}

// como se mueve al hablarle o al acariciarle la cabeza, y con que expresion
static void temperReact(uint32_t ms, const char *say) {
  static const uint8_t HOW[TP_COUNT][2] = {
    { REACT_BOUNCE, EMO_NOTE }, { PMD_NOD, EMO_HEART }, { PMD_IDLE, EMO_SWEAT }, { PMD_POSE, EMO_EXCLAIM }, { REACT_BOUNCE, EMO_FOOD }, { PMD_SIT, EMO_DOTS },
    { PMD_NOD, EMO_QUESTION }, { PMD_POSE, EMO_SPARK }, { PMD_NOD, EMO_HEART }, { REACT_SPIN, EMO_EXCLAIM }, { PMD_NOD, EMO_NOTE }, { PMD_BREATH, EMO_SPARK } };
  const uint8_t *h = HOW[personaOf(pet.speciesId).temper];
  react(h[0], ms, say);
  showEmote(h[1], ms);
}

void petTalk() { temperReact(1600, petChat(pet.speciesId, bubbleBuf, sizeof(bubbleBuf))); }

// una caricia (TC_*): se nota si es la que mas le gusta o la que no
void petTouched(uint8_t tc, uint8_t act, uint32_t ms, uint8_t situation, StrId id) {
  const Persona &p = personaOf(pet.speciesId);
  const char *say = petSay(situation, id);
  if (p.noTouch == tc) {
    react(PMD_IDLE, ms, random(3) ? personaLike(pet.speciesId, PK_NOTOUCH) : say);
    showEmote(EMO_SWEAT, ms);
    return;
  }
  bool fav = p.touch == tc;
  if (fav && random(2)) say = personaLike(pet.speciesId, PK_TOUCH);
  if (tc == TC_HEAD) temperReact(ms, say);
  else react(act, ms, say);
  if (fav) showEmote(EMO_HEART, ms + 600);
}

// ---------- la costumbre ----------
// cada especie a su paso, y segun lo que este haciendo
float petPace() {
  float v = 0.76f + 0.12f * personaOf(pet.speciesId).pace;
  if (beh.activity != ACT_HABIT) return v;
  return v * (hab.id == HB_LAPS ? 2.3f : hab.id == HB_CHASE ? 1.7f : hab.id == HB_SNEAK ? 0.5f : 1.0f);
}

// da vueltas por todo el patio: el de la granja se aparta a mirar, como con la pelota
bool habitRoams() { return beh.activity == ACT_HABIT && (hab.id == HB_LAPS || hab.id == HB_CHASE || hab.id == HB_PATROL); }

// adonde ir en un paseo cualquiera: a veces a su sitio; si hace el tiempo que no le gusta, junto a la casa
bool petSpot(float &x, float &y) {
  const Persona &p = personaOf(pet.speciesId);
  bool no = skyNow() == p.wxNo;
  if (random(no ? 2 : 3)) return false;
  yardPlace(no ? (uint8_t)SP_HOUSE : p.spot, x, y);
  return habitClear(x, y);
}

// con un invitado en la senda, por delante de el
static bool habitClear(float &x, float &y) {
  float g;
  if (guestSpot(g) && yardGap(x, y, g, visitorGround(0)) < 1) y = visitorGround(0) + 64;
  yardClamp(x, y);
  return true;
}

static void habitGo(float x, float y) {
  habitClear(x, y);
  hab.side = x > beh.x ? 1 : -1;
  beh.mode = 1;
  beh.targetX = x;
  beh.targetY = y;
  petShorten();
  beh.until = millis() + 15000;
}

static void habitGoPlace(uint8_t spot) {
  float x, y;
  yardPlace(spot, x, y);
  habitGo(x, y);
}

static void habitRing(float da, float r) {  // al siguiente punto de la vuelta
  hab.a += da;
  habitGo(YARD_CX + YARD_RX * r * cosf(hab.a), YARD_CY + YARD_RY * r * sinf(hab.a));
}

static bool habitPose(uint8_t act, uint32_t ms, uint8_t e) {
  uint32_t now = millis();
  beh.mode = 0;
  beh.t0 = hab.t0 = now;
  beh.until = now + ms;
  hab.act = act;
  if (e) showEmote(e, min(ms, (uint32_t)2200));
  if (hab.step == 2 && hab.id == personaOf(pet.speciesId).habit && !bubbleUntil && !dimStage && !tripOn() && !random(3)) {  // al llegar, a veces lo cuenta
    bubbleText = personaLike(pet.speciesId, PK_HABIT);
    bubbleUntil = now + 4000;
    nextBubble = now + 60000;
  }
  return true;
}

static void habitFly(float x, float y) { hab.gx = x; hab.gy = y; }

void habitForce(int n) { habForce = n >= 0 && n < HB_COUNT ? n : -1; }
bool habitDue(uint32_t now) { return (int32_t)(now - hab.next) >= 0 && !mailVisitorOn() && !guestReportOn(); }

void habitStart(uint32_t now) {
  const Persona &p = personaOf(pet.speciesId);
  hab.id = tripHabit(habForce >= 0 ? habForce : p.habit);
  habForce = -1;
  hab.step = 0;
  hab.side = random(2) ? 1 : -1;
  hab.a = atan2f((beh.y - YARD_CY) / YARD_RY, (beh.x - YARD_CX) / YARD_RX);
  hab.fx = beh.x + hab.side * 90;
  hab.fy = beh.y - 110;
  hab.next = now + (personaHour(sceneHour()) == p.hour ? 45000 : 75000) + random(45000);  // a su hora, mas
  habitStep(now);
}

// lo siguiente de la costumbre, cuando llega adonde iba o acaba la pose; false: ya esta
bool habitStep(uint32_t now) {
  if (!yardOn()) return false;
  int s = hab.step++;
  uint8_t spot = personaOf(pet.speciesId).spot, sit = pmd.has(PMD_SIT) ? PMD_SIT : PMD_IDLE;
  switch (hab.id) {
    case HB_PATROL:  // cinco paradas alrededor, mirando a los lados
      if (s > 10) return false;
      if (s == 10) return habitPose(PMD_NOD, 1300, EMO_SPARK);
      if (s & 1) return habitPose(HA_LOOK, 1300, s == 5 ? EMO_QUESTION : EMO_NONE);
      habitRing(1.25f, 0.8f);
      return true;
    case HB_SOAK:
      if (!s) habitGoPlace(SP_POND);
      else return s == 1 && habitPose(sit, 7500, EMO_NOTE);
      return true;
    case HB_SNIFF:
      if (!s) habitGoPlace(SP_FLOWERS);
      else return s == 1 ? (hab.side = -1, habitPose(HA_FACE, 1500, EMO_NONE)) : s == 2 && habitPose(PMD_NOD, 4200, EMO_HEART);
      return true;
    case HB_NAP:  // bajo un arbol
      if (!s) habitGoPlace(spot == SP_TREE_L || spot == SP_PINE || spot == SP_HOUSE ? spot : (uint8_t)SP_TREE_R);
      else return s == 1 ? habitPose(PMD_SLEEP, 15000, EMO_NONE) : s == 2 && habitPose(HA_HOP, 900, EMO_NOTE);
      return true;
    case HB_CHASE: {  // cuatro carreras detras de la mariposa, que se escapa siempre
      if (s == 8) { habitFly(hab.fx + hab.side * 160, -60); return habitPose(PMD_IDLE, 2200, EMO_DOTS); }
      if (s > 8) return false;
      if (s & 1) { habitFly(hab.fx - hab.side * 40, hab.fy - 34); return habitPose(HA_HOP, 800, s == 1 ? EMO_EXCLAIM : EMO_NONE); }
      habitRing(1.6f + random(20) / 10.0f, 0.75f);
      habitFly(beh.targetX + hab.side * 34, beh.targetY - 74);
      return true;
    }
    case HB_PRACTICE:  // su golpe, tres veces
      if (!s) { habitGoPlace(SP_MIDDLE); return true; }
      if (s > 6) return false;
      if (s == 6) return habitPose(pmd.has(PMD_POSE) ? (uint8_t)PMD_POSE : (uint8_t)HA_HOP, 1500, EMO_SPARK);
      if (!(s & 1)) return habitPose(PMD_IDLE, 500, EMO_NONE);
      if (!pmd.has(PMD_ATTACK)) return habitPose(HA_HOP, 900, EMO_NONE);
      habitPose(PMD_ATTACK, pmdActTotalMs(pmd.acts[PMD_ATTACK]), EMO_NONE);
      beh.mode = 2;  // entera y una sola vez
      beh.act = PMD_ATTACK;
      return true;
    case HB_DANCE:
      if (!s) habitGoPlace(SP_MIDDLE);
      else return s == 1 ? habitPose(HA_DANCE, 6000, EMO_NONE) : s == 2 && habitPose(pmd.has(PMD_POSE) ? (uint8_t)PMD_POSE : (uint8_t)HA_HOP, 1300, EMO_SPARK);
      return true;
    case HB_HIDE:  // entre la hierba alta, asomandose, y sale de un salto
      if (!s) habitGoPlace(spot);
      else return s == 1 ? habitPose(PMD_IDLE, 6000, EMO_NONE) : s == 2 && habitPose(HA_HOP, 1400, EMO_EXCLAIM);
      return true;
    case HB_DIG:
      if (!s) habitGoPlace(spot);
      else return s == 1 ? habitPose(PMD_IDLE, 3800, EMO_NONE) : s == 2 && habitPose(PMD_IDLE, 2800, EMO_SPARK);
      return true;
    case HB_LAPS:  // dos vueltas corriendo
      if (s == 16) return habitPose(sit, 2400, EMO_SWEAT);
      if (s > 16) return false;
      habitRing(0.785f, 0.85f);
      return true;
    case HB_SNEAK: {  // de puntillas hasta el otro lado, parandose
      if (s > 7) return false;
      if (s == 7) return habitPose(HA_HOP, 1100, EMO_EXCLAIM);
      if (s & 1) return habitPose(HA_FACE, 800, s == 3 ? EMO_DOTS : EMO_NONE);
      if (!s) { hab.gx = beh.x < YARD_CX ? YARD_CX + 90 : YARD_CX - 90; hab.gy = YARD_CY + random(31) - 10; }
      habitGo(beh.x + (hab.gx - beh.x) / (4 - s / 2), beh.y + (hab.gy - beh.y) / (4 - s / 2));
      return true;
    }
    case HB_GREET:  // se acerca a saludarte
      if (!s) habitGoPlace(SP_FRONT);
      else return s == 1 ? habitPose(PMD_NOD, 1000, EMO_NONE) : s == 2 ? habitPose(HA_HOP, 1900, EMO_HEART) : s == 3 && habitPose(sit, 2000, EMO_NONE);
      return true;
    case HB_BALL:
      if (!s) { habitGoPlace(SP_MIDDLE); return true; }
      if (s > 1) return false;
      ball.on = true;
      ball.x = beh.x + hab.side * 60;
      ball.vx = 0;
      ball.last = now;
      return habitPose(HA_BALL, 9500, EMO_EXCLAIM);
    case HB_LETTER:  // mira el buzon y se queda pensando en la carta
      if (!s) habitGoPlace(SP_MAIL);
      else return s == 1 ? (hab.side = -1, habitPose(HA_FACE, 1600, EMO_QUESTION)) : s == 2 ? habitPose(sit, 4500, EMO_NONE) : s == 3 && habitPose(HA_HOP, 900, EMO_HEART);
      return true;
    case HB_GAZE:
      if (!s) habitGoPlace(spot);
      else return s == 1 && habitPose(sit, 7500, EMO_DOTS);
      return true;
    default:  // HB_STILL
      if (!s) habitGoPlace(spot);
      else return s == 1 && habitPose(pmd.has(PMD_BREATH) ? (uint8_t)PMD_BREATH : sit, 7500, EMO_NONE);
      return true;
  }
}

// animacion de la pose de ahora (parado)
uint8_t habitAct(uint32_t now) {
  switch (hab.act) {
    case HA_LOOK: beh.t0 = now; return now - hab.t0 < 650 ? PMD_WALKL : PMD_WALKR;  // fotograma fijo: no camina
    case HA_FACE: beh.t0 = now; return hab.side > 0 ? PMD_WALKR : PMD_WALKL;
    case HA_DANCE: { static const uint8_t P[4] = { PMD_WALKL, PMD_IDLE, PMD_WALKR, PMD_IDLE }; return P[(now - hab.t0) / 300 % 4]; }
    case HA_BALL: return ballStep(now);
    case HA_HOP: return PMD_IDLE;
    case PMD_SLEEP: showEmote(EMO_ZZZ, 300); return PMD_SLEEP;
  }
  return hab.act;
}

// cuanto se levanta del suelo (negativo: agachado)
int habitLift(uint32_t now) {
  if (beh.mode != 0) return 0;
  uint32_t t = now - hab.t0;
  if (hab.act == HA_HOP) return (int)(12 * fabsf(sinf(t * 0.012f)));
  if (hab.act == HA_DANCE) return (int)(6 * fabsf(sinf(t * 0.0105f)));
  if (hab.id == HB_DIG && hab.step == 2) return (now / 80) & 1 ? 3 : 0;
  if (hab.id == HB_HIDE && hab.step == 2) return -(int)(min(t / 14, (uint32_t)22) + 9 * sinf(t * 0.0022f));
  return 0;
}

// ---------- los dibujitos (en cuadros de 2 px, como el patio) ----------
static void dot(float x, float y, int w, int h, uint16_t c) { gfx->fillRect((int)x & ~1, (int)y & ~1, w, h, c); }

// cosas que salen al escarbar: solo para enseñarlas
static const char *const DUG[4][8] = {
  { "..oooo..", ".oaabao.", "oabaabao", "oabaabao", "oabaabao", ".oabbao.", "..oaao..", "...oo..." },  // concha
  { "........", ".oooooo.", "oabbbbao", "oaabbaao", ".oaabao.", "..oaao..", "...oo...", "........" },  // piedra de color
  { "..oooo..", ".oaaaao.", "oabaabao", "oaaaaaao", "oabaabao", ".oaaaao.", "..oooo..", "........" },  // boton
  { "...oo...", "..obbo..", ".obbbbo.", "oooooooo", ".oaaaao.", ".oaaaao.", "..oaao..", "...oo..." },  // bellota
};
static const uint16_t DUG_COL[4][2] = { { C565(0xf8, 0xc8, 0xb8), C565(0xe8, 0x90, 0x88) }, { C565(0x58, 0xb8, 0xe8), C565(0xc8, 0xf0, 0xff) },
                                        { C565(0xf0, 0xb8, 0x40), C565(0x80, 0x50, 0x20) }, { C565(0xd0, 0x90, 0x48), C565(0x80, 0x58, 0x30) } };

// debajo del compañero
void habitBack(uint32_t now) {
  int x = (int)beh.x, g = petGround();
  uint32_t t = now - hab.t0;
  if (hab.id == HB_LAPS && beh.mode == 1) {  // polvo detras
    for (int i = 0; i < 4; i++) {
      int k = (now / 60 + i * 5) % 20;
      gfx->fillCircle(x - hab.side * (14 + k), g - 2 - k / 4, 5 - k / 5, C565(0xd8, 0xc8, 0xa0));
    }
  }
  if (beh.mode != 0) return;
  if (hab.id == HB_SOAK) {
    int r = min((int)(t / 14), 46);
    gfx->fillEllipse(x, g - 2, r, r / 4 + 1, C565(0x58, 0xa8, 0xd8));
    int o = (t / 40) % 24;
    if (r > 40) gfx->drawEllipse(x, g - 2, 22 + o, 5 + o / 4, C565(0xd0, 0xf0, 0xff));
  } else if (hab.id == HB_DIG) {
    gfx->fillEllipse(x, g, 28, 7, C565(0x70, 0x50, 0x30));
  } else if (hab.id == HB_STILL) {
    for (int i = 0; i < 2; i++) {
      int k = (t / 40 + i * 22) % 44;
      gfx->drawEllipse(x, g - 2, 16 + k, 4 + k / 4, k < 30 ? C565(0xff, 0xf0, 0xa0) : C565(0xc8, 0xe0, 0x90));
    }
  }
}

static void habitGrass(int cx, int ground, int rows) {  // brota del suelo: solo las filas de arriba
  const YardSprite &s = YARD_SPRITES[YP_TALLGRASS];
  if (rows > s.h) rows = s.h;
  for (int r = 0; r < rows; r++)
    for (int c = 0; c < s.w; c++) {
      uint8_t v = s.px[r * s.w + c];
      if (v != YARD_CLEAR) gfx->fillRect(cx - s.w + 2 * c, ground - 2 * (rows - r), 2, 2, yardColor(v, false, false, 0));
    }
}

static void habitFlyer(uint32_t now) {  // la mariposa; en invierno un copo y de noche una luciernaga
  hab.fx += (hab.gx - hab.fx) * 0.09f;
  hab.fy += (hab.gy - hab.fy) * 0.09f;
  int x = (int)(hab.fx + 8 * sinf(now / 260.0f)), y = (int)(hab.fy + 6 * cosf(now / 190.0f));
  if (y < -10) return;
  if (gNight) {
    gfx->fillCircle(x, y, 6, C565(0x50, 0x70, 0x20));
    gfx->fillCircle(x, y, 3, C565(0xf0, 0xff, 0x80));
  } else if (yardSeasonNow() == SEASON_WINTER) {
    gfx->fillRect(x - 7, y - 1, 14, 2, C565(0x90, 0xc8, 0xf0));
    gfx->fillRect(x - 1, y - 7, 2, 14, C565(0x90, 0xc8, 0xf0));
    gfx->fillRect(x - 3, y - 3, 6, 6, UI_WHITE);
  } else {  // mas grande que las del verano, y rosa
    int a = (now / 110) % 2 ? 11 : 4;
    gfx->fillEllipse(x - a, y - 3, a, 8, C565(0xf0, 0x60, 0xa8));
    gfx->fillEllipse(x + a, y - 3, a, 8, C565(0xf0, 0x60, 0xa8));
    gfx->fillEllipse(x - a, y - 3, a / 2, 4, C565(0xff, 0xd0, 0xe8));
    gfx->fillEllipse(x + a, y - 3, a / 2, 4, C565(0xff, 0xd0, 0xe8));
    gfx->fillRect(x - 1, y - 8, 3, 14, UI_INK);
  }
}

// por delante del compañero (ya dibujado: gPmdTopX/Y es su cabeza)
void habitFront(uint32_t now) {
  int x = (int)beh.x, g = petGround(), top = gPmdTopY;
  uint32_t t = now - hab.t0;
  if (hab.id == HB_CHASE) habitFlyer(now);
  if (hab.id == HB_PRACTICE && beh.mode == 2) {  // el golpe: a media animacion, el destello a los lados
    int k = (int)t - pmdActTotalMs(pmd.acts[PMD_ATTACK]) / 2;
    if (k > 0 && k < 320)
      for (int i = 0; i < 6; i++) {
        float a = i * 1.047f + 0.5f, r = 34 + k / 11.0f;
        gfx->fillTriangle((int)(x + r * cosf(a)), (int)(g - 22 + r * 0.6f * sinf(a)), (int)(x + (r + 16) * cosf(a - 0.12f)), (int)(g - 22 + (r + 16) * 0.6f * sinf(a - 0.12f)),
                          (int)(x + (r + 16) * cosf(a + 0.12f)), (int)(g - 22 + (r + 16) * 0.6f * sinf(a + 0.12f)), i & 1 ? C565(0xff, 0xe0, 0x60) : C565(0xff, 0xa0, 0x40));
      }
  }
  if (beh.mode != 0) return;
  switch (hab.id) {
    case HB_SOAK:
      for (int i = 0; i < 7; i++) {  // gotas
        float k = (t / 45 + i * 4) % 22 / 22.0f;
        dot(x + (i - 3) * 14 * (0.4f + k), g - 6 - 54 * k * (1 - k) * (1 + i % 3 * 0.4f), 4, 4, i & 1 ? C565(0xd0, 0xf0, 0xff) : C565(0x60, 0xb0, 0xf0));
      }
      break;
    case HB_SNIFF:
      if (hab.step > 2)
        for (int i = 0; i < 5; i++) {
          int k = (t / 50 + i * 9) % 45;
          petal((int)(x - 30 + i * 12 + 6 * sinf(now / 300.0f + i)), g - 8 - k * 2, now, i);
        }
      break;
    case HB_NAP: {  // una hoja que cae
      if (hab.act != PMD_SLEEP) break;
      int k = (t / 45) % 80;
      dot(x - 34 + 12 * sinf(k / 8.0f), g - 80 + k, 6, 4, yardSeasonNow() == SEASON_AUTUMN ? C565(0xe0, 0x90, 0x30) : C565(0x58, 0xb0, 0x50));
      break;
    }
    case HB_DANCE:
      if (hab.act == HA_DANCE)
        for (int i = 0; i < 3; i++) {
          int k = (t / 45 + i * 13) % 40, nx = x + (i - 1) * 46 + (int)(6 * sinf(now / 220.0f + i)), ny = g - 24 - 2 * k;
          uint16_t c = i == 0 ? C565(0xe8, 0x50, 0x80) : i == 1 ? C565(0x40, 0x90, 0xe0) : C565(0xe0, 0xa0, 0x20);
          gfx->fillCircle(nx, ny, 4, c);
          gfx->fillRect(nx + 2, ny - 14, 2, 14, c);
          gfx->fillRect(nx + 2, ny - 14, 8, 4, c);
        }
      break;
    case HB_HIDE:
      if (hab.step == 2) {
        int rows = min((int)(t / 20), 21);
        for (int i = -1; i <= 1; i++) habitGrass(x + i * 32, g + (i ? 30 : 34), rows);
      } else {
        for (int i = 0; i < 8; i++)  // hojas por el aire
          dot(x + (i - 3.5f) * t / 18, g - 20 - t / 12.0f + t * t / 12000.0f, 6, 4, C565(0x50, 0xa8, 0x48));
      }
      break;
    case HB_GAZE:
      if (gNight) {
        for (int i = 0; i < 4; i++)
          if ((now / 350 + i * 3) % 5) {
            int sx = x - 54 + i * 34, sy = max(top - 18, 130) - (i & 1 ? 14 : 0);
            dot(sx - 4, sy, 10, 2, C565(0xff, 0xf0, 0xa0));
            dot(sx, sy - 4, 2, 10, C565(0xff, 0xf0, 0xa0));
          }
      } else {  // una nubecilla
        int cx = x - 60 + (int)(t / 70), cy = max(top - 22, 130);
        gfx->fillCircle(cx - 12, cy, 8, UI_WHITE);
        gfx->fillCircle(cx, cy - 5, 11, UI_WHITE);
        gfx->fillCircle(cx + 13, cy, 8, UI_WHITE);
        gfx->fillRect(cx - 14, cy, 30, 8, UI_WHITE);
      }
      break;
    case HB_DIG:
      if (hab.step == 2) {
        for (int i = 0; i < 8; i++) {  // tierra
          float k = (t / 40 + i * 3) % 14 / 14.0f;
          dot(x + (i - 3.5f) * 13 * (0.5f + k), g - 90 * k * (1 - k) - 4, 4, 4, i & 1 ? C565(0x90, 0x68, 0x40) : C565(0x68, 0x48, 0x28));
        }
      } else {
        int o = hab.next / 1000 % 4, ox = x - 12, oy = max(top - 34, 116) + (int)(3 * sinf(now / 200.0f));
        for (int r = 0; r < 8; r++)
          for (int c = 0; c < 8; c++) {
            char k = DUG[o][r][c];
            if (k != '.') gfx->fillRect(ox + 3 * c, oy + 3 * r, 3, 3, k == 'o' ? UI_INK : DUG_COL[o][k == 'b']);
          }
      }
      break;
    case HB_LETTER:
      if (hab.step == 3) {  // piensa en una carta
        int ex = x + 34, ey = max(top - 30, 118);
        gfx->fillCircle(ex - 18, ey + 34, 3, UI_WHITE);
        gfx->fillCircle(ex - 10, ey + 26, 4, UI_WHITE);
        gfx->fillRoundRect(ex - 8, ey - 8, 44, 32, 12, UI_WHITE);
        gfx->fillRect(ex + 2, ey, 24, 16, C565(0xff, 0xf0, 0xd0));
        gfx->drawRect(ex + 2, ey, 24, 16, UI_INK);
        gfx->drawLine(ex + 2, ey, ex + 14, ey + 8, UI_INK);
        gfx->drawLine(ex + 25, ey, ex + 14, ey + 8, UI_INK);
      }
      break;
    case HB_STILL:
      for (int i = 0; i < 5; i++) {
        int k = (t / 55 + i * 11) % 55;
        dot(x - 40 + i * 20 + 4 * sinf(now / 400.0f + i), g - 10 - k * 3 / 2, 4, 4, C565(0xff, 0xf0, 0xa0));
      }
      break;
  }
}
