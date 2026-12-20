// El patio: la principal vista desde arriba (yard.ino la dibuja; los dibujos, yard_art.h).
// Aqui solo las medidas y la geometria, sin nada de la placa (test/test_yard.cpp).
#pragma once
#include <math.h>
#include <stdint.h>
#include "holiday.h"
#include "weather.h"
#include "yard_art.h"

// el compañero anda (con los pies) dentro de una elipse sin nada en medio; las visitas, siempre por la
// senda de detras, que es su borde de arriba: asi van detras de el y no hace falta ordenar a nadie
#define YARD_CX 224
#define YARD_CY 276
#define YARD_RX 112
#define YARD_RY 48
#define YARD_LANE (YARD_CY - YARD_RY)

enum : uint8_t {
  YF_SHADOW = 1,      // con sombra debajo (los demas ya la llevan dibujada)
  YF_LEAF = 2,        // hojas verdes: naranjas en otoño
  YF_WINTER = 4,      // solo en invierno
  YF_NOT_WINTER = 8,  // y solo el resto del año
  YF_NIGHT = 16,      // solo de noche
  YF_FLAT = 32,       // a ras de suelo: no tapa a quien esta al lado
  YF_GLOW = 64,       // de noche, encendido
};
// en pixeles del dibujo: centro y linea de apoyo
struct YardItem { uint8_t id; int16_t x, base; uint8_t flags; uint8_t hol = HOL_NONE; };  // hol: solo en esa fiesta
static const YardItem YARD_ITEMS[] = {  // de atras adelante
  { YP_FENCE, 70, 62, YF_NOT_WINTER },
  { YP_SNOWMAN, 64, 63, YF_SHADOW | YF_WINTER },
  { YP_TREE, 36, 88, YF_LEAF },
  { YP_HOUSE, 158, 90, YF_SHADOW },
  { YP_MAIL, 78, 92, YF_SHADOW },
  { YP_TREE, 203, 104, YF_LEAF },
  { YP_LANTERN, 118, 104, YF_SHADOW | YF_NIGHT },
  { YP_H_EGG, 158, 110, YF_SHADOW, HOL_EASTER },
  { YP_H_PARTYHAT, 48, 112, YF_SHADOW, HOL_NEWYEAR },
  { YP_H_FIREWORKS, 166, 112, YF_SHADOW, HOL_NEWYEAR },
  { YP_H_CRACKERS, 48, 112, YF_SHADOW, HOL_CNY },
  { YP_H_REDLANTERN, 166, 112, YF_SHADOW | YF_GLOW, HOL_CNY },
  { YP_H_REDLANTERN, 48, 112, YF_SHADOW | YF_GLOW, HOL_LANTERN },
  { YP_H_TANGYUAN, 166, 112, YF_SHADOW, HOL_LANTERN },
  { YP_H_HEARTS, 48, 112, YF_SHADOW, HOL_VALENTINE },
  { YP_H_ROSES, 166, 112, YF_SHADOW, HOL_VALENTINE },
  { YP_H_EGGS, 48, 112, YF_SHADOW, HOL_EASTER },
  { YP_H_EGG, 174, 112, YF_SHADOW, HOL_EASTER },
  { YP_H_CARNATIONS, 48, 112, YF_SHADOW, HOL_MOTHER },
  { YP_H_CARNATIONS, 166, 112, YF_SHADOW, HOL_MOTHER },
  { YP_H_ZONGZI, 48, 112, YF_SHADOW, HOL_DRAGONBOAT },
  { YP_H_TIEGIFT, 48, 112, YF_SHADOW, HOL_FATHER },
  { YP_H_TOOLBOX, 166, 112, YF_SHADOW, HOL_FATHER },
  { YP_H_LEAFFLAG, 48, 112, YF_SHADOW, HOL_CANADA },
  { YP_H_LEAFFLAG, 166, 112, YF_SHADOW, HOL_CANADA },
  { YP_H_STARLAMP, 48, 112, YF_SHADOW | YF_GLOW, HOL_MIDAUTUMN },
  { YP_H_MOONCAKES, 166, 112, YF_SHADOW, HOL_MIDAUTUMN },
  { YP_H_HARVEST, 48, 112, YF_SHADOW, HOL_THANKSGIVING },
  { YP_PUMPKIN, 166, 112, YF_SHADOW, HOL_THANKSGIVING },
  { YP_H_GHOST, 48, 112, YF_SHADOW, HOL_HALLOWEEN },
  { YP_H_CAULDRON, 166, 112, YF_SHADOW, HOL_HALLOWEEN },
  { YP_H_CANES, 48, 112, YF_SHADOW, HOL_CHRISTMAS },
  { YP_H_GIFTS, 166, 112, YF_SHADOW, HOL_CHRISTMAS },
  { YP_H_BALLOONS, 48, 112, YF_SHADOW, HOL_BIRTHDAY },
  { YP_H_CAKE, 166, 112, YF_SHADOW, HOL_BIRTHDAY },
  { YP_BUSH, 216, 128, YF_LEAF },
  { YP_PINE, 20, 146, 0 },
  { YP_POND, 196, 160, YF_SHADOW | YF_FLAT },
  { YP_H_BOAT, 196, 160, YF_FLAT, HOL_DRAGONBOAT },
  { YP_FLOWERS, 52, 166, YF_SHADOW },
  { YP_ROCK, 28, 176, 0 },
  { YP_TALLGRASS, 150, 176, YF_SHADOW },
  { YP_H_EGG, 92, 188, YF_SHADOW, HOL_EASTER },
  { YP_PUMPKIN, 92, 188, YF_SHADOW | YF_GLOW, HOL_HALLOWEEN },
  { YP_ROCK, 184, 192, 0 },
};

