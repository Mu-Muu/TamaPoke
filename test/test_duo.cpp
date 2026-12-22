// Las escenas de dos (duo.h): se reproducen enteras, con los mas pequeños, los medianos y los mas grandes,
// y se mira lo que sale por fuera. DUO_SHEET=carpeta make run FILTER=duo deja una hoja de cada escena.
#include "framework.h"
#include "../duo.h"
#include "../holiday.h"
#include "../persona.h"
#include "../sport.h"
#include "../weather.h"
#include "../yard_art.h"
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <map>
#include <set>
class String;
#include "../sdmon.h"

static const uint16_t WALKS = 1 << PMD_IDLE | 1 << PMD_WALKL | 1 << PMD_WALKR;
static const uint16_t FULL = WALKS | 1 << PMD_EAT | 1 << PMD_POSE | 1 << PMD_NOD | 1 << PMD_SIT | 1 << PMD_HOP | 1 << PMD_HURT | 1 << PMD_ATTACK;

static DuoBody body(int w, int h, int hand, uint16_t acts) {
  DuoBody b;
  b.w = w; b.h = h; b.hand = hand; b.acts = acts;
  return b;
}
// medidos en los dibujos de las 1025 especies: el mas pequeño, el de en medio y el mas grande
static const DuoBody SMALL = body(28, 27, 12, WALKS), MEDIUM = body(68, 75, 30, WALKS), LARGE = body(180, 138, 78, WALKS);

struct Show { uint8_t scene, step; const char *name; };
static const Show SHOWS[] = {
  { DS_CHASE, 0, "chase" }, { DS_GARDEN, 0, "garden0" }, { DS_GARDEN, 1, "garden1" }, { DS_GARDEN, 2, "garden2" }, { DS_GARDEN, 3, "garden3" },
  { DS_BERRY, 0, "berry" }, { DS_EGG, 0, "egg" }, { DS_BABY, 0, "baby" }, { DS_BABY, 1, "baby_short" }, { DS_FIRST, 0, "first" }, { DS_SULK, 0, "sulk" },
  { DS_QUARREL, 0, "quarrel" }, { DS_BUTT, 0, "butt" }, { DS_SORRY, 0, "sorry" }, { DS_SOOTHE, 0, "soothe" }, { DS_OVERNIGHT, 0, "overnight" },
  { DS_BALL, 0, "ball" }, { DS_NAP, 0, "nap" }, { DS_SKY, 0, "sky_day" }, { DS_SKY, 1, "sky_night" }, { DS_SKY, 2, "sky_snow" },
  { DS_SNOWMAN, 0, "snowman0" }, { DS_SNOWMAN, 1, "snowman1" }, { DS_SNOWMAN, 2, "snowman2" }, { DS_SNOWMAN, 3, "snowman3" }, { DS_LEAF, 0, "leaf" },
  { DS_PUDDLE, 0, "puddle" }, { DS_PUDDLE, 1, "puddle_fire" }, { DS_HUDDLE, 0, "huddle" }, { DS_HUDDLE, 1, "huddle_storm" }, { DS_HUDDLE, 2, "huddle_ice" }, { DS_STROLL, 0, "stroll" },
  { DS_SHY, 0, "shy" }, { DS_ALONE, 0, "alone" }, { DS_MAIL, 0, "mail" }, { DS_PETALS, 0, "petals" }, { DS_INCH, 0, "inch" },
  { DS_REUNION, 0, "reunion" }, { DS_SNATCH, 0, "snatch" }, { DS_JEALOUS, 0, "jealous" }, { DS_TIDY, 0, "tidy" },
};
static bool daily(const Show &s) { return duoDaily(s.scene); }  // las de cada dia: salen con los cuatro niveles y con su toque
static bool touched(const Show &s) { return daily(s) || s.scene == DS_JEALOUS; }  // las que tienen un toque
static DuoCast castOf(const Show &s, const DuoBody &a, const DuoBody &b, int v) {  // v: 0-3, o 0-7 en las que tienen un toque
  DuoCast c;
  c.a = a; c.b = b;
  c.step = s.step;
  c.level = touched(s) ? v & 3 : v & 1 ? 3 : 0;
  c.match = v & 1 ? 4 : -2;
  c.late = (touched(s) ? v + (v >> 2) : v >> 1) & 1 ? 600 : 0;
  c.trait = v & 4;
  return c;
}

static std::string say(const Show &s, const DuoCast &c, uint32_t t) {
  char m[120];
  snprintf(m, sizeof m, "%s w %d+%d acts %x+%x nivel %d tarde %d toque %d t %u", s.name, c.a.w, c.b.w, c.a.acts, c.b.acts, c.level, c.late, c.trait, (unsigned)t);
  return m;
}

// todas las escenas con todas las parejas de tamaños y de dibujos, amigos y no, y B rapido y lento
static void everyCast(const std::function<void(const Show &, const DuoCast &)> &f) {
  const DuoBody BODIES[] = { SMALL, MEDIUM, LARGE };
  const uint16_t ACTS[][2] = { { WALKS, WALKS }, { FULL, WALKS }, { 1 << PMD_IDLE, FULL }, { 1 << PMD_IDLE, 1 << PMD_IDLE } };
  for (const Show &s : SHOWS)
    for (const DuoBody &a : BODIES)
      for (const DuoBody &b : BODIES)
        for (const auto &acts : ACTS)
          for (int v = 0; v < (touched(s) ? 8 : 4); v++) {
            DuoCast c = castOf(s, a, b, v);
            c.a.acts = acts[0]; c.b.acts = acts[1];
            c.a.tail = c.b.tail = v & 2 ? 51 : 0;  // la cola mas larga que hay, o sin ella
            f(s, c);
          }
}

static int touching(const DuoCast &c) { return (c.a.w + c.b.w) / 2 - 6; }

TEST(duo, estan_todas) {  // cada escena nueva tiene que estar en SHOWS: asi pasa por todo lo de abajo
  for (int id = 0; id < DS_COUNT; id++)
    CHECK_MSG(std::any_of(std::begin(SHOWS), std::end(SHOWS), [&](const Show &s) { return s.scene == id; }), "falta la " + std::to_string(id));
}

// ---------- las que ya estaban ----------
// Cada fotograma de cada escena, en un numero: lo que se añade para las nuevas no puede moverlas ni un pixel.
// Si se retoca una a proposito, aqui va el numero que dice el fallo. Los de ahora salen del duo.cpp de antes de lo nuevo
static uint32_t frameSum(uint32_t h, const DuoFrame &f) {
  auto mix = [&](int32_t v) { for (int i = 0; i < 4; i++) h = (h ^ (uint8_t)(v >> i * 8)) * 16777619u; };
  for (const DuoActor &o : f.a) { mix(o.x); mix(o.y); mix(o.act); mix(o.ms); mix(o.face); mix(o.lift); mix(o.lean); mix(o.sink); mix(o.emote); }
  mix(f.n);
  for (int i = 0; i < f.n; i++) { const DuoProp &p = f.p[i]; mix(p.id); mix(p.frame); mix(p.x); mix(p.y); mix(p.flip); mix(p.front); }
  return h;
}
TEST(duo, c0_las_de_antes_no_cambian) {
  static const std::map<std::string, uint32_t> SUM = {
    { "baby", 0xcf8eabb1 }, { "baby_short", 0xa6cceb9d }, { "ball", 0xe23626fd }, { "berry", 0x0d02f3ed },
    { "butt", 0xd700bab5 }, { "chase", 0xe5b27b71 }, { "egg", 0xe961b0ad }, { "first", 0x1cc10f55 },
    { "garden0", 0xeb88783d }, { "garden1", 0x1b3e06b5 }, { "garden2", 0x4ea6857d }, { "garden3", 0xb60be67d },
    { "huddle", 0xbbcc820e }, { "huddle_ice", 0x7e9f70d6 }, { "huddle_storm", 0x5a7eb46d }, { "leaf", 0x120053d9 },
    { "nap", 0x9f1e66cd }, { "overnight", 0x1156230d }, { "puddle", 0x4dc82011 }, { "puddle_fire", 0xe0a10135 },
    { "quarrel", 0x063bcfa5 }, { "sky_day", 0x74e62b51 }, { "sky_night", 0x685534dd }, { "sky_snow", 0x6fc84002 },
    { "snowman0", 0x08d8f025 }, { "snowman1", 0xe12131fd }, { "snowman2", 0x0aa78a0d }, { "snowman3", 0x10fb0355 },
    { "soothe", 0x0169e1bd }, { "sorry", 0x8981d18d }, { "stroll", 0x8c444f55 }, { "sulk", 0x423f1805 },
    { "baby+", 0xcf8eabb1 }, { "baby_short+", 0xa6cceb9d }, { "ball+", 0xe23626fd }, { "berry+", 0x0d02f3ed },
    { "butt+", 0xd700bab5 }, { "chase+", 0xe5b27b71 }, { "egg+", 0xe961b0ad }, { "first+", 0x1cc10f55 },
    { "garden0+", 0xeb88783d }, { "garden1+", 0x1b3e06b5 }, { "garden2+", 0x4ea6857d }, { "garden3+", 0xb60be67d },
    { "huddle+", 0xbbcc820e }, { "huddle_ice+", 0x7e9f70d6 }, { "huddle_storm+", 0x5a7eb46d }, { "leaf+", 0x120053d9 },
    { "nap+", 0x48e0e973 }, { "overnight+", 0x1156230d }, { "puddle+", 0x4dc82011 }, { "puddle_fire+", 0xe0a10135 },
    { "quarrel+", 0x063bcfa5 }, { "sky_day+", 0x74e62b51 }, { "sky_night+", 0x685534dd }, { "sky_snow+", 0x6fc84002 },
    { "snowman0+", 0x08d8f025 }, { "snowman1+", 0xe12131fd }, { "snowman2+", 0x0aa78a0d }, { "snowman3+", 0x10fb0355 },
    { "soothe+", 0x971358cd }, { "sorry+", 0x8981d18d }, { "stroll+", 0x8c444f55 }, { "sulk+", 0x423f1805 },
  };
  std::map<std::string, uint32_t> got;
  for (bool other : { false, true }) everyCast([&](const Show &s, const DuoCast &cast) {  // "+": dormidos sobresalen, y el dedo no da en medio
    if (s.scene > DS_STROLL) return;  // las que ya estaban
    uint32_t &h = got.emplace(std::string(s.name) + (other ? "+" : ""), 2166136261u).first->second;
    DuoCast c = cast;
    if (other) {
      c.a.nap[0] = 52; c.a.nap[1] = 14; c.b.nap[0] = 8; c.b.nap[1] = 41;
      c.tapX = 170; c.tapY = 352;
    }
    for (bool mirror : { false, true }) {
      c.mirror = mirror;
      for (uint32_t t = 0; t <= duoMs(s.scene, s.step) + 50; t += 50) {
        DuoFrame f;
        duoAt(c, s.scene, t, f);
        h = frameSum(h, f);
      }
    }
  });
  for (const auto &k : got) {
    const auto was = SUM.find(k.first);
    char m[80];
    snprintf(m, sizeof m, "{ \"%s\", 0x%08x },", k.first.c_str(), (unsigned)k.second);
    CHECK_MSG(was != SUM.end() && was->second == k.second, m);
  }
  CHECK_EQ(got.size(), SUM.size());  // ni falta ninguna
  CHECK(got["nap"] != got["nap+"] && got["soothe"] != got["soothe+"]);  // y la segunda vuelta se nota
}

