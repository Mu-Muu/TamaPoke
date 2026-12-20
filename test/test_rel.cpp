// El cariño entre los de casa (rel.h): como se llevan, puntos, herencia del bebe, los tres de hoy, riñas y el fichero.
#include "framework.h"
#include "../dex.h"
#include "../rel.h"
#include <algorithm>
#include <map>
#include <random>
#include <set>
#include <vector>

#define HOY 20000  // un dia cualquiera

static RelPet bicho(int dex, uint32_t born = 0) {
  RelPet p;
  p.dex = (int16_t)dex;
  p.born = born ? born : 1700000000u + (uint32_t)dex * 7919u;
  return p;
}

struct Mesa {  // la tabla con su memoria
  std::vector<RelRec> v;
  RelTable t;
  Mesa() : v(REL_MAX) { t.rec = v.data(); }
  Mesa(const Mesa &) = delete;
};

static std::vector<int> especies(int hasta = DEX_COUNT) {
  std::vector<int> v;
  for (int d = 1; d <= hasta; d++)
    if (DEX_TBL[d].rarity != R_NONE) v.push_back(d);
  return v;
}

static int franja(int fit) { return fit <= -2 ? 0 : fit <= 0 ? 1 : fit <= 2 ? 2 : 3; }

// dos que se lleven justo asi y que no sean familia
static void pareja(int fit, RelPet &a, RelPet &b) {
  for (int x = 1; x < 400; x++)
    for (int y = x + 1; y < 400; y++) {
      a = bicho(x);
      b = bicho(y);
      if (relFit(a, b) == fit && relStart(a, b) < 50) return;
    }
  CHECK_MSG(false, "no hay pareja con " + std::to_string(fit));
}

// deja a la pareja en `pts` (por la puerta de atras)
static RelRec *conPuntos(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, int pts) {
  RelRec *r = relMeet(t, a, b, day);
  CHECK(r != nullptr);
  if (r) r->pts = (uint8_t)pts;
  return r;
}

// ---------- B1: como se llevan ----------
TEST(rel, se_llevan_igual_en_los_dos_sentidos) {
  int mal = 0;
  for (int a = 1; a <= DEX_COUNT; a += 2)
    for (int b = a + 1; b <= DEX_COUNT; b += 3) {
      int c = relChem(a, b, (a + b) % 3 - 1);
      mal += c != relChem(b, a, (a + b) % 3 - 1) || c < -3 || c > 6;
    }
  CHECK_EQ(mal, 0);
  for (int a = 1; a < 300; a++) {
    RelPet x = bicho(a), y = bicho(a + 300);
    CHECK(relFit(x, y) == relFit(y, x) && relStart(x, y) == relStart(y, x));
  }
}

TEST(rel, como_se_llevan_sale_de_la_tabla_del_diseno) {
  static const int16_t CASOS[][3] = { { 783, 379, -3 }, { 350, 405, -2 }, { 757, 348, -1 }, { 123, 625, 0 }, { 979, 862, 1 }, { 631, 242, 2 },
                                      { 813, 702, 3 }, { 946, 647, 4 }, { 805, 409, 5 }, { 468, 682, 6 }, { 25, 26, 4 }, { 133, 134, 3 } };
  for (auto &c : CASOS) CHECK_EQ(relChem(c[0], c[1], 0), (int)c[2]);
}

TEST(rel, las_cuatro_franjas_tienen_su_parte) {
  static const double DISENO[4] = { 7.8, 34.6, 43.1, 14.5 };  // poco, normal, bien, muy bien
  std::vector<int> sp = especies();
  CHECK_EQ((int)sp.size(), 983);
  double peso[4] = {}, real[4] = {}, n = 0;
  std::mt19937 rnd(7);
  std::vector<uint32_t> born;
  for (size_t i = 0; i < sp.size(); i++) born.push_back(1700000000u + rnd() % 60000000u);
  for (size_t i = 0; i < sp.size(); i++)
    for (size_t k = i + 1; k < sp.size(); k++, n++) {
      int c[3] = { relChem(sp[i], sp[k], -1), relChem(sp[i], sp[k], 0), relChem(sp[i], sp[k], 1) };
      for (int l = 0; l < 3; l++) peso[franja(c[l])] += l == 1 ? .5 : .25;
      real[franja(c[relLuck(bicho(sp[i], born[i]), bicho(sp[k], born[k])) + 1])]++;
    }
  for (int f = 0; f < 4; f++) {
    CHECK_RANGE(100 * peso[f] / n, DISENO[f] - 1, DISENO[f] + 1);
    CHECK_RANGE(100 * real[f] / n, DISENO[f] - 1, DISENO[f] + 1);  // y con nacimientos de verdad
  }
}

TEST(rel, la_suerte_sale_de_los_nacimientos) {
  int n[3] = {};
  for (uint32_t i = 0; i < 20000; i++) {
    RelPet a = bicho(1, 1700000000u + i * 3571u), b = bicho(4, 1710000000u + i * 91u);
    int l = relLuck(a, b);
    CHECK_RANGE(l, -1, 1);
    CHECK_EQ(l, relLuck(b, a));
    n[l + 1]++;
  }
  CHECK_RANGE(n[0] / 200.0, 23.5, 26.5);
  CHECK_RANGE(n[1] / 200.0, 48.5, 51.5);
  CHECK_RANGE(n[2] / 200.0, 23.5, 26.5);
  RelPet viejo;  // de antes de apuntar el nacimiento
  viejo.dex = 7;
  CHECK_EQ(relLuck(viejo, bicho(25)), 0);
}

// ---------- B2: niveles y con cuanto empiezan ----------
TEST(rel, cuatro_niveles) {
  for (int p = 0; p <= 100; p++) CHECK_EQ((int)relLevel(p), p < 25 ? RL_STRANGER : p < 50 ? RL_KNOWN : p < 80 ? RL_FRIEND : RL_CLOSE);
}

TEST(rel, empiezan_segun_se_llevan_y_la_familia_en_50) {
  static const int INICIO[] = { 2, 4, 8, 12, 16, 20, 24, 28, 32, 34 };  // de -3 a 6
  bool visto[10] = {};
  for (int a = 1; a < 500; a++)
    for (int b = a + 1; b < 1025; b += 7) {
      RelPet x = bicho(a), y = bicho(b);
      int f = relFit(x, y), s = relStart(x, y);
      if (s == 50) continue;  // familia
      CHECK_EQ(s, INICIO[f + 3]);
      visto[f + 3] = true;
    }
  for (bool v : visto) CHECK(v);
  // por la linea, por las ramas, y entre hermanos
  CHECK(relStart(bicho(1), bicho(3)) == 50 && relStart(bicho(133), bicho(700)) == 50 && relStart(bicho(135), bicho(196)) == 50);
  CHECK(relStart(bicho(1), bicho(4)) < 50);
}

// ---------- B3: puntos ----------
TEST(rel, cada_dia_sube_hasta_su_tope) {
  static const int TOPE[] = { 6, 6, 8, 8, 8, 8, 10, 10, 10, 10 };
  for (int fit = -3; fit <= 6; fit++) {
    Mesa m;
    RelPet a, b;
    pareja(fit, a, b);
    int antes = relPoints(m.t, a, b);
    for (int d = 0; d < 3; d++) {
      for (int i = 0; i < 20; i++) {
        relTogether(m.t, a, b, HOY + d);
        relScene(m.t, b, a, HOY + d);
      }
      int ahora = relPoints(m.t, a, b);
      CHECK_EQ(ahora - antes, TOPE[fit + 3]);
      antes = ahora;
    }
  }
}

TEST(rel, estar_juntos_cuenta_tres_veces_al_dia) {
  Mesa m;
  RelPet a, b;
  pareja(0, a, b);
  for (int i = 0; i < 10; i++) relTogether(m.t, a, b, HOY);
  CHECK_EQ((int)relPoints(m.t, a, b), 12 + 3);
  relScene(m.t, a, b, HOY);
  CHECK_EQ((int)relPoints(m.t, a, b), 12 + 5);
  relTogether(m.t, a, b, HOY + 1);
  CHECK_EQ((int)relPoints(m.t, a, b), 12 + 6);
}

