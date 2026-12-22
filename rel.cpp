#include "rel.h"
#include <string.h>
#include "persona.h"
#include "pet.h"    // isNightMinute
#include "sport.h"  // typeOf

// ---------- como se llevan ----------
// por caracter, en el orden de TP_*; es simetrica
static const int8_t CARACTER[TP_COUNT][TP_COUNT] = {
  { 2, 0, 0, 2, 1, -1, 2, 1, 1, 2, 0, -1 },   // activo
  { 0, 2, 2, 0, 1, 2, 0, 0, 2, -1, 1, 2 },    // tranquilo
  { 0, 2, 1, 1, 1, 1, 0, -1, 3, -2, 1, 1 },   // timido
  { 2, 0, 1, -1, 1, 0, 2, -1, 1, 0, 2, 0 },   // valiente
  { 1, 1, 1, 1, 1, 2, 1, 1, 2, 0, 0, 1 },     // gloton
  { -1, 2, 1, 0, 2, 2, 0, 0, 1, 0, -1, 2 },   // perezoso
  { 2, 0, 0, 2, 1, 0, 2, 0, 1, 2, 1, 1 },     // curioso
  { 1, 0, -1, -1, 1, 0, 0, -2, 1, -1, 1, 1 },  // orgulloso
  { 1, 2, 3, 1, 2, 1, 1, 1, 2, 1, 1, 2 },     // dulce
  { 2, -1, -2, 0, 0, 0, 2, -1, 1, 1, -2, 0 },  // travieso
  { 0, 1, 1, 2, 0, -1, 1, 1, 1, -2, 1, -1 },  // serio
  { -1, 2, 1, 0, 1, 2, 1, 1, 2, 0, -1, 1 },   // soñador
};

// tipos que hacen buena pareja y los que se miran con recelo (no es la tabla de combate)
static const struct { uint8_t a, b; int8_t v; } TIPOS[] = {
  { TY_GRASS, TY_WATER, 1 }, { TY_GRASS, TY_GROUND, 1 }, { TY_GRASS, TY_BUG, 1 }, { TY_FIRE, TY_ICE, 1 }, { TY_WATER, TY_ICE, 1 },
  { TY_ROCK, TY_GROUND, 1 }, { TY_ROCK, TY_FIGHTING, 1 }, { TY_STEEL, TY_ELECTRIC, 1 }, { TY_GHOST, TY_DARK, 1 },
  { TY_GHOST, TY_PSYCHIC, 1 }, { TY_FAIRY, TY_DRAGON, 1 }, { TY_NORMAL, TY_FLYING, 1 },
  { TY_ELECTRIC, TY_WATER, -1 }, { TY_FIRE, TY_GRASS, -1 }, { TY_BUG, TY_FLYING, -1 }, { TY_POISON, TY_FAIRY, -1 }, { TY_DARK, TY_PSYCHIC, -1 },
};

// la forma de la que evoluciona, o 0 si sale de un huevo
static int16_t anterior(int16_t dex) {
  if (DEX_TBL[dex].rarity != R_EVO) return 0;
  if (DEX_TBL[dex - 1].evolvesTo == dex) return dex - 1;  // casi siempre es la de al lado
  for (const DexBranch &r : DEX_BRANCHES)
    if (r.to == dex) return (int16_t)r.from;
  for (int16_t p = 1; p <= DEX_COUNT; p++)
    if (DEX_TBL[p].evolvesTo == dex) return p;
  return 0;
}

static int16_t raiz(int16_t dex) {  // la primera de su familia
  if (dex < 1 || dex > DEX_COUNT) return 0;
  while (int16_t p = anterior(dex)) dex = p;
  return dex;
}

static bool familia(int16_t a, int16_t b) { return raiz(a) && raiz(a) == raiz(b); }

static int quimica(int16_t a, int16_t b, int luck, bool fam) {
  const Persona &p = personaOf(a), &q = personaOf(b);
  uint8_t ta = typeOf(a), tb = typeOf(b);
  int c = CARACTER[p.temper][q.temper] + (ta == tb);
  for (const auto &x : TIPOS)
    if ((x.a == ta && x.b == tb) || (x.a == tb && x.b == ta)) c += x.v;
  int gustos = (p.spot == q.spot) + (p.wx == q.wx) + (p.hour == q.hour) + (p.play == q.play) + (p.flavor == q.flavor && p.candy == q.candy);
  c += gustos >= 3 ? 2 : gustos == 2;
  c -= p.wx == q.wxNo || q.wx == p.wxNo;  // a uno le encanta el tiempo que el otro no aguanta
  if (fam) c = (c < 0 ? 0 : c) + 3;
  c += luck;
  return c < -3 ? -3 : c > 6 ? 6 : c;
}