// donde estan la mata del premio y el pino de Navidad, en pantalla
#define YARD_GRASS_X 300
#define YARD_GRASS_Y 352
#define YARD_PINE_X 40
#define YARD_PINE_Y 292
// esquina del dibujo del estanque, en el mapa
#define YARD_POND_X (196 - 22)
#define YARD_POND_Y (160 - 33)

// mete un punto en la elipse (hacia el centro)
// donde puede pararse el de la granja: el borde, media vuelta mas adentro y el centro
#define YARD_SPOTS 25
inline void yardSpot(int i, float &x, float &y) {
  float r = i < 16 ? 1.0f : i < 24 ? 0.55f : 0.0f, a = i < 16 ? i * 0.3927f : 0.2f + i * 0.7854f;
  x = YARD_CX + YARD_RX * r * cosf(a);
  y = YARD_CY + YARD_RY * r * sinf(a);
}
// sitio entre dos: a partir de 1 no se tapan
inline float yardGap(float x, float y, float ox, float oy) {
  float dx = (x - ox) / 84, dy = (y - oy) / 64;
  return sqrtf(dx * dx + dy * dy);
}

// lo que ocupa uno: el ancho, y de donde a donde llega por encima de los pies (los que flotan no llegan al suelo), en
// cualquier postura; y lo que se ve de el en la mas encogida
struct YardBody { int16_t w = 64, low = 0, top = 75; int32_t area = 64 * 75; };

// lo que hay que separar de lado a dos para que el de delante (el que pisa mas abajo; si empatan, a) no tape del otro
// mas que esa parte, o que se rocen (6 pixeles). 0: uno detras del otro ya se ven
inline float yardApart(const YardBody &a, float ay, const YardBody &b, float by, float parte) {
  if ((int)ay < (int)by) return yardApart(b, by, a, ay, parte);
  const float filas = fminf(by - b.low, ay - a.low) - fmaxf(by - b.top, ay - a.top);  // en las que coinciden
  const float tapa = fmaxf(parte * b.area, 6 * (b.top - b.low));
  return filas * fminf(a.w, b.w) <= tapa ? 0 : (a.w + b.w) / 2.0f - tapa / filas;
}

inline void yardClamp(float &x, float &y) {
  float dx = (x - YARD_CX) / YARD_RX, dy = (y - YARD_CY) / YARD_RY, r = sqrtf(dx * dx + dy * dy);
  if (r <= 1.0f) return;
  x = YARD_CX + (x - YARD_CX) / r;
  y = YARD_CY + (y - YARD_CY) / r;
}

// los sitios favoritos (SP_* de persona.h): junto a cada cosa, sin salir de la elipse
inline void yardPlace(uint8_t spot, float &x, float &y) {
  static const int16_t AT[][2] = { { 392, 320 }, { 104, 332 }, { 72, 176 }, { 406, 208 }, { 316, 180 }, { 156, 184 }, { 40, 292 }, { 300, 352 },
                                   { YARD_CX, YARD_CY }, { YARD_CX, 340 } };
  x = AT[spot][0];
  y = AT[spot][1];
  yardClamp(x, y);
}

// f(x, y, v) por cada pixel del objeto que cae en el mapa (en pixeles del dibujo)
template <class F> inline void yardEach(const YardItem &it, F f) {
  const YardSprite &s = YARD_SPRITES[it.id];
  int x0 = it.x - s.w / 2, y0 = it.base - s.h;
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < s.w; c++) {
      uint8_t v = s.px[r * s.w + c];
      int x = x0 + c, y = y0 + r;
      if (v != YARD_CLEAR && x >= 0 && x < YARD_N && y >= 0 && y < YARD_N) f(x, y, v);
    }
}