// ---------- C1 ----------
TEST(duo, c1_cada_escena_dura_lo_suyo) {
  for (const Show &s : SHOWS) {
    int ms = duoMs(s.scene, s.step);
    if (s.scene == DS_BABY && !s.step) CHECK_RANGE(ms, 55000, 62000);
    else CHECK_RANGE(ms, 6000, 14000);
    CHECK_EQ(duoSkips(s.scene), s.scene == DS_BABY);
  }
}

TEST(duo, c1_no_salen_ni_saltan_ni_se_montan) {
  everyCast([](const Show &s, const DuoCast &c) {
    const uint32_t end = duoMs(s.scene, s.step), DT = 20;
    const int top = s.scene == DS_CHASE || s.scene == DS_LEAF || s.scene == DS_PUDDLE || s.scene == DS_HUDDLE || s.scene == DS_REUNION || s.scene == DS_SNATCH ? 80 : 48;
    std::vector<int> x[2];
    for (uint32_t t = 0; t <= end; t += DT) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      for (int i = 0; i < 2; i++) {
        const DuoActor &o = f.a[i];
        if (o.x < 122 || o.x > 326 || o.y != DUO_GROUND) CHECK_MSG(false, say(s, c, t) + " sale");
        x[i].push_back(o.x);
        size_t n = x[i].size();
        if (n > 1 && abs(x[i][n - 1] - x[i][n - 2]) > 6) CHECK_MSG(false, say(s, c, t) + " salta");  // temblando son 4
        if (n > 25 && abs(x[i][n - 1] - x[i][n - 26]) * 2 > top + 10) CHECK_MSG(false, say(s, c, t) + " corre demasiado");
      }
      if (f.a[1].x - f.a[0].x < touching(c) - 4) CHECK_MSG(false, say(s, c, t) + " encima");
    }
    CHECK(!x[0].empty());
  });
}

TEST(duo, c1_al_empujarse_solo_se_tocan_las_cabezas) {  // contando lo que se echan hacia delante
  for (const DuoBody &a : { SMALL, MEDIUM, LARGE })
    for (const DuoBody &b : { SMALL, MEDIUM, LARGE }) {
      DuoCast c;
      c.a = a; c.b = b;
      int most = -99;
      for (uint32_t t = 2500; t < 6200; t += 20) {
        DuoFrame f;
        duoAt(c, DS_BUTT, t, f);
        most = std::max(most, f.a[0].x + a.w / 2 + f.a[0].lean * 3 - (f.a[1].x - b.w / 2 + f.a[1].lean * 3));
      }
      CHECK_RANGE(most, 4, 12);
    }
}

TEST(duo, c1_la_cola_no_tapa_al_bebe) {  // ni el bebe a el: al darse la vuelta, la cola barre hacia el otro
  const DuoBody MID_ = body(57, 75, 30, WALKS), BIG = body(140, 138, 60, WALKS);
  for (DuoBody a : { SMALL, MID_, BIG })
    for (DuoBody b : { SMALL, MID_, BIG })
      for (int who = 0; who < 2; who++) {
        DuoCast c;
        (who ? b : a).tail = 51;
        c.a = a; c.b = b;
        for (uint32_t t = 0; t < duoMs(DS_BABY, 0); t += 50) {
          DuoFrame f;
          duoAt(c, DS_BABY, t, f);
          if (t > 23000 && t < 24900 && f.a[1].face == 1) CHECK_MSG(false, "lo sigue hacia atras, w " + std::to_string(a.w) + "+" + std::to_string(b.w));
          if (f.a[who].face != (who ? 1 : -1)) continue;
          int over = (a.w + b.w) / 2 + 51 - (f.a[1].x - f.a[0].x);
          if (over > 20) CHECK_MSG(false, "w " + std::to_string(a.w) + "+" + std::to_string(b.w) + " cola de " + std::to_string(who) + " t " + std::to_string(t) + ": " + std::to_string(over));
        }
      }
  CHECK(true);
}

TEST(duo, c1_acabada_se_queda_en_el_final) {
  for (const Show &s : SHOWS) {
    DuoCast c;
    c.step = s.step;
    DuoFrame a, b;
    duoAt(c, s.scene, duoMs(s.scene, s.step), a);
    duoAt(c, s.scene, 4000000000u, b);
    CHECK_EQ(a.a[0].x, b.a[0].x);
    CHECK_EQ(a.a[1].x, b.a[1].x);
    CHECK(a.a[0].x != 0);
  }
}

// ---------- C2 ----------
// cuando empieza algo a la vista: se vuelve, echa a andar o salta
static std::vector<int> starts(const Show &s, const DuoCast &c, int who) {
  std::vector<int> r;
  DuoFrame was;
  duoAt(c, s.scene, 0, was);
  bool moved = false;
  const int DT = 10, end = duoMs(s.scene, s.step);
  for (int t = DT; t <= end; t += DT) {
    DuoFrame f, then;
    duoAt(c, s.scene, t, f);
    duoAt(c, s.scene, t + 240, then);
    const DuoActor &o = f.a[who], &p = was.a[who];
    bool moves = abs(then.a[who].x - o.x) > 4;  // temblando son 4
    int at = t;
    if (moves && !moved)
      for (duoAt(c, s.scene, at + 30, then); then.a[who].x == o.x; duoAt(c, s.scene, at + 30, then)) at += 10;
    const bool ends = p.act != o.act && p.act != PMD_IDLE && p.act != PMD_WALKL && p.act != PMD_WALKR;  // acaba un gesto suyo y vuelve a mirar
    const bool jumps = o.lift && !p.lift && !moves && (r.empty() || t - r.back() > 150);  // se encoge antes
    if ((o.face != p.face && !ends) || jumps || (moves && !moved)) r.push_back(at);
    moved = moves;
    was = f;
  }
  return r;
}

TEST(duo, c2_uno_y_luego_el_otro) {
  for (const Show &s : SHOWS)
    for (int v = 0; v < 8; v++) {
      DuoCast c = castOf(s, MEDIUM, MEDIUM, v);
      if (daily(s) ? v & 1 : v & 4) c.a.acts = c.b.acts = FULL;
      std::vector<int> a = starts(s, c, 0), b = starts(s, c, 1);
      CHECK_MSG(!a.empty() && !b.empty(), say(s, c, 0));
      for (int x : a)
        for (int y : b)
          if (abs(x - y) > 130 && abs(x - y) < 260) CHECK_MSG(false, say(s, c, x) + " y " + std::to_string(y));
    }
}

TEST(duo, c2_cada_gesto_se_ve) {  // lo mismo al menos 350 ms
  everyCast([](const Show &s, const DuoCast &c) {
    const uint32_t end = duoMs(s.scene, s.step);
    for (int i = 0; i < 2; i++) {
      int act = -1, face = 9;
      uint32_t since = 0;
      for (uint32_t t = 0; t <= end; t += 10) {
        DuoFrame f;
        duoAt(c, s.scene, t, f);
        if (f.a[i].act == act && f.a[i].face == face) continue;
        if (act >= 0 && t - since < 350) CHECK_MSG(false, say(s, c, t));
        act = f.a[i].act; face = f.a[i].face; since = t;
      }
      CHECK(act >= 0);
    }
  });
}

TEST(duo, c2_se_miran) {
  for (const Show &s : SHOWS) {
    DuoCast c;
    c.a = c.b = MEDIUM;
    c.step = s.step;
    c.level = 3;
    c.match = 4;
    int in = 0, away = 0, n = 0;
    for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 50, n++) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      in += (f.a[0].face == 1) + (f.a[1].face == -1);
      away += (f.a[0].face == -1) + (f.a[1].face == 1);
    }
    const bool turns = s.scene == DS_CHASE || s.scene == DS_SULK || s.scene == DS_QUARREL || s.scene == DS_SORRY || s.scene == DS_SOOTHE ||
                       s.scene == DS_OVERNIGHT || s.scene == DS_BABY || s.scene == DS_STROLL ||
                       s.scene == DS_SHY || s.scene == DS_ALONE || s.scene == DS_MAIL || s.scene == DS_INCH ||
                       s.scene == DS_REUNION || s.scene == DS_SNATCH || s.scene == DS_JEALOUS || s.scene == DS_TIDY;  // huyen, se enfadan, disimulan, dan vueltas, se van o pasean
    if (!turns) CHECK_MSG(away == 0, say(s, c, 0));
    if (s.scene == DS_SULK) CHECK(away > in * 3);
    else if (s.scene == DS_ALONE || s.scene == DS_INCH) CHECK_MSG(in > 0 && away > 0, say(s, c, in));  // a_cada_uno_a_lo_suyo, a_poquito_a_poco
    else if (s.scene == DS_NAP) CHECK_MSG(in * 3 > n, say(s, c, in));  // duermen la mitad del rato
    else if (s.scene == DS_JEALOUS) CHECK_MSG(in * 3 > n * 2, say(s, c, in));  // A, hacia el niño que lo acaricia; y luego B, de espaldas
    else CHECK_MSG(in > n, say(s, c, in));  // de media, mas de la mitad del tiempo mirando hacia el otro
  }
}

TEST(duo, c2_andan_hacia_donde_miran) {  // salvo los pasitos atras, que van despacio
  everyCast([](const Show &s, const DuoCast &c) {
    for (uint32_t t = 0; t + 200 < duoMs(s.scene, s.step); t += 100) {
      DuoFrame f, g;
      duoAt(c, s.scene, t, f);
      duoAt(c, s.scene, t + 200, g);
      for (int i = 0; i < 2; i++) {
        int d = g.a[i].x - f.a[i].x;
        if (abs(d) >= 8 && f.a[i].face == g.a[i].face && f.a[i].face != (d > 0 ? 1 : -1)) CHECK_MSG(false, say(s, c, t));
      }
    }
    CHECK(true);
  });
}

// ---------- C3 ----------
TEST(duo, c3_solo_las_acciones_que_tienen) {
  everyCast([](const Show &s, const DuoCast &c) {
    if (s.scene == DS_NAP) return;  // l1_la_siesta
    std::set<int> used;
    for (uint32_t t = 0; t <= duoMs(s.scene, s.step); t += 50) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      for (int i = 0; i < 2; i++) {
        const DuoActor &o = f.a[i];
        if (!((i ? c.b : c.a).acts >> o.act & 1)) CHECK_MSG(false, say(s, c, t));
        used.insert(o.act);
      }
    }
    CHECK(!used.count(PMD_HURT) && !used.count(PMD_ATTACK) && !used.count(PMD_SLEEP));
  });
}

