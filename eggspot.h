// Donde cae un huevo del nido y por donde se anda con huevos en el suelo. Solo geometria, sin nada de la
// placa (test/test_eggspot.cpp): vale para el patio y para cualquier mapa de 233x233 que traiga su suelo,
// lo que tapa, los dos sitios de las fiestas y los botones. El sitio sale solo del azar guardado con el
// huevo (NestEgg.seed): tras un reinicio, el mismo.
// Mapa: pixeles del dibujo (pantalla = x2). Pies y toques: pixeles de pantalla.
#pragma once
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "yard.h"

#define EGG_W 15   // el huevo: x-7..x+7, b-19..b-1 (b, su linea de apoyo, como YardItem.base)
#define EGG_H 19
#define EGG_HX 7
#define EGG_CY 10  // su centro, por encima de la linea
#define EGG_FOOT 7 // filas de abajo que pisan el suelo
#define EGG_B0 129 // mas arriba lo taparia el boton de evolucionar
#define EGG_B1 190
#define EGG_GAP 28 // entre los centros de dos huevos
#define EGG_FAR 48 // y entre uno y el ultimo que se puso, para que cambie de sitio
#define EGG_HUECO_W 20  // medio ancho y alto de un sitio de fiesta
#define EGG_HUECO_H 44
#define EGG_TAP 32      // el dedo, en pantalla

struct EggSpot { int16_t x = 0, b = 0; };  // b = 0: no hay

struct EggMap {
  uint8_t suelo[(YARD_N * YARD_N + 7) / 8];  // un bit por punto: se puede pisar
  uint8_t tapa[YARD_N * YARD_N];             // linea de apoyo mas adelantada de lo pintado ahi (0: nada)
  EggSpot hueco[2];                          // sitios de las fiestas, siempre como ocupados
  uint8_t boton[5][2];                       // centros de los botones redondos
};

inline bool eggGround(const EggMap &m, int x, int y) { int i = y * YARD_N + x; return m.suelo[i >> 3] & (1 << (i & 7)); }

// el suelo al que no se llega andando desde el centro (una roca en el agua) no cuenta
inline void eggMapJoin(EggMap &m) {
  uint8_t *va = (uint8_t *)calloc(1, sizeof(m.suelo));  // 7 KB: en la pila no caben
  if (!va) return;
  auto pon = [&](int x, int y) { int i = y * YARD_N + x; va[i >> 3] |= 1 << (i & 7); };
  auto hay = [&](int x, int y) { int i = y * YARD_N + x; return x >= 0 && y >= 0 && x < YARD_N && y < YARD_N && (va[i >> 3] & (1 << (i & 7))); };
  for (int y = 0; y < YARD_N; y++)
    for (int x = 0; x < YARD_N; x++) {
      float dx = (2 * x - YARD_CX) / (float)YARD_RX, dy = (2 * y - YARD_CY) / (float)YARD_RY;
      if (dx * dx + dy * dy <= 1 && eggGround(m, x, y)) pon(x, y);
    }
  for (bool mas = true; mas;) {  // de arriba abajo y de abajo arriba hasta que no crece
    mas = false;
    for (int k = 0; k < 2 * YARD_N * YARD_N; k++) {
      int i = k < YARD_N * YARD_N ? k : 2 * YARD_N * YARD_N - 1 - k, x = i % YARD_N, y = i / YARD_N;
      if (hay(x, y) || !eggGround(m, x, y) || !(hay(x - 1, y) || hay(x + 1, y) || hay(x, y - 1) || hay(x, y + 1))) continue;
      pon(x, y);
      mas = true;
    }
  }
  memcpy(m.suelo, va, sizeof(m.suelo));
  free(va);
}

