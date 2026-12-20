// Donde caen los huevos (eggspot.h), comprobado pixel a pixel en pantalla: no con las cuentas de eggFits,
// sino pintando el huevo encima de los dibujos del patio. Y por donde anda el compañero entre ellos.
#include "framework.h"
#include "../eggspot.h"
#include <cstdlib>
#include <string>
#include <vector>

static const EggMap &casa() {
  static EggMap *m = nullptr;
  if (!m) { m = new EggMap; eggMapHome(*m); eggMapJoin(*m); }
  return *m;
}

static uint32_t gAzar = 1;
static uint16_t dado16() { gAzar = gAzar * 1103515245u + 12345u; return (uint16_t)(gAzar >> 12); }
static float uno() { return dado16() / 65535.0f; }
static bool siempre(EggSpot) { return true; }

// de los dibujos, sin pasar por EggMap: la linea de apoyo mas adelantada que pinta en ese punto
static int tapado(int x, int y) {
  static std::vector<int> o;
  if (o.empty()) {
    o.assign(YARD_N * YARD_N, 0);
    for (const YardItem &it : YARD_ITEMS) {
      const YardSprite &s = YARD_SPRITES[it.id];
      for (int r = 0; r < s.h; r++)
        for (int c = 0; c < s.w; c++) {
          int px = it.x - s.w / 2 + c, py = it.base - s.h + r;
          if (s.px[r * s.w + c] != YARD_CLEAR && px >= 0 && py >= 0 && px < YARD_N && py < YARD_N)
            o[py * YARD_N + px] = std::max<int>(o[py * YARD_N + px], it.base);
        }
    }
  }
  return o[y * YARD_N + x];
}

// lo que esta mal de un huevo en (x, b), mirando sus pixeles (todos los de su caja: el dibujo cabe dentro)
static std::string pegas(int x, int b) {
  static const int BOT[5][2] = { { 140, 390 }, { 202, 404 }, { 264, 404 }, { 326, 390 }, { 380, 352 } };
  std::string mal;
  int arriba = 0, total = 0;
  for (int sy = 2 * (b - EGG_H); sy < 2 * b; sy++)
    for (int sx = 2 * (x - 7); sx < 2 * (x + 8); sx++) {
      bool pie = sy >= 2 * (b - EGG_FOOT);
      total++;
      if (hypotf(sx - 232.5f, sy - 232.5f) > 226 && mal.find("borde") == std::string::npos) mal += " borde";
      if (sy < 236) arriba++;
      if (sy < 104 && abs(sx - 233) < 70) return " hora";
      for (auto &p : BOT)
        if (hypotf(sx - p[0], sy - p[1]) <= 30) return " boton";
      if (abs(sx - YARD_GRASS_X) <= 34 && sy >= YARD_GRASS_Y - 58 && sy <= YARD_GRASS_Y + 10) return " mata";
      int t = tapado(sx / 2, sy / 2);
      if (pie && t) return " pisa algo";
      if (pie && sx >= 191 && sx <= 257 && sy >= 290 && sy <= 336) return " bancal";  // con la zanahoria crecida
      if (t > b) return " tapado";
      if (pie && sx >= 122 && sx <= 326 && sy >= 276 && sy <= 316) return " centro";
    }
  if (arriba > total * 62 / 100) mal += " evolucionar";
  for (auto &p : BOT)
    if (hypotf(2 * x - p[0], 2 * b - 20 - p[1]) < 60) return " dedo";
  return mal;
}

TEST(eggspot, doscientos_huevos_y_ninguno_mal_puesto) {
  const EggMap &m = casa();
  std::vector<EggSpot> hay;
  EggSpot antes;
  int mal = 0;
  for (int i = 0; i < 200; i++) {
    if (hay.size() == 3) hay.erase(hay.begin());
    uint16_t seed = eggSeed(m, hay.data(), (int)hay.size(), antes, dado16, siempre);
    EggSpot s = eggSpot(m, seed);
    std::string p = s.b ? pegas(s.x, s.b) : " sin sitio";
    for (EggSpot o : hay)
      if (hypotf(o.x - s.x, o.b - s.b) < 28) p += " encima de otro";
    if (antes.b && hypotf(antes.x - s.x, antes.b - s.b) < 48) p += " donde el ultimo";
    if (!p.empty()) { mal++; printf("huevo %d en (%d, %d):%s\n", i, s.x, s.b, p.c_str()); }
    EggSpot otra = eggSpot(m, seed);  // como tras un reinicio: del mismo azar, el mismo sitio
    if (otra.x != s.x || otra.b != s.b) mal++;
    hay.push_back(antes = s);
  }
  CHECK_EQ(mal, 0);
}