TEST(duo, c3_sin_dibujo_de_andar_la_escena_es_la_misma) {
  for (const Show &s : SHOWS) {
    DuoCast c, d;
    c.a = c.b = d.a = d.b = MEDIUM;
    c.step = d.step = s.step;
    d.a.acts = d.b.acts = 1 << PMD_IDLE;
    int hops = 0;
    for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 100) {
      DuoFrame f, g, h;
      duoAt(c, s.scene, t, f);
      duoAt(d, s.scene, t, g);
      duoAt(d, s.scene, t + 100, h);
      for (int i = 0; i < 2; i++) {
        CHECK_EQ(f.a[i].x, g.a[i].x);
        CHECK_EQ(f.a[i].face, g.a[i].face);
        if (g.a[i].face) CHECK(g.a[i].lean * g.a[i].face >= -1 || f.a[i].lean * f.a[i].face < 0);  // echado hacia donde mira
        if (g.a[i].lift && abs(h.a[i].x - g.a[i].x) > 1) hops++;
      }
    }
    CHECK_MSG(hops > 1, s.name);  // andan a saltitos
  }
}

// ---------- C4 ----------
static bool loose(uint8_t id) {  // lo que vuela o chispea: polvo, agua, migas, terrones, hilos, estrellas, puntitos
  return id == DP_DUST || id == DP_WATER || id == DP_CRUMB || id == DP_CLOD || id == DP_STRAND || id == DP_SPARK || id == DP_TALK ||
         id == DP_DROP || id == DP_SPLASH || id == DP_ZED || id == DP_GLOW || id == DP_STEP;
}

TEST(duo, c4_cada_cosa_en_su_escena) {
  const uint64_t HEARTS = 1ull << DP_HEART | 1ull << DP_HALVES | 1ull << DP_SPARK | 1ull << DP_DUST | 1ull << DP_TALK | 1ull << DP_TICKS;
  static_assert(DP_COUNT <= 64, "");
  const std::map<int, uint64_t> MAY = {
    { DS_CHASE, 0 }, { DS_GARDEN, 1ull << DP_BED | 1ull << DP_SEED | 1ull << DP_SPROUT | 1ull << DP_VEG | 1ull << DP_CAN | 1ull << DP_WATER | 1ull << DP_CLOD },
    { DS_BERRY, 1ull << DP_BERRY | 1ull << DP_HALF | 1ull << DP_CRUMB | 1ull << DP_THINK }, { DS_EGG, 1ull << DP_EGG | 1ull << DP_HUM },
    { DS_BABY, 1ull << DP_BERRY | 1ull << DP_HALF | 1ull << DP_CRUMB | 1ull << DP_FLOWER | 1ull << DP_ASK }, { DS_FIRST, 1ull << DP_THINK | 1ull << DP_HOLLOW },
    { DS_SULK, 1ull << DP_CLOUD | 1ull << DP_HUFF },
    { DS_QUARREL, 1ull << DP_YARNA | 1ull << DP_YARNB | 1ull << DP_TANGLE | 1ull << DP_BURST | 1ull << DP_STRAND | 1ull << DP_ANGRY | 1ull << DP_HUFF },
    { DS_BUTT, 1ull << DP_POOF | 1ull << DP_HUFF }, { DS_SORRY, 1ull << DP_CLOUD | 1ull << DP_BERRY | 1ull << DP_HALF | 1ull << DP_CRUMB },
    { DS_SOOTHE, 1ull << DP_CLOUD }, { DS_OVERNIGHT, 1ull << DP_FLOWER | 1ull << DP_ASK },
    { DS_BALL, 1ull << DP_WOOL | 1ull << DP_ASK | 1ull << DP_NOTE }, { DS_NAP, 1ull << DP_ZED }, { DS_SKY, 1ull << DP_PUFF | 1ull << DP_MOON | 1ull << DP_METEOR | 1ull << DP_FLAKE },
    { DS_SNOWMAN, 1ull << DP_SNOWBALL | 1ull << DP_SNOWMAN | 1ull << DP_HAT | 1ull << DP_TWIG | 1ull << DP_HUFF }, { DS_LEAF, 1ull << DP_FROND | 1ull << DP_DROP },
    { DS_PUDDLE, 1ull << DP_PUDDLE | 1ull << DP_SPLASH | 1ull << DP_DROP | 1ull << DP_PEBBLE | 1ull << DP_RAINBOW },
    { DS_HUDDLE, 1ull << DP_HUFF | 1ull << DP_GLOW | 1ull << DP_BOLT | 1ull << DP_CLOUD }, { DS_STROLL, 1ull << DP_STEP | 1ull << DP_SPROUT | 1ull << DP_NOTE },
    { DS_SHY, 1ull << DP_ASK | 1ull << DP_TUNE | 1ull << DP_DROP }, { DS_ALONE, 1ull << DP_NOTE }, { DS_MAIL, 1ull << DP_LETTER | 1ull << DP_SHEET | 1ull << DP_ASK | 1ull << DP_HOLLOW },
    { DS_PETALS, 1ull << DP_FLOWER | 1ull << DP_PETAL | 1ull << DP_THINK | 1ull << DP_HUFF }, { DS_INCH, 1ull << DP_CLOUD | 1ull << DP_THAW },
    { DS_REUNION, 0 }, { DS_SNATCH, 1ull << DP_BERRY | 1ull << DP_HALF | 1ull << DP_CRUMB | 1ull << DP_ANGRY | 1ull << DP_THINK | 1ull << DP_HUFF },
    { DS_JEALOUS, 1ull << DP_THINK | 1ull << DP_CLOUD | 1ull << DP_HUFF }, { DS_TIDY, 1ull << DP_WOOL | 1ull << DP_STRAND | 1ull << DP_CLOUD },
  };
  std::map<int, uint64_t> seen;
  everyCast([&](const Show &s, const DuoCast &c) {
    for (uint32_t t = 0; t <= duoMs(s.scene, s.step); t += 50) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      if (f.n >= DUO_MAX_PROPS) CHECK_MSG(false, say(s, c, t) + " no caben");
      for (int i = 0; i < f.n; i++) {
        seen[s.scene] |= 1ull << f.p[i].id;
        if (f.p[i].id >= DP_COUNT || f.p[i].x & 1 || f.p[i].y & 1 || (f.p[i].y > DUO_GROUND + (s.scene == DS_GARDEN ? 48 : 20) && s.scene != DS_SOOTHE))  // el corazon viene del dedo
           CHECK_MSG(false, say(s, c, t) + " cosa " + std::to_string(f.p[i].id));
        const DuoSprite &d = duoSprite(f.p[i].id, f.p[i].frame);
        if (!loose(f.p[i].id) && (f.p[i].x - d.w < 0 || f.p[i].x + d.w > 466 || f.p[i].y - d.h * 2 < 60)) CHECK_MSG(false, say(s, c, t) + " fuera " + std::to_string(f.p[i].id));
      }
    }
    CHECK_EQ(seen[s.scene] & ~(MAY.at(s.scene) | HEARTS), 0ull);
  });
  for (const auto &m : MAY) CHECK_EQ(seen[m.first] & m.second, m.second);  // y salen todas
}

TEST(duo, c4_nada_salta_de_sitio) {  // ni de golpe ni parpadeando
  everyCast([](const Show &s, const DuoCast &c) {
    DuoFrame was;
    was.n = 0;
    for (uint32_t t = 0; t <= duoMs(s.scene, s.step); t += 20) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      for (int i = 0; i < f.n; i++) {
        if (loose(f.p[i].id) || f.p[i].id == DP_POOF) continue;
        auto same = [&](const DuoProp &p) { return p.id == f.p[i].id && p.flip == f.p[i].flip; };
        int near = 9999;
        for (int k = 0; k < was.n; k++)
          if (same(was.p[k])) near = std::min(near, std::max(abs(was.p[k].x - f.p[i].x), abs(was.p[k].y - f.p[i].y)));
        if (near != 9999 && near > 14 && std::count_if(f.p, f.p + f.n, same) <= std::count_if(was.p, was.p + was.n, same))  // si no, es otra mas
          CHECK_MSG(false, say(s, c, t) + " cosa " + std::to_string(f.p[i].id) + " a " + std::to_string(near));
      }
      was = f;
    }
    CHECK(true);
  });
}

TEST(duo, c4_lo_que_llevan_va_en_la_boca) {
  struct { uint8_t scene, step, who, id; uint32_t t0, t1; } const CARRY[] = {
    { DS_BERRY, 0, 0, DP_BERRY, 0, 2900 }, { DS_BERRY, 0, 0, DP_HALF, 4500, 6300 }, { DS_BERRY, 0, 1, DP_HALF, 6000, 6700 }, { DS_SORRY, 0, 0, DP_BERRY, 2200, 3700 },
    { DS_SORRY, 0, 1, DP_HALF, 9500, 10600 }, { DS_GARDEN, 0, 1, DP_SEED, 3000, 3900 }, { DS_GARDEN, 3, 0, DP_VEG, 5200, 6400 }, { DS_GARDEN, 3, 1, DP_VEG, 7000, 10000 },
    { DS_BABY, 0, 0, DP_BERRY, 15900, 16300 }, { DS_SNOWMAN, 0, 0, DP_TWIG, 5900, 6200 }, { DS_SNOWMAN, 0, 1, DP_HAT, 6400, 6900 }, { DS_SNOWMAN, 3, 1, DP_HAT, 5000, 5400 },
    { DS_MAIL, 0, 0, DP_LETTER, 0, 2900 },
  };
  for (const auto &k : CARRY)
    for (const DuoBody &b : { SMALL, MEDIUM, LARGE }) {
      DuoCast c;
      c.a = c.b = b;
      c.step = k.step;
      for (uint32_t t = k.t0; t < k.t1; t += 50) {
        DuoFrame f;
        duoAt(c, k.scene, t, f);
        const DuoActor &o = f.a[k.who];
        int best = 9999;
        for (int i = 0; i < f.n; i++) {
          if (f.p[i].id != k.id) continue;
          int dx = (f.p[i].x - o.x) * (k.who ? -1 : 1) - b.hand, dy = f.p[i].y - (o.y - o.lift - b.h * 42 / 100);
          if (dx >= -6 && dx <= 22 && dy >= -4 && dy <= 48) best = 0;
        }
        CHECK_MSG(best == 0, std::to_string(k.scene) + " t " + std::to_string(t) + " w " + std::to_string(b.w));
      }
    }
}

TEST(duo, c4_lo_de_en_medio_no_tapa_a_nadie) {  // el bancal, el huevo y la flor caben entre los dos
  everyCast([](const Show &s, const DuoCast &c) {
    if (s.scene != DS_GARDEN && s.scene != DS_EGG) return;
    for (uint32_t t = 0; t <= duoMs(s.scene, s.step); t += 100) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      for (int i = 0; i < f.n; i++) {
        const DuoProp &p = f.p[i];
        if (p.id != DP_BED && p.id != DP_EGG && p.id != DP_VEG && p.id != DP_SPROUT) continue;
        if (p.id == DP_VEG && p.frame == 2) continue;  // arrancada: la lleva alguien
        int hw = duoSprite(p.id, p.frame).w;
        int over = std::max(f.a[0].x + c.a.w / 2 - (p.x - hw), p.x + hw - (f.a[1].x - c.b.w / 2));
        if (over > (p.id == DP_BED ? 30 : 16)) CHECK_MSG(false, say(s, c, t) + " cosa " + std::to_string(p.id) + " tapa " + std::to_string(over));
      }
    }
    CHECK(true);
  });
}