TEST(rel, juntos_cada_dia_amigos_en_5_e_inseparables_en_9) {
  for (int fit = -1; fit <= 0; fit++) {
    Mesa m;
    RelPet a, b;
    pareja(fit, a, b);
    int amigos = 0, inseparables = 0;
    for (int d = 1; d <= 15; d++) {
      for (int mirada = 0; mirada < 3; mirada++) {  // tres ratos al dia, con dos escenas cada uno
        if (!mirada)
          for (int i = 0; i < 3; i++) relTogether(m.t, a, b, HOY + d);
        relScene(m.t, a, b, HOY + d);
        relScene(m.t, a, b, HOY + d);
      }
      int l = relLevel(relPoints(m.t, a, b));
      if (l >= RL_FRIEND && !amigos) amigos = d;
      if (l >= RL_CLOSE && !inseparables) inseparables = d;
    }
    CHECK_RANGE(amigos, 4, 6);
    CHECK_RANGE(inseparables, 8, 10);
    CHECK_EQ((int)relPoints(m.t, a, b), 100);  // y ahi se queda
  }
}

TEST(rel, no_verse_no_resta) {
  Mesa m;
  RelPet a, b;
  pareja(1, a, b);
  conPuntos(m.t, a, b, HOY, 57);
  CHECK_EQ((int)relPoints(m.t, a, b), 57);
  CHECK_EQ((int)relMeet(m.t, a, b, HOY + 400)->pts, 57);
}

// ---------- B4: el bebe ----------
TEST(rel, el_bebe_hereda_los_amigos) {
  Mesa m;
  RelPet vieja = bicho(25), bebe = bicho(198, 1765000000u);  // travieso: con unos cuantos se lleva mal
  std::vector<RelPet> granja;
  for (int d = 30; d < 130; d++) granja.push_back(bicho(d));
  for (size_t i = 0; i < granja.size(); i++) conPuntos(m.t, vieja, granja[i], HOY - 1 - (int)i % 9, 20 + (int)i % 81);
  relQuarrel(m.t, vieja, granja[3], HOY - 1, 600, 0);
  conPuntos(m.t, bicho(198, 5), granja[0], HOY - 50, 99);  // lo de otro de su especie no es suyo
  std::vector<RelRec> antes;
  for (int i = 0; i < m.t.h.n; i++)
    if (m.v[i].a == 25 || m.v[i].b == 25) antes.push_back(m.v[i]);
  CHECK_EQ((int)antes.size(), 100);

  granja.push_back(vieja);  // da igual que ya este en la granja
  relBaby(m.t, vieja, bebe, granja.data(), (int)granja.size(), HOY);
  CHECK_EQ((int)relPoints(m.t, bebe, vieja), 60);
  int mal = 0, bien = 0;
  for (int i = 0; i < 100; i++) {
    int suyo = relPoints(m.t, vieja, granja[i]), p = relPoints(m.t, bebe, granja[i]), inicio = relStart(bebe, granja[i]);
    bool poco = relFit(bebe, granja[i]) <= -2;
    CHECK_EQ(p, std::max(inicio, suyo - (poco ? 10 : 0)));
    (poco ? mal : bien)++;
    CHECK(!relFind(m.t, bebe, granja[i]) && !relPeaceDue(m.t, bebe, granja[i], 100000));  // ni dias juntos, ni las riñas
  }
  CHECK(mal > 0 && bien > 0);
  // lo de la vieja sigue igual, byte a byte
  for (const RelRec &r : antes) {
    bool esta = false;
    for (int i = 0; i < m.t.h.n; i++) esta |= !memcmp(&m.v[i], &r, sizeof(r));
    CHECK(esta);
  }
  // repetirlo no cambia nada
  int n = m.t.h.n;
  relBaby(m.t, vieja, bebe, granja.data(), (int)granja.size(), HOY);
  CHECK_EQ((int)m.t.h.n, n);
}

TEST(rel, lo_heredado_no_cambia_aunque_evolucionen_o_vuelva_la_vieja) {
  RelPet vieja = bicho(25), x, bebe;
  // un bebe que se lleva regular con x y, al evolucionar, mal: lo que heredo es lo que heredo
  for (int d = 1, hay = 0; d < 900 && !hay; d++)
    for (int e = 30; e < 400 && !hay; e++) {
      bebe = bicho(d, 1765000000u);
      x = bicho(e);
      RelPet luego = bebe;
      luego.dex = DEX_TBL[d].evolvesTo;
      hay = luego.dex && DEX_TBL[d].rarity != R_EVO && relFit(bebe, x) > -2 && relFit(luego, x) <= -2;
    }
  Mesa m;
  conPuntos(m.t, vieja, x, HOY - 1, 55);
  relBaby(m.t, vieja, bebe, &x, 1, HOY);
  CHECK_EQ((int)relPoints(m.t, bebe, x), 55);
  relEvolve(m.t, bebe, DEX_TBL[bebe.dex].evolvesTo);
  bebe.dex = DEX_TBL[bebe.dex].evolvesTo;
  CHECK_EQ((int)relPoints(m.t, bebe, x), 55);
  relEvolve(m.t, vieja, 26);
  vieja.dex = 26;
  CHECK_EQ((int)relPoints(m.t, bebe, x), 55);
  for (int i = 0; i < 9; i++) relScene(m.t, vieja, x, HOY + 1);  // la vieja sale de la granja y sigue con x
  CHECK(relPoints(m.t, vieja, x) > 55);
  CHECK_EQ((int)relPoints(m.t, bebe, x), 55);
  CHECK_EQ((int)relPoints(m.t, vieja, bebe), 60);
}

TEST(rel, el_bebe_de_la_misma_familia_que_la_vieja) {
  Mesa m;
  RelPet ivy = bicho(2, 5), x = bicho(60), bulba = bicho(1, 6), nieto = bicho(152);
  conPuntos(m.t, ivy, x, HOY - 1, 95);
  relBaby(m.t, ivy, bulba, &x, 1, HOY);
  relEvolve(m.t, bulba, 2);  // ahora hay dos iguales: entre ellos nada, pero de la vieja sigue viniendo lo demas
  bulba.dex = 2;
  CHECK_EQ((int)relPoints(m.t, bulba, x), 95);
  relEvolve(m.t, bulba, 3);
  bulba.dex = 3;
  CHECK_EQ((int)relPoints(m.t, bulba, x), 95);
  CHECK_EQ((int)relPoints(m.t, bulba, ivy), 60);
  // y al reves: la vieja pasa a ser de la especie de un amigo, y el bebe no lo pierde
  RelPet raichu = bicho(26, 7), pika = bicho(25, 8);
  conPuntos(m.t, pika, raichu, HOY - 1, 88);
  relBaby(m.t, pika, nieto, &raichu, 1, HOY);
  int tenia = relPoints(m.t, nieto, raichu);
  CHECK(tenia >= 78);
  relEvolve(m.t, pika, 26);
  CHECK_EQ((int)relPoints(m.t, nieto, raichu), tenia);
}

TEST(rel, el_bebe_no_hereda_de_quien_no_conoce_a_nadie) {
  Mesa m;
  RelPet vieja = bicho(25), bebe = bicho(152), otro = bicho(60);
  relBaby(m.t, vieja, bebe, &otro, 1, HOY);
  CHECK(!relFind(m.t, bebe, otro));
  CHECK_EQ((int)m.t.h.n, 1);
  relBaby(m.t, RelPet(), bebe, &otro, 1, HOY);  // sin compañero, nada
  CHECK_EQ((int)m.t.h.n, 1);
}

// ---------- B5: los tres de hoy ----------
static std::vector<RelPet> granjaDe(int n, int desde = 30) {
  std::vector<RelPet> g;
  for (int i = 0; i < n; i++) g.push_back(bicho(desde + i));
  return g;
}

static std::vector<int> trio(RelTable &t, uint16_t day, const std::vector<RelPet> &g, const RelPet &comp, bool (*fuera)(int16_t) = nullptr) {
  int out[3];
  int n = relTrio(t, day, g.data(), (int)g.size(), comp, fuera, out);
  std::vector<int> v;
  for (int i = 0; i < n; i++) v.push_back(g[out[i]].dex);
  return v;
}

static int16_t deVisita = 0;
static bool fuera(int16_t dex) { return dex == deVisita; }