TEST(eggspot, cualquier_azar_guardado_tiene_sitio) {
  const EggMap &m = casa();
  int mal = 0;
  std::vector<bool> visto(YARD_N * YARD_N);
  for (int s = 0; s < 65536; s++) {
    EggSpot e = eggSpot(m, (uint16_t)s);
    if (!e.b || !eggFits(m, e.x, e.b)) mal++;
    visto[e.b * YARD_N + e.x] = true;
  }
  CHECK_EQ(mal, 0);
  int n = 0, usados = 0;
  for (int b = 0; b < YARD_N; b++)
    for (int x = 0; x < YARD_N; x++) {
      if (!eggFits(m, x, b)) continue;
      n++;
      usados += visto[b * YARD_N + x];
      if (!pegas(x, b).empty()) { mal++; printf("(%d, %d):%s\n", x, b, pegas(x, b).c_str()); }
    }
  CHECK_EQ(mal, 0);        // ninguno de los puntos que da por buenos tiene pegas
  CHECK_EQ(n, 1535);       // los que salian en el estudio del patio (si cambia un objeto, cambia)
  CHECK(usados > n * 99 / 100);  // y salen todos
}

// un mapa de viaje: casi todo agua, con una isla, una roca suelta, un objeto alto y un sitio de fiesta
TEST(eggspot, en_otro_mapa_con_poco_suelo) {
  EggMap *m = new EggMap;
  memset(m, 0, sizeof(*m));
  auto tierra = [](int x, int y) { return (x - 112) * (x - 112) / 3 + (y - 150) * (y - 150) < 46 * 46; };
  auto roca = [](int x, int y) { return x > 200 && y > 130 && y < 160; };
  for (int y = 0; y < YARD_N; y++)
    for (int x = 0; x < YARD_N; x++)
      if (tierra(x, y) || roca(x, y)) m->suelo[(y * YARD_N + x) >> 3] |= 1 << ((y * YARD_N + x) & 7);
  for (int y = 120; y < 182; y++)
    for (int x = 60; x < 70; x++) m->tapa[y * YARD_N + x] = 182;
  m->hueco[0].x = 150;
  m->hueco[0].b = 135;
  eggMapJoin(*m);
  CHECK(!eggGround(*m, 210, 145));
  CHECK(eggGround(*m, 112, 150));
  int mal = 0;
  for (int i = 0; i < 400; i++) {
    EggSpot s = eggSpot(*m, dado16());
    if (!s.b) { mal++; continue; }
    for (int y = s.b - 7; y <= s.b; y++)
      for (int x = s.x - 7; x <= s.x + 7; x++) mal += !tierra(x, y) || m->tapa[y * YARD_N + x] || (x >= 130 && x < 170 && y >= 91 && y < 135);
    for (int y = s.b - 19; y < s.b; y++)
      for (int x = s.x - 7; x <= s.x + 7; x++) mal += m->tapa[y * YARD_N + x] > s.b;
  }
  CHECK_EQ(mal, 0);
  memset(m->suelo, 0, sizeof(m->suelo));  // sin suelo: no hay sitio, y no se cuelga
  CHECK_EQ(eggSpot(*m, 7).b, 0);
  CHECK_EQ(eggSpot(*m, eggSeed(*m, nullptr, 0, EggSpot(), dado16, siempre)).b, 0);
  delete m;
}

static void trio(EggSpot *e) {
  for (int i = 0; i < 3; i++) e[i] = eggSpot(casa(), eggSeed(casa(), e, i, i ? e[i - 1] : EggSpot(), dado16, siempre));
}