// ---------- el agua del estanque y la luz de la casa ----------
// Todo en pixeles del dibujo (c, r: columna y fila dentro del objeto). Solo da tonos; los colores, en yard.ino.
enum : uint8_t { AGUA_QUIETA, AGUA_HONDA, AGUA_CLARA, AGUA_LUZ, AGUA_BRILLO, AGUA_HIELO, AGUA_ESCARCHA, AGUA_TONOS };
// Cada fila da un paso cada 420 ms, las impares medio paso despues: asi ningun pixel cambia mas de 3 veces por segundo.
#define YARD_HALF_MS 210
#define YARD_WATER_MS (YARD_HALF_MS * 96)  // y aqui vuelve a empezar (pasos y gotas a la vez)
#define YARD_GLITTER_X 22                  // el camino de luz, entre el nenufar y la flor

// por cada pixel del estanque, cuanto le falta hasta la orilla (1: pegado; 0: no es agua). Los nenufares no son orilla
inline void yardShore(uint8_t *o) {
  static const int8_t D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } };
  const YardSprite &s = YARD_SPRITES[YP_POND];
  for (int i = 0; i < YARD_POND; i++) {
    o[i] = s.px[i] == YARD_WATER ? 255 : 0;
    for (int d = 0; o[i] && d < 4; d++) {
      int ultimo = 0;  // la ultima agua que hay hacia ese lado
      for (int k = 1, c = i % s.w + D[d][0], r = i / s.w + D[d][1]; c >= 0 && c < s.w && r >= 0 && r < s.h; k++, c += D[d][0], r += D[d][1])
        if (s.px[r * s.w + c] == YARD_WATER) ultimo = k;
      if (ultimo + 1 < o[i]) o[i] = ultimo + 1;
    }
  }
}

// el tono de un pixel de agua ahora mismo
inline uint8_t yardWater(int c, int r, int orilla, uint8_t luz, bool lluvia, bool hielo, uint32_t ms) {
  if (hielo && orilla == 1) return AGUA_HIELO;
  if (hielo && orilla == 2 && (c / 3 * 5 + r / 2 * 3) % 4 == 0) return AGUA_ESCARCHA;
  int medio = ms / YARD_HALF_MS % 96;
  if (lluvia) {  // una gota cada 420 ms; su anillo crece tres veces y se deshace
    static const uint8_t GOTA[8][2] = { { 8, 18 }, { 21, 11 }, { 34, 16 }, { 17, 23 }, { 8, 16 }, { 18, 11 }, { 16, 23 }, { 26, 23 } };
    static const uint8_t ANILLO[4][3] = { { 1, 2, AGUA_BRILLO }, { 9, 20, AGUA_BRILLO }, { 37, 58, AGUA_LUZ }, { 70, 100, AGUA_CLARA } };
    for (int k = medio & 1; k < 4; k += 2) {
      const uint8_t *g = GOTA[(medio + 96 - k) / 2 % 8];
      int dx = 2 * (c - g[0]) - 1, dy = r - g[1], d = dx * dx + 12 * dy * dy;
      if (d >= ANILLO[k][0] && d < ANILLO[k][1]) return ANILLO[k][2];
    }
    return AGUA_QUIETA;
  }
  float t = (medio + (r & 1)) / 2 * 0.3927f;  // 16 pasos, una vuelta
  float v = sinf(c * 0.42f + r * 1.7f + 2 * t) + sinf(c * 0.23f - r * 1.1f - t) + 0.6f * sinf(c * 0.9f + r * 0.6f + 3 * t);
  if (luz != PH_DAY) {  // camino de luz: estrecho al fondo, ancho delante, y cada fila se mece a su aire
    float d = fabsf(c - YARD_GLITTER_X + 0.5f - 1.2f * sinf(r * 1.3f + t)) / (1.2f + (r - 8) * 0.22f);
    if (d < 0.7f && v > 0.1f) return AGUA_BRILLO;
    if (d < 1.2f && v > -0.9f) return AGUA_LUZ;
    if (d < 2.2f && v > 0.5f) return AGUA_CLARA;
    v -= 0.5f;
  }
  return v > 1.9f ? AGUA_BRILLO : v > 1.5f ? AGUA_LUZ : v > 1.1f ? AGUA_CLARA : v < -1.7f ? AGUA_HONDA : AGUA_QUIETA;
}

// la casa de noche: lo que se enciende (la puerta abierta y la huella de encima)
inline bool yardWindow(int c, int r, uint8_t v) {
  if (v == YARD_CLEAR) return false;
  const uint8_t *p = YARD_PAL[v & ~YARD_SNOW];
  if (r >= 13 && r <= 18 && c >= 11 && c <= 18) return p[0] < 100;  // la huella, en oscuro sobre la pared
  return c >= 10 && c <= 19 && r >= 21 && r <= 31 && (r > 23 || p[0] == 97);  // el arco, sin su contorno
}
// y lo que le llega al suelo de delante (0-255)
inline int yardDoorLight(int x, int y) {
  int dx = x - 152, dy = 2 * (y - 94), d = dx * dx + dy * dy;
  return d <= 8 * 8 ? 130 : d <= 12 * 12 ? 85 : d <= 16 * 16 ? 45 : 0;
}