TEST(rel, tres_distintos_sin_el_companero_ni_los_de_visita) {
  RelPet comp = bicho(40);  // tambien en la lista: no sale
  std::vector<RelPet> g = granjaDe(20);
  deVisita = 41;
  for (int d = 0; d < 300; d++) {
    Mesa m;
    std::vector<int> v = trio(m.t, HOY + d, g, comp, fuera);
    CHECK_EQ((int)v.size(), 3);
    CHECK_EQ((int)std::set<int>(v.begin(), v.end()).size(), 3);
    for (int x : v) CHECK(x != 40 && x != 41);
  }
}

TEST(rel, con_menos_de_tres_vienen_los_que_hay) {
  for (int n = 0; n <= 3; n++) {
    Mesa m;
    CHECK_EQ((int)trio(m.t, HOY, granjaDe(n), bicho(1)).size(), n);
  }
  Mesa m;
  std::vector<RelPet> g = granjaDe(3);
  deVisita = 31;
  CHECK_EQ((int)trio(m.t, HOY, g, bicho(30), fuera).size(), 1);  // uno es el compañero y otro esta de visita
  CHECK_EQ(trio(m.t, HOY, g, bicho(30), fuera)[0], 32);
}

TEST(rel, los_mismos_todo_el_dia_y_tras_reiniciar) {
  std::mt19937 rnd(3);
  for (int vuelta = 0; vuelta < 60; vuelta++) {
    Mesa m, antes, despues;
    RelPet comp = bicho(1);
    std::vector<RelPet> g = granjaDe(40);
    for (int i = 0; i < 25; i++) conPuntos(m.t, comp, g[i], HOY - 1 - rnd() % 9, rnd() % 101);
    std::copy(m.v.begin(), m.v.end(), antes.v.begin());  // la tabla de antes de elegir: si se apaga sin guardar
    antes.t.h = m.t.h;
    std::vector<int> v = trio(m.t, HOY, g, comp);
    for (int x : v)
      for (int i = 0; i < 9; i++) relScene(m.t, comp, bicho(x), HOY);  // cambian puntos, niveles y dias
    std::shuffle(g.begin(), g.end(), rnd);  // el orden de la lista no importa
    CHECK(trio(m.t, HOY, g, comp) == v);
    CHECK(trio(antes.t, HOY, g, comp) == v);
    std::vector<uint8_t> f(REL_FILE_MAX);
    size_t n = relSave(m.t, f.data(), f.size());
    CHECK_EQ((int)relLoad(despues.t, f.data(), n, nullptr, 0, nullptr, 0), (int)RELF_MAIN);
    CHECK(trio(despues.t, HOY, g, comp) == v);
  }
}

TEST(rel, si_uno_se_va_solo_cambia_ese) {
  Mesa m;
  RelPet comp = bicho(1);
  std::vector<RelPet> g = granjaDe(30);
  for (int i = 0; i < 12; i++) conPuntos(m.t, comp, g[i], HOY - 1 - i, 8 * i);
  std::vector<int> v = trio(m.t, HOY, g, comp);
  deVisita = (int16_t)v[1];
  std::vector<int> w = trio(m.t, HOY, g, comp, fuera);
  CHECK(w.size() == 3 && w[0] == v[0] && w[2] == v[2] && w[1] != v[1]);
  // el primero sale de compañero y el compañero vuelve a la granja
  RelPet nuevo = bicho(w[0]);
  g.push_back(comp);
  std::vector<int> z = trio(m.t, HOY, g, nuevo);
  CHECK(z.size() == 3 && z[1] == w[1] && z[2] == w[2] && z[0] != w[0]);
}

TEST(rel, un_amigo_un_conocido_y_una_cara_nueva) {
  for (int d = 0; d < 50; d++) {
    Mesa m;
    RelPet comp = bicho(1);
    std::vector<RelPet> g = granjaDe(40);
    for (int i = 0; i < 30; i++) conPuntos(m.t, comp, g[i], HOY - 1 - i % 5, i < 10 ? 10 : i < 20 ? 35 : 70);
    std::vector<int> v = trio(m.t, HOY + d, g, comp);
    CHECK_EQ((int)v.size(), 3);
    CHECK_EQ((int)relLevel(relPoints(m.t, comp, bicho(v[0]))), (int)RL_FRIEND);
    CHECK_EQ((int)relLevel(relPoints(m.t, comp, bicho(v[1]))), (int)RL_KNOWN);
    CHECK(!relFind(m.t, comp, bicho(v[2])));
  }
}

TEST(rel, los_amigos_vienen_por_turnos) {
  Mesa m;
  RelPet comp = bicho(1);
  std::vector<RelPet> g = granjaDe(60);
  for (int i = 0; i < 6; i++) conPuntos(m.t, comp, g[i], HOY - 1, 60);
  for (int i = 6; i < 60; i++) conPuntos(m.t, comp, g[i], HOY - 1, 30)->days = 1;
  for (int ronda = 0; ronda < 3; ronda++) {
    std::set<int> vistos;
    for (int d = 0; d < 6; d++) {
      uint16_t day = (uint16_t)(HOY + ronda * 6 + d);
      int x = trio(m.t, day, g, comp)[0];
      vistos.insert(x);
      relMeet(m.t, comp, bicho(x), day);
    }
    CHECK_EQ((int)vistos.size(), 6);  // los seis antes de que repita nadie
  }
}

TEST(rel, el_turno_de_los_amigos_sigue_con_el_bebe) {
  Mesa m;
  RelPet comp = bicho(1);
  std::vector<RelPet> g = granjaDe(6);
  for (RelPet &x : g) conPuntos(m.t, comp, x, HOY - 1, 90);
  std::set<int> vistos;
  for (int d = 0; d < 6; d++) {
    int x = trio(m.t, HOY + d, g, comp)[0];
    vistos.insert(x);
    relMeet(m.t, comp, bicho(x), HOY + d);
    RelPet bebe = bicho(400 + d);  // cada dia, otro compañero
    relBaby(m.t, comp, bebe, g.data(), (int)g.size(), HOY + d);
    comp = bebe;
  }
  CHECK_EQ((int)vistos.size(), 6);
}

TEST(rel, si_nace_con_los_tres_aqui_siguen_los_mismos_y_primero_el_amigo) {
  int cambia = 0;
  for (int d = 0; d < 200; d++) {
    Mesa m;
    RelPet comp = bicho(1), bebe = bicho(198, 1765000000u + (uint32_t)d);  // travieso: con unos cuantos se lleva mal
    std::vector<RelPet> g = granjaDe(40);
    for (int i = 0; i < 25; i++) conPuntos(m.t, comp, g[i], HOY - 1 - i % 5, 52 + i % 30)->days = 1;
    for (int i = 25; i < 40; i++) conPuntos(m.t, comp, g[i], HOY - 9, 10);
    std::vector<int> v = trio(m.t, HOY + d, g, comp);
    relBaby(m.t, comp, bebe, g.data(), (int)g.size(), HOY + d);
    std::vector<int> w = trio(m.t, HOY + d, g, bebe);
    auto amigo = [&](int dex) { return relPoints(m.t, bebe, bicho(dex)) >= 50; };
    bool toca = !amigo(v[0]) && amigo(v[1]);
    CHECK(w.size() == 3 && w[2] == v[2] && w[0] == v[toca] && w[1] == v[!toca]);
    cambia += toca;
  }
  CHECK(cambia > 5 && cambia < 100);
}

TEST(rel, el_que_vuelve_a_la_granja_viene_al_dia_siguiente) {
  Mesa m;
  RelPet a = bicho(1), b = bicho(4), c = bicho(7);
  std::vector<RelPet> g = granjaDe(50);
  for (int i = 0; i < 30; i++) conPuntos(m.t, a, g[i], HOY - 1 - i % 4, i < 10 ? 70 : 35);
  auto vuelve = [&](RelPet p, uint32_t seg) {
    p.home = HOY * 86400u + 25200u + seg;
    g.push_back(p);
  };
  relBaby(m.t, a, b, g.data(), (int)g.size(), HOY);  // dos bebes el mismo dia
  vuelve(a, 3600);
  relBaby(m.t, b, c, g.data(), (int)g.size(), HOY);
  vuelve(b, 3700);
  std::vector<int> v = trio(m.t, HOY, g, c);
  for (int x : v) CHECK(x != 1 && x != 4);  // hoy no: se acaban de ir
  v = trio(m.t, HOY + 1, g, c);
  CHECK_EQ(v[1], 1);  // primero el compañero de antes
  relMeet(m.t, c, a, HOY + 1);
  v = trio(m.t, HOY + 2, g, c);
  CHECK_EQ(v[1], 4);  // y luego el bebe
  relMeet(m.t, c, b, HOY + 2);
  v = trio(m.t, HOY + 3, g, c);
  CHECK(v[1] != 1 && v[1] != 4);
}

