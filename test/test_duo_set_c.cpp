// Las cuatro de duo_set_c.h: el reencuentro, la baya robada, los celos y recogerlo todo. Lo que tienen de suyo; lo que vale para
// todas (C1-C8) lo mira test_duo.cpp, que ya las lleva en SHOWS.
#include "framework.h"
#include "../duo.h"
#include "../persona.h"
#include "../weather.h"
#include <algorithm>
#include <set>
class String;
#include "../sdmon.h"

static const uint16_t STAND = 1 << PMD_IDLE, WALKS = STAND | 1 << PMD_WALKL | 1 << PMD_WALKR;
static DuoBody body(int w, int h, int hand) {
  DuoBody b;
  b.w = w; b.h = h; b.hand = hand; b.acts = WALKS;
  return b;
}
static const DuoBody SIZES[] = { body(28, 27, 12), body(68, 75, 30), body(180, 138, 78) };  // como en test_duo.cpp

static void everyCast(const std::function<void(const DuoCast &)> &f) {
  for (const DuoBody &a : SIZES)
    for (const DuoBody &b : SIZES)
      for (uint16_t acts : { STAND, WALKS })
        for (int v = 0; v < 8; v++) {
          DuoCast c;
          c.a = a; c.b = b;
          c.a.acts = c.b.acts = acts;
          c.level = v & 3;
          c.trait = v & 4;
          f(c);
        }
}
static std::string say(const DuoCast &c, uint32_t t) {
  return "w " + std::to_string(c.a.w) + "+" + std::to_string(c.b.w) + " acts " + std::to_string(c.a.acts) + " nivel " + std::to_string(c.level) + " t " + std::to_string(t);
}
static DuoFrame at(const DuoCast &c, uint8_t scene, uint32_t t) { DuoFrame f; duoAt(c, scene, t, f); return f; }
static const DuoProp *find(const DuoFrame &f, uint8_t id) {
  for (int i = 0; i < f.n; i++)
    if (f.p[i].id == id) return &f.p[i];
  return nullptr;
}
static int gap(const DuoCast &c, const DuoFrame &f) { return f.a[1].x - f.a[0].x - (c.a.w + c.b.w) / 2 + 6; }  // 0: se tocan

// ---------- cuando salen ----------
TEST(duo_set_c, el_reencuentro_a_los_tres_dias) {
  for (int level = 0; level < 4; level++)
    for (int apart = 0; apart < 10; apart++)
      for (uint32_t r = 0; r < 300; r++) {
        DuoNow n;
        n.level = level; n.apart = apart;
        const bool want = level && apart >= 3;  // 2 dias, no; 3, si. Entre desconocidos, nunca
        CHECK_EQ(duoPick(n, r * 7919) == DS_REUNION, want);  // y es lo primero
        CHECK_EQ(duoWeight(n, DS_REUNION) > 0, want);
      }
  for (int s = 0; s < DS_COUNT; s++) CHECK_EQ(duoReunion(s), s == DS_REUNION);  // al contar, duos.ino pone apart a 0: una por visita
  CHECK(!duoIsQuarrel(DS_REUNION, 1) && duoAfter(DS_REUNION, 1, false) == DS_NONE);
}

TEST(duo_set_c, los_celos_a_la_tercera_caricia) {
  srand(7);
  for (int i = 0; i < 20000; i++) {
    DuoNow n;
    n.level = rand() % 4; n.temperA = rand() % TP_COUNT; n.temperB = rand() % TP_COUNT; n.wx = rand() % (WX_STORM + 1); n.hour = rand() % 24;
    n.quarrelOk = rand() % 2; n.egg = rand() % 2; n.fed = rand() % 2; n.pets = rand() % 6; n.petsB = rand() % 2; n.apart = rand() % 5;
    const bool want = n.level && n.pets >= 3;
    if ((duoPick(n, rand()) == DS_JEALOUS) != want) CHECK_MSG(false, "nivel " + std::to_string(n.level) + " caricias " + std::to_string(n.pets));
  }
  DuoNow n;
  n.pets = 3;
  duoPlayed(n.log, DS_JEALOUS);
  for (uint8_t s : { DS_SORRY, DS_CHASE, DS_BERRY, DS_BALL }) {  // de las 4 ultimas: ahora no, y ni siquiera adelanta otra (duosPetted mira este peso)
    CHECK(!duoWeight(n, DS_JEALOUS) && duoPick(n, 5) != DS_JEALOUS);
    duoPlayed(n.log, s);
  }
  CHECK_EQ(duoPick(n, 5), (uint8_t)DS_JEALOUS);
  n.sulk = DK_NOW;  // reñidos: antes, las paces
  CHECK_EQ(duoPick(n, 5), (uint8_t)DS_SORRY);
  n.sulk = DK_OK;
  n.met = false;
  CHECK_EQ(duoPick(n, 5), (uint8_t)DS_FIRST);
}

