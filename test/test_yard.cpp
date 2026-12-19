// El patio (yard.h): por donde se anda y donde esta cada cosa.
#include "framework.h"
#include "../yard.h"
#include <cstdlib>

static float radio(float x, float y) {
  float dx = (x - YARD_CX) / YARD_RX, dy = (y - YARD_CY) / YARD_RY;
  return sqrtf(dx * dx + dy * dy);
}

TEST(yard, nunca_sale_de_donde_se_anda) {
  srand(7);
  float x = YARD_CX, y = YARD_CY;
  for (int i = 0; i < 100000; i++) {
    x += rand() % 81 - 40;
    y += rand() % 81 - 40;
    yardClamp(x, y);
    if (radio(x, y) > 1.001f) { CHECK(radio(x, y) <= 1.001f); return; }
  }
  x = 466; y = 0;  // de una esquina de la pantalla
  yardClamp(x, y);
  CHECK(radio(x, y) <= 1.001f && x > YARD_CX && y < YARD_CY);
  x = YARD_CX + 10; y = YARD_CY - 5;  // dentro no se toca
  yardClamp(x, y);
  CHECK(x == YARD_CX + 10 && y == YARD_CY - 5);
}

TEST(yard, los_objetos_no_estorban_y_van_de_atras_adelante) {
  int antes = 0;
  for (const YardItem &it : YARD_ITEMS) {
    CHECK(it.id < YP_COUNT);
    CHECK(it.base >= antes);  // se pintan en este orden
    antes = it.base;
    int hw = YARD_SPRITES[it.id].w;  // en pantalla: media anchura de la base
    for (int x = it.x * 2 - hw * 2 / 3; x <= it.x * 2 + hw * 2 / 3; x++)
      if (!(it.flags & YF_WINTER)) CHECK(radio(x, it.base * 2) > 1.0f);
  }
}

TEST(yard, los_dibujos_usan_la_paleta) {
  for (int i = 0; i < YARD_N * YARD_N; i++)
    if (YARD_GROUND[i] >= YARD_COLORS) { CHECK(YARD_GROUND[i] < YARD_COLORS); return; }
  for (const YardSprite &s : YARD_SPRITES) {
    bool algo = false;
    for (int i = 0; i < s.w * s.h; i++) {
      uint8_t v = s.px[i];
      if (v == YARD_CLEAR) continue;
      algo = true;
      if ((v & ~YARD_SNOW) >= YARD_COLORS) { CHECK((v & ~YARD_SNOW) < YARD_COLORS); return; }
    }
    CHECK(algo);
  }
}

TEST(yard, yardEach_recorta_en_el_borde) {
  for (int x = -40; x <= YARD_N + 40; x += 8) {
    YardItem it = { YP_HOUSE, (int16_t)x, (int16_t)x, 0 };
    int fuera = 0;
    yardEach(it, [&](int px, int py, uint8_t) { fuera += px < 0 || px >= YARD_N || py < 0 || py >= YARD_N; });
    CHECK_EQ(fuera, 0);
  }
}

TEST(yard, siempre_hay_sitio_para_el_de_la_granja) {
  float peor = 9;
  for (int r = 0; r <= 5; r++)
    for (int a = 0; a < 36; a++) {  // el compañero, en cualquier parte de donde anda
      float ox = YARD_CX + YARD_RX * r / 5.0f * cosf(a * 0.1745f), oy = YARD_CY + YARD_RY * r / 5.0f * sinf(a * 0.1745f);
      for (int gx = 57; gx <= 409; gx += 4) {  // y un invitado en su camino, a 110 de el (gvWander)
        if (fabsf(gx - ox) < 110) continue;
        float mejor = 0;
        for (int i = 0; i < YARD_SPOTS; i++) {
          float x, y;
          yardSpot(i, x, y);
          if (radio(x, y) > 1.001f) { CHECK(radio(x, y) <= 1.001f); return; }
          mejor = fmaxf(mejor, fminf(yardGap(x, y, ox, oy), yardGap(x, y, gx, YARD_LANE)));
        }
        peor = fminf(peor, mejor);
      }
    }
  CHECK(peor >= 1.1f);  // lo que pide yfPick
}