// el patio de casa, con todo lo que puede salir alguna vez: estaciones, noche y fiestas
inline void eggMapHome(EggMap &m) {
  static const uint8_t BOTON[5][2] = { { 70, 195 }, { 101, 202 }, { 132, 202 }, { 163, 195 }, { 190, 176 } };
  memset(&m, 0, sizeof(m));
  memset(m.suelo, 0xFF, sizeof(m.suelo));
  memcpy(m.boton, BOTON, sizeof(BOTON));
  for (const YardItem &it : YARD_ITEMS)
    yardEach(it, [&](int x, int y, uint8_t) {
      uint8_t &t = m.tapa[y * YARD_N + x];
      if (it.base > t) t = it.base;
    });
}

// ¿cabe ahi? Entero a la vista, en suelo firme, sin pisar nada y lejos de los botones, la mata, el bancal y el centro
inline bool eggFits(const EggMap &m, int x, int b) {
  if (b < EGG_B0 || b > EGG_B1 || x < EGG_HX + 1 || x > YARD_N - EGG_HX - 2) return false;
  const int x0 = x - EGG_HX, x1 = x + EGG_HX, y0 = b - EGG_H, y1 = b - 1, cy = b - EGG_CY;
  auto clamp = [](int v, int a, int z) { return v < a ? a : v > z ? z : v; };
  int dx = 2 * x - 233, dy0 = 2 * y0 - 233, dy1 = 2 * y1 - 233;  // el circulo de la pantalla
  dx = (dx < 0 ? -dx : dx) + 2 * EGG_HX;
  if (dx * dx + (dy0 * dy0 > dy1 * dy1 ? dy0 * dy0 : dy1 * dy1) > 220 * 220) return false;
  for (const uint8_t *p : m.boton) {
    int nx = clamp(p[0], x0, x1) - p[0], ny = clamp(p[1], y0, y1) - p[1], ox = x - p[0], oy = cy - p[1];
    if (nx * nx + ny * ny <= 16 * 16 || ox * ox + oy * oy < 30 * 30) return false;
  }
  if (x1 >= 133 && x0 <= 167 && y1 >= 147 && y0 <= 181) return false;                        // la mata del premio
  if (b >= 138 && b - EGG_FOOT <= 158 && x1 + 1 >= 61 && x0 - 1 <= 163) return false;        // el centro, donde se reunen
  if (x1 >= 94 && x0 <= 130 && b > 144) return false;                                        // el bancal (duoGardenBed), tambien por delante: lo taparia
  for (const EggSpot &h : m.hueco) {
    if (!h.b) continue;
    int hx0 = h.x - EGG_HUECO_W, hx1 = h.x + EGG_HUECO_W - 1, hy0 = h.b - EGG_HUECO_H, hy1 = h.b - 1;
    if (x1 + 1 >= hx0 && x0 - 1 <= hx1 && b >= hy0 && b - EGG_FOOT <= hy1) return false;
    if (h.b > b && x1 >= hx0 && x0 <= hx1 && y1 >= hy0 && y0 <= hy1) return false;
  }
  for (int y = b - EGG_FOOT; y <= b; y++)
    for (int q = x0 - 1; q <= x1 + 1; q++)
      if (!eggGround(m, q, y) || m.tapa[y * YARD_N + q]) return false;
  for (int y = y0; y < b - EGG_FOOT; y++)
    for (int q = x0; q <= x1; q++)
      if (m.tapa[y * YARD_N + q] > b) return false;
  return true;
}

// el sitio de un azar: siempre el mismo
inline EggSpot eggSpot(const EggMap &m, uint16_t seed) {
  EggSpot s;
  uint32_t r = seed * 2654435761u + 12345;
  auto dado = [&](int n) { r = r * 1664525u + 1013904223u; return (int)((r >> 16) % n); };
  for (int t = 0; t < 400; t++) {
    s.x = EGG_HX + 1 + dado(YARD_N - 2 * EGG_HX - 2);
    s.b = EGG_B0 + dado(EGG_B1 - EGG_B0 + 1);
    if (eggFits(m, s.x, s.b)) return s;
  }
  int n = YARD_N * (EGG_B1 - EGG_B0 + 1), i0 = dado(n);  // casi sin suelo: el primero que haya
  for (int i = 0; i < n; i++) {
    s.x = (i0 + i) % n % YARD_N;
    s.b = EGG_B0 + (i0 + i) % n / YARD_N;
    if (eggFits(m, s.x, s.b)) return s;
  }
  return EggSpot();
}

