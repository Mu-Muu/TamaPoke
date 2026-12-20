// Lo que se ve en los viajes (SCN_* de travel.h) y el sello de cada sitio. Aqui solo se pinta; todo sale del
// tiempo que se le pasa. drawSight va sobre el mapa y antes que los bichos, la hora y los botones.
// (pestaña de TamaPoke.ino: Arduino la une al final del principal)
#include "places.h"
#include "travel.h"

#define SIGHT_TOP 98   // px: de aqui para arriba, entre SIGHT_L y SIGHT_R, estan la hora y las monedas
#define SIGHT_L 126
#define SIGHT_R 340
#define SIGHT_END 346  // px: y desde aqui, los botones

static bool sightFree(int x, int y) { return y < SIGHT_END && (y >= SIGHT_TOP || x < SIGHT_L || x > SIGHT_R); }

// a/32 de c sobre la celda (x, y) del mapa, que son 2x2 pixeles iguales
static inline void mixCell(uint16_t *fb, int x, int y, uint16_t c, int a) {
  if (a <= 0 || x < 0 || y < 0 || x >= PLACE_N || y >= PLACE_N) return;
  uint16_t *p = fb + 2 * y * LCD_WIDTH + 2 * x;
  uint32_t v = (*p | (uint32_t)*p << 16) & 0x07E0F81F, w = (c | (uint32_t)c << 16) & 0x07E0F81F;
  v = (v + ((w - v) * (uint32_t)a >> 5)) & 0x07E0F81F;
  p[0] = p[1] = p[LCD_WIDTH] = p[LCD_WIDTH + 1] = (uint16_t)(v | v >> 16);
}

// 0-32: entra en in ms y se va en los ultimos out
static int sightFade(uint32_t ms, uint32_t dur, uint32_t in, uint32_t out) {
  if (ms >= dur) return 0;
  return (int)min(min(ms * 32 / in, (dur - ms) * 32 / out), (uint32_t)32);
}

// el que cae por la calle lane (dos por calle, a medio viaje uno de otro, a v px/s), solo viajes enteros: ni aparece
// ni desaparece a medias. Cada calle es de uno, asi ningun punto cambia mas que al pasar ese. false: ahora no esta
static bool sightFall(uint32_t ms, uint32_t dur, int lane, int second, int v, int *y) {
  uint32_t trip = (SIGHT_END + 24) * 1000u / v, first = (uint32_t)lane * 2654435761u % (trip / 2) + second * trip / 2;
  if (ms < first) return false;
  uint32_t t = (ms - first) % trip;
  if (ms - t + trip > dur) return false;
  *y = (int)(t * v / 1000) - 12;
  return true;
}

// un dibujo de n filas, cada letra un cuadro de z px: w, k y g, los tres colores
static void sightPix(const char *const *rows, int n, int x, int y, int z, uint16_t w, uint16_t k, uint16_t g) {
  for (int r = 0; r < n; r++)
    for (int c = 0; rows[r][c]; c++)
      if (rows[r][c] != '.') gfx->fillRect(x + z * c, y + z * r, z, z, rows[r][c] == 'k' ? k : rows[r][c] == 'g' ? g : w);
}

static void sightSpark(uint16_t *fb, int x, int y, uint16_t c, int a) {  // destello de cuatro puntas (en celdas)
  mixCell(fb, x, y, UI_WHITE, a);
  for (int d = 1; d <= 3; d++) {
    int b = a * (4 - d) / 4;
    mixCell(fb, x - d, y, c, b);
    mixCell(fb, x + d, y, c, b);
    mixCell(fb, x, y - d, c, b);
    mixCell(fb, x, y + d, c, b);
  }
}