// el compañero pasea sin parar: no pisa los huevos ni se queda atascado, y al parar no tapa ninguno
TEST(eggspot, se_anda_entre_los_huevos_sin_pisarlos) {
  int pisados = 0, total = 0, atascos = 0, malPuestos = 0;
  for (int v = 0; v < 400; v++) {
    EggSpot e[3];
    trio(e);
    float x = 233, y = YARD_CY;
    eggStandNear(e, 3, x, y);
    for (int k = 0; k < 12; k++) {
      float a = uno() * 6.2832f, r = sqrtf(uno()), tx = YARD_CX + YARD_RX * r * cosf(a), ty = YARD_CY + YARD_RY * r * sinf(a);
      eggStandNear(e, 3, tx, ty);
      if (!eggStand(e, 3, tx, ty)) malPuestos++;
      int pasos = 0;
      // una vez de cada tres cambia de idea a medio camino (lo tocan, una costumbre nueva): donde este, se para
      int corta = k % 3 == 2 ? 10 + dado16() % 40 : 400;
      while (hypotf(tx - x, ty - y) > 4 && pasos < corta) {
        float gx = tx, gy = ty;
        eggWay(e, 3, x, y, gx, gy);
        float d = hypotf(gx - x, gy - y), paso = std::min(d, 6.4f);  // 80 ms a 80 px/s
        if (d > 0) { x += (gx - x) * paso / d; y += (gy - y) * paso / d; }
        yardClamp(x, y);  // como drawPetPMD
        pasos++;
        total++;
        for (EggSpot &o : e) {
          pisados += eggAway(o, x, y) < 0.85f;
        }
      }
      atascos += pasos >= 400;
    }
  }
  CHECK(pisados * 10000.0f <= total);  // solo si lo pararon encajado entre dos que casi se tocan
  CHECK_EQ(atascos, 0);
  CHECK_EQ(malPuestos, 0);
}

// de la esquina al sitio que queda debajo de un huevo (van a una escena): lo rodea
TEST(eggspot, en_su_misma_columna_tambien_lo_rodea) {
  EggSpot e[3] = {};
  e[0].x = 71; e[0].b = 137;
  e[1].x = 160; e[1].b = 131;
  e[2].x = 112; e[2].b = 134;
  float x = 133, y = 247, cerca = 9;
  const float tx = 142, ty = 296;
  int pasos = 0;
  for (; hypotf(tx - x, ty - y) > 4 && pasos < 400; pasos++) {
    float gx = tx, gy = ty;
    eggWay(e, 3, x, y, gx, gy);
    float d = hypotf(gx - x, gy - y), paso = std::min(d, 4.0f);
    if (d > 0) { x += (gx - x) * paso / d; y += (gy - y) * paso / d; }
    cerca = std::min(cerca, eggAway(e[0], x, y));
  }
  CHECK(pasos < 400);
  CHECK(cerca >= 0.85f);
}

// el de la granja llega por la calle de arriba y baja a un sitio: tampoco los pisa, ni se queda dando vueltas
TEST(eggspot, el_que_llega_por_arriba_los_rodea) {
  int pisados = 0, atascos = 0, paseos = 0;
  for (int v = 0; v < 1500; v++) {
    EggSpot e[3];
    trio(e);
    for (float x : { 84.0f, 170.0f, 278.0f, 372.0f }) {
      float y = YARD_LANE, tx, ty;
      yardSpot(dado16() % YARD_SPOTS, tx, ty);
      if (!eggStand(e, 3, tx, ty)) continue;
      paseos++;
      int pasos = 0;
      bool pisa = false;
      for (; hypotf(tx - x, ty - y) > 4 && pasos < 400; pasos++) {
        float gx = tx, gy = ty;
        eggWay(e, 3, x, y, gx, gy);
        float d = hypotf(gx - x, gy - y), paso = std::min(d, 4.0f);
        if (d > 0) { x += (gx - x) * paso / d; y += (gy - y) * paso / d; }
        for (EggSpot &o : e) pisa |= eggAway(o, x, y) < 0.85f;
      }
      pisados += pisa;
      atascos += pasos >= 400;
    }
  }
  CHECK(pisados * 100 <= paseos);  // como mucho 1 de cada 100, entre dos que casi se tocan
  CHECK_EQ(atascos, 0);
}

// vaya a donde vaya, aunque ahi no se pueda parar (una escena, irse con el compañero en medio), llega
TEST(eggspot, siempre_se_llega) {
  int atascos = 0;
  for (int v = 0; v < 6000; v++) {
    EggSpot e[3];
    trio(e);
    auto punto = [](float &x, float &y) {
      const float a = uno() * 6.2832f, r = sqrtf(uno());
      x = YARD_CX + YARD_RX * r * cosf(a);
      y = YARD_CY + YARD_RY * r * sinf(a);
    };
    float x, y, tx, ty;
    punto(x, y);
    punto(tx, ty);
    if (v % 3 == 0) {  // a la calle de arriba, mas o menos alta segun el mapa
      tx = 60 + uno() * 340;
      ty = YARD_LANE + dado16() % 33;
    }
    if (v % 2) eggStandNear(e, 3, x, y);
    int pasos = 0;
    for (; hypotf(tx - x, ty - y) > 4 && pasos < 400; pasos++) {
      float gx = tx, gy = ty;
      eggWay(e, 3, x, y, gx, gy);
      const float d = hypotf(gx - x, gy - y), paso = std::min(d, 4.0f);
      if (d > 0) { x += (gx - x) * paso / d; y += (gy - y) * paso / d; }
    }
    atascos += pasos >= 400;
  }
  CHECK_EQ(atascos, 0);
}