TEST(duo, c4_la_regadera_no_tapa_a_quien_riega) {
  for (const DuoBody &b : { SMALL, MEDIUM, LARGE }) {
    DuoCast c;
    c.b = b;
    c.step = 1;
    for (uint32_t t = 0; t < duoMs(DS_GARDEN, 1); t += 50) {
      DuoFrame f;
      duoAt(c, DS_GARDEN, t, f);
      for (int i = 0; i < f.n; i++) {
        if (f.p[i].id != DP_CAN) continue;
        const DuoSprite &d = duoSprite(DP_CAN, f.p[i].frame);
        int w = std::min(f.p[i].x + d.w, f.a[1].x + b.w / 2) - std::max(f.p[i].x - d.w, f.a[1].x - b.w / 2);
        int h = std::min<int>(f.p[i].y, DUO_GROUND) - std::max(f.p[i].y - d.h * 2, DUO_GROUND - b.h);
        if (w > 0 && h > 0 && w * h * 100 > b.w * b.h * 20)
          CHECK_MSG(false, "w " + std::to_string(b.w) + " t " + std::to_string(t) + ": " + std::to_string(w * h * 100 / (b.w * b.h)) + " %");
      }
    }
  }
  CHECK(true);
}

TEST(duo, c4_los_puntitos_no_le_caen_a_nadie_en_la_cara) {
  everyCast([](const Show &s, const DuoCast &c) {
    for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 50) {
      DuoFrame f;
      duoAt(c, s.scene, t, f);
      for (int k = 0; k < f.n; k++)
        for (int i = 0; i < 2 && f.p[k].id == DP_TALK; i++) {
          const DuoBody &b = i ? c.b : c.a;
          if (abs(f.p[k].x - f.a[i].x) < b.w * 2 / 5 && f.p[k].y > DUO_GROUND - b.h + 4) CHECK_MSG(false, say(s, c, t));
        }
    }
  });
}

TEST(duo, c4_un_solo_estilo) {  // los colores del patio, y un borde oscuro de un pixel
  for (const auto &c : DUO_PAL) {
    bool found = false;
    for (const auto &y : YARD_PAL) found |= !memcmp(c, y, 3);
    CHECK(found);
  }
  auto dark = [](uint8_t v) { return DUO_PAL[v][0] * 299 + DUO_PAL[v][1] * 587 + DUO_PAL[v][2] * 114 < 75000; };
  std::set<int> rain;
  const DuoSprite &water = duoSprite(DP_WATER, 0);
  for (int i = 0; i < water.w * water.h; i++) rain.insert(water.px[i]);
  for (int id = 0; id < DP_COUNT; id++)
    for (int fr = 0; fr < 8; fr++) {
      const DuoSprite &d = duoSprite(id, fr);
      CHECK(d.w && d.h && d.w <= 90 && d.h <= 60);
      auto px = [&](int x, int y) { return x < 0 || y < 0 || x >= d.w || y >= d.h ? DUO_CLEAR : d.px[y * d.w + x]; };
      int n = 0;
      for (int y = 0; y < d.h; y++)
        for (int x = 0; x < d.w; x++) {
          uint8_t v = px(x, y);
          if (v == DUO_CLEAR) continue;
          n++;
          if (v >= DUO_COLORS) { CHECK(v < DUO_COLORS); return; }
          bool edge = px(x - 1, y) == DUO_CLEAR || px(x + 1, y) == DUO_CLEAR || px(x, y - 1) == DUO_CLEAR || px(x, y + 1) == DUO_CLEAR;
          if (id == DP_DUST || id == DP_WATER || id == DP_CRUMB || id == DP_DROP || id == DP_SPLASH) continue;  // lo que vuela, suelto
          if ((id == DP_SPROUT || id == DP_VEG) && y == d.h - 1) continue;          // metido en la tierra
          if (id == DP_CLOUD && rain.count(v)) continue;                            // las gotas
          if (edge && !dark(v)) CHECK_MSG(false, "cosa " + std::to_string(id) + "." + std::to_string(fr));
        }
      CHECK(n > 0);
    }
}

TEST(duo, c4_en_espejo_es_lo_mismo) {  // y lo que se lee y el muñeco de nieve, del derecho
  int asks = 0;
  auto sign = [](uint8_t id) { return id == DP_ASK || id == DP_ZED || id == DP_NOTE || id == DP_TUNE || id == DP_SNOWBALL || id == DP_SNOWMAN || id == DP_HAT; };
  for (const Show &s : SHOWS) {
    DuoCast c;
    c.a = MEDIUM; c.b = SMALL;
    c.step = s.step;
    DuoCast m = c;
    m.mirror = true;
    m.tapX = 2 * DUO_CX - c.tapX;
    for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 330) {
      DuoFrame f, g;
      duoAt(c, s.scene, t, f);
      duoAt(m, s.scene, t, g);
      CHECK_EQ(f.n, g.n);
      for (int i = 0; i < 2; i++) CHECK(f.a[i].x + g.a[i].x == 2 * DUO_CX && f.a[i].face == -g.a[i].face && f.a[i].lean == -g.a[i].lean);
      for (int i = 0; i < f.n && i < g.n; i++) {
        CHECK(f.p[i].x + g.p[i].x == 2 * DUO_CX && (f.p[i].flip != g.p[i].flip) == !sign(f.p[i].id) && f.p[i].id == g.p[i].id);
        asks += sign(f.p[i].id);
      }
    }
  }
  CHECK(asks > 1);
}

// ---------- la pantalla, de mentira: un pixel por cada 2x2, cuerpos como cajas ----------
#define RW 233
#define RH 170
#define RY 80  // la fila de arriba (en pixeles de 2x2 es la 40)
struct Raster { uint8_t c[RH][RW][3]; };
static void dot(Raster &r, int x, int y, const uint8_t *c) {
  if (x >= 0 && y >= 0 && x < RW && y < RH) memcpy(r.c[y][x], c, 3);
}
static void drawProps(Raster &r, const DuoFrame &f, bool front) {
  for (int i = 0; i < f.n; i++) {
    const DuoProp &p = f.p[i];
    if (p.front != front) continue;
    const DuoSprite &d = duoSprite(p.id, p.frame);
    int x0 = p.x / 2 - d.w / 2, y0 = (p.y - RY) / 2 - d.h;
    for (int y = 0; y < d.h; y++)
      for (int x = 0; x < d.w; x++) {
        uint8_t v = d.px[y * d.w + (p.flip ? d.w - 1 - x : x)];
        if (v != DUO_CLEAR) dot(r, x0 + x, y0 + y, DUO_PAL[v]);
      }
  }
}
static void draw(Raster &r, const DuoCast &c, const DuoFrame &f, const uint8_t *ground, uint8_t (*pet)[RW] = nullptr) {
  static const uint8_t COL[2][3] = { { 246, 209, 149 }, { 140, 200, 236 } }, INK[3] = { 43, 29, 32 };
  for (auto &row : r.c)
    for (auto &px : row) memcpy(px, ground, 3);
  drawProps(r, f, false);
  for (int k = 0; k < 2; k++) {
    const int i = k ^ (f.a[1].y < f.a[0].y);  // el de delante, despues
    const DuoBody &b = i ? c.b : c.a;
    const DuoActor &o = f.a[i];
    int h = (b.h - o.sink * 3) / 2, feet = (o.y - o.lift - RY) / 2;
    for (int y = 0; y < h; y++) {
      int cx = (o.x + o.lean * 3 * y / h) / 2, hw = b.w / 4;
      for (int x = -hw; x <= hw; x++) {
        dot(r, cx + x, feet - 1 - y, abs(x) == hw || !y || y == h - 1 ? INK : COL[i]);
        if (pet) pet[feet - 1 - y][cx + x] = 2;
      }
      if (y > h * 2 / 3 && y < h * 2 / 3 + 4)  // los ojos, hacia donde mira
        for (int e : { o.face ? o.face * hw * 2 / 3 : -hw / 3, o.face ? o.face * hw / 4 : hw / 3 })
          for (int x = 0; x < 2; x++) dot(r, cx + e + x, feet - 1 - y, INK);
    }
  }
  drawProps(r, f, true);
}

// ---------- C5 ----------
TEST(duo, c5_nada_parpadea) {  // en ningun punto, mas de tres veces por segundo entre claro y oscuro
  static const uint8_t GROUND[2][3] = { { 103, 168, 66 }, { 26, 42, 40 } };  // la hierba, de dia y de noche
  static float last[RH][RW];
  static int8_t dir[RH][RW];
  static std::vector<int> when[RH][RW];
  static uint8_t pet[RH][RW];  // por donde acaba de pasar uno de los dos: eso es moverse, no parpadear
  static Raster r;
  for (const Show &s : SHOWS)
    for (int v = 0; v < 9; v++) {
      const DuoBody BODIES[] = { SMALL, MEDIUM, LARGE };
      DuoCast c = castOf(s, BODIES[v / 3], BODIES[v % 3], v & 7);
      c.late = 0;
      c.a.acts = c.b.acts = v & 2 ? FULL : v & 4 ? 1 << PMD_IDLE : WALKS;
      const int DT = 80 + v % 4 * 10;
      int worst = 0, wx = 0, wy = 0, wt = 0;
      for (int t = 0; t <= (int)duoMs(s.scene, s.step); t += DT) {
        DuoFrame f;
        duoAt(c, s.scene, t, f);
        for (auto &row : pet)
          for (uint8_t &q : row) q = q / 2;
        draw(r, c, f, GROUND[v >> 2 & 1], pet);
        for (int y = 0; y < RH; y++)
          for (int x = 0; x < RW; x++) {
            const uint8_t *p = r.c[y][x];
            float l = p[0] * 0.299f + p[1] * 0.587f + p[2] * 0.114f;
            if (!t) { last[y][x] = l; dir[y][x] = 0; when[y][x].clear(); continue; }
            float d = l - last[y][x];
            if ((d > 0 && dir[y][x] > 0) || (d < 0 && dir[y][x] < 0)) { last[y][x] = l; continue; }  // sigue igual de camino
            if (fabsf(d) <= 25) continue;
            last[y][x] = l;
            dir[y][x] = d > 0 ? 1 : -1;
            if (pet[y][x]) continue;
            std::vector<int> &w = when[y][x];
            w.push_back(t);
            int n = 0;
            for (int k = (int)w.size() - 1; k >= 0 && t - w[k] < 1000; k--) n++;
            if (n > worst) { worst = n; wx = x * 2; wy = y * 2 + RY; wt = t; }
          }
      }
      CHECK_MSG(worst <= 6, say(s, c, wt) + " en " + std::to_string(wx) + "," + std::to_string(wy) + ": " + std::to_string(worst));  // dos medios cambios por vez
    }
}