// nace por la izquierda, por debajo de la hora, y se va igual; las puntas se deshacen antes del suelo
static void sightRainbow(uint16_t *fb, uint32_t ms, uint32_t dur) {
  static const uint16_t COL[7] = { C565(0xff, 0x60, 0x60), C565(0xff, 0xa0, 0x40), C565(0xff, 0xe8, 0x50), C565(0x68, 0xe0, 0x70),
                                   C565(0x58, 0xc8, 0xf0), C565(0x68, 0x80, 0xf0), C565(0xb8, 0x78, 0xe8) };
  const int CX0 = PLACE_N / 2, CY0 = 166, R = 119, END = 130;
  int head = (int)(ms * PLACE_N / 10000), tail = PLACE_N - (int)((dur - ms) * PLACE_N / 10000);
  for (int y = CY0 - R; y < END; y++) {
    int dy = CY0 - y, x1 = (int)sqrtf((float)(R * R - dy * dy));
    for (int i = 0; i < 7; i++) {
      int r = R - 3 * (i + 1), x0 = r > dy ? (int)sqrtf((float)(r * r - dy * dy)) : 0;
      for (int x = x0; x < x1; x++)
        for (int s = -1; s <= 1; s += 2) {
          int px = CX0 + s * x - (s < 0);
          mixCell(fb, px, y, COL[i], min(min(16, (END - y) / 2), min(head - px, px - tail) / 2));
        }
      x1 = x0;
    }
  }
}

static void sightSnow(uint32_t ms, uint32_t dur) {  // copos grandes, azulados para que se vean tambien en la nieve
  static const char *const A[7] = { "..w.w..", ".wwgww.", "wwgggww", ".ggggg.", "wwgggww", ".wwgww.", "..w.w.." };
  static const char *const B[5] = { ".w.w.", "wwgww", ".ggg.", "wwgww", ".w.w." };
  for (int k = 0, y; k < 30; k++) {
    int i = k % 15;
    if (!sightFall(ms, dur, i, k / 15, 34 + i % 4 * 7, &y)) continue;
    if (!sightFree(8 + i * 32, y)) continue;  // (la calle, no el copo: si no, el vaiven lo haria parpadear junto a la hora)
    int x = 8 + i * 32 + (int)(14 * sinf(ms / 900.0f + i * 0.3f));
    const char *const *p = i % 3 ? B : A;
    int n = i % 3 ? 5 : 7, z = i % 2 ? 2 : 3, r = n * z / 2;
    sightPix(p, n, x - r, y - r, z, C565(0xb8, 0xd4, 0xf8), 0, C565(0xd8, 0xe8, 0xff));
  }
}

// dos cortinas con el borde de abajo marcado, que ondulan bajo la hora, por detras de lo que hay en el mapa
static void sightAurora(uint16_t *fb, uint32_t ms, uint32_t dur) {
  const uint16_t lo[2] = { C565(0x60, 0xf8, 0xa8), C565(0x78, 0xc8, 0xff) }, hi[2] = { C565(0x70, 0x90, 0xf8), C565(0xd0, 0x78, 0xf0) };
  int fade = sightFade(ms, dur, 5000, 5000);
  for (int b = 0; b < 2; b++) {
    const int H = b ? 22 : 34;
    uint16_t col[34];
    for (int k = 0; k < H; k++) col[k] = lerp565(lo[b], hi[b], k, H);
    for (int x = 0; x < PLACE_N; x++) {
      int y0 = (b ? 86 : 62) + (int)(9 * sinf(x / 21.0f + ms / 3400.0f + b * 2) + 4 * sinf(x / 8.0f - ms / 2600.0f));
      int ray = 16 + (int)(6 * sinf(x / 2.6f + sinf(x / 13.0f + ms / 2300.0f) * 2));
      int top = PLACE_N / 2 - (int)sqrtf((float)(x * (PLACE_N - 1 - x)));  // el borde de la pantalla redonda
      for (int k = 0; k < H && y0 - k >= top; k++)
        if (!placeMap->occ[(y0 - k) * PLACE_N + x]) mixCell(fb, x, y0 - k, col[k], (k < 3 ? ray * (k + 1) / 4 : ray * (H - k) / H) * fade / 32);
    }
  }
}