TEST(duo_set_c, los_celos_acaban_en_las_paces) {
  for (int level = 0; level < 4; level++) {
    CHECK(!duoIsQuarrel(DS_JEALOUS, level));  // no gasta la riña del dia, ni quita puntos
    CHECK_EQ(duoAfter(DS_JEALOUS, level, false), (uint8_t)DS_SORRY);
    CHECK_EQ(duoAfter(DS_JEALOUS, level, true), (uint8_t)DS_SOOTHE);  // el niño toca al celoso
  }
}

TEST(duo_set_c, de_todas_las_rinas_a_todas_las_paces) {
  for (int s = 0; s < DS_COUNT; s++)
    for (int level = 0; level < 4; level++) {
      if (!duoIsQuarrel(s, level)) continue;
      CHECK_EQ(duoAfter(s, level, false), (uint8_t)DS_SULK);
      for (int a = 0; a < TP_COUNT; a++)
        for (int b = 0; b < TP_COUNT; b++)
          for (uint32_t r = 0; r < 2; r++) {
            const uint8_t p = duoPeace(duoPeaceWay(s, a, b, r));
            CHECK(duoIsPeace(p) && duoAfter(DS_SULK, level, false, p) == p && duoAfter(p, level, false) == DS_NONE);
            if (s == DS_SNATCH) CHECK_EQ(p, (uint8_t)DS_SORRY);  // la baya robada, siempre con otra baya
          }
    }
  for (int level = 0; level < 4; level++) CHECK(duoIsQuarrel(DS_SNATCH, level));
  CHECK(duoIsPeace(DS_TIDY) && duoPeace(PEACE_PLAY) == DS_TIDY);
  std::set<int> got;
  for (uint32_t r = 0; r < 2; r++) got.insert(duoPeace(duoPeaceWay(DS_QUARREL, TP_LIVELY, TP_PROUD, r)));
  CHECK(got == std::set<int>({ DS_TIDY }));
  DuoNow n;  // y sin riña no se sortea
  CHECK_EQ(duoWeight(n, DS_TIDY), 0);
}

TEST(duo_set_c, la_baya_robada_solo_si_pueden_renir) {
  DuoNow n;
  n.temperA = n.temperB = TP_CALM;
  CHECK_EQ(duoWeight(n, DS_SNATCH), 0);
  n.quarrelOk = true;
  int was = 9999;
  for (n.level = 0; n.level < 4; n.level++) {
    const int w = duoWeight(n, DS_SNATCH);
    CHECK(w < was && (w > 0) == (n.level < 3));  // los inseparables no se roban
    was = w;
  }
  n.level = 1;
  const int plain = duoWeight(n, DS_SNATCH);
  for (int t : { TP_FOODIE, TP_NAUGHTY }) { n.temperB = t; CHECK_EQ(duoWeight(n, DS_SNATCH), plain * 2); }
}