TEST(rel, a_quien_le_toca_salir) {
  CHECK_EQ(relSeat(0, 5), -1);
  static const int PESO[4][3] = { {}, { 100, 0, 0 }, { 62, 38, 0 }, { 50, 30, 20 } };
  for (int n = 1; n <= 3; n++) {
    int c[3] = {};
    std::mt19937 rnd(1);
    for (int i = 0; i < 40000; i++) {
      int s = relSeat(n, rnd());
      CHECK_RANGE(s, 0, n - 1);
      c[s]++;
    }
    for (int s = 0; s < 3; s++) CHECK_RANGE(c[s] / 400.0, PESO[n][s] - 1.5, PESO[n][s] + 1.5);
  }
}

// ---------- B6: como se juega ----------
// Los dias en que nace alguien, con las cuentas del plan: puntos al dia, huevos de 1, 3 y 7 dias, pociones y un huevo
// regalado cada dos dias; se abre el 93 % de los dias. -1 = no se abrio
static std::vector<int> nacimientos(uint32_t semilla, double puntos, bool mezcla, int dias) {
  static const int ESPERA[3] = { 1, 3, 7 }, PRECIO[3] = { 10, 50, 300 }, META[3] = { 1, 1, 2 };
  std::mt19937 rnd(semilla);
  auto u = [&] { return rnd() / 4294967296.0; };
  struct Huevo { int falta; bool pocion; };
  std::vector<Huevo> nido;
  std::vector<int> out;
  double pts = 0;
  int gratis = 0, meta = 0;
  for (int d = 0; d < dias; d++) {
    pts += puntos * 2 * u();
    gratis += u() < .5;
    for (Huevo &h : nido) { h.falta--; h.pocion = false; }
    if (u() > .93) { out.push_back(-1); continue; }
    int n = 0;
    for (;;) {
      for (size_t i = nido.size(); i-- > 0;)
        if (nido[i].falta <= 0) { nido.erase(nido.begin() + (long)i); n++; }
      while (nido.size() < 3) {
        int q = mezcla ? META[meta % 3] : 0, k = -1;
        if (mezcla && pts >= PRECIO[q]) { k = q; pts -= PRECIO[k]; meta++; }
        else if (gratis) { k = 0; gratis--; }
        else if (pts >= 10 && (!mezcla || u() < .35)) { k = 0; pts -= 10; }
        if (k < 0) break;
        nido.push_back({ ESPERA[k], false });
      }
      std::stable_sort(nido.begin(), nido.end(), [](const Huevo &a, const Huevo &b) { return a.falta < b.falta; });
      bool listo = false;
      for (Huevo &h : nido) {
        if (h.falta > 0 && !h.pocion && pts >= 20 && (!mezcla || nido.size() == 3)) { h.falta--; h.pocion = true; pts -= 20; }
        listo |= h.falta <= 0;
      }
      if (!listo) break;
    }
    out.push_back(n);
  }
  return out;
}

struct Parte { int miradas = 0, amigo = 0; double pct() const { return miradas ? 100.0 * amigo / miradas : 0; } };
struct Cuentas { Parte sem2, mes2, tarde; int dias = 0, cambios = 0, lleno = 0; };
struct Uso { const char *que; double puntos; bool mezcla; };
static const Uso USOS[] = { { "compañero nuevo casi cada dia", 33, false }, { "huevos variados", 24, true } };

// 95 en la granja. Cada dia abierto: nacen los que tocan (el bebe pasa a compañero), los tres de hoy y tres miradas.
// Con `antes`, los tres ya habian venido cuando se tocan los huevos
static void jugar(uint32_t semilla, const Uso &u, bool hereda, bool antes, int hasta, int dias, Cuentas &c) {
  std::mt19937 rnd(semilla * 77 + 5);
  std::vector<int> sp = especies(hasta);
  std::shuffle(sp.begin(), sp.end(), rnd);
  Mesa m;
  uint32_t nac = 1700000000u;
  auto sale = [&] { RelPet p = bicho(sp.back(), nac += 1 + rnd() % 90000); sp.pop_back(); return p; };
  std::vector<RelPet> g;
  for (int i = 0; i < 95; i++) g.push_back(sale());
  RelPet comp = sale();
  std::vector<int> nacen = nacimientos(semilla, u.puntos, u.mezcla, dias);
  for (int d = 0; d < dias; d++) {
    if (nacen[d] < 0) continue;
    uint16_t day = (uint16_t)(HOY + d);
    int out[3];
    if (antes) relTrio(m.t, day, g.data(), (int)g.size(), comp, nullptr, out);
    for (int i = 0; i < nacen[d] && !sp.empty(); i++) {
      RelPet bebe = sale();
      if (hereda) relBaby(m.t, comp, bebe, g.data(), (int)g.size(), day);
      comp.home = day * 86400u + 25200u + 3600u + (uint32_t)i * 60u;
      g.push_back(comp);
      comp = bebe;
    }
    c.dias++;
    c.cambios += nacen[d] > 0;
    for (int mirada = 0; mirada < 3; mirada++) {
      int n = relTrio(m.t, day, g.data(), (int)g.size(), comp, nullptr, out);
      CHECK_EQ(n, 3);
      const RelPet &x = g[out[relSeat(n, rnd())]];
      bool amigo = relPoints(m.t, comp, x) >= 50;
      for (Parte *p : { d >= 7 && d < 14 ? &c.sem2 : nullptr, d >= 30 && d < 60 ? &c.mes2 : nullptr, d >= 90 ? &c.tarde : nullptr })
        if (p) { p->miradas++; p->amigo += amigo; }
      for (int i = 0; i < 3; i++) relTogether(m.t, comp, x, day);
      for (int i = 0; i < 2; i++) {
        uint32_t ms = (uint32_t)(mirada * 1000000 + i * 60000);
        if (rnd() % 100 < 10 && relQuarrel(m.t, comp, x, day, 600, ms)) {
          CHECK(relPeaceDue(m.t, comp, x, ms + REL_PEACE_MS));
          relPeace(m.t, comp, x, day, false);
        } else relScene(m.t, comp, x, day);
      }
    }
  }
  c.lleno += m.t.h.n == REL_MAX;
}

TEST(rel, jugando_como_en_casa_el_de_al_lado_es_un_amigo) {
  for (const Uso &u : USOS) {
    Cuentas con, sin, otro;
    for (uint32_t s = 1; s <= 100; s++) {  // con 500: 78.0 y 78.4 %, 79.0 y 78.8 %; si vienen antes, 76.0 y 75.6 %, 78.2 y 78.0 %
      if (s <= 50) jugar(s, u, true, false, 493, 60, con);
      if (s <= 10) jugar(s, u, false, false, 493, 60, sin);
      jugar(s, u, true, true, 493, 60, otro);
    }
    printf("    %s (%.0f %% de los dias): semana 2 %.1f %%, mes 2 %.1f %% | sin heredar %.1f %%, %.1f %% | si vienen antes de nacer %.1f %%, %.1f %%\n",
           u.que, 100.0 * con.cambios / con.dias, con.sem2.pct(), con.mes2.pct(), sin.sem2.pct(), sin.mes2.pct(), otro.sem2.pct(), otro.mes2.pct());
    CHECK(con.sem2.pct() >= 75 && con.mes2.pct() >= 75);
    CHECK(sin.sem2.pct() < 5 && sin.mes2.pct() < 5);
    CHECK(otro.sem2.pct() >= 75 && otro.mes2.pct() >= 75);
  }
}

// y a los seis meses, igual y con sitio en la tabla
TEST(rel, a_los_seis_meses_sigue_habiendo_amigos) {
  Cuentas c;
  for (uint32_t s = 1; s <= 2; s++) jugar(s, USOS[0], true, false, DEX_COUNT, 170, c);
  printf("    desde el dia 90 %.1f %%, tablas llenas %d de 2\n", c.tarde.pct(), c.lleno);
  CHECK_EQ(c.lleno, 0);
  CHECK(c.tarde.pct() >= 75);
}