// una sola, despacio; a los lados de su camino queda polvo de luz que se apaga
static void sightMeteor(uint16_t *fb, uint32_t ms, uint32_t dur) {
  const int X0 = 214, Y0 = 44, DX = -190, DY = 84, T0 = 1200, T = 2600;  // celdas y ms
  const uint16_t c = C565(0xff, 0xe8, 0x90);
  int32_t t = (int32_t)ms - T0;
  for (int i = 0; i < 22; i++) {
    int32_t old = t - T * (i + 1) / 24;
    if (old < 0) continue;
    int lado = (i & 1 ? 1 : -1) * (8 + i * 5 % 7);
    sightSpark(fb, X0 + DX * (i + 1) / 24, Y0 + DY * (i + 1) / 24 + lado, c, 26 - (int)(old * 26 / 4200));
  }
  if (t < 0 || t > T + 500) return;
  for (int k = 60; k >= 0; k--) {  // la cola, mas fina y palida cuanto mas lejos
    int32_t p = t * 190 / T - k;   // en celdas de camino
    if (p < 0 || p > 190) continue;
    int x = X0 - p, y = Y0 + p * DY / 190, w = k > 40 ? 0 : k > 16 ? 1 : 2;
    for (int j = -w; j <= w; j++) mixCell(fb, x, y + j, k < 10 ? UI_WHITE : c, 30 - k / 2 - abs(j) * 3);
  }
  if (t <= T)
    for (int d = 5, x = X0 - t * 190 / T, y = Y0 + t * DY / T; d >= 0; d--)  // la cabeza, una estrella
      for (int j = -(5 - d) / 2; j <= (5 - d) / 2; j++)
        for (int s = -1; s <= 1; s += 2) {
          mixCell(fb, x + s * d, y + j, UI_WHITE, 32);
          mixCell(fb, x + j, y + s * d, UI_WHITE, 32);
        }
}

// luna llena: haces de luz que entran por arriba a la izquierda y cruzan el mapa, con motas de plata
static void sightMoon(uint16_t *fb, uint32_t ms, uint32_t dur) {
  const uint16_t luz = C565(0xc8, 0xdc, 0xff);
  const int TOP = 48, END = 164;
  int fade = sightFade(ms, dur, 4000, 4000);
  for (int b = 0; b < 3; b++)
    for (int y = TOP; y < END; y++) {
      int half = 4 + (y - TOP) / 14, c = 8 + b * 48 + (y - TOP) * 6 / 10 + (int)(4 * sinf(ms / 4000.0f + b * 2));
      int a = min(min(11, (END - y) / 4), (y - TOP) / 3);
      for (int x = c - half; x <= c + half; x++) mixCell(fb, x, y, luz, min(a, half - abs(x - c)) * fade / 32);
    }
  for (int i = 0; i < 21; i++) {
    int y = TOP + 16 + i * 37 % 92, x = 8 + i % 3 * 48 + (y - TOP) * 6 / 10 + i * 5 % 17 - 8;
    sightSpark(fb, x, y, luz, (int)(28 * sinf(ms / 700.0f + i * 2.1f)) * fade / 32);
  }
}

static void sightFireflies(uint16_t *fb, uint32_t ms, uint32_t dur) {
  const uint16_t halo = C565(0xb0, 0xf0, 0x40), core = C565(0xf8, 0xff, 0xa8);
  int fade = sightFade(ms, dur, 3000, 3000);
  for (int i = 0; i < 24; i++) {  // cada una por su casilla: no se cruzan
    int a = (int)(30 * sinf(ms / 800.0f + i * 1.7f)) * fade / 32;  // se enciende y se apaga en 5 s
    int x = 27 + i % 6 * 36 + (int)(10 * sinf(ms / 2300.0f + i * 2.3f)), y = 46 + i / 6 * 32 + i % 2 * 8 + (int)(7 * cosf(ms / 1900.0f + i));
    if (a <= 0 || !sightFree(2 * x, 2 * y)) continue;
    for (int dy = -5; dy <= 5; dy++)
      for (int dx = -5; dx <= 5; dx++) {
        int d = dx * dx + dy * dy;
        mixCell(fb, x + dx, y + dy, d < 3 ? core : halo, d < 3 ? a : a * (27 - d) / 40);
      }
  }
}