inline int eggDist2(EggSpot p, EggSpot q) { return (p.x - q.x) * (p.x - q.x) + (p.b - q.b) * (p.b - q.b); }

// el de un huevo en un mapa que no es donde se puso: si caeria junto a otro de los n, prueba otro
inline EggSpot eggSpotClear(const EggMap &m, uint16_t seed, const EggSpot *otros, int n) {
  EggSpot s;
  for (int t = 0; t < 60; t++) {
    s = eggSpot(m, (uint16_t)(seed + t * 7919));
    bool ok = true;
    for (int i = 0; i < n; i++) ok = ok && !(otros[i].b && eggDist2(s, otros[i]) < EGG_GAP * EGG_GAP);
    if (ok) break;
  }
  return s;
}

// el mismo azar da otro sitio en cada mapa, aunque el de antes tambien valga. mapa: 0 es el patio
inline uint16_t eggTurn(int mapa) { return (uint16_t)(mapa * 40503u); }

// el azar de uno nuevo: lejos de los n que ya hay y del ultimo que se puso, y donde libre(sitio) diga que si
template <class R, class L> inline uint16_t eggSeed(const EggMap &m, const EggSpot *otros, int n, EggSpot ultimo, R azar, L libre) {
  uint16_t seed = 0;
  for (int vuelta = 0; vuelta < 4; vuelta++)  // cada una pide menos; la distancia entre huevos, siempre
    for (int t = 0; t < 120; t++) {
      seed = azar();
      EggSpot s = eggSpot(m, seed);
      int lejos = vuelta < 2 ? EGG_FAR : vuelta < 3 ? EGG_GAP : 0;
      bool ok = s.b && !(ultimo.b && eggDist2(s, ultimo) < lejos * lejos) && (vuelta || libre(s));
      for (int i = 0; i < n; i++) ok = ok && !(otros[i].b && eggDist2(s, otros[i]) < EGG_GAP * EGG_GAP);
      if (ok) return seed;
    }
  return seed;
}

// ---------- andar y pararse entre huevos (pantalla) ----------
// La huella: una elipse en el suelo. Por detras y por delante se pasa; dentro, no se pisa.
#define EGG_OX 32
#define EGG_OY 16
#define EGG_LINE 296    // la linea del centro donde nunca hay huevos, de EGG_LX0 a EGG_LX1
#define EGG_LX0 126
#define EGG_LX1 322

// cuanto se separa (x, y) del huevo: a partir de 1, fuera
inline float eggAway(EggSpot e, float x, float y) {
  float dx = (x - 2 * e.x) / EGG_OX, dy = (y - (2 * e.b - 6)) / EGG_OY;
  return sqrtf(dx * dx + dy * dy);
}

// ¿se puede parar ahi sin pisar ni tapar ninguno? Los de delante del centro se dibujan encima: basta no pisarlos
inline bool eggStand(const EggSpot *e, int n, float x, float y) {
  for (int i = 0; i < n; i++)
    if (e[i].b && (e[i].b > 158 ? eggAway(e[i], x, y) < 1 : fabsf(x - 2 * e[i].x) < EGG_OX)) return false;
  return true;
}

// el sitio donde se puede parar mas cerca de (x, y), dentro de la elipse por donde se anda
inline void eggStandNear(const EggSpot *e, int n, float &x, float &y) {
  if (eggStand(e, n, x, y)) return;
  float mejor = 1e9f, bx = YARD_CX, by = EGG_LINE;
  auto prueba = [&](float px, float py) {
    yardClamp(px, py);
    float d = hypotf(px - x, py - y);
    if (d < mejor && eggStand(e, n, px, py)) { mejor = d; bx = px; by = py; }
  };
  for (int i = 0; i < n; i++) {
    if (!e[i].b) continue;
    prueba(2 * e[i].x - EGG_OX - 1, y);
    prueba(2 * e[i].x + EGG_OX + 1, y);
    prueba(2 * e[i].x - EGG_OX - 1, EGG_LINE);
    prueba(2 * e[i].x + EGG_OX + 1, EGG_LINE);
  }
  for (int k = 0; k < YARD_SPOTS; k++) {
    float px, py;
    yardSpot(k, px, py);
    prueba(px, py);
  }
  prueba(YARD_CX, EGG_LINE);
  x = bx;
  y = by;
}