// ---------- B7: la tabla y el fichero ----------
TEST(rel, cada_pareja_una_vez_y_nunca_consigo_mismo) {
  Mesa m;
  RelPet a = bicho(25), b = bicho(7);
  CHECK(relMeet(m.t, a, b, HOY) == relMeet(m.t, b, a, HOY));
  CHECK_EQ((int)m.t.h.n, 1);
  CHECK(m.v[0].a == 7 && m.v[0].b == 25);
  CHECK(!relMeet(m.t, a, bicho(25, 99), HOY));
  CHECK(!relMeet(m.t, a, RelPet(), HOY));
  RelPet invitado = bicho(7);  // hasta con la misma especie que uno de casa
  invitado.guest = true;
  CHECK(!relMeet(m.t, a, invitado, HOY) && !relFind(m.t, a, invitado));
  relScene(m.t, a, invitado, HOY);
  relTogether(m.t, a, invitado, HOY);
  relBaby(m.t, a, invitado, &b, 1, HOY);
  CHECK(!relQuarrel(m.t, a, invitado, HOY, 600, 0));
  CHECK_EQ((int)m.t.h.n, 1);
  CHECK_EQ((int)m.v[0].pts, (int)relStart(a, b));
  RelTable vacia;  // sin memoria (ps_malloc fallo): nada, pero sin caerse
  CHECK(!relMeet(vacia, a, b, HOY) && !relFind(vacia, a, b));
  relBaby(vacia, a, bicho(9), &b, 1, HOY);
  relEvolve(vacia, a, 26);
  int out[3];
  CHECK_EQ(relTrio(vacia, HOY, &b, 1, a, nullptr, out), 1);
  CHECK_EQ((int)relLoad(vacia, nullptr, 0, nullptr, 0, nullptr, 0), (int)RELF_NONE);
}

TEST(rel, al_evolucionar_conserva_lo_suyo) {
  Mesa m;
  RelPet pika = bicho(25), x = bicho(10), y = bicho(400), entre = pika;
  entre.dex = 26;
  conPuntos(m.t, pika, x, HOY, 66)->days = 12;
  relScene(m.t, pika, y, HOY, 0);
  CHECK(relQuarrel(m.t, pika, x, HOY, 600, 0));
  CHECK_EQ((int)relBegan(*relFind(m.t, pika, x)), 25);
  conPuntos(m.t, bicho(26, 5), x, HOY - 90, 90);     // de un Raichu que ya no esta
  conPuntos(m.t, bicho(26, 5), pika, HOY - 90, 90);
  conPuntos(m.t, bicho(25, 3), y, HOY, 44);          // y otro Pikachu, que no evoluciona
  relEvolve(m.t, pika, 26);
  CHECK_EQ((int)m.t.h.n, 4);  // las dos suyas y las de los otros dos; ninguna de un Raichu con otro
  CHECK_EQ((int)relPoints(m.t, bicho(25, 3), y), 44);
  for (int i = 0; i < m.t.h.n; i++) CHECK(m.v[i].a < m.v[i].b);
  CHECK_EQ((int)relPoints(m.t, bicho(26, 5), x), 90);
  const RelRec *r = relFind(m.t, entre, x);
  CHECK(r && r->pts == 64 && r->days == 12 && (r->flags & RF_PENDING));
  CHECK_EQ((int)relBegan(*r), 26);
  CHECK(relFind(m.t, entre, y) && !relFind(m.t, pika, x));
  // sin nacimiento apuntado todos parecen el mismo: que su evolucion no pase por una amistad
  RelPet viejo, otro;
  viejo.dex = 172;
  otro.dex = 25;
  Mesa k;
  relBaby(k.t, viejo, y, nullptr, 0, HOY);
  relEvolve(k.t, viejo, 25);
  CHECK(!relFind(k.t, viejo, otro));
  // el orden dentro de la pareja puede cambiar: 133 < 400 < 700
  RelPet eevee = bicho(133), syl = eevee;
  syl.dex = 700;
  conPuntos(m.t, eevee, y, HOY, 40);
  relScene(m.t, eevee, y, HOY);
  CHECK(relQuarrel(m.t, y, eevee, HOY, 600, 0));
  relEvolve(m.t, eevee, 700);
  r = relFind(m.t, syl, y);
  CHECK(r && r->a == 400 && r->b == 700);
  if (r) CHECK_EQ((int)relBegan(*r), 400);
}

TEST(rel, otro_de_la_misma_especie_empieza_de_cero) {
  Mesa m;
  RelPet a = bicho(25), b = bicho(7), otro = bicho(7, 1234567890u);
  conPuntos(m.t, a, b, HOY - 1, 88)->flags = RF_PENDING;
  CHECK(!relFind(m.t, a, otro));
  CHECK_EQ((int)relPoints(m.t, a, otro), (int)relStart(a, otro));
  RelRec *r = relMeet(m.t, a, otro, HOY);
  CHECK(r && r->pts == relStart(a, otro) && !r->flags && r->days == 1);
  CHECK_EQ((int)relPoints(m.t, a, b), 88);  // y el primero no pierde lo suyo: puede haber uno de compañero y otro en la granja
}

TEST(rel, lleno_sale_el_que_hace_mas_que_no_se_ve) {
  Mesa m;
  // 2000 parejas: los dias, de atras adelante; una de cada cuatro, amigos
  for (int i = 0; i < REL_MAX; i++) conPuntos(m.t, bicho(1 + i / 500), bicho(100 + i % 500), HOY - 1 - i, i % 4 ? 10 + i % 40 : 50 + i % 50);
  CHECK_EQ((int)m.t.h.n, REL_MAX);
  int amigos = 0, vieja = -1;
  for (int i = 0; i < REL_MAX; i++) {
    amigos += m.v[i].pts >= 50;
    if (m.v[i].pts < 50 && (vieja < 0 || m.v[i].day < m.v[vieja].day)) vieja = i;
  }
  RelRec fuera = m.v[vieja];
  CHECK(relMeet(m.t, bicho(20), bicho(21), HOY) != nullptr);
  CHECK_EQ((int)m.t.h.n, REL_MAX);
  for (int i = 0; i < REL_MAX; i++) CHECK(!(m.v[i].a == fuera.a && m.v[i].b == fuera.b));
  // 1499 mas: salen todas las demas, ni un amigo
  for (int i = 0; i < 1499; i++) conPuntos(m.t, bicho(30 + i / 400), bicho(500 + i % 400), HOY, 60);
  int quedan = 0;
  for (int i = 0; i < REL_MAX; i++) quedan += m.v[i].pts >= 50 && m.v[i].a < 5;
  CHECK_EQ(quedan, amigos);
  // y con todo amigos (la 20-21 sale y entra esta), no cabe nadie mas
  CHECK(conPuntos(m.t, bicho(40), bicho(41), HOY, 60) != nullptr);
  CHECK(!relMeet(m.t, bicho(50), bicho(51), HOY));
  relScene(m.t, bicho(50), bicho(51), HOY);  // sin caerse
  CHECK_EQ((int)relPoints(m.t, bicho(50), bicho(51)), (int)relStart(bicho(50), bicho(51)));
}

TEST(rel, el_amigo_por_familia_no_depende_de_una_ficha_que_puede_salir) {
  Mesa m;
  RelPet vieja = bicho(60), x = bicho(26), pichu = bicho(172), nieto = bicho(152);
  conPuntos(m.t, vieja, x, HOY - 90, 12);
  relBaby(m.t, vieja, pichu, &x, 1, HOY);  // de la familia de x: 50, aunque la vieja tuviera 12
  relBaby(m.t, pichu, nieto, &x, 1, HOY);
  int tenia = relPoints(m.t, nieto, x);
  CHECK(tenia >= 40 && relPoints(m.t, pichu, x) == 50);
  const RelRec *r = relFind(m.t, pichu, x);
  CHECK(r && r->day == HOY - 90);  // y el turno sigue por donde iba
  for (int i = 0; i < REL_MAX + 100; i++) conPuntos(m.t, bicho(200 + i / 500), bicho(300 + i % 500), HOY, 10);
  CHECK(!relFind(m.t, vieja, x));
  CHECK_EQ((int)relPoints(m.t, nieto, x), tenia);
  Mesa k;  // y sin x en la lista, lo mismo mientras siga la de la vieja
  conPuntos(k.t, vieja, x, HOY - 90, 12);
  relBaby(k.t, vieja, pichu, nullptr, 0, HOY);
  relBaby(k.t, pichu, nieto, nullptr, 0, HOY);
  CHECK(relPoints(k.t, nieto, x) == tenia && relPoints(k.t, x, nieto) == tenia);
}