int relChem(int16_t a, int16_t b, int luck) { return quimica(a, b, luck, familia(a, b)); }

static uint32_t mezcla(uint32_t x) {  // revuelve los bits (murmur3)
  x = (x ^ x >> 16) * 0x85EBCA6Bu;
  x = (x ^ x >> 13) * 0xC2B2AE35u;
  return x ^ x >> 16;
}

// el nacimiento en 16 bits: 0 = no se sabe
static uint16_t tagOf(const RelPet &p) {
  uint16_t t = (uint16_t)mezcla(p.born);
  return p.born && !t ? 1 : t;
}

static int suerte(uint32_t x, uint32_t y) {
  if (!x || !y) return 0;
  uint32_t h = mezcla(x < y ? x << 16 | y : y << 16 | x) & 3;
  return h == 0 ? -1 : h == 3 ? 1 : 0;
}

int relLuck(const RelPet &a, const RelPet &b) { return suerte(tagOf(a), tagOf(b)); }
int relFit(const RelPet &a, const RelPet &b) { return relChem(a.dex, b.dex, relLuck(a, b)); }

static const uint8_t NIVEL[RL_COUNT] = { 0, 25, 50, 80 };

static uint8_t inicio(int fit, bool fam) {
  if (fam) return NIVEL[RL_FRIEND];
  int s = 12 + 4 * fit;
  return (uint8_t)(s < 2 ? 2 : s > 34 ? 34 : s);
}

uint8_t relStart(const RelPet &a, const RelPet &b) { return inicio(relFit(a, b), familia(a.dex, b.dex)); }

uint8_t relLevel(uint8_t pts) {
  uint8_t l = RL_CLOSE;
  while (pts < NIVEL[l]) l--;
  return l;
}

// ---------- la tabla ----------
static bool valen(const RelPet &a, const RelPet &b) { return a.dex > 0 && b.dex > 0 && a.dex != b.dex && !a.guest && !b.guest; }

// Las fichas van por orden de llegada, y lo que hereda un bebe no se copia: se busca hacia atras. Antes de nacer, lo
// suyo era lo de la vieja, y lo de la vieja antes de nacer ella, de la suya. Puede haber mas de uno de una especie (el
// compañero y uno de la granja), cada uno con lo suyo
struct Quien {
  int16_t dex;  // la especie de hoy, que es la que llevan las fichas...
  uint16_t tag;
  int16_t era;  // ...y la que tenia en el momento por el que va la busqueda
  bool es(uint16_t d, uint16_t g) const { return d == dex && g == tag; }
  bool en(const RelRec &r) const { return es(r.a, r.tagA) || es(r.b, r.tagB); }
};

struct Lazo {
  RelRec *r = nullptr;  // de donde sale: la suya o la de una vieja. nullptr: no se conocen
  bool suya = false;
  bool fija = false;    // despues nacio un bebe que hereda de ella: no se toca
  uint8_t pts = 0;
  bool amigo() const { return r && pts >= NIVEL[RL_FRIEND]; }
};

// un paso atras: si r es una evolucion de q, era de la especie de antes; si es su nacimiento, pasa a ser su vieja
static bool atras(const RelRec &r, Quien &q) {
  if (r.flags & RF_EVO) {
    if (r.tagA == q.tag && (r.a == q.era || r.b == q.era)) q.era = (int16_t)(r.a == q.era ? r.b : r.a);
    return false;
  }
  bool b = r.flags & RF_B_BABY;
  if (!(r.flags & RF_BABY) || !(b ? q.es(r.b, r.tagB) : q.es(r.a, r.tagA))) return false;
  q.dex = q.era = (int16_t)(b ? r.a : r.b);
  q.tag = b ? r.tagA : r.tagB;
  for (int i = r.flags / RF_OLD_EVO; i > 0; i--) q.era = anterior(q.era);
  return true;
}