static void sightPetals(uint32_t ms, uint32_t dur) {  // el viento los trae en rachas y dan una vuelta al caer
  static const char *const P[3][5] = { { ".w.w.", "wwwww", "wwwww", ".www.", "..g.." }, { "www..", "wwww.", ".wwwg", "wwww.", "www.." },
                                       { "..w..", ".www.", ".www.", ".wwg.", "..g.." } };
  for (int k = 0, y; k < 40; k++) {
    int i = k % 20;
    if (!sightFall(ms, dur, i, k / 20, 40 + i % 5 * 6, &y)) continue;
    if (!sightFree(i * 30 - 91, y) || !sightFree(i * 30 - 131, y)) continue;  // (la calle entera, como la nieve)
    int x = i * 30 - 130 + y * 2 / 5 + (int)(26 * sinf(y / 34.0f + i * 0.25f)), z = i % 3 ? 3 : 2;
    y += (int)(12 * cosf(y / 34.0f + i * 0.25f));
    sightPix(P[(ms / 600 + i) % 3], 5, x - 5 * z / 2, y - 5 * z / 2, z, C565(0xfc, 0xc4, 0xdc), 0, C565(0xf0, 0xa0, 0xc4));
  }
}

static void sightLeaves(uint32_t ms, uint32_t dur) {  // muchas hojas, llevadas por el viento
  static const uint16_t c[3] = { C565(0xe0, 0x70, 0x20), C565(0xc8, 0x40, 0x20), C565(0xe8, 0xb0, 0x30) };
  for (int k = 0, y; k < 32; k++) {
    int i = k % 16;
    if (!sightFall(ms, dur, i, k / 16, 36 + i % 4 * 6, &y)) continue;
    int x = i * 34 - 70 + y / 4 + (int)(20 * sinf(y / 26.0f + i * 0.3f));
    if (sightFree(x, y)) leaf(x, y, 4 + i % 2, c[i % 3]);
  }
}

// hasta tres sitios con agua a half celdas a cada lado y up hacia arriba, a la vista y separados; se buscan al empezar
static int sightWater(uint8_t spot[3][2], int half, int up) {
  int n = 0;
  for (int k = 0; k < 4000 && n < 3 && placeMap; k++) {
    int x = 22 + (int)(k * 7919u % 189), y = 48 + (int)(k * 104729u / 189 % 122);
    bool ok = sightFree(2 * x, 2 * y - 60) && (x - 116) * (x - 116) + (y - 116) * (y - 116) < 98 * 98;
    for (int j = 0; j < n; j++) ok = ok && abs(spot[j][0] - x) + abs(spot[j][1] - y) > 26;
    for (int dy = -max(half / 4, up); dy <= half / 3 && ok; dy++)
      for (int dx = -half; dx <= half && ok; dx++) ok = placeMap->flags[(y + dy) * PLACE_N + x + dx] & PLF_RINGS;
    if (!ok) continue;
    spot[n][0] = x;
    spot[n++][1] = y;
  }
  return n;
}

// saltos de un pez plateado, cada uno en su sitio. false: aqui no hay agua despejada donde saltar
static bool sightFish(uint32_t ms) {
  static const char *const FISH[7] = { ".....kkkk....", "kk..kggggkk..", "kgkkgggggegk.", ".kggggggggggk", "kgkkwwwwwwwk.", "kk..kwwwwkk..", ".....kkkk...." };
  static uint8_t spot[3][2];
  static int n = 0, half, alto;
  static uint32_t last = 0xFFFFFFFF;
  if (ms < last) {  // que no salte por delante de un barco: agua tambien por arriba. Si hay poca, saltos bajos
    alto = 46;
    if (!(n = sightWater(spot, half = 13, 28))) {
      alto = 20;
      if (!(n = sightWater(spot, half = 13, 15))) n = sightWater(spot, half = 8, 15);  // en un rio, mas justo
    }
  }
  last = ms;
  const int AIR = 2200, EVERY = 3700;
  int j = (int)(ms / EVERY), t = (int)(ms % EVERY) - 500;
  if (!n) return false;
  if (j > 2 || t < 0) return true;
  int cx = 2 * spot[j % n][0], cy = 2 * spot[j % n][1], dir = j & 1 ? -1 : 1;
  for (int s = 0; s < 2; s++) {  // la onda, donde sale y donde entra: solo por delante, y mas ancha que el pez
    int r = 18 + (t - s * (AIR - 150)) / 60, x = cx + (s ? 1 : -1) * dir * 16;
    if (r < 19 || r > 2 * half + 6) continue;
    for (int i = -r; i <= r; i += 2) gfx->fillRect(x + i, cy + (int)(r * 0.4f * sqrtf(1 - (float)(i * i) / (r * r))), 2, 2, C565(0xb0, 0xd8, 0xf0));
  }
  if (t >= AIR) return true;
  int x = cx + dir * (t * 32 / AIR - 16), y = cy - (int)((int64_t)alto * 4 * t * (AIR - t) / AIR / AIR);
  int tilt = 10 * (2 * t - AIR) / AIR;  // sube mirando arriba y baja mirando abajo
  for (int r = 0; r < 7; r++)
    for (int c = 0; c < 13; c++) {
      char v = FISH[r][c];
      int py = y - 10 + 3 * r + (c - 6) * tilt / 5;
      if (v != '.' && py < cy + 2)
        gfx->fillRect(x + dir * (3 * c - 18) - 1, py, 3, 3, v == 'e' ? UI_INK : v == 'k' ? C565(0x28, 0x44, 0x70) : v == 'g' ? C565(0x88, 0xb0, 0xd0) : C565(0xc8, 0xdc, 0xec));
    }
  return true;
}