// ---------- C6 ----------
TEST(duo, c6_de_cada_rina_se_sale_bien) {
  for (int level = 0; level < 4; level++)
    for (bool helped : { false, true }) {
      uint8_t s = DS_QUARREL;
      CHECK_EQ(duoAfter(s, level, helped), (uint8_t)DS_SULK);
      s = duoAfter(DS_SULK, level, helped);
      CHECK_EQ(s, (uint8_t)(helped ? DS_SOOTHE : DS_SORRY));
      CHECK_EQ(duoAfter(s, level, helped), (uint8_t)DS_NONE);
      CHECK_EQ(duoAfter(DS_BUTT, level, helped), (uint8_t)(level < 2 ? DS_SULK : DS_NONE));
    }
  DuoNow n;
  n.sulk = DK_NOW;
  CHECK_EQ(duoPick(n, 12345), (uint8_t)DS_SORRY);
  n.helped = true;
  CHECK_EQ(duoPick(n, 12345), (uint8_t)DS_SOOTHE);
  n.sulk = DK_BEFORE;
  CHECK_EQ(duoPick(n, 12345), (uint8_t)DS_OVERNIGHT);
}

TEST(duo, c6_una_empieza_donde_acaba_la_otra) {
  const uint8_t CHAIN[][2] = { { DS_QUARREL, DS_SULK }, { DS_BUTT, DS_SULK }, { DS_SULK, DS_SORRY }, { DS_SULK, DS_SOOTHE }, { DS_SULK, DS_INCH },
                              { DS_SNATCH, DS_SULK }, { DS_SULK, DS_TIDY }, { DS_JEALOUS, DS_SORRY }, { DS_JEALOUS, DS_SOOTHE } };
  for (const auto &k : CHAIN)
    for (const DuoBody &a : { SMALL, MEDIUM, LARGE })
      for (const DuoBody &b : { SMALL, MEDIUM, LARGE }) {
        DuoCast c;
        c.a = a; c.b = b;
        c.level = 1;
        DuoFrame f, g;
        duoAt(c, k[0], duoMs(k[0], 0), f);
        duoAt(c, k[1], 0, g);
        for (int i = 0; i < 2; i++) {
          CHECK(f.a[i].x != 0 && abs(f.a[i].x - g.a[i].x) <= 2);
          CHECK_EQ(f.a[i].face, g.a[i].face);
        }
      }
}

TEST(duo, c6_acaban_bien) {  // las paces terminan juntos, mirando al niño y con un corazon poco antes
  for (uint8_t s : { DS_SORRY, DS_SOOTHE, DS_OVERNIGHT, DS_INCH, DS_TIDY }) {
    DuoCast c;
    c.a = c.b = MEDIUM;
    DuoFrame f;
    duoAt(c, s, duoMs(s, 0), f);
    CHECK(f.a[0].face == 0 && f.a[1].face == 0 && f.a[1].x - f.a[0].x < touching(c) + 50);
    bool heart = false;
    for (int t = duoMs(s, 0) - 2000; t < (int)duoMs(s, 0); t += 100) {
      duoAt(c, s, t, f);
      for (int i = 0; i < f.n; i++) heart |= f.p[i].id == DP_HEART;
    }
    CHECK(heart);
  }
}

TEST(duo, c6_cortada) {
  for (const Show &s : SHOWS) {
    DuoCast c;
    c.step = s.step;
    const uint32_t ms = duoMs(s.scene, s.step);
    CHECK(!duoDone(s.scene, s.step, 0) && !duoDone(s.scene, s.step, ms * 59 / 100) && duoDone(s.scene, s.step, ms * 60 / 100 + 1));
    for (uint32_t t = 0; t < ms; t += 290) {
      DuoFrame f, g;
      duoAt(c, s.scene, t, f);
      g = f;
      duoStop(g);
      CHECK_EQ(g.n, 0);
      for (int i = 0; i < 2; i++)
        CHECK(g.a[i].x == f.a[i].x && g.a[i].y == DUO_GROUND && g.a[i].act == PMD_IDLE && !g.a[i].lift && !g.a[i].lean && !g.a[i].sink && g.a[i].emote == DP_NONE);
    }
  }
}

// ---------- C7 ----------
static std::vector<std::vector<int>> bedOf(const DuoFrame &f) {  // lo que hay plantado: que, donde y como
  std::vector<std::vector<int>> r;
  for (int i = 0; i < f.n; i++) {
    const DuoProp &p = f.p[i];
    if (p.id == DP_BED || p.id == DP_SPROUT || (p.id == DP_VEG && p.frame < 2)) r.push_back({ p.id, p.id == DP_BED ? p.frame : 0, p.x, p.y });
  }
  return r;
}

TEST(duo, c7_cuatro_pasos) {
  const uint8_t MARK[4] = { DP_SEED, DP_WATER, DP_SPROUT, DP_VEG };  // lo suyo de cada paso
  for (int step = 0; step < 4; step++) {
    DuoCast c;
    c.step = step;
    uint32_t saw = 0;
    DuoFrame f;
    for (uint32_t t = 0; t < duoMs(DS_GARDEN, step); t += 50) {
      duoAt(c, DS_GARDEN, t, f);
      for (int i = 0; i < f.n; i++) saw |= 1u << f.p[i].id;
    }
    for (int k = 0; k < 4; k++) CHECK_EQ(saw >> MARK[k] & 1, (uint32_t)(k == step));
    CHECK_EQ(duoGardenNext(step, duoMs(DS_GARDEN, step)), (uint8_t)((step + 1) % 4));
    CHECK_EQ(duoGardenNext(step, duoMs(DS_GARDEN, step) / 2), (uint8_t)step);  // cortada: se repite
  }
}

TEST(duo, c7_el_bancal_sigue_igual_con_otro) {
  for (int step = 0; step < 4; step++) {
    DuoCast c, d;
    c.step = step;
    c.a = c.b = LARGE;
    d.step = (step + 1) % 4;  // el paso siguiente, con otros dos
    d.a = SMALL; d.b = MEDIUM;
    DuoFrame f, g;
    duoAt(c, DS_GARDEN, duoMs(DS_GARDEN, step) - 1, f);
    duoAt(d, DS_GARDEN, 0, g);
    DuoProp p[2];
    if (step < 2) CHECK(bedOf(f) == bedOf(g));  // tras brotar crece de noche; tras cosechar, tierra nueva
    g.n = duoGardenBed(d.step, true, p);  // y entre medias, lo mismo que al empezar
    CHECK_RANGE((int)g.n, 0, 2);
    for (int i = 0; i < g.n; i++) g.p[i] = p[i];
    DuoFrame h;
    duoAt(d, DS_GARDEN, 0, h);
    CHECK(bedOf(g) == bedOf(h));
    if (step == 2) {  // aun no ha crecido: el brote de antes
      g.n = duoGardenBed(3, false, p);
      for (int i = 0; i < g.n; i++) g.p[i] = p[i];
      CHECK(bedOf(g) == bedOf(f) && g.n == 2);
    }
  }
}

TEST(duo, c7_un_paso_al_dia) {  // asi, entre brotar y cosechar siempre pasa una noche
  DuoNow n;
  CHECK(duoWeight(n, DS_GARDEN) > 0);
  n.today[DS_GARDEN] = 1;
  CHECK_EQ(duoWeight(n, DS_GARDEN), 0);
}

// ---------- L: las de cada dia ----------
static bool has(const DuoFrame &f, uint8_t id) {
  for (int i = 0; i < f.n; i++)
    if (f.p[i].id == id) return true;
  return false;
}

TEST(duo, l1_la_siesta) {  // los dos dormidos a la vez un buen rato: los amigos, pegados; si no, cada uno en su lado
  for (int v = 0; v < 8; v++)
    for (uint16_t acts : { (uint16_t)(WALKS | 1 << PMD_SLEEP), WALKS }) {
      DuoCast c = castOf({ DS_NAP, 0, "" }, MEDIUM, MEDIUM, v);
      c.a.acts = c.b.acts = acts;
      int both = 0;
      for (uint32_t t = 0; t < duoMs(DS_NAP, 0); t += 50) {
        DuoFrame f;
        duoAt(c, DS_NAP, t, f);
        int zeds[2] = {};
        for (int i = 0; i < f.n; i++)
          if (f.p[i].id == DP_ZED) zeds[f.p[i].x > DUO_CX]++;
        const bool lying = acts == WALKS ? f.a[0].act == PMD_IDLE && f.a[1].act == PMD_IDLE && f.a[0].sink && f.a[1].sink : f.a[0].act == PMD_SLEEP && f.a[1].act == PMD_SLEEP;
        if (!lying) continue;
        both += 50;
        const int gap = f.a[1].x - f.a[0].x - touching(c);
        if (c.level == 3 ? gap > 8 : c.level == 2 ? gap > 18 : gap < 28) CHECK_MSG(false, "nivel " + std::to_string(c.level) + " hueco " + std::to_string(gap));
        if (t > 8000 && t < 10000) CHECK(zeds[0] && zeds[1]);
      }
      CHECK_MSG(both >= 3000, "toque " + std::to_string(c.trait) + ": " + std::to_string(both));
    }
}

TEST(duo, l1_dormidos_no_se_tapan) {  // tumbados, algunos ocupan mucho mas, y no por los dos lados igual
  for (int v = 0; v < 16; v++)
    for (const DuoBody &b : { SMALL, MEDIUM }) {
      DuoCast c = castOf({ DS_NAP, 0, "" }, b, MEDIUM, v & 7), d = c;
      c.mirror = d.mirror = v & 8;
      const int right = 30, left = 24;  // los mas largos que hay
      c.a.nap[!c.mirror] = right;       // el lado que da al otro
      c.b.nap[c.mirror] = left;
      d.a.nap[c.mirror] = d.b.nap[!c.mirror] = 35;  // y el de fuera, que da igual
      for (uint32_t t = 6600; t < 10800; t += 100) {
        DuoFrame f, g;
        duoAt(c, DS_NAP, t, f);
        duoAt(d, DS_NAP, t, g);
        const int far = abs(f.a[1].x - f.a[0].x), lie = (c.a.w + c.b.w) / 2 + right + left;
        CHECK_MSG(far >= lie - 8, "nivel " + std::to_string(c.level) + ": " + std::to_string(far - lie));
        if (c.level == 3) CHECK_MSG(far <= lie + 2 && abs(g.a[1].x - g.a[0].x) <= touching(c) + 8, "separados " + std::to_string(far - lie));  // pegados, pero sin taparse
      }
    }
}

TEST(duo, l2_cada_nivel_se_ve) {  // cuanto mas amigos, mas juntos acaban; y solo los amigos, con un corazon
  for (const Show &s : SHOWS) {
    if (!daily(s)) continue;
    int was = 9999, gap[4], hearts[4] = {};
    for (int level = 0; level < 4; level++) {
      DuoCast c = castOf(s, MEDIUM, MEDIUM, level);
      c.late = 0;
      DuoFrame f;
      duoAt(c, s.scene, duoMs(s.scene, s.step) - 900, f);
      gap[level] = f.a[1].x - f.a[0].x;
      if (gap[level] > was) CHECK_MSG(false, say(s, c, gap[level]));
      was = gap[level];
      for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 100) {
        duoAt(c, s.scene, t, f);
        hearts[level] += has(f, DP_HEART) || has(f, DP_HALVES);
      }
    }
    CHECK_MSG(gap[0] - gap[3] >= 20, std::string(s.name) + " " + std::to_string(gap[0]) + " " + std::to_string(gap[3]));
    CHECK_MSG(!hearts[0] && !hearts[1] && hearts[2] && hearts[3], s.name);
  }
}