TEST(duo_set_c, papeles) {
  auto set = [](uint8_t scene, int ta, int tb, bool petsB, DuoCast &c) {
    DuoNow n;
    n.temperA = ta; n.temperB = tb; n.pets = 3; n.petsB = petsB;
    c = DuoCast();
    return duoSet(n, scene, c);
  };
  DuoCast c;
  CHECK(set(DS_SNATCH, TP_CALM, TP_FOODIE, false, c) && set(DS_SNATCH, TP_LIVELY, TP_NAUGHTY, false, c));  // roba el gloton, o el travieso
  CHECK(!set(DS_SNATCH, TP_NAUGHTY, TP_FOODIE, false, c) && !set(DS_SNATCH, TP_FOODIE, TP_CALM, false, c) && !set(DS_SNATCH, TP_CALM, TP_CALM, false, c));
  CHECK(!set(DS_JEALOUS, TP_CALM, TP_PROUD, false, c) && !c.trait);  // A es siempre el de las caricias; el toque, segun como sea el otro
  CHECK(set(DS_JEALOUS, TP_CALM, TP_PROUD, true, c) && c.trait);
  CHECK(!set(DS_JEALOUS, TP_PROUD, TP_GENTLE, false, c) && c.trait);
  CHECK(set(DS_JEALOUS, TP_PROUD, TP_GENTLE, true, c) && !c.trait);
}

// ---------- lo que se ve ----------
TEST(duo_set_c, se_reencuentran) {
  everyCast([](const DuoCast &c) {
    DuoFrame f = at(c, DS_REUNION, 1400);
    int ticks[2] = {};
    for (int i = 0; i < f.n; i++)
      if (f.p[i].id == DP_TICKS) ticks[f.p[i].x > (f.a[0].x + f.a[1].x) / 2]++;
    CHECK_MSG(ticks[0] == 1 && ticks[1] == 1 && f.a[0].face == 1 && f.a[1].face == -1, say(c, 1400));  // los dos a la vez
    std::set<int> a, b;
    for (uint32_t t = 3150; t < 5500; t += 50) {  // dan vueltas, en espejo
      f = at(c, DS_REUNION, t);
      a.insert(f.a[0].face); b.insert(f.a[1].face);
      CHECK(f.a[0].face == -f.a[1].face);
    }
    CHECK(a.size() == 3 && b.size() == 3);
    const DuoFrame g = at(c, DS_REUNION, 7000);
    const DuoProp *h = find(g, DP_HEART);
    CHECK_MSG(h && (h->frame == 1) == (c.level >= 2), say(c, 7000));  // el corazon grande, los amigos
    CHECK_MSG(gap(c, g) <= (c.a.w > 100 || c.b.w > 100 ? 45 : 16), say(c, 7000) + " hueco " + std::to_string(gap(c, g)));
    if (c.a.w < 100 && c.b.w < 100) CHECK_EQ(at(c, DS_REUNION, 3000).a[1].x != at(c, DS_REUNION, 2200).a[1].x, c.level >= 2);  // corren los dos, o solo A
  });
}

TEST(duo_set_c, se_lleva_la_baya) {  // de la boca de uno a la del otro, y queda media
  everyCast([](const DuoCast &c) {
    auto held = [&](const DuoFrame &f, uint8_t id, int who, uint32_t t) {
      const DuoProp *p = find(f, id);
      const DuoActor &o = f.a[who];
      const DuoBody &m = who ? c.b : c.a;
      const int side = who ? -1 : t < 2300 ? 1 : -1;  // A huye hacia su orilla
      const int dx = p ? (p->x - o.x) * side - m.hand : 999, dy = p ? p->y - (o.y - o.lift - m.h * 42 / 100) : 999;
      if (dx < -6 || dx > 22 || dy < -4 || dy > 48) CHECK_MSG(false, say(c, t) + " " + std::to_string(dx) + "," + std::to_string(dy));
    };
    for (uint32_t t = 0; t < duoMs(DS_SNATCH, 0); t += 50) {
      const DuoFrame f = at(c, DS_SNATCH, t);
      CHECK((find(f, DP_BERRY) != nullptr) == (t < 4100) && (find(f, DP_HALF) != nullptr) == (t >= 4100));
      if (t < 2300) held(f, DP_BERRY, 1, t);
      else if (t >= 2700) held(f, t < 4100 ? DP_BERRY : DP_HALF, 0, t);
      else CHECK(find(f, DP_BERRY)->x < f.a[1].x);  // por el camino
    }
    const int before = at(c, DS_SNATCH, 2250).a[1].x, after = at(c, DS_SNATCH, 3300).a[1].x;
    CHECK_MSG(before - after >= 20, say(c, 3300));  // lo persigue dos pasos
    CHECK(gap(c, at(c, DS_SNATCH, 1950)) <= 18);  // y llegaba a la boca
  });
}