static void sightBirds(uint32_t ms, uint32_t dur) {  // golondrinas en cuña, desde arriba: pasan y vuelven
  static const char *const W[2][11] = {  // las alas, abiertas y a medio batir
    { "...kk......", "...kkk.....", "....kkk....", "....kkkk...", "kkkkkkkkk..", ".kkkkkkkkkk", "kkkkkkkkk..", "....kkkk...", "....kkk....", "...kkk.....", "...kk......" },
    { "...........", "..kkk......", "...kkkk....", "....kkkk...", "kkkkkkkkk..", ".kkkkkkkkkk", "kkkkkkkkk..", "....kkkk...", "...kkkk....", "..kkk......", "..........." } };
  uint32_t half = dur / 2, t = ms % half;
  bool vuelta = ms / half & 1;
  int lx = (int)(t * 740 / half) - 40, sube = (int)(t * 36 / half), ly = vuelta ? 200 + sube : 236 - sube;
  for (int i = 0; i < 5; i++) {  // cada una por su altura: ninguna pasa por donde otra
    int k = (i + 1) / 2, x = lx - k * 42, y = ly + (i & 1 ? k * 44 : -k * 44);
    if (vuelta) x = LCD_WIDTH - x;
    if (!sightFree(x, y)) continue;
    const char *const *w = W[(ms / 400 + i) % 2];
    for (int r = 0; r < 11; r++)
      for (int c = 0; c < 11; c++)
        if (w[r][c] != '.') gfx->fillRect(x + (vuelta ? 5 - c : c - 5) * 3 - 1, y + (r - 5) * 3 - 1, 3, 3, C565(0x34, 0x44, 0x68));
  }
}

// el compañero dice su nombre y la cueva se lo devuelve dos veces, cada vez mas lejos y mas bajito
static void sightEcho(uint32_t ms) {
  if (!placeMap) return;
  const uint8_t *m = placeMap->landmark;
  int x0 = constrain((int)beh.x, 150, 316), y0 = constrain(petGround() - 100, 170, 300), k = (int)(ms % 6000) / 1500;
  if (k > 2) return;
  int lejos = m[0] + m[2] - x0;  // hacia el centro de la caja (en px), y siempre algo de lado y hacia arriba
  if (abs(lejos) < 130) lejos = lejos < 0 || (lejos == 0 && x0 > CX) ? -130 : 130;
  int t = (int)(ms % 6000) % 1500, x = x0 + lejos * k / 2, y = y0 - (y0 - 116) * k / 2;
  const uint16_t c = k == 0 ? UI_WHITE : k == 1 ? C565(0xc8, 0xd4, 0xe8) : C565(0x98, 0xa8, 0xc4);
  if (t > 1250) return;
  char s[40];
  snprintf(s, sizeof(s), "%s!", pet.nick[0] ? pet.nick : dexName(pet.speciesId));
  int z = 3 - k;
  while (z > 1 && textW(s, z) > 300) z--;
  setSize(z);
  int w = textW(s, z);
  x = constrain(x, 40 + w / 2, 426 - w / 2);
  printOutlined(s, x - w / 2, y, c, UI_INK, z);
  int rx = w / 2 + 12 + t / 60, ry = 8 + 7 * z + t / 160;
  const uint16_t onda = k ? c : C565(0xc8, 0xd4, 0xe8);  // por fuera de la palabra, y nunca blanca: parpadearia con la siguiente
  for (int i = 0; i < 2; i++) gfx->drawEllipse(x, y + 4 * z, rx - i, ry - i, onda);
}