static Lazo lazo(const RelTable &t, const RelPet &x, const RelPet &y) {
  Lazo l;
  if (!valen(x, y)) return l;
  const Quien X = { x.dex, tagOf(x), x.dex }, Y = { y.dex, tagOf(y), y.dex };
  Quien p = X, q = Y;
  int i = t.h.n - 1;
  l.suya = true;
  for (; i >= 0; i--) {
    const RelRec &r = t.rec[i];
    bool deP = p.en(r), deQ = q.en(r);
    if (deP && deQ && !(r.flags & RF_EVO)) break;
    if (atras(r, p) || atras(r, q)) l.suya = false;
    else if ((r.flags & RF_BABY) && (deP || deQ)) l.fija = true;
  }
  if (i < 0) return Lazo();
  l.r = &t.rec[i];
  l.pts = l.r->pts;
  if (l.suya) return l;
  // y otra vez el camino, con lo que descuenta cada bebe que no se lleva bien con el otro
  int resta = 0, suelo = 0;
  p = X;
  q = Y;
  int16_t rp = raiz(p.dex), rq = raiz(q.dex);
  for (int k = t.h.n - 1; k > i; k--) {
    Quien u = p, v = q;
    bool deP = atras(t.rec[k], p);
    if (!deP && !atras(t.rec[k], q)) continue;
    int fit = quimica(u.era, v.era, suerte(u.tag, v.tag), rp == rq), s = inicio(fit, rp == rq) - resta;
    if (s > suelo) suelo = s;
    if (fit <= -2) resta += 10;
    if (deP) rp = raiz(p.dex);
    else rq = raiz(q.dex);
  }
  l.pts = (uint8_t)(l.pts - resta > suelo ? l.pts - resta : suelo);
  return l;
}

static void saca(RelTable &t, int i) {
  t.h.n--;
  memmove(&t.rec[i], &t.rec[i + 1], (size_t)(t.h.n - i) * sizeof(RelRec));
}

// Sitio para otra ficha, al final. Con la tabla llena sale la que hace mas que no se ve de las que no son amigas; las
// amigas, los nacimientos y las evoluciones no salen nunca: nullptr. Si nace un bebe, las de la vieja, las ultimas
static RelRec *hueco(RelTable &t, int16_t vieja = 0) {
  if (!t.rec) return nullptr;
  if (t.h.n == REL_MAX) {
    int sale = -1;
    uint32_t mejor = UINT32_MAX;
    for (int i = 0; i < t.h.n; i++) {
      const RelRec &r = t.rec[i];
      uint32_t k = (uint32_t)(r.a == vieja || r.b == vieja) << 16 | r.day;
      if (r.pts < NIVEL[RL_FRIEND] && k < mejor) { mejor = k; sale = i; }
    }
    if (sale < 0) return nullptr;
    saca(t, sale);
  }
  t.dirty = true;
  return &t.rec[t.h.n++];
}

static RelRec nueva(const RelPet &x, const RelPet &y, uint8_t pts, uint16_t day) {
  const RelPet &a = x.dex < y.dex ? x : y, &b = x.dex < y.dex ? y : x;
  return { (uint16_t)a.dex, (uint16_t)b.dex, tagOf(a), tagOf(b), day, 0, pts, 0, 0, 0 };
}

const RelRec *relFind(const RelTable &t, const RelPet &a, const RelPet &b) {
  Lazo l = lazo(t, a, b);
  return l.suya ? l.r : nullptr;
}

uint8_t relPoints(const RelTable &t, const RelPet &a, const RelPet &b) {
  Lazo l = lazo(t, a, b);
  return l.r ? l.pts : relStart(a, b);
}

uint16_t relApart(const RelTable &t, const RelPet &a, const RelPet &b, uint16_t day) {
  const RelRec *r = relFind(t, a, b);
  return r && r->days && day > r->day ? day - r->day : 0;
}

RelRec *relMeet(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day) {
  if (!valen(a, b)) return nullptr;
  Lazo l = lazo(t, a, b);
  RelRec *r = l.r;
  if (!l.suya || l.fija) {  // la primera vez que se ven, o de la que tienen hereda un bebe: sigue en otra
    RelRec otra = l.suya ? *r : nueva(a, b, r ? l.pts : relStart(a, b), day);
    otra.flags &= RF_PENDING | RF_B_BEGAN | RF_TODAY;  // el nacimiento se queda en la de antes
    RelRec *h = hueco(t);
    if (h) *(r = h) = otra;
    else if (!l.suya) return nullptr;
  }
  if (r->day != day || !r->days) {  // la primera vez que se ven hoy
    r->day = day;
    r->days++;
    r->gain = r->spells = 0;
    r->flags &= ~RF_TODAY;
    t.dirty = true;
  }
  return r;
}