TEST(duo, l2_el_toque_se_ve) {  // un caracter o un tipo, al menos en una version de cada escena
  std::map<int, int> seen;
  for (const Show &s : SHOWS) {
    if (!daily(s)) continue;
    DuoCast c = castOf(s, MEDIUM, MEDIUM, 2), d = c;
    d.trait = true;
    for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 100) {
      DuoFrame f, g;
      duoAt(c, s.scene, t, f);
      duoAt(d, s.scene, t, g);
      bool same = f.n == g.n;
      for (int i = 0; i < 2; i++) same &= f.a[i].x == g.a[i].x && f.a[i].act == g.a[i].act && f.a[i].lift == g.a[i].lift && f.a[i].lean == g.a[i].lean;
      for (int i = 0; same && i < f.n; i++) same &= f.p[i].id == g.p[i].id && f.p[i].frame == g.p[i].frame;
      seen[s.scene] += !same;
    }
  }
  for (int s = 0; s < DS_COUNT; s++) if (duoDaily(s)) CHECK_MSG(seen[s] >= 5, std::to_string(s));
}

TEST(duo, l2_la_hoja_la_lleva_alguien) {  // el rabo, siempre en la cabeza de uno; si no son amigos, se la da a B y se moja A
  for (const DuoBody &a : { SMALL, MEDIUM, LARGE })
    for (const DuoBody &b : { SMALL, MEDIUM, LARGE })
      for (int v = 0; v < 16; v++) {
        DuoCast c = castOf({ DS_LEAF, 0, "" }, a, b, v & 7);
        c.mirror = v & 8;
        int loose_ = 0, given = 0, shared = 0;
        for (uint32_t t = 0; t < duoMs(DS_LEAF, 0); t += 50) {
          DuoFrame f;
          duoAt(c, DS_LEAF, t, f);
          const DuoProp *leaf = nullptr;
          bool wet = false;
          for (int i = 0; i < f.n; i++) {
            if (f.p[i].id == DP_FROND) leaf = &f.p[i];
            if (f.p[i].id == DP_DROP) wet |= abs(f.p[i].x - f.a[0].x) < 20 && f.p[i].y <= DUO_GROUND - a.h + 20;
          }
          CHECK(leaf && !leaf->front);
          if (!leaf) return;
          bool held = false;
          for (int i = 0; i < 2; i++) {
            const DuoBody &m = i ? b : a;
            const int dy = leaf->y - (DUO_GROUND - m.h);
            held |= abs(leaf->x - f.a[i].x) <= m.w / 3 + 6 && dy >= 8 && dy <= 32;
          }
          loose_ = held ? 0 : loose_ + 50;
          if (loose_ > 600) { CHECK_MSG(false, "suelta: w " + std::to_string(a.w) + "+" + std::to_string(b.w) + " nivel " + std::to_string(c.level) + " t " + std::to_string(t)); break; }
          const int hw = duoSprite(DP_FROND, leaf->frame).w - 8;
          auto under = [&](int i) { return abs(leaf->x - f.a[i].x - f.a[i].face * (i ? b : a).w / 4) < hw; };  // la cabeza, que es lo que asoma por delante
          given += under(1) && !under(0) && wet;
          shared += t > 7000 && under(0) && under(1);
        }
        if (c.level < 2 && a.w < 100 && b.w < 100) {
          if (a.w == MEDIUM.w && b.w == MEDIUM.w) CHECK_MSG(given >= 20, "nivel " + std::to_string(c.level) + ": se la da " + std::to_string(given * 50) + " ms");
          CHECK_MSG(shared >= 40, "nivel " + std::to_string(c.level) + ": la comparten " + std::to_string(shared * 50) + " ms");
        }
      }
}

TEST(duo, l2_los_de_fuego_no_pisan_el_charco) {
  for (const DuoBody &b : { SMALL, MEDIUM })
    for (int v = 0; v < 8; v++) {
      DuoCast c = castOf({ DS_PUDDLE, 1, "" }, b, b, v);
      for (uint32_t t = 0; t < duoMs(DS_PUDDLE, 1); t += 50) {
        DuoFrame f;
        duoAt(c, DS_PUDDLE, t, f);
        for (int i = 0; i < f.n; i++)
          if (f.p[i].id == DP_PUDDLE)
            for (const DuoActor &o : f.a) CHECK(abs(o.x - f.p[i].x) - b.w / 2 >= duoSprite(DP_PUDDLE, f.p[i].frame).w - 4);
      }
    }
}

TEST(duo, l2_papeles) {  // quien hace de A, y como sale hoy
  auto set = [](uint8_t scene, uint8_t ta, uint8_t ya, uint8_t tb, uint8_t yb, uint8_t wx, DuoCast &c, int hour = 12, uint8_t snowman = 0) {
    DuoNow n;
    n.temperA = ta; n.typeA = ya; n.temperB = tb; n.typeB = yb; n.wx = wx; n.hour = hour; n.snowman = snowman;
    c = DuoCast();
    return duoSet(n, scene, c);
  };
  DuoCast c;
  CHECK(!set(DS_BALL, TP_CALM, 0, TP_CALM, 0, WX_CLEAR, c) && !c.trait && !c.step);
  CHECK(set(DS_BALL, TP_CALM, 0, TP_NAUGHTY, 0, WX_CLEAR, c) && c.trait);      // el travieso, el primero
  CHECK(!set(DS_NAP, TP_LAZY, 0, TP_CALM, 0, WX_CLEAR, c) && c.trait);
  CHECK(!set(DS_SKY, TP_FOODIE, 0, TP_CALM, 0, WX_CLEAR, c) && c.trait && c.step == 0);
  set(DS_SKY, TP_CALM, 0, TP_CALM, 0, WX_CLEAR, c, 22);
  CHECK(c.step == 1 && !c.trait);
  set(DS_SKY, TP_CALM, 0, TP_CALM, 0, WX_SNOW, c, 22);
  CHECK_EQ(c.step, 2);
  for (int k = 0; k < 4; k++) {
    set(DS_SNOWMAN, TP_CALM, 0, TP_CALM, 0, WX_SNOW, c, 12, k);
    CHECK_EQ(c.step, k);
  }
  CHECK(set(DS_SNOWMAN, TP_CALM, TY_FIRE, TP_CALM, TY_ICE, WX_SNOW, c) && c.trait);
  CHECK(set(DS_LEAF, TP_CALM, 0, TP_CALM, TY_WATER, WX_RAIN, c) && !c.trait);  // la lleva el de agua...
  CHECK(set(DS_LEAF, TP_CALM, TY_WATER, TP_CALM, TY_GRASS, WX_RAIN, c) && c.trait);  // ...y mejor aun el de planta, que le crece
  CHECK(set(DS_PUDDLE, TP_CALM, 0, TP_CALM, TY_WATER, WX_RAIN, c) && c.trait && c.step == 0);
  set(DS_PUDDLE, TP_CALM, TY_FIRE, TP_CALM, 0, WX_RAIN, c);
  CHECK_EQ(c.step, 1);
  CHECK(set(DS_HUDDLE, TP_CALM, TY_FIRE, TP_CALM, 0, WX_SNOW, c) && c.trait && c.step == 0);  // B es quien da calor
  CHECK(!set(DS_HUDDLE, TP_SHY, 0, TP_CALM, 0, WX_SNOW, c) && !c.trait);
  CHECK(set(DS_HUDDLE, TP_SHY, 0, TP_CALM, 0, WX_STORM, c) && c.trait && c.step == 1);        // y el miedoso
  CHECK(!set(DS_HUDDLE, TP_CALM, 0, TP_CALM, TY_FIRE, WX_STORM, c) && !c.trait);
  CHECK(set(DS_STROLL, TP_CALM, 0, TP_CALM, TY_GRASS, WX_CLEAR, c) && c.trait);
  c.step = 3; c.trait = false;
  CHECK(!duoSet(DuoNow(), DS_GARDEN, c) && c.step == 3 && !c.trait);  // a las demas no las toca
}

TEST(duo, l2_los_de_hielo_no_tiemblan_de_frio) {
  for (int ya = 0; ya < TY_COUNT; ya++)
    for (int yb = 0; yb < TY_COUNT; yb++)
      for (uint8_t scene : { DS_HUDDLE, DS_SNOWMAN }) {
        DuoNow n;
        n.wx = WX_SNOW; n.typeA = ya; n.typeB = yb;
        DuoCast c;
        c.a = c.b = MEDIUM;
        const bool swap = duoSet(n, scene, c);
        const int types[2] = { swap ? yb : ya, swap ? ya : yb };
        int shakes[2] = {};
        DuoFrame was, f;
        duoAt(c, scene, 0, was);
        for (uint32_t t = 50; t < 800; t += 50, was = f) {
          duoAt(c, scene, t, f);
          for (int i = 0; i < 2; i++) shakes[i] += abs(f.a[i].x - was.a[i].x) == 4;
        }
        for (int i = 0; i < 2; i++)
          if (types[i] == TY_ICE) CHECK_MSG(!shakes[i], std::to_string(scene) + ": tipos " + std::to_string(types[0]) + " y " + std::to_string(types[1]));
        if (scene == DS_HUDDLE && types[0] != TY_ICE) CHECK(shakes[0] >= 2);  // los demas, si
      }
  DuoNow n;
  n.wx = WX_SNOW;
  const int plain = duoWeight(n, DS_HUDDLE);
  n.typeA = TY_ICE; n.typeB = TY_FIRE;
  CHECK(duoWeight(n, DS_HUDDLE) < plain);  // a ninguno de los dos le hace falta
}

TEST(duo, l1_estrellas_con_el_patio_a_oscuras) {  // el 19 de diciembre a las 17:30 ya es de noche; el 21 de junio a las 20:30, no
  struct { int rise, set; } const DAYS[] = { { 476, 998 }, { 336, 1272 }, { 446, 1176 } };
  for (const auto &d : DAYS)
    for (int m = 0; m < 1440; m += 10) {
      DuoNow n;
      n.wx = WX_CLEAR; n.hour = m / 60;
      n.phase = PH_DAY;
      const int light = duoWeight(n, DS_SKY);
      n.phase = dayPhase(m, d.rise, d.set);
      DuoCast c;
      duoSet(n, DS_SKY, c);
      CHECK_MSG(c.step == (n.phase == PH_NIGHT), std::to_string(m / 60) + ":" + std::to_string(m % 60));
      CHECK(n.phase == PH_NIGHT ? duoWeight(n, DS_SKY) > light : duoWeight(n, DS_SKY) == light);
    }
}

TEST(duo, l4_el_ovillo_no_es_de_nadie) {  // ni rojo ni blanco
  for (int fr = 0; fr < 4; fr++) {
    const DuoSprite &d = duoSprite(DP_WOOL, fr);
    for (int i = 0; i < d.w * d.h; i++) {
      if (d.px[i] == DUO_CLEAR) continue;
      const uint8_t *c = DUO_PAL[d.px[i]];
      CHECK(!(c[0] > 190 && c[2] < 100) && !(c[0] > 200 && c[1] > 215 && c[2] > 190));
    }
  }
}