// un brillo recorre lo que distingue al sitio, sin salirse de su dibujo, y deja destellos
static void sightLandmark(uint16_t *fb, uint32_t ms, uint32_t dur) {
  if (!placeMap) return;
  const uint8_t *m = placeMap->landmark;
  const uint16_t c = C565(0xff, 0xf0, 0xb0);
  int w = m[2] - m[0], h = m[3] - m[1], len = w + h / 2 + 24, t = (int)(ms % 5000), at = t * len / 3600 - 12;
  for (int y = m[1]; y <= m[3] && at < len; y++)
    for (int x = m[0] + at - (y - m[1]) / 2 - 10, i = -10; i <= 10; i++, x++)
      if (x >= m[0] && x <= m[2] && placeMap->occ[y * PLACE_N + x] && sightFree(2 * x, 2 * y)) mixCell(fb, x, y, c, min(20, 33 - 3 * abs(i)));
  int fade = sightFade(ms, dur, 1000, 1500);
  for (int i = 0; i < 9; i++) {
    int a = (int)(34 * sinf(ms / 620.0f + i * 2.4f)), x = m[0] + (i * 41 + 11) % (w + 1), y = m[1] + (i * 23 + 5) % (h + 1);
    if (sightFree(2 * x, 2 * y)) sightSpark(fb, x, y, c, min(a, 30) * fade / 32);
  }
}

// la escena id, ms despues de empezar (travelSceneSecs dice cuanto dura)
void drawSight(uint8_t id, uint32_t ms) {
  uint32_t dur = travelSceneSecs(id) * 1000u;
  uint16_t *fb = gfx->getFramebuffer();
  if (ms >= dur) return;
  switch (id) {
    case SCN_RAINBOW: sightRainbow(fb, ms, dur); break;
    case SCN_SNOW: sightSnow(ms, dur); break;
    case SCN_AURORA: sightAurora(fb, ms, dur); break;
    case SCN_METEOR: sightMeteor(fb, ms, dur); break;
    case SCN_MOON: sightMoon(fb, ms, dur); break;
    case SCN_FIREFLIES: sightFireflies(fb, ms, dur); break;
    case SCN_PETALS: sightPetals(ms, dur); break;
    case SCN_LEAVES: sightLeaves(ms, dur); break;
    case SCN_FISH: if (!sightFish(ms)) sightLandmark(fb, ms, dur); break;
    case SCN_BIRDS: sightBirds(ms, dur); break;
    case SCN_ECHO: sightEcho(ms); break;
    case SCN_LANDMARK: sightLandmark(fb, ms, dur); break;
  }
}

// ---------- el sello ----------
#define STAMP_MS 1900  // lo que tarda en caer el tampon, apretar y levantarse
#define STAMP_R 42     // radio del sello puesto

