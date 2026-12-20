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

// ---------- el agua del estanque y la casa de noche ----------
static const YardSprite &ESTANQUE = YARD_SPRITES[YP_POND];
static uint8_t ORILLA[YARD_POND];

struct Agua { uint8_t luz; bool lluvia, hielo; };
template <class F> static void cadaAgua(F f) {  // todas las luces, con y sin lluvia, con y sin hielo
  yardShore(ORILLA);
  for (uint8_t luz = PH_DAY; luz <= PH_NIGHT; luz++)
    for (int k = 0; k < 4; k++) f(Agua{ luz, (k & 1) != 0, (k & 2) != 0 });
}
static uint8_t tono(const Agua &a, int i, uint32_t ms) {
  return yardWater(i % ESTANQUE.w, i / ESTANQUE.w, ORILLA[i], a.luz, a.lluvia, a.hielo, ms);
}

TEST(yard, solo_es_agua_lo_que_es_agua_en_el_dibujo) {
  CHECK_EQ(ESTANQUE.w * ESTANQUE.h, YARD_POND);
  yardShore(ORILLA);
  int agua = 0, borde = 0;
  for (int i = 0; i < YARD_POND; i++) {
    CHECK_EQ(ORILLA[i] != 0, ESTANQUE.px[i] == YARD_WATER);
    agua += ORILLA[i] != 0;
    borde += ORILLA[i] == 1;
  }
  CHECK(agua > 200 && borde > 30 && borde < agua / 2);
  CHECK(ORILLA[14 * ESTANQUE.w + 21] > 2);  // entre el nenufar y la flor no hay orilla
  for (const YardItem &it : YARD_ITEMS) {
    if (it.id == YP_POND) CHECK(it.x - ESTANQUE.w / 2 == YARD_POND_X && it.base - ESTANQUE.h == YARD_POND_Y);
    if (it.id == YP_H_BOAT)  // la barca, entera dentro del dibujo del estanque (yardCompose no lo mira)
      yardEach(it, [&](int x, int y, uint8_t) { CHECK(x >= YARD_POND_X && x < YARD_POND_X + ESTANQUE.w && y >= YARD_POND_Y && y < YARD_POND_Y + ESTANQUE.h); });
  }
}

TEST(yard, el_agua_no_parpadea) {  // ningun pixel cambia mas de 3 veces en un segundo, a cualquier ritmo de dibujo
  static const int CADA[] = { 20, 90, 100, 110, 150, 200, 250, 300, 500, 1000 };
  int peor = 0;
  cadaAgua([&](Agua a) {
    for (int dt : CADA)
      for (int i = 0; i < YARD_POND; i++) {
        if (!ORILLA[i]) continue;
        uint32_t cambio[4] = { 0, 0, 0, 0 };  // cuando fueron los cuatro ultimos
        int n = 0;
        uint8_t antes = tono(a, i, 0);
        for (uint32_t ms = dt; ms < 2 * YARD_WATER_MS; ms += dt) {
          uint8_t v = tono(a, i, ms);
          if (v == antes) continue;
          antes = v;
          cambio[n++ % 4] = ms;
          int c = 0;
          for (int j = 0; j < 4 && j < n; j++) c += ms - cambio[j] < 1000;
          if (c > peor) peor = c;
        }
      }
  });
  CHECK(peor > 0 && peor <= 3);
}

TEST(yard, el_agua_se_mueve_siempre_y_vuelve_a_empezar) {
  cadaAgua([&](Agua a) {
    for (uint32_t ms = 0; ms < YARD_WATER_MS; ms += 630) {
      int n = 0;
      for (int i = 0; i < YARD_POND; i++) n += ORILLA[i] && tono(a, i, ms) != tono(a, i, ms + 630);
      CHECK(n >= 5);
    }
    int distintos = 0;
    for (int i = 0; i < YARD_POND; i++) distintos += ORILLA[i] && tono(a, i, 1234) != tono(a, i, 1234 + YARD_WATER_MS);
    CHECK_EQ(distintos, 0);
  });
}

TEST(yard, cada_luz_tiene_su_agua) {
  cadaAgua([&](Agua a) {
    int cuenta[AGUA_TONOS] = {}, camino = 0, luz = 0;
    for (uint32_t ms = 0; ms < YARD_WATER_MS; ms += 210)
      for (int i = 0; i < YARD_POND; i++) {
        if (!ORILLA[i]) continue;
        uint8_t v = tono(a, i, ms);
        cuenta[v]++;
        bool helado = v == AGUA_HIELO || v == AGUA_ESCARCHA;
        if (a.hielo && ORILLA[i] == 1) CHECK_EQ(helado, true);   // un cerco de hielo en la orilla
        if (!a.hielo || ORILLA[i] > 2) CHECK_EQ(helado, false);  // y en medio, agua
        if (v < AGUA_LUZ || helado) continue;
        luz++;
        camino += abs(i % ESTANQUE.w - YARD_GLITTER_X) <= 7;
      }
    CHECK(cuenta[AGUA_BRILLO] > 0 && cuenta[AGUA_LUZ] > 0);
    if (a.lluvia) return;
    if (a.luz == PH_DAY) CHECK(camino < luz * 6 / 10);  // de dia, chispas por todas partes
    else CHECK(camino > luz * 8 / 10);                  // al atardecer y de noche, un camino de luz
  });
}

TEST(yard, las_ventanas_son_la_puerta_y_la_huella) {
  const YardSprite &s = YARD_SPRITES[YP_HOUSE];
  int puerta = 0, huella = 0;
  for (int i = 0; i < s.w * s.h; i++) {
    if (!yardWindow(i % s.w, i / s.w, s.px[i])) continue;
    CHECK(s.px[i] != YARD_CLEAR && !(s.px[i] & YARD_SNOW));
    (i / s.w < 20 ? huella : puerta)++;
  }
  CHECK(puerta > 70 && puerta < 110);
  CHECK(huella > 12 && huella < 25);
  CHECK(yardDoorLight(152, 93) > 0);    // el suelo delante de la puerta
  CHECK_EQ(yardDoorLight(152, 104), 0);  // y nada mas
  CHECK_EQ(yardDoorLight(128, 93), 0);   // el farol, como estaba
}