// lo que sube, sin pasar del tope del dia
static void sube(RelTable &t, RelRec &r, const RelPet &a, const RelPet &b, int n) {
  int fit = relFit(a, b), queda = (fit >= 3 ? 10 : fit <= -2 ? 6 : 8) - r.gain;
  if (n > queda) n = queda;
  if (n > 100 - r.pts) n = 100 - r.pts;
  if (n <= 0) return;
  r.pts += (uint8_t)n;
  r.gain += (uint8_t)n;
  t.dirty = true;
}

// lo que se lleva por dia, a cero si ya es otro
static void hoy(RelTable &t, uint16_t day) {
  if (t.h.day == day) return;
  t.h.day = day;
  memset(t.h.trio, 0, sizeof(t.h.trio));
  t.h.scenes = t.h.quarrels = 0;
  t.dirty = true;
}

void relTogether(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day) {
  RelRec *r = relMeet(t, a, b, day);
  if (!r || r->spells >= 3) return;
  r->spells++;
  t.dirty = true;
  sube(t, *r, a, b, 1);
}

void relScene(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, uint8_t pts) {
  hoy(t, day);
  t.h.scenes++;
  t.dirty = true;
  RelRec *r = relMeet(t, a, b, day);
  if (r) sube(t, *r, a, b, pts);
}

void relBaby(RelTable &t, const RelPet &old, const RelPet &baby, const RelPet *farm, int n, uint16_t day) {
  if (!valen(old, baby) || relFind(t, old, baby)) return;  // ya estaba hecho
  RelRec *r = hueco(t, old.dex);
  if (!r) return;
  *r = nueva(old, baby, 60, day);
  r->days = 1;
  r->flags = r->b == baby.dex ? RF_BABY | RF_B_BABY : RF_BABY;
  // al ser de la familia de x puede ser amigo suyo sin que lo fuera la vieja: con ficha, que la de ella puede salir
  for (int i = 0; i < n; i++) {
    Lazo l = lazo(t, baby, farm[i]);
    if (!l.amigo() || l.r->pts >= NIVEL[RL_FRIEND]) continue;
    RelRec otra = nueva(baby, farm[i], l.pts, l.r->day);
    if ((r = hueco(t, old.dex))) *r = otra;
  }
  // si los tres de hoy ya estaban y el del sitio de los amigos no lo es del bebe, se lo cambia al segundo, que si lo es
  bool amigo[2] = {};
  for (int i = 0; i < n; i++)
    for (int s = 0; s < 2; s++)
      if (t.h.day == day && farm[i].dex == t.h.trio[s]) amigo[s] = lazo(t, baby, farm[i]).amigo();
  if (amigo[1] && !amigo[0]) {
    int16_t dex = t.h.trio[0];
    t.h.trio[0] = t.h.trio[1];
    t.h.trio[1] = dex;
  }
}

void relEvolve(RelTable &t, const RelPet &p, int16_t to) {
  uint16_t tag = tagOf(p);
  bool bebes = false;  // ha nacido alguno despues, que hereda de las de antes
  for (int i = t.h.n - 1; i >= 0; i--) {
    RelRec &r = t.rec[i];
    if (r.flags & RF_EVO) continue;
    bool esA = r.a == p.dex && r.tagA == tag, nace = r.flags & RF_BABY;
    bebes |= nace;
    if (!esA && !(r.b == p.dex && r.tagB == tag)) continue;
    t.dirty = true;
    if (nace && esA == !!(r.flags & RF_B_BABY)) r.flags += RF_OLD_EVO;
    (esA ? r.a : r.b) = (uint16_t)to;
    if (r.a == r.b && !bebes) saca(t, i);  // lo que tenia con otro que ya era de la especie nueva
    else if (r.a > r.b) {
      uint16_t dex = r.a, suyo = r.tagA;
      r.a = r.b;
      r.tagA = r.tagB;
      r.b = dex;
      r.tagB = suyo;
      r.flags ^= nace ? RF_B_BEGAN | RF_B_BABY : RF_B_BEGAN;
    }
  }
  if (!bebes) return;
  // lo heredado se cuenta con la especie que tenia cada uno: se apunta cuando cambio
  RelPet ya = p;
  ya.dex = to;
  RelRec *r = hueco(t);
  if (!r) return;
  *r = nueva(p, ya, 100, 0);
  r->flags = RF_EVO;
}