TEST(duo, l5_el_muneco_se_queda) {  // al empezar, lo que habia; si la cortan, lo que ya se veia; nunca se deshace
  auto standing = [](const DuoFrame &f, int &frame) {  // el cuerpo, en su sitio: 1 el cuerpo, 2 con cabeza...
    for (int i = 0; i < f.n; i++)
      if (f.p[i].id == DP_SNOWMAN) { frame = f.p[i].frame; return 2; }
    return 0;
  };
  DuoProp p[1];
  auto same = [](const DuoFrame &f, const DuoProp &q) {  // tal cual: sin dar la vuelta ni un salto
    for (int i = 0; i < f.n; i++)
      if (f.p[i].id == q.id) return f.p[i].frame == q.frame && f.p[i].x == q.x && f.p[i].y == q.y && f.p[i].flip == q.flip && !f.p[i].front;
    return false;
  };
  CHECK_EQ(duoSnowman(0, p), 0);
  for (int k = 0; k < 8; k++) {
    const int step = k & 3;
    DuoCast c;
    c.step = step;
    c.mirror = k & 4;
    c.a = LARGE;
    uint8_t was = step;
    const uint32_t ms = duoMs(DS_SNOWMAN, step);
    if (step) {
      DuoFrame f;
      duoAt(c, DS_SNOWMAN, 0, f);
      CHECK_EQ(duoSnowman(step, p), 1);
      CHECK_MSG(same(f, p[0]), "al empezar " + std::to_string(k));
    }
    for (uint32_t t = 0; t <= ms; t += 50) {
      const uint8_t now = duoSnowmanNext(step, t);
      CHECK(now >= was && now <= 3);
      was = now;
      DuoFrame f;
      duoAt(c, DS_SNOWMAN, t, f);
      int seen = -1, left = -1;
      const bool up = standing(f, seen);
      if (!up) continue;
      CHECK_EQ(duoSnowman(now, p), 1);
      f.p[0] = p[0];
      f.n = 1;
      standing(f, left);
      CHECK_MSG(left >= seen, "paso " + std::to_string(step) + " t " + std::to_string(t) + ": " + std::to_string(seen) + " y queda " + std::to_string(left));
    }
    CHECK_EQ(was, 3);
    DuoFrame f;  // y al acabar, entero
    duoAt(c, DS_SNOWMAN, ms, f);
    int seen = -1;
    CHECK_MSG(standing(f, seen) && duoSnowman(3, p) == 1 && same(f, p[0]), "al acabar " + std::to_string(k));
  }
}

TEST(duo, l5_lo_que_se_queda_no_estorba) {  // el bancal y el muñeco siguen ahi en todas las demas escenas
  struct Box { int x0, y0, x1, y1; };
  auto box = [](const DuoProp &p) { const DuoSprite &d = duoSprite(p.id, p.frame); return Box{ p.x - d.w, p.y - 2 * d.h, p.x + d.w, p.y }; };
  auto over = [](const Box &a, const Box &b) { return std::min(a.x1, b.x1) > std::max(a.x0, b.x0) ? std::min(a.y1, b.y1) - std::max(a.y0, b.y0) : 0; };  // filas que comparten
  DuoProp bed[2], man[1];
  CHECK_EQ(duoSnowman(3, man), 1);
  CHECK_EQ(duoGardenBed(3, true, bed), 2);
  for (const DuoProp &p : bed) CHECK(over(box(p), box(man[0])) <= 0);
  CHECK(bed[0].id == DP_BED && bed[0].y <= 338 && box(bed[0]).y0 >= DUO_GROUND);  // delante de sus pies; en todos los mapas hay suelo hasta ahi
  for (const Show &s : SHOWS) {
    if (s.scene == DS_GARDEN) continue;
    for (int v = 0; v < (touched(s) ? 8 : 4); v++) {
      const DuoCast c = castOf(s, MEDIUM, MEDIUM, v);
      for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 50) {
        DuoFrame f;
        duoAt(c, s.scene, t, f);
        for (int i = 0; i < f.n; i++) {
          const DuoProp &p = f.p[i];
          if (loose(p.id) || (s.scene == DS_SOOTHE && p.id == DP_HEART)) continue;  // el corazon viene del dedo
          if (over(box(p), box(bed[0])) > 2) CHECK_MSG(false, say(s, c, t) + " en el bancal, cosa " + std::to_string(p.id));
          const bool food = p.id == DP_BERRY || p.id == DP_HALF || p.id == DP_WOOL || p.id == DP_EGG || p.id == DP_FLOWER || p.id == DP_PUDDLE;
          if (food && over(box(p), box(man[0])) > 8) CHECK_MSG(false, say(s, c, t) + " por encima del muñeco, cosa " + std::to_string(p.id));
        }
      }
    }
  }
}

TEST(duo, l_nada_tapa_al_pequeno) {  // lo que va por delante, menos lo que vuela
  for (const Show &s : SHOWS)
    for (int v = 0; daily(s) && v < 8; v++)
      for (const DuoBody &big : { SMALL, LARGE })
        for (int who = 0; who < 2; who++) {
          const DuoCast c = castOf(s, who ? big : SMALL, who ? SMALL : big, v);
          int hid = 0;
          for (uint32_t t = 0; t < duoMs(s.scene, s.step); t += 50) {
            DuoFrame f;
            duoAt(c, s.scene, t, f);
            int most = 0;
            for (int i = 0; i < f.n; i++) {
              const DuoProp &p = f.p[i];
              if (!p.front || loose(p.id)) continue;
              const DuoSprite &d = duoSprite(p.id, p.frame);
              const DuoActor &o = f.a[who];
              const int w = std::min(p.x + d.w, o.x + SMALL.w / 2) - std::max(p.x - d.w, o.x - SMALL.w / 2), low = o.y - o.lift;
              const int h = std::min<int>(p.y, low) - std::max(p.y - d.h * 2, low - SMALL.h);
              if (w > 0 && h > 0) most = std::max(most, w * h * 100 / (SMALL.w * SMALL.h));
            }
            hid = most > 45 ? hid + 50 : 0;
            if (hid > 400) { CHECK_MSG(false, say(s, c, t) + " tapado " + std::to_string(most) + " %"); break; }
          }
        }
  CHECK(true);
}

// ---------- C8 ----------
static int choices(const DuoNow &n) {
  int k = 0;
  for (int s = 0; s < DS_COUNT; s++) k += duoWeight(n, s) > 0;
  return k;
}

static DuoNow someDay() {  // un dia cualquiera que pueda darse
  DuoNow n;
  n.level = rand() % 4; n.match = rand() % 10 - 3;
  n.temperA = rand() % TP_COUNT; n.temperB = rand() % TP_COUNT;
  n.typeA = rand() % TY_COUNT; n.typeB = rand() % TY_COUNT;
  n.wx = rand() % (WX_STORM + 1); n.hour = rand() % 24; n.season = rand() % 4;
  n.snow = n.season == SEASON_WINTER && rand() % 2; n.wet = rand() % 3 == 0; n.snowman = rand() % 4;
  n.quarrelOk = rand() % 2; n.egg = rand() % 2; n.fed = rand() % 2;
  n.roof = n.wx <= WX_CLOUDY && rand() % 5 == 0;  // en una cueva
  n.apart = rand() % 20 ? rand() % 3 : 3 + rand() % 9; n.pets = rand() % 20 ? rand() % 3 : 3; n.petsB = rand() % 2;
  return n;
}

// L3: sin contar lo que no siempre esta (el huevo, el bancal, las riñas), quitando las 4 ultimas quedan dos; con tormenta, una
TEST(duo, l3_siempre_hay_donde_elegir) {
  for (int level = 0; level < 4; level++)
    for (int wx = WX_UNKNOWN; wx <= WX_STORM; wx++)
      for (int hour = 0; hour < 24; hour++)
        for (int season = 0; season < 4; season++)
          for (int ground = 0; ground < 4; ground++)
            for (int who = 0; who < TP_COUNT * TY_COUNT; who++) {
              DuoNow n;
              n.level = level; n.wx = wx; n.hour = hour; n.season = season; n.snow = ground & 1; n.wet = ground & 2;
              n.temperA = who % TP_COUNT; n.temperB = (who + 5) % TP_COUNT; n.typeA = n.typeB = who / TP_COUNT;
              n.match = -3;
              n.today[DS_GARDEN] = 1;
              const int want = wx == WX_STORM ? 5 : 6, k = choices(n);
              if (k < want)
                CHECK_MSG(false, "nivel " + std::to_string(level) + " wx " + std::to_string(wx) + " h " + std::to_string(hour) + " estacion " + std::to_string(season) +
                                   " suelo " + std::to_string(ground) + ": " + std::to_string(k));
            }
  CHECK(true);
}

TEST(duo, l3_una_hora_a_una_por_minuto) {  // ninguna de las 4 ultimas, ni mas de 3 al dia si queda otra, ni un minuto sin nada
  srand(5);
  for (int day = 0; day < 3000; day++) {
    DuoNow n = someDay();
    std::vector<uint8_t> was;
    for (int i = 0; i < 60; i++) {
      const uint8_t s = duoPick(n, rand() * 32768u + rand());
      if (s >= DS_COUNT) { CHECK_MSG(false, "nada que hacer, wx " + std::to_string(n.wx)); return; }
      for (size_t k = 0; k < was.size() && k < 4; k++)
        if (was[k] == s) CHECK_MSG(false, "escena " + std::to_string(s) + " otra vez, wx " + std::to_string(n.wx));
      if (n.today[s] >= 3)
        for (int o = 0; o < DS_COUNT; o++) {
          DuoNow fresh = n;
          memset(fresh.today, 0, sizeof fresh.today);
          fresh.today[DS_GARDEN] = n.today[DS_GARDEN];
          if (duoWeight(fresh, o) && n.today[o] < 3) CHECK_MSG(false, "la " + std::to_string(s) + " ya iba por 3 y quedaba la " + std::to_string(o));
        }
      duoPlayed(n.log, s);
      n.today[s]++;
      was.insert(was.begin(), s);
    }
  }
  CHECK(true);
}