// ¿la recta de (ax, ay) a (bx, by) pasa por encima de alguno?
inline bool eggClear(const EggSpot *e, int n, float ax, float ay, float bx, float by, float cerca = 0.999f) {
  for (int i = 0; i < n; i++) {
    if (!e[i].b) continue;
    float px = (ax - 2 * e[i].x) / EGG_OX, py = (ay - 2 * e[i].b + 6) / EGG_OY, dx = (bx - ax) / EGG_OX, dy = (by - ay) / EGG_OY;
    float q = dx * dx + dy * dy, t = q > 0 ? -(px * dx + py * dy) / q : 0;
    t = t < 0 ? 0 : t > 1 ? 1 : t;
    px += t * dx;
    py += t * dy;
    if (px * px + py * py < cerca) return false;
  }
  return true;
}

// hacia donde dar el siguiente paso para ir de (x, y) a (tx, ty): derecho si no hay ninguno en medio; si no,
// hasta la linea del centro, por ella y luego derecho
inline void eggWay(const EggSpot *e, int n, float x, float y, float &tx, float &ty) {
  if (eggClear(e, n, x, y, tx, ty)) return;
  const bool calle = hypotf((tx - YARD_CX) / YARD_RX, (ty - YARD_CY) / YARD_RY) > 1.01f;
  float corto = 1e9f, px = 0, py = 0;
  for (int i = 0; calle && i < 2 * n; i++) {  // a la calle de arriba: por el lado de uno, si por ahi se pasa
    const EggSpot &o = e[i / 2];
    const float lado = 2 * o.x + (i % 2 ? EGG_OX + 13 : -EGG_OX - 13), medio = 2 * o.b - 6, d = hypotf(lado - x, medio - y) + hypotf(tx - lado, ty - medio);
    if (!o.b || d >= corto || !eggClear(e, n, x, y, lado, medio) || !eggClear(e, n, lado, medio, tx, ty)) continue;
    corto = d;
    px = lado;
    py = medio;
  }
  if (corto < 1e9f) { tx = px; ty = py; return; }
  auto centro = [](float v) { return v < EGG_LX0 ? (float)EGG_LX0 : v > EGG_LX1 ? (float)EGG_LX1 : v; };
  const float baja = centro(tx);  // por donde se deja la linea del centro
  const bool columna = fabsf(x - tx) <= 12 || (baja != tx && (x - baja) * (tx - baja) >= 0);
  // en su columna: derecho si como mucho lo roza, o si desde la linea tampoco se llega (dar el rodeo seria no acabar)
  if (columna && (eggClear(e, n, x, y, tx, ty, 0.72f) || !eggClear(e, n, baja, EGG_LINE, tx, ty))) return;
  px = centro(x);
  if (fabsf(y - EGG_LINE) < 1) {
    if (fabsf(x - baja) >= 1) { tx = baja; ty = EGG_LINE; }
    return;
  }
  for (int i = 0; i < n; i++) {  // lo pararon justo detras de uno: primero, a un lado (si alli no hay otro)
    if (!e[i].b || eggAway(e[i], x, y) < 1 || eggClear(e + i, 1, x, y, px, EGG_LINE)) continue;
    for (int k = 0; k < 2; k++) {  // el mas cercano, o el otro
      float lado = 2 * e[i].x + ((x < 2 * e[i].x) == (k == 0) ? -EGG_OX - 5 : EGG_OX + 5);
      if (!eggClear(e, n, x, y, lado, y) || !eggClear(e, n, lado, y, centro(lado), EGG_LINE)) continue;
      tx = lado;
      ty = y;
      return;
    }
  }
  tx = px;
  ty = EGG_LINE;
}
