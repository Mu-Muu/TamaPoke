// El patio: la principal vista desde arriba (yard.ino la dibuja; los dibujos, yard_art.h).
// Aqui solo las medidas y la geometria, sin nada de la placa (test/test_yard.cpp).
#pragma once
#include <math.h>
#include <stdint.h>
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
};
// en pixeles del dibujo: centro y linea de apoyo
struct YardItem { uint8_t id; int16_t x, base; uint8_t flags; };
static const YardItem YARD_ITEMS[] = {  // de atras adelante
  { YP_FENCE, 70, 62, YF_NOT_WINTER },
  { YP_SNOWMAN, 64, 63, YF_SHADOW | YF_WINTER },
  { YP_TREE, 36, 88, YF_LEAF },
  { YP_HOUSE, 158, 90, YF_SHADOW },
  { YP_MAIL, 78, 92, YF_SHADOW },
  { YP_TREE, 203, 104, YF_LEAF },
  { YP_LANTERN, 118, 104, YF_SHADOW | YF_NIGHT },
  { YP_BUSH, 216, 128, YF_LEAF },
  { YP_PINE, 20, 146, 0 },
  { YP_POND, 196, 160, YF_SHADOW | YF_FLAT },
  { YP_FLOWERS, 52, 166, YF_SHADOW },
  { YP_ROCK, 28, 176, 0 },
  { YP_TALLGRASS, 150, 176, YF_SHADOW },
  { YP_ROCK, 184, 192, 0 },
};

// donde estan la mata del premio y el pino de Navidad, en pantalla
#define YARD_GRASS_X 300
#define YARD_GRASS_Y 352
#define YARD_PINE_X 40
#define YARD_PINE_Y 292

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

inline void yardClamp(float &x, float &y) {
  float dx = (x - YARD_CX) / YARD_RX, dy = (y - YARD_CY) / YARD_RY, r = sqrtf(dx * dx + dy * dy);
  if (r <= 1.0f) return;
  x = YARD_CX + (x - YARD_CX) / r;
  y = YARD_CY + (y - YARD_CY) / r;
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