TEST(rel, con_la_tabla_llena_nace_rine_y_hace_las_paces) {
  Mesa m;
  RelPet vieja = bicho(700), bebe = bicho(701), x = bicho(50), y = bicho(51);
  conPuntos(m.t, vieja, x, HOY - 50, 12);  // lo mas antiguo, pero es de la vieja
  conPuntos(m.t, vieja, y, HOY - 50, 70);
  for (int i = 0; i < REL_MAX - 2; i++) conPuntos(m.t, bicho(1 + i / 500), bicho(100 + i % 500), HOY - 1, i ? 75 : 10);
  relBaby(m.t, vieja, bebe, &x, 1, HOY);
  CHECK(relFind(m.t, vieja, bebe) && relFind(m.t, vieja, x));
  relMeet(m.t, bicho(800), bicho(801), HOY)->pts = 60;  // sale la de x: ya no queda mas que amigos
  CHECK(!relFind(m.t, vieja, x));
  relScene(m.t, vieja, y, HOY, 0);
  CHECK(relQuarrel(m.t, vieja, y, HOY, 600, 0));
  relPeace(m.t, vieja, y, HOY, false);
  CHECK(!relPeaceDue(m.t, vieja, y, 100000));
  CHECK_RANGE((int)relPoints(m.t, vieja, y), 70, 75);
  CHECK_EQ((int)m.t.h.n, REL_MAX);
}

TEST(rel, llena_de_amigos_no_sale_ninguno_ni_los_heredados) {
  Mesa m;
  RelPet vieja = bicho(700), bebe = bicho(701), x = bicho(50);
  for (int i = 0; i < REL_MAX - 3; i++) conPuntos(m.t, bicho(1 + i / 500), bicho(100 + i % 500), HOY - 1, 75);
  conPuntos(m.t, vieja, x, HOY - 10, 90);
  relBaby(m.t, vieja, bebe, &x, 1, HOY);
  for (int i = 0; i < 20; i++) relMeet(m.t, bicho(800 + i), bicho(900 + i), HOY);  // llegan mas
  CHECK_EQ((int)relPoints(m.t, bebe, x), 90);
  CHECK_EQ((int)relPoints(m.t, vieja, x), 90);
  CHECK_EQ((int)relPoints(m.t, vieja, bebe), 60);
  int amigos = 0;
  for (int i = 0; i < REL_MAX - 3; i++) amigos += relPoints(m.t, bicho(1 + i / 500), bicho(100 + i % 500)) == 75;
  CHECK_EQ(amigos, REL_MAX - 3);
}

// Meses de juego al lado de una copia de todo, sin limite de sitio: al nacer un bebe se le apunta cada amigo de la
// vieja. La tabla tiene que decir siempre lo mismo. Con `ocupadas` fichas de otros se llena: ahi, al menos los amigos
static void comparar(uint32_t semilla, int dias, int ocupadas) {
  std::mt19937 rnd(semilla);
  std::vector<int> huevos, sp = especies();
  for (int d : sp)
    if (DEX_TBL[d].rarity != R_EVO) huevos.push_back(d);
  std::shuffle(huevos.begin(), huevos.end(), rnd);
  std::shuffle(sp.begin(), sp.end(), rnd);
  Mesa m;
  for (int i = 0; i < ocupadas; i++) conPuntos(m.t, bicho(1 + i / 500, 5), bicho(100 + i % 500, 6), HOY - 1, 50 + i % 50);
  std::vector<RelPet> todos;  // el indice es su numero para la copia
  std::set<int> usadas;
  std::map<std::pair<int, int>, int> copia;
  uint32_t nac = 1700000000u;
  auto llega = [&](int dex) { todos.push_back(bicho(dex, nac += 1 + rnd() % 90000)); usadas.insert(dex); };
  auto clave = [](int a, int b) { return std::make_pair(std::min(a, b), std::max(a, b)); };
  int mal = 0, amigos = 0;
  auto mira = [&](int a, int b) {
    if (a == b || todos[a].dex == todos[b].dex) return;
    auto c = copia.find(clave(a, b));
    bool amigo = c != copia.end() && c->second >= 50;
    amigos += amigo;
    if (ocupadas && !amigo) return;
    mal += relPoints(m.t, todos[a], todos[b]) != (c != copia.end() ? c->second : relStart(todos[a], todos[b]));
  };
  for (int i = 0; i < 60; i++) llega(sp[(size_t)i]);
  int comp = 0;
  for (int d = 0; d < dias; d++) {
    uint16_t day = (uint16_t)(HOY + d);
    for (int k = (int)(rnd() % 3); k > 0; k--) {  // nacen
      while (!huevos.empty() && usadas.count(huevos.back())) huevos.pop_back();
      if (huevos.empty()) break;
      llega(huevos.back());
      int bebe = (int)todos.size() - 1;
      relBaby(m.t, todos[(size_t)comp], todos.back(), todos.data(), bebe, day);
      if (!relFind(m.t, todos[(size_t)comp], todos.back())) { CHECK(ocupadas > 0); continue; }  // no cabia
      for (int i = 0; i < bebe; i++) {
        auto c = copia.find(clave(comp, i));
        if (c == copia.end()) continue;
        const RelPet &x = todos[(size_t)i];
        int inicio = relStart(todos.back(), x);
        if (ocupadas && c->second < 50 && inicio == 50) continue;  // la de la vieja pudo salir antes: no se sabe
        copia[clave(bebe, i)] = std::max(inicio, c->second - (relFit(todos.back(), x) <= -2 ? 10 : 0));
      }
      copia[clave(bebe, comp)] = 60;
      comp = bebe;
    }
    if (rnd() % 6 == 0) comp = (int)(todos.size() - 1 - rnd() % std::min<size_t>(todos.size(), 20));  // sale otro de la granja
    if (rnd() % 3 == 0) {
      RelPet &p = todos[(size_t)comp];
      int a = DEX_TBL[p.dex].evolvesTo;
      if (a && !usadas.count(a)) {
        relEvolve(m.t, p, (int16_t)a);
        p.dex = (int16_t)a;
        usadas.insert(a);
      }
    }
    for (int k = 0; k < 3; k++) {  // y tres ratos con alguien
      int x = (int)(rnd() % todos.size());
      mira(comp, x);
      const RelPet &a = todos[(size_t)comp], &b = todos[(size_t)x];
      for (int i = 0; i < 3; i++) relTogether(m.t, a, b, day);
      relScene(m.t, a, b, day);
      if (rnd() % 4 == 0 && relQuarrel(m.t, a, b, day, 600, 0) && rnd() % 2) relPeace(m.t, a, b, day, false);
      if (relFind(m.t, a, b)) copia[clave(comp, x)] = relPoints(m.t, a, b);
    }
    for (int k = 0; k < 60; k++) mira((int)(rnd() % todos.size()), (int)(rnd() % todos.size()));
  }
  for (int a = 0; a < (int)todos.size(); a++)
    for (int b = a + 1; b < (int)todos.size(); b++) mira(a, b);
  CHECK_EQ(mal, 0);
  CHECK(amigos > 1000);
  if (!ocupadas) CHECK(m.t.h.n < REL_MAX);  // y cabe de sobra
}

TEST(rel, heredar_es_como_copiarlo_todo_sin_perder_nada) {
  for (uint32_t s = 1; s <= 3; s++) comparar(s, 170, 0);
  comparar(4, 170, 1500);  // sin sitio para todos
}

static std::vector<uint8_t> fichero(const RelTable &t) {
  std::vector<uint8_t> f(REL_FILE_MAX);
  f.resize(relSave(t, f.data(), f.size()));
  return f;
}

static RelFile carga(RelTable &t, const std::vector<uint8_t> &bin, const std::vector<uint8_t> &bak, const std::vector<uint8_t> &tmp) {
  return relLoad(t, bin.data(), bin.size(), bak.data(), bak.size(), tmp.data(), tmp.size());
}