// la marca, centrada: un borde para cada clase de sitio (PLK_*) y su dibujo dentro
static void stampMark(int cx, int cy, uint8_t kind) {
  static const uint16_t TINTA[3] = { C565(0x4c, 0x58, 0xa8), C565(0x2e, 0x84, 0x50), C565(0xb8, 0x5c, 0x20) };
  static const char *const DIB[3][11] = {  // dos tejados, una montaña con su arbol, una torre con estrella
    { ".....w.......", "....www......", "...wwwww.....", "..wwwwwww.w..", ".wwwwwwwwwww.", "..w.w.w.wwwww", "..wwwww..w.w.",
      "..w...w..www.", "..w.w.w..w.w.", "..w.w.w..w.w.", "wwwwwwwwwwwww" },
    { ".....w.......", "....w.w......", "...w...w.....", "..ww.w.ww....", "..w.w.w.w..w.", ".w.......wwww", ".w.......wwww",
      "w.......wwwww", "w........w.w.", "...........w.", "wwwwwwwwwwwww" },
    { "......w......", "....wwwww....", ".....www.....", "....w...w....", "......w......", ".....www.....", ".....w.w.....",
      ".....www.....", "....ww.ww....", "....ww.ww....", "wwwwwwwwwwwww" } };
  const uint16_t t = TINTA[kind % 3], papel = C565(0xff, 0xf6, 0xe0);
  gfx->fillCircle(cx, cy, STAMP_R + 3, papel);
  if (kind == PLK_TOWN) {  // ciudad: dos aros
    gfx->fillCircle(cx, cy, STAMP_R, t);
    gfx->fillCircle(cx, cy, STAMP_R - 4, papel);
    gfx->fillCircle(cx, cy, STAMP_R - 7, t);
    gfx->fillCircle(cx, cy, STAMP_R - 9, papel);
  } else {
    const int n = kind == PLK_NATURE ? 12 : 20;  // naturaleza: ondas como petalos; edificio: cuentas y un aro
    for (int i = 0; i < n; i++) {
      float a = i * 6.2832f / n;
      int r = kind == PLK_NATURE ? 10 : 3, d = STAMP_R - r;
      gfx->fillCircle(cx + (int)roundf(d * cosf(a)), cy + (int)roundf(d * sinf(a)), r, t);
    }
    if (kind == PLK_NATURE) gfx->fillCircle(cx, cy, STAMP_R - 7, papel);
    else {
      gfx->fillCircle(cx, cy, STAMP_R - 8, t);
      gfx->fillCircle(cx, cy, STAMP_R - 11, papel);
    }
  }
  sightPix(DIB[kind % 3], 11, cx - 19, cy - 17, 3, t, t, t);
}

// el sello cayendo sobre (cx, cy), ms despues de empezar; pasado STAMP_MS se queda puesto. Antes que la hora: el
// mango pasa por detras de ella
void drawStamp(int cx, int cy, uint8_t kind, uint32_t ms) {
  const int DOWN = 600, PRESS = 350, UP = STAMP_MS - DOWN - PRESS;
  int t = (int)min(ms, (uint32_t)STAMP_MS);
  if (t >= DOWN) stampMark(cx, cy, kind);
  if (t >= STAMP_MS) return;
  int up = t < DOWN ? 60 * (DOWN - t) / DOWN : t < DOWN + PRESS ? 0 : 130 * (t - DOWN - PRESS) / UP, y = cy - up;
  if (t >= DOWN)  // el golpe levanta rayitas alrededor
    for (int i = 0; i < 10; i++) {
      float a = i * 0.6283f + 0.3f;
      int r = STAMP_R + 8 + min((t - DOWN) / 25, 16), l = 12 - (t - DOWN) / 80;
      if (l > 0)
        for (int k = 0; k < l; k += 3) gfx->fillRect(cx + (int)((r + k) * cosf(a)) - 1, cy + (int)((r + k) * sinf(a)) - 1, 3, 3, UI_WHITE);
    }
  const uint16_t madera = C565(0xc8, 0x8a, 0x50), clara = C565(0xe8, 0xb0, 0x70);
  gfx->fillCircle(cx, y - 52, 17, UI_INK);  // el mango
  gfx->fillCircle(cx, y - 52, 15, madera);
  gfx->fillCircle(cx - 5, y - 57, 5, clara);
  gfx->fillRect(cx - 9, y - 40, 18, 22, UI_INK);
  gfx->fillRect(cx - 7, y - 40, 14, 22, madera);
  gfx->fillRoundRect(cx - STAMP_R, y - 20, 2 * STAMP_R, 30, 8, UI_INK);
  gfx->fillRoundRect(cx - STAMP_R + 2, y - 18, 2 * STAMP_R - 4, 18, 6, madera);
  gfx->fillRect(cx - STAMP_R + 8, y - 15, 2 * STAMP_R - 30, 4, clara);
  gfx->fillRect(cx - STAMP_R + 4, y, 2 * STAMP_R - 8, 6, C565(0x70, 0x68, 0x80));
}