TEST(duo_set_c, tiene_celos) {
  everyCast([](const DuoCast &c) {
    int lift = 0;
    for (uint32_t t = 0; t < duoMs(DS_JEALOUS, 0); t += 50) {
      const DuoFrame f = at(c, DS_JEALOUS, t);
      if (t < 4500) CHECK(f.a[0].face == 0);  // A, a lo suyo: con el niño
      if (t < 4100) CHECK(f.a[1].face == -1);
      if (t > 4300) CHECK_MSG(f.a[1].face == 1, say(c, t));  // y B ya no se vuelve
      if (t > 1700 && t < 3100) lift = std::max<int>(lift, f.a[1].lift);
      if (t > 600 && t < 4000) CHECK(find(f, DP_HEART) != nullptr);
      if (t > 4900) CHECK(find(f, DP_CLOUD) != nullptr);
    }
    CHECK_EQ(lift > 0, !c.trait);  // el callado solo agacha la cabeza
    const int near = gap(c, at(c, DS_JEALOUS, 6000)), far = gap(c, at(c, DS_JEALOUS, 4000));
    CHECK_MSG(near >= 0 && near <= far && (c.a.w > 100 || near < far), say(c, 6000));  // A se le arrima
  });
}

TEST(duo_set_c, lo_recogen_todo) {
  everyCast([](const DuoCast &c) {
    auto threads = [&](uint32_t t) { const DuoFrame f = at(c, DS_TIDY, t); int n = 0; for (int i = 0; i < f.n; i++) n += f.p[i].id == DP_STRAND; return n; };
    CHECK(threads(0) == 4 && threads(5900) == 4 && threads(7100) == 0);
    CHECK(find(at(c, DS_TIDY, duoMs(DS_TIDY, 0) - 1), DP_WOOL) != nullptr);
    const DuoFrame bump = at(c, DS_TIDY, 3600);
    const int heads = bump.a[0].x + c.a.w / 2 + bump.a[0].lean * 3 - (bump.a[1].x - c.b.w / 2 + bump.a[1].lean * 3);
    if (c.a.acts != STAND) CHECK_RANGE(heads, 4, 12);  // solo se tocan las cabezas, como en DS_BUTT
    CHECK(find(at(c, DS_TIDY, 3900), DP_TICKS) != nullptr);
    std::set<int> faces;
    for (uint32_t t = 7050; t < 9400; t += 50) faces.insert(at(c, DS_TIDY, t).a[0].face);
    CHECK_EQ(faces.size(), 3u);
  });
}

TEST(duo_set_c, nada_tapa_al_pequeno) {  // como l_nada_tapa_al_pequeno, que solo mira las de cada dia
  for (uint8_t s : { DS_REUNION, DS_SNATCH, DS_JEALOUS, DS_TIDY })
    everyCast([&](const DuoCast &c) {
      int hid[2] = {};
      for (uint32_t t = 0; t < duoMs(s, 0); t += 50) {
        const DuoFrame f = at(c, s, t);
        for (int who = 0; who < 2; who++) {
          const DuoBody &b = who ? c.b : c.a;
          const DuoActor &o = f.a[who];
          int most = 0;
          for (int i = 0; i < f.n; i++) {
            const DuoProp &p = f.p[i];
            if (!p.front || p.id == DP_DUST || p.id == DP_SPARK || p.id == DP_CRUMB || p.id == DP_TALK || p.id == DP_STRAND) continue;
            const DuoSprite &d = duoSprite(p.id, p.frame);
            const int w = std::min(p.x + d.w, o.x + b.w / 2) - std::max(p.x - d.w, o.x - b.w / 2), low = o.y - o.lift;
            const int h = std::min<int>(p.y, low) - std::max(p.y - d.h * 2, low - b.h);
            if (w > 0 && h > 0) most = std::max(most, w * h * 100 / (b.w * b.h));
          }
          hid[who] = most > 45 ? hid[who] + 50 : 0;
          if (hid[who] > 400) { CHECK_MSG(false, std::to_string(s) + " " + say(c, t) + " tapado " + std::to_string(most) + " %"); return; }
        }
      }
    });
  CHECK(true);
}