// el mismo fichero con un campo de la cabecera cambiado, mas largo y con el crc bien puesto
static uint32_t crcDe(const uint8_t *p, size_t n) {
  uint32_t c = ~0u;
  while (n--) {
    c ^= *p++;
    for (int i = 0; i < 8; i++) c = (c >> 1) ^ (c & 1 ? 0xEDB88320u : 0);
  }
  return ~c;
}
static std::vector<uint8_t> con(std::vector<uint8_t> f, size_t campo, uint16_t valor, int mas = 0) {
  memcpy(&f[campo], &valor, 2);
  f.resize(f.size() + (size_t)mas, 7);
  uint32_t c = crcDe(&f[8], f.size() - 8);
  memcpy(&f[4], &c, 4);
  return f;
}

TEST(rel, guarda_y_carga_igual) {
  CHECK_EQ((int)sizeof(RelRec), 16);
  CHECK_EQ((int)crcDe((const uint8_t *)"123456789", 9), (int)0xCBF43926);
  for (int n : { 0, 1, 37, REL_MAX }) {
    Mesa m, k;
    for (int i = 0; i < n; i++) conPuntos(m.t, bicho(1 + i / 500), bicho(100 + i % 500), HOY + i % 9, i % 101);
    std::vector<uint8_t> f = fichero(m.t);
    CHECK_EQ(f.size(), sizeof(RelHead) + (size_t)n * 16);
    uint32_t c;
    memcpy(&c, &f[4], 4);
    CHECK_EQ(c, crcDe(&f[8], f.size() - 8));
    CHECK_EQ((int)carga(k.t, f, {}, {}), (int)RELF_MAIN);
    CHECK(!k.t.locked && !k.t.dirty);
    CHECK_EQ((int)k.t.h.n, n);
    CHECK(!memcmp(k.v.data(), m.v.data(), (size_t)n * 16));
    CHECK(fichero(k.t) == f);
    std::vector<uint8_t> corto(f.size() - 1);
    CHECK_EQ(relSave(m.t, corto.data(), corto.size()), (size_t)0);  // no cabe: nada
  }
}

TEST(rel, fichero_cortado_o_roto) {
  Mesa m, otra, k;
  for (int i = 0; i < 20; i++) conPuntos(m.t, bicho(1), bicho(100 + i), HOY, 40 + i);
  conPuntos(otra.t, bicho(2), bicho(3), HOY, 77);
  std::vector<uint8_t> f = fichero(m.t), bak = fichero(otra.t);
  for (size_t n = 0; n < f.size(); n++) {  // cortado por cualquier sitio
    std::vector<uint8_t> c(f.begin(), f.begin() + (long)n);
    CHECK_EQ((int)carga(k.t, c, {}, {}), (int)RELF_NONE);
    CHECK(k.t.h.n == 0 && !k.t.locked);
    CHECK_EQ((int)carga(k.t, c, bak, {}), (int)RELF_BAK);
    CHECK_EQ((int)relPoints(k.t, bicho(2), bicho(3)), 77);
  }
  for (size_t i = 0; i < f.size() * 8; i++) {  // un bit cambiado, cualquiera
    std::vector<uint8_t> c = f;
    c[i / 8] ^= (uint8_t)(1 << (i % 8));
    CHECK_EQ((int)carga(k.t, c, bak, {}), (int)RELF_BAK);
    CHECK(!k.t.locked);
  }
  std::vector<uint8_t> c = f;
  c.push_back(0);  // y con algo de mas
  CHECK_EQ((int)carga(k.t, c, {}, {}), (int)RELF_NONE);
  for (int n : { 0, 19, 21, REL_MAX, REL_MAX + 1, 65535 })  // o diciendo que trae otra cantidad, aun con el crc bien
    CHECK_EQ((int)carga(k.t, con(f, offsetof(RelHead, n), (uint16_t)n), {}, {}), (int)RELF_NONE);
}

TEST(rel, si_solo_queda_el_temporal_vale) {
  Mesa nueva, vieja, k;
  conPuntos(nueva.t, bicho(1), bicho(9), HOY, 81);
  conPuntos(vieja.t, bicho(1), bicho(9), HOY - 1, 73);
  std::vector<uint8_t> f = fichero(nueva.t), v = fichero(vieja.t), medio(f.begin(), f.begin() + 30);
  CHECK_EQ((int)carga(k.t, {}, {}, f), (int)RELF_TMP);
  CHECK_EQ((int)relPoints(k.t, bicho(1), bicho(9)), 81);
  CHECK_EQ((int)carga(k.t, {}, v, f), (int)RELF_TMP);  // un corte entre los dos rename: el temporal es mas nuevo
  CHECK_EQ((int)relPoints(k.t, bicho(1), bicho(9)), 81);
  CHECK_EQ((int)carga(k.t, v, {}, medio), (int)RELF_MAIN);  // un corte escribiendo el temporal
  CHECK_EQ((int)carga(k.t, {}, v, medio), (int)RELF_BAK);
  CHECK_EQ((int)carga(k.t, {}, {}, medio), (int)RELF_NONE);
  CHECK_EQ((int)k.t.h.n, 0);
}

// la SD, con un corte tras `pasos` operaciones; escribir a medias cuenta como una
struct Tarjeta {
  std::vector<uint8_t> bin, bak, tmp;
  int pasos = 1000;
  bool sigue() { return pasos-- > 0; }
  void mueve(std::vector<uint8_t> &de, std::vector<uint8_t> &a) {
    if (!sigue()) return;
    a = de;
    de.clear();
  }
  void arranca(RelTable &t) {  // como dice rel.h
    RelFile f = carga(t, bin, bak, tmp);
    if (t.locked || f == RELF_NONE || f == RELF_MAIN) return;
    if (!bin.empty() && sigue()) bin.clear();
    if (f == RELF_TMP) mueve(tmp, bin);
  }
  void guarda(const RelTable &t) {
    std::vector<uint8_t> f = fichero(t);
    if (sigue()) tmp.assign(f.begin(), f.begin() + (long)f.size() / 2);
    if (sigue()) tmp = f;
    if (!bin.empty()) {
      if (sigue()) bak.clear();
      mueve(bin, bak);
    }
    mueve(tmp, bin);
  }
};

TEST(rel, un_corte_en_cualquier_momento_no_pierde_la_tabla) {
  RelPet a = bicho(1), b = bicho(9);
  for (int roto = 0; roto < 2; roto++)       // con /rel.bin sano, o roto y solo el .bak
    for (int c1 = 0; c1 < 9; c1++)           // un corte al guardar ...
      for (int c2 = 0; c2 < 9; c2++) {       // ... y otro en el arranque y el guardado siguientes
        Tarjeta sd;
        Mesa m;
        for (int p = 50; p < 53; p++) { conPuntos(m.t, a, b, HOY, p); sd.guarda(m.t); }
        int antes = roto ? 51 : 52;
        if (roto) sd.bin[20] ^= 1;
        for (int corte : { c1, c2 }) {
          Mesa k;
          sd.pasos = corte;
          sd.arranca(k.t);
          int p = relPoints(k.t, a, b);
          CHECK_RANGE(p, antes, antes + 1);  // lo de antes del corte, o ya lo nuevo
          antes = p;
          conPuntos(k.t, a, b, HOY, p + 1);
          if (sd.pasos > 0) sd.guarda(k.t);
        }
        Mesa fin;
        sd.pasos = 1000;
        sd.arranca(fin.t);
        CHECK_RANGE((int)relPoints(fin.t, a, b), antes, antes + 1);
      }
}

TEST(rel, sin_memoria_no_se_pisa_el_fichero) {
  Mesa m, k;
  for (int i = 0; i < 300; i++) conPuntos(m.t, bicho(1 + i / 100), bicho(100 + i % 100), HOY, 60);
  std::vector<uint8_t> f = fichero(m.t), buf(REL_FILE_MAX);
  RelTable t;  // ps_malloc fallo
  CHECK_EQ(relSave(t, buf.data(), buf.size()), (size_t)0);
  carga(t, f, f, {});
  CHECK(t.locked);
  RelPet a = bicho(1), b = bicho(100);
  int out[3];
  relTrio(t, HOY + 1, &b, 1, a, nullptr, out);
  relScene(t, a, b, HOY + 1);
  CHECK_EQ(relSave(t, buf.data(), buf.size()), (size_t)0);
}