// ---------- riñas ----------
bool relCanQuarrel(const RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, int minute) {
  if (t.h.day != day || !t.h.scenes || t.h.quarrels >= 2) return false;       // ni la primera del dia, ni mas de dos
  if (Pet::isNightMinute(minute) || Pet::isNightMinute(minute + 60)) return false;  // ni en la hora de antes de dormir
  const RelRec *r = relFind(t, a, b);
  return r && !(r->flags & RF_PENDING) && !(r->day == day && (r->flags & RF_TODAY));
}

bool relQuarrel(RelTable &t, const RelPet &first, const RelPet &other, uint16_t day, int minute, uint32_t ms) {
  if (!relCanQuarrel(t, first, other, day, minute)) return false;
  RelRec &r = *relMeet(t, first, other, day);  // se conocen: ya tiene ficha
  int baja = r.pts - NIVEL[relLevel(r.pts)];   // sin bajar de nivel
  if (baja > 2) baja = 2;
  r.pts -= (uint8_t)baja;
  r.gain = r.gain > baja ? (uint8_t)(r.gain - baja) : 0;
  r.flags = (r.flags & ~RF_B_BEGAN) | RF_PENDING | RF_TODAY | (first.dex == r.b ? RF_B_BEGAN : 0);
  t.h.scenes++;
  t.h.quarrels++;
  t.quarrelMs = ms;
  t.quarrelA = r.a;
  t.quarrelB = r.b;
  t.dirty = true;
  return true;
}

bool relPeaceDue(const RelTable &t, const RelPet &a, const RelPet &b, uint32_t ms) {
  const RelRec *r = relFind(t, a, b);
  if (!r || !(r->flags & RF_PENDING)) return false;
  return r->a != t.quarrelA || r->b != t.quarrelB || ms - t.quarrelMs >= REL_PEACE_MS;
}

void relPeace(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, bool helped) {
  const RelRec *p = relFind(t, a, b);
  if (!p || !(p->flags & RF_PENDING)) return;
  hoy(t, day);
  t.h.scenes++;
  RelRec &r = *relMeet(t, a, b, day);
  sube(t, r, a, b, helped ? 6 : r.flags & RF_TODAY ? 5 : 4);  // de un dia para otro, 4
  r.flags &= ~(RF_PENDING | RF_B_BEGAN);
  t.quarrelA = t.quarrelB = 0;
  t.dirty = true;
}

// ---------- los tres de hoy ----------
// Que tal le va el sitio s (0 amigo, 1 recien vuelto o conocido, 2 cara nueva): gana el numero mas bajo. Los empates,
// al azar pero igual todo el dia: solo salen del dia, el sitio y la especie
static uint64_t turno(int s, const Lazo &l, const RelPet &x, uint16_t day) {
  const RelRec *r = l.r;
  bool amigo = l.amigo(), renido = r && l.suya && (r->flags & RF_PENDING);
  uint32_t clase, orden = 0;
  if (s == 0) {
    clase = amigo ? (renido ? 0 : 1) : r ? 2 : 3;
    if (r) orden = amigo ? r->day : 100 - l.pts;  // por turnos: el que hace mas que no viene. Sin amigos, el que mas cerca este
  } else if (s == 1) {
    uint32_t volvio = relDay(x.home), hace = day - volvio;
    if (renido) clase = 0;  // quedaron reñidos: que hagan las paces
    else if (x.home && day > volvio && hace <= 7 && (!r || r->day <= volvio)) {
      clase = 1;  // volvio hace poco y aun no ha venido: los de ayer antes, y ese dia por orden de llegada
      orden = hace << 17 | (x.home - 25200) % 86400;
    } else if (!r) clase = 5;
    else {
      clase = amigo ? 3 : l.pts >= NIVEL[RL_KNOWN] ? 2 : 4;
      if (amigo) orden = r->day;
    }
  } else {
    clase = r ? 1 : 0;
    if (r) orden = l.pts;
  }
  uint32_t azar = mezcla((uint32_t)day << 16 ^ (uint32_t)s << 12 ^ (uint32_t)x.dex);
  return (uint64_t)clase << 56 | (uint64_t)orden << 32 | (azar & ~0x7FFu) | (uint32_t)x.dex;
}