TEST(duo, c8_lo_que_no_toca_no_sale) {  // y L1: cada una con su tiempo
  srand(3);
  int got[DS_COUNT] = {};
  for (int i = 0; i < 300000; i++) {
    DuoNow n = someDay();
    for (uint8_t &v : n.today) v = rand() % 3;
    const uint8_t s = duoPick(n, rand() * 32768u + rand());
    if (s >= DS_COUNT) { CHECK(s < DS_COUNT); return; }
    got[s]++;
    const bool falls = n.wx >= WX_RAIN, rains = n.wx == WX_RAIN || n.wx == WX_STORM;
    bool ok = true;
    switch (s) {
      case DS_CHASE: case DS_BERRY: break;
      case DS_EGG: ok = n.egg; break;
      case DS_QUARREL: case DS_BUTT: ok = n.quarrelOk; break;
      case DS_SNATCH: ok = n.quarrelOk && n.level < 3; break;
      case DS_REUNION: ok = n.apart >= 3 && n.level; break;
      case DS_JEALOUS: ok = n.pets >= 3 && n.level; break;
      case DS_GARDEN: ok = !falls && !n.today[DS_GARDEN]; break;
      case DS_BALL: ok = !falls && !n.wet && !n.snow; break;
      case DS_NAP: ok = !falls; break;
      case DS_SKY: ok = !n.roof && (n.wx <= WX_CLOUDY || n.wx == WX_SNOW); break;  // nevando, miran un copo
      case DS_SNOWMAN: ok = n.wx == WX_SNOW || (n.snow && !rains); break;
      case DS_LEAF: ok = rains; break;
      case DS_PUDDLE: ok = rains || (n.wet && n.wx != WX_SNOW); break;
      case DS_HUDDLE: ok = n.wx >= WX_FOG || n.snow || n.season == SEASON_WINTER; break;
      case DS_STROLL: ok = n.wx != WX_STORM; break;
      case DS_SHY: { auto shy = [](uint8_t t) { return t == TP_SHY || t == TP_DREAMY || t == TP_CALM; }; ok = n.level < 2 && (shy(n.temperA) || shy(n.temperB)); break; }
      case DS_ALONE: ok = n.level < 2; break;
      case DS_MAIL: ok = n.level > 0; break;
      case DS_PETALS: ok = n.level > 0 && (n.season == SEASON_SPRING || n.ground & DG_FLOWERS); break;
      default: ok = false;
    }
    if (!ok) CHECK_MSG(false, "escena " + std::to_string(s) + " wx " + std::to_string(n.wx));
  }
  for (int s = 0; s < DS_COUNT; s++)
    if (s != DS_BABY && s != DS_FIRST && s != DS_SULK && s != DS_SORRY && s != DS_SOOTHE && s != DS_OVERNIGHT && s != DS_INCH && s != DS_TIDY) CHECK_MSG(got[s] > 1000, std::to_string(s));
  DuoNow n;
  n.met = false;
  for (int i = 0; i < 50; i++) CHECK_EQ(duoPick(n, rand()), (uint8_t)DS_FIRST);
}

TEST(duo, c8_pesos) {
  DuoNow n;
  n.level = 2; n.temperA = TP_CALM; n.temperB = TP_CALM; n.quarrelOk = true;
  auto w = [&](uint8_t s) { return duoWeight(n, s); };
  const int chase = w(DS_CHASE), berry = w(DS_BERRY), garden = w(DS_GARDEN), all = chase + berry + garden + w(DS_QUARREL) + w(DS_BUTT);
  CHECK(w(DS_QUARREL) > 0 && w(DS_QUARREL) * 100 < all * 10);  // pocas riñas
  n.temperA = TP_LIVELY;
  CHECK(w(DS_CHASE) > chase);
  n.temperA = TP_LAZY;
  CHECK(w(DS_CHASE) < chase);
  n.temperA = TP_FOODIE;
  CHECK(w(DS_BERRY) > berry);
  n.temperA = TP_CALM;
  n.hour = 23;
  CHECK(w(DS_CHASE) < chase && w(DS_GARDEN) < garden);
  n.hour = 12;
  n.fed = true;
  CHECK(w(DS_BERRY) > berry);
  n.fed = false;
  n.today[DS_CHASE] = 1;
  CHECK(w(DS_CHASE) < chase && w(DS_BERRY) == berry);
  const int once = w(DS_CHASE);
  n.today[DS_CHASE] = 2;
  CHECK(w(DS_CHASE) < once && w(DS_CHASE) > 0);
  n.today[DS_CHASE] = 3;
  CHECK_EQ(w(DS_CHASE), 0);
  n.today[DS_CHASE] = 0;
  // cada cual, la suya
  const struct { uint8_t scene, wx, temper, type; } LIKES[] = {
    { DS_BALL, WX_CLEAR, TP_NAUGHTY, 0 }, { DS_NAP, WX_CLEAR, TP_LAZY, 0 }, { DS_SNOWMAN, WX_SNOW, TP_CALM, TY_ICE }, { DS_LEAF, WX_RAIN, TP_CALM, TY_GRASS },
    { DS_PUDDLE, WX_RAIN, TP_CALM, TY_WATER }, { DS_HUDDLE, WX_SNOW, TP_CALM, TY_FIRE }, { DS_HUDDLE, WX_STORM, TP_SHY, 0 },
    { DS_MAIL, WX_CLEAR, TP_EARNEST, 0 }, { DS_MAIL, WX_CLEAR, TP_PROUD, 0 }, { DS_PETALS, WX_CLEAR, TP_GENTLE, 0 }, { DS_PETALS, WX_CLEAR, TP_DREAMY, 0 }, { DS_PETALS, WX_CLEAR, TP_CALM, TY_GRASS },
    { DS_PETALS, WX_CLEAR, TP_CALM, TY_FAIRY },
  };
  for (const auto &k : LIKES) {
    DuoNow p;
    p.level = 2; p.temperA = p.temperB = TP_CALM; p.wx = k.wx;
    const int plain = duoWeight(p, k.scene);
    p.temperB = k.temper; p.typeB = k.type;
    CHECK_MSG(plain > 0 && duoWeight(p, k.scene) > plain, std::to_string(k.scene));
  }
  int before = 9999;
  for (n.level = 0; n.level < 4; n.level++) {  // cuanto mas amigos, menos riñas
    CHECK(w(DS_QUARREL) < before);
    before = w(DS_QUARREL);
  }
}

TEST(duo, quien_empieza_y_cuanto_tarda) {
  CHECK(duoLeads(TP_LIVELY, 900, TP_SHY, 1) && !duoLeads(TP_SHY, 1, TP_LIVELY, 900));
  CHECK(duoLeads(TP_CALM, 1, TP_PROUD, 2) && !duoLeads(TP_CALM, 2, TP_PROUD, 1));  // igual de lanzados: el de numero menor
  for (int t = 0; t < TP_COUNT; t++)
    for (int l = 0; l < 4; l++) {
      CHECK_RANGE((int)duoLate(t, l), 0, 600);
      if (l) CHECK(duoLate(t, l) <= duoLate(t, l - 1));
    }
  CHECK(duoLate(TP_SHY, 0) > duoLate(TP_LIVELY, 0));
}

TEST(duo, medir_el_cuerpo) {
  // de frente 6x8; de perfil 8x8 con el hocico hacia la derecha a media altura
  uint8_t idle[10 * 10], walk[12 * 10];
  memset(idle, 0xFF, sizeof idle);
  memset(walk, 0xFF, sizeof walk);
  for (int y = 1; y < 9; y++) {
    for (int x = 2; x < 8; x++) idle[y * 10 + x] = 1;
    for (int x = 2; x < (y == 5 ? 10 : 8); x++) walk[y * 12 + x] = 1;
  }
  DuoBody b = duoBody(idle, 10, 10, walk, 12, 10, 3, WALKS);
  CHECK_EQ(b.h, 24);
  CHECK_EQ(b.w, 24);
  CHECK_EQ(b.hand, 12);
  CHECK_EQ(b.acts, WALKS);
  CHECK_EQ(b.tail, 0);
  walk[6 * 12] = walk[6 * 12 + 1] = 1;  // ahora, con cola
  b = duoBody(idle, 10, 10, walk, 12, 10, 3, WALKS);
  CHECK_EQ(b.w, 24);
  CHECK_EQ(b.tail, 6);
  CHECK(!b.nap[0] && !b.nap[1]);
  uint8_t nap[16 * 8];  // tumbado: de 1 a 15, y el centro en 8
  memset(nap, 0xFF, sizeof nap);
  for (int x = 1; x < 14; x++) nap[7 * 16 + x] = 1;
  b = duoBody(idle, 10, 10, walk, 12, 10, 3, WALKS, nap, 16, 8);
  CHECK(b.w == 24 && b.nap[0] == 21 - 12 && b.nap[1] == 18 - 12);
  b = duoBody(idle, 10, 10, nullptr, 0, 0, 2, 1);
  CHECK_EQ(b.h, 16);
  CHECK_EQ(b.w, 12);
}

// ---------- la hoja de cada escena, para mirarla ----------
static void png(const std::string &path, const std::vector<uint8_t> &rgb, int w, int h) {
  FILE *f = fopen(path.c_str(), "wb");
  if (!f) { CHECK_MSG(false, path); return; }
  auto be = [](std::string &s, uint32_t v) { for (int i = 24; i >= 0; i -= 8) s += (char)(v >> i); };
  auto chunk = [&](const char *type, const std::string &d) {
    std::string s(type);
    s += d;
    uint32_t crc = ~0u;
    for (uint8_t b : s) { crc ^= b; for (int k = 0; k < 8; k++) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0); }
    std::string o;
    be(o, d.size());
    o += s;
    be(o, ~crc);
    fwrite(o.data(), 1, o.size(), f);
  };
  std::string head, raw, z = "\x78\x01";
  be(head, w); be(head, h);
  head += std::string("\x08\x02\x00\x00\x00", 5);
  uint32_t a = 1, b = 0;
  for (int y = 0; y < h; y++) { raw += '\0'; raw.append((const char *)&rgb[y * w * 3], w * 3); }
  for (uint8_t v : raw) { a = (a + v) % 65521; b = (b + a) % 65521; }
  for (size_t i = 0; i < raw.size(); i += 65535) {  // sin comprimir
    size_t n = std::min<size_t>(65535, raw.size() - i);
    z += (char)(i + n == raw.size());
    z += (char)n; z += (char)(n >> 8); z += (char)~n; z += (char)(~n >> 8);
    z.append(raw, i, n);
  }
  be(z, b << 16 | a);
  fwrite("\x89PNG\r\n\x1a\n", 1, 8, f);
  chunk("IHDR", head);
  chunk("IDAT", z);
  chunk("IEND", "");
  fclose(f);
}

TEST(duo, hojas) {
  const char *dir = getenv("DUO_SHEET");
  if (!dir) return;
  static const uint8_t GRASS[3] = { 103, 168, 66 }, WHITE[3] = { 250, 250, 250 };
  const DuoBody SIZES[3] = { MEDIUM, SMALL, LARGE };
  static Raster r;
  for (const Show &s : SHOWS)
    for (int v = 0; v < 3; v++) {
      DuoCast c;
      c.a = SIZES[v];
      c.b = MEDIUM;
      c.step = s.step;
      c.level = v == 1 ? 0 : 2;
      const int ms = duoMs(s.scene, s.step), per = s.scene == DS_BABY && !s.step ? 1000 : 330, n = (ms + per - 1) / per, cols = 6, rows = (n + cols - 1) / cols;
      const int W = cols * (RW + 2), H = rows * (RH + 2);
      std::vector<uint8_t> out(W * H * 3, 0);
      for (int k = 0; k < n; k++) {
        DuoFrame f;
        duoAt(c, s.scene, k * per, f);
        draw(r, c, f, GRASS);
        for (int i = 0; i < k * per * RW / ms; i++) dot(r, i, RH - 2, WHITE);  // por donde va
        for (int y = 0; y < RH; y++) memcpy(&out[((k / cols * (RH + 2) + y) * W + k % cols * (RW + 2)) * 3], r.c[y], RW * 3);
      }
      png(std::string(dir) + "/" + s.name + (v == 1 ? "_small" : v == 2 ? "_large" : "") + ".png", out, W, H);
    }
}