TEST(rel, de_un_firmware_mas_nuevo_no_se_pisa) {
  Mesa m, k;
  conPuntos(m.t, bicho(1), bicho(9), HOY, 81);
  std::vector<uint8_t> f = fichero(m.t), nuevo = con(f, offsetof(RelHead, ver), REL_VER + 1, 40), buf(REL_FILE_MAX);
  CHECK_EQ((int)carga(k.t, nuevo, {}, {}), (int)RELF_NONE);
  CHECK(k.t.locked);
  relMeet(k.t, bicho(1), bicho(2), HOY);  // se juega igual, sin guardar
  CHECK_EQ(relSave(k.t, buf.data(), buf.size()), (size_t)0);
  CHECK_EQ((int)carga(k.t, nuevo, f, {}), (int)RELF_BAK);  // con lo de antes, pero sin escribir
  CHECK(k.t.locked && relPoints(k.t, bicho(1), bicho(9)) == 81);
  CHECK_EQ((int)carga(k.t, {}, f, nuevo), (int)RELF_BAK);
  CHECK(k.t.locked);
  CHECK_EQ((int)carga(k.t, f, nuevo, {}), (int)RELF_MAIN);  // el bueno es de los nuestros
  CHECK(!k.t.locked);
}

// ---------- B8: riñas ----------
TEST(rel, rinen_una_vez_por_pareja_y_dos_al_dia) {
  Mesa m;
  RelPet c = bicho(1), x[5] = { bicho(30), bicho(50), bicho(70), bicho(90), bicho(110) };
  for (int d = 0; d < 3; d++) {
    uint16_t day = (uint16_t)(HOY + d);
    for (RelPet &p : x) relMeet(m.t, c, p, day);
    relScene(m.t, c, x[0], day);
    CHECK(relQuarrel(m.t, c, x[0], day, 600, 0));
    CHECK(!relCanQuarrel(m.t, c, x[0], day, 600));  // aun sin hacer las paces
    relPeace(m.t, c, x[0], day, false);
    CHECK(!relQuarrel(m.t, c, x[0], day, 900, 0));
    CHECK(relQuarrel(m.t, x[1], c, day, 900, 0));
    relPeace(m.t, c, x[1], day, false);
    for (RelPet &p : x) CHECK(!relQuarrel(m.t, c, p, day, 1000, 0));
    // y tras reiniciar, tampoco
    std::vector<uint8_t> f = fichero(m.t);
    Mesa k;
    carga(k.t, f, {}, {});
    for (RelPet &p : x) CHECK(!relQuarrel(k.t, c, p, day, 1000, 0));
  }
}

TEST(rel, ni_la_primera_escena_ni_antes_de_dormir) {
  Mesa m;
  RelPet a = bicho(1), b = bicho(30);
  CHECK(!relCanQuarrel(m.t, a, b, HOY, 600));  // ni se conocen
  trio(m.t, HOY, { b }, a);
  relMeet(m.t, a, b, HOY);
  CHECK(!relCanQuarrel(m.t, a, b, HOY, 600));  // la primera del dia
  relScene(m.t, a, b, HOY);
  CHECK(relCanQuarrel(m.t, a, b, HOY, 600));
  for (int min = 0; min < 1440; min++) CHECK_EQ(relCanQuarrel(m.t, a, b, HOY, min), min >= 7 * 60 && min < 22 * 60);  // se duermen a las 23
  trio(m.t, HOY + 1, { b }, a);
  relMeet(m.t, a, b, HOY + 1);
  CHECK(!relCanQuarrel(m.t, a, b, HOY + 1, 600));  // otro dia: otra primera
}

TEST(rel, la_rina_resta_dos_sin_bajar_de_nivel) {
  for (int p = 0; p <= 100; p++) {
    Mesa m;
    RelPet a = bicho(1), b = bicho(30);
    conPuntos(m.t, a, b, HOY, p);
    relScene(m.t, a, b, HOY, 0);
    CHECK(relQuarrel(m.t, a, b, HOY, 600, 0));
    int q = relPoints(m.t, a, b), suelo = p < 25 ? 0 : p < 50 ? 25 : p < 80 ? 50 : 80;
    CHECK_EQ(q, std::max(suelo, p - 2));
  }
  // el tope del dia tambien cuenta con ella: riñendo y haciendo las paces no se sube mas
  Mesa m;
  RelPet a, b;
  pareja(0, a, b);
  for (int i = 0; i < 9; i++) relScene(m.t, a, b, HOY);
  CHECK_EQ((int)relPoints(m.t, a, b), 20);
  CHECK(relQuarrel(m.t, a, b, HOY, 600, 0));
  CHECK_EQ((int)relPoints(m.t, a, b), 18);
  relPeace(m.t, a, b, HOY, true);
  CHECK_EQ((int)relPoints(m.t, a, b), 20);  // y queda como estaba, no peor
}

TEST(rel, las_paces_antes_de_un_minuto_o_lo_primero_al_verse) {
  static const uint32_t MS[] = { 0, 5000, 0xFFFFFF00u };  // tambien cuando millis() da la vuelta
  for (uint32_t ms : MS) {
    Mesa m;
    RelPet a, b;
    pareja(0, a, b);
    relScene(m.t, a, b, HOY, 0);
    CHECK(!relPeaceDue(m.t, a, b, ms));
    CHECK(relQuarrel(m.t, b, a, HOY, 600, ms));
    CHECK_EQ((int)relBegan(*relFind(m.t, a, b)), (int)b.dex);
    CHECK(!relPeaceDue(m.t, a, b, ms) && !relPeaceDue(m.t, a, b, ms + 1000));
    uint32_t t = 0;
    while (t < 100000 && !relPeaceDue(m.t, a, b, ms + t)) t += 100;
    CHECK(t <= 46000);  // y lo que tarda en acabar la escena de antes: 14 s
    // se apaga a medias: al volver, lo primero
    std::vector<uint8_t> f = fichero(m.t);
    Mesa k;
    carga(k.t, f, {}, {});
    CHECK(relPeaceDue(k.t, a, b, 10));
    CHECK(!relCanQuarrel(k.t, a, b, HOY + 1, 600));
    relPeace(k.t, a, b, HOY + 1, false);
    CHECK_EQ((int)relPoints(k.t, a, b), 10 + 4);  // de un dia para otro, +4
    CHECK(!relPeaceDue(k.t, a, b, 10));
    relPeace(k.t, a, b, HOY + 1, false);  // ya estaban en paz
    CHECK_EQ((int)relPoints(k.t, a, b), 14);
    relPeace(m.t, a, b, HOY, false);
    CHECK_EQ((int)relPoints(m.t, a, b), 10 + 5);
  }
  Mesa m;  // ayudando, +6
  RelPet a, b;
  pareja(0, a, b);
  relScene(m.t, a, b, HOY, 0);
  relQuarrel(m.t, a, b, HOY, 600, 0);
  relPeace(m.t, a, b, HOY, true);
  CHECK_EQ((int)relPoints(m.t, a, b), 10 + 6);
}

TEST(rel, si_cambia_el_companero_las_paces_esperan_a_que_se_vean) {
  Mesa m;
  RelPet a = bicho(1), b = bicho(30), bebe = bicho(152);
  relScene(m.t, a, b, HOY);
  CHECK(relQuarrel(m.t, a, b, HOY, 600, 0));
  relBaby(m.t, a, bebe, &b, 1, HOY);
  CHECK(!relPeaceDue(m.t, bebe, b, 100000));
  relEvolve(m.t, a, 2);
  a.dex = 2;
  CHECK(relPeaceDue(m.t, a, b, 100000));
}

TEST(rel, al_abrir_vuelve_el_que_quedo_renido) {
  for (int pts : { 10, 35, 70 }) {
    Mesa m;
    RelPet c = bicho(1);
    std::vector<RelPet> g = granjaDe(40);
    for (int i = 0; i < 30; i++) conPuntos(m.t, c, g[i], HOY - 2 - i % 5, i < 10 ? 10 : i < 20 ? 35 : 70);
    conPuntos(m.t, c, g[35], HOY - 1, pts);
    relScene(m.t, c, g[35], HOY - 1, 0);
    CHECK(relQuarrel(m.t, c, g[35], HOY - 1, 600, 0));
    std::vector<int> v = trio(m.t, HOY, g, c);
    CHECK(std::count(v.begin(), v.end(), g[35].dex) == 1);
  }
}