int relTrio(RelTable &t, uint16_t day, const RelPet *farm, int n, const RelPet &comp, bool (*away)(int16_t), int out[3]) {
  hoy(t, day);
  int quien[3] = { -1, -1, -1 };
  auto puede = [&](int i) { return farm[i].dex > 0 && farm[i].dex != comp.dex && !farm[i].guest && !(away && away(farm[i].dex)); };
  for (int s = 0; s < 3; s++)
    for (int i = 0; i < n && t.h.trio[s]; i++)
      if (farm[i].dex == t.h.trio[s] && puede(i)) quien[s] = i;
  int salen = 0;
  for (int s = 0; s < 3; s++) {
    if (quien[s] < 0) {  // sitio libre, o el que habia ya no esta
      uint64_t mejor = UINT64_MAX;
      for (int i = 0; i < n; i++) {
        if (i == quien[0] || i == quien[1] || i == quien[2] || !puede(i)) continue;
        uint64_t k = turno(s, lazo(t, comp, farm[i]), farm[i], day);
        if (k < mejor) { mejor = k; quien[s] = i; }
      }
      int16_t dex = quien[s] < 0 ? 0 : farm[quien[s]].dex;
      if (t.h.trio[s] != dex) { t.h.trio[s] = dex; t.dirty = true; }
    }
    if (quien[s] >= 0) out[salen++] = quien[s];
  }
  return salen;
}

int relSeat(int n, uint32_t rnd) {
  static const uint8_t PESO[3] = { 5, 3, 2 };
  int total = 0, s = 0;
  for (int i = 0; i < n && i < 3; i++) total += PESO[i];
  if (!total) return -1;
  int v = (int)(rnd % (uint32_t)total);
  while (v >= PESO[s]) v -= PESO[s++];
  return s;
}

// ---------- el fichero ----------
#define REL_MAGIC 0x314C4552u  // "REL1"

static uint32_t suma(const uint8_t *p, size_t n) {
  uint32_t c = ~0u;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++) c = c >> 1 ^ (c & 1 ? 0xEDB88320u : 0);
  }
  return ~c;
}

size_t relSave(const RelTable &t, uint8_t *buf, size_t cap) {
  size_t n = sizeof(RelHead) + t.h.n * sizeof(RelRec);
  if (t.locked || !t.rec || n > cap) return 0;
  RelHead h = t.h;
  h.magic = REL_MAGIC;
  h.ver = REL_VER;
  memcpy(buf, &h, sizeof(h));
  if (h.n) memcpy(buf + sizeof(h), t.rec, h.n * sizeof(RelRec));
  h.crc = suma(buf + 8, n - 8);
  memcpy(buf, &h, sizeof(h));
  return n;
}

enum : uint8_t { F_ROTO, F_BUENO, F_NUEVO };
static uint8_t revisa(const uint8_t *buf, size_t n, RelHead &h) {
  if (!buf || n < sizeof(h)) return F_ROTO;
  memcpy(&h, buf, sizeof(h));
  if (h.magic != REL_MAGIC || h.crc != suma(buf + 8, n - 8)) return F_ROTO;
  if (h.ver > REL_VER) return F_NUEVO;
  return h.ver == REL_VER && h.n <= REL_MAX && n == sizeof(h) + h.n * sizeof(RelRec) ? F_BUENO : F_ROTO;
}

RelFile relLoad(RelTable &t, const uint8_t *bin, size_t nBin, const uint8_t *bak, size_t nBak, const uint8_t *tmp, size_t nTmp) {
  RelRec *rec = t.rec;
  t = RelTable();
  t.rec = rec;
  t.locked = !rec;  // sin memoria no se ha leido: que no se pise
  if (!rec) return RELF_NONE;
  // si falta el bueno, el temporal es mas nuevo que el .bak: se apago entre los dos rename
  const struct { const uint8_t *buf; size_t n; RelFile cual; } COPIAS[] = { { bin, nBin, RELF_MAIN }, { tmp, nTmp, RELF_TMP }, { bak, nBak, RELF_BAK } };
  for (const auto &f : COPIAS) {
    RelHead h;
    uint8_t como = revisa(f.buf, f.n, h);
    if (como == F_NUEVO) t.locked = true;
    if (como != F_BUENO) continue;
    t.h = h;
    if (h.n) memcpy(rec, f.buf + sizeof(h), h.n * sizeof(RelRec));
    return f.cual;
  }
  return RELF_NONE;
}