// y desde el patio vuelve a la calle de arriba (a mirar la pelota desde la esquina, o a irse)
TEST(eggspot, a_las_esquinas_tambien_se_llega) {
  int pisados = 0, atascos = 0, paseos = 0;
  for (int v = 0; v < 1500; v++) {
    EggSpot e[3];
    trio(e);
    for (float tx : { 84.0f, 170.0f, 278.0f, 372.0f }) {
      float x, y, ty = YARD_LANE;
      yardSpot(dado16() % YARD_SPOTS, x, y);
      if (!eggStand(e, 3, x, y) || !eggStand(e, 3, tx, ty)) continue;
      paseos++;
      int pasos = 0;
      bool pisa = false;
      for (; hypotf(tx - x, ty - y) > 4 && pasos < 400; pasos++) {
        float gx = tx, gy = ty;
        eggWay(e, 3, x, y, gx, gy);
        float d = hypotf(gx - x, gy - y), paso = std::min(d, 4.0f);
        if (d > 0) { x += (gx - x) * paso / d; y += (gy - y) * paso / d; }
        for (EggSpot &o : e) pisa |= eggAway(o, x, y) < 0.85f;
      }
      pisados += pisa;
      atascos += pasos >= 400;
    }
  }
  CHECK(pisados * 100 <= paseos);
  CHECK_EQ(atascos, 0);
}

// y cabe otro mas: el de la granja, sin taparse con el compañero ni pisar un huevo
TEST(eggspot, queda_sitio_para_el_de_la_granja) {
  int n = 0, sin = 0;
  for (int v = 0; v < 4000; v++) {
    EggSpot e[3];
    trio(e);
    float x = YARD_CX + YARD_RX * (2 * uno() - 1) * 0.7f, y = YARD_CY + YARD_RY * (2 * uno() - 1) * 0.7f;
    eggStandNear(e, 3, x, y);
    bool hay = false;
    for (int i = 0; i < YARD_SPOTS; i++) {
      float px, py;
      yardSpot(i, px, py);
      hay = hay || (yardGap(px, py, x, y) >= 1.1f && eggStand(e, 3, px, py));
    }
    n++;
    sin += !hay;
  }
  CHECK(sin * 100 <= n * 3);  // sale 1,7 %: entonces se queda donde estaba
}

// en otro mapa (de viaje) el azar de cada uno cae donde sea: nunca dos juntos, y tras un reinicio igual
TEST(eggspot, en_otro_mapa_tampoco_caen_juntos) {
  int juntos = 0, movidos = 0, sin = 0;
  for (int v = 0; v < 4000; v++) {
    EggSpot a[3], b[3];
    uint16_t s[3] = { dado16(), dado16(), dado16() };
    if (v & 1) s[1] = s[0];  // lo peor: el mismo azar
    for (int i = 0; i < 3; i++) a[i] = eggSpotClear(casa(), s[i], a, 3);
    for (int i = 0; i < 3; i++) b[i] = eggSpotClear(casa(), s[i], b, 3);
    for (int i = 0; i < 3; i++) {
      sin += !a[i].b;
      movidos += a[i].x != b[i].x || a[i].b != b[i].b;
      for (int k = 0; k < i; k++) juntos += eggDist2(a[i], a[k]) < EGG_GAP * EGG_GAP;
    }
  }
  CHECK_EQ(juntos, 0);
  CHECK_EQ(movidos, 0);
  CHECK_EQ(sin, 0);
}

// aunque el suelo fuera el mismo en todos los mapas: al cambiar de sitio casi todos cambian de lugar
TEST(eggspot, en_cada_mapa_otro_lugar) {
  CHECK_EQ(eggTurn(0), 0);
  int igual = 0, n = 0;
  for (int v = 0; v < 300; v++) {
    uint16_t s = dado16();
    for (int m = 0; m < 76; m++, n++) {
      EggSpot a = eggSpot(casa(), s + eggTurn(m)), b = eggSpot(casa(), s + eggTurn(m + 1));
      igual += eggDist2(a, b) < 8 * 8;
    }
  }
  CHECK(igual * 10 < n);  // por azar, uno de cada 17
}
