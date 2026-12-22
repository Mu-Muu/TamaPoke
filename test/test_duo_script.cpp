// Lo que tienen para escribirse las escenas nuevas (duo_script.h y duo.h): pisar por delante o por detras, cruzarse, dar vueltas,
// atacar, las condiciones, las caricias, una vez al dia y como hacen las paces. Con guiones de prueba: ninguno sale en el juego.
#include "framework.h"
#include "../duo_script.h"
#include "../holiday.h"
#include "../persona.h"
#include "../rel.h"
#include "../travel.h"
#include "../yard.h"
#include <algorithm>
#include <set>
#include <vector>
class String;
#include "../sdmon.h"

static const uint16_t STAND = 1 << PMD_IDLE, WALKS = STAND | 1 << PMD_WALKL | 1 << PMD_WALKR, FULL = WALKS | 1 << PMD_POSE | 1 << PMD_ATTACK;

static DuoBody body(int w, int h, int hand) {
  DuoBody b;
  b.w = w; b.h = h; b.hand = hand; b.acts = WALKS;
  return b;
}
static const DuoBody SIZES[] = { body(28, 27, 12), body(68, 75, 30), body(180, 138, 78) };  // como en test_duo.cpp

template <size_t N> static Script play(const Beat (&b)[N], uint16_t ms) { return { DS_BERRY, 0, b, nullptr, (uint8_t)N, 0, ms }; }

static void everyCast(const std::function<void(const DuoCast &)> &f) {
  for (const DuoBody &a : SIZES)
    for (const DuoBody &b : SIZES)
      for (uint16_t acts : { STAND, WALKS, FULL })
        for (int v = 0; v < 4; v++) {
          DuoCast c;
          c.a = a; c.b = b;
          c.a.acts = c.b.acts = acts;
          c.mirror = v & 1;
          c.late = v & 2 ? 600 : 0;
          f(c);
        }
}
static std::string say(const DuoCast &c, uint32_t t) {
  return "w " + std::to_string(c.a.w) + "+" + std::to_string(c.b.w) + " acts " + std::to_string(c.a.acts) + " espejo " + std::to_string(c.mirror) + " t " + std::to_string(t);
}
static bool overlap(const DuoCast &c, const DuoFrame &f) { return abs(f.a[1].x - f.a[0].x) < (c.a.w + c.b.w) / 2 - 6 - 4; }  // como c1

// nadie sale (ni lo recoloca yardClamp al pintar), ni salta, ni tapa al otro sin permiso
static void onStage(const DuoCast &c, const Script &s) {
  DuoFrame was;
  for (uint32_t t = 0; t <= s.ms; t += 20) {
    DuoFrame f;
    duoPlay(c, s, t, f);
    for (int i = 0; i < 2; i++) {
      const DuoActor &o = f.a[i];
      float x = o.x, y = o.y;
      yardClamp(x, y);
      if (o.x < 122 || o.x > 326 || fabsf(x - o.x) > 1 || fabsf(y - o.y) > 1) CHECK_MSG(false, say(c, t) + " sale");
      if (t && (abs(o.x - was.a[i].x) > 6 || abs(o.y - was.a[i].y) > 3)) CHECK_MSG(false, say(c, t) + " salta");
    }
    if (overlap(c, f) && !f.pass) CHECK_MSG(false, say(c, t) + " encima");
    was = f;
  }
  CHECK(true);
}

// ---------- 1: delante, detras y cruzarse ----------
static const Beat LANES[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, NEAR }, { 1000, A, LANE, 8 }, { 1000, B, LANE, -8 }, { 1200, A, WALK, NEAR }, { 2000, B, HOP, 2 },
  { 6000, AB, LANE, 0 }, { 6000, AB, LOOK, 0 },
};
TEST(duo_script, delante_y_detras) {
  everyCast([](const DuoCast &c) {
    const Script s = play(LANES, 8000);
    onStage(c, s);
    DuoFrame f;
    duoPlay(c, s, 900, f);
    CHECK(f.a[0].y == DUO_GROUND && f.a[1].y == DUO_GROUND);
    duoPlay(c, s, 5900, f);
    CHECK_MSG(f.a[0].y - f.a[1].y == 16, say(c, 5900));  // render.ino pinta antes al de menos y: B, y A encima
    duoPlay(c, s, 7000, f);
    CHECK(f.a[0].y == DUO_GROUND && f.a[1].y == DUO_GROUND);
    CHECK(!f.pass);
  });
}

TEST(duo_script, en_la_orilla_tampoco_salen) {  // y el de delante sigue delante
  static const Beat EDGE[] = {
    { 0, A, AT, SIDE }, { 0, B, AT, SIDE }, { 0, A, LANE, 127 }, { 0, B, LANE, -127 }, { 1500, A, RUN, TOUCH }, { 3500, A, STEP, SIDE }, { 3500, B, RUN, TOUCH },
    { 7000, A, LANE, -14 }, { 7000, B, LANE, 14 }, { 8500, B, RUN, SIDE },
  };
  everyCast([](const DuoCast &c) {
    const Script s = play(EDGE, 11000);
    onStage(c, s);
    for (uint32_t t = 0; t <= s.ms; t += 50) {
      DuoFrame f;
      duoPlay(c, s, t, f);
      const int d = f.a[0].y - f.a[1].y;
      if (t < 7000 ? d != 2 * LANE_MAX : t > 8200 && d != -2 * LANE_MAX) CHECK_MSG(false, say(c, t) + " " + std::to_string(d));
    }
  });
}

TEST(duo_script, correrse_no_corta_el_gesto) {  // lo mismo sin los LANE: solo cambia la y, y lo que lleva va con el
  static const Beat PLAIN_[] = { { 0, A, AT, SIDE }, { 0, B, AT, NEAR }, { 1200, A, WALK, NEAR }, { 2000, B, HOP, 2 }, { 6000, AB, LOOK, 0 } };
  static const Clip HELD[] = { { 0, 8000, DP_BERRY, HA, 0, 1, 0, 0, 0, 0 }, { 0, 8000, DP_ASK, TB, 0, 1, 0, 0, 0, 0 } };
  Script s = play(LANES, 8000), p = play(PLAIN_, 8000);
  s.c = p.c = HELD;
  s.nc = p.nc = 2;
  everyCast([&](const DuoCast &c) {
    for (uint32_t t = 0; t < 8000; t += 50) {
      DuoFrame f, g;
      duoPlay(c, s, t, f);
      duoPlay(c, p, t, g);
      for (int i = 0; i < 2; i++) {
        const DuoActor &o = f.a[i], &q = g.a[i];
        if (o.x != q.x || o.act != q.act || o.ms != q.ms || o.face != q.face || o.lift != q.lift || o.lean != q.lean || o.sink != q.sink) CHECK_MSG(false, say(c, t));
        const DuoProp &h = f.p[f.n - 2 + i], &k = g.p[g.n - 2 + i];
        if (h.x != k.x || abs(h.y - k.y - (o.y - DUO_GROUND)) > 1) CHECK_MSG(false, say(c, t) + " lo que lleva");
      }
    }
    CHECK(true);
  });
}

TEST(duo_script, se_cambian_el_sitio) {
  static const Beat SWAP[] = {
    { 0, A, AT, NEAR }, { 0, B, AT, NEAR }, { 300, A, LANE, 8 }, { 300, B, LANE, -8 }, { 700, A | PASS, RUN, NEAR }, { 1000, B | PASS | LATE, RUN, NEAR },
    { 5000, A, LOOK, 1 }, { 5300, B, LOOK, 1 }, { 6000, AB, STEP, APART }, { 7000, AB, LOOK, -1 }, { 8000, AB, LOOK, 1 },
  };
  everyCast([](const DuoCast &c) {
    const Script s = play(SWAP, 9000);
    onStage(c, s);
    const int right = c.mirror ? -1 : 1;
    int covered = 0;
    for (uint32_t t = 0; t < s.ms; t += 50) {
      DuoFrame f;
      duoPlay(c, s, t, f);
      covered += overlap(c, f);
      if (f.pass != (t >= 700 && t < 5300)) CHECK_MSG(false, say(c, t) + " solo mientras dura ese gesto");
    }
    CHECK_MSG(covered > 0, say(c, 0));
    DuoFrame f;
    duoPlay(c, s, 600, f);
    CHECK((f.a[1].x - f.a[0].x) * right > 0 && f.a[0].face == right && f.a[1].face == -right);
    duoPlay(c, s, 5900, f);  // ya cruzados, se miran...
    CHECK_MSG((f.a[1].x - f.a[0].x) * right < 0 && f.a[0].face == -right && f.a[1].face == right, say(c, 5900));
    const int gap = abs(f.a[1].x - f.a[0].x);
    duoPlay(c, s, 7900, f);  // ...se apartan cada uno por su lado nuevo, y se dan la espalda
    CHECK_MSG(abs(f.a[1].x - f.a[0].x) >= gap && (f.a[1].x - f.a[0].x) * right < 0 && f.a[0].face == right && f.a[1].face == -right, say(c, 7900));
  });
}

TEST(duo_script, pasa_uno_solo_y_vuelve) {  // B no se mueve: mira a A cuando esta a un lado y cuando esta al otro
  static const Beat OVER[] = {
    { 0, A, AT, SIDE }, { 0, B, AT, TOUCH }, { 0, A, LANE, 10 }, { 500, A | PASS, WALK, SIDE }, { 900, B, LOOK, 1 }, { 6000, B, LOOK, 1 }, { 6400, A | PASS, WALK, SIDE }, { 12000, B, LOOK, 1 },
  };
  DuoCast c;
  c.a = SIZES[0]; c.b = SIZES[0];
  const Script s = play(OVER, 13000);
  onStage(c, s);
  DuoFrame f;
  duoPlay(c, s, 1000, f);
  CHECK(f.a[0].x < f.a[1].x && f.a[1].face == -1);  // aun no ha pasado
  duoPlay(c, s, 6300, f);
  CHECK(f.a[0].x > f.a[1].x && f.a[1].face == 1);
  duoPlay(c, s, 12900, f);
  CHECK(f.a[0].x < f.a[1].x && f.a[1].face == -1);
}

TEST(duo_script, cruzados_el_corazon_no_se_hace_un_lio) {  // cada mitad, del lado de quien la pone
  static const Beat B_[] = { { 0, A | PASS, AT, NEAR }, { 0, B | PASS, AT, NEAR }, { 100, AB, LOOK, 1 } };
  static const Clip C_[] = { { 0, 2000, DP_HALVES, PAIR, 0, 1, 0, -8, -24, 0 }, { 0, 2000, DP_HALVES, PAIR, 1, 1, 0, 8, -24, 0 } };
  Script s = play(B_, 2000);
  s.c = C_;
  s.nc = 2;
  DuoCast c;
  DuoFrame f;
  duoPlay(c, s, 1900, f);  // ya sin los puntitos de volverse
  CHECK(f.n == 2 && f.a[0].x > f.a[1].x);
  CHECK(f.p[0].frame == 1 && f.p[1].frame == 0 && f.p[0].x == f.p[1].x + 16);
}

TEST(duo_script, sin_pass_no_se_cruzan) {
  static const Beat NO[] = { { 0, A, AT, SIDE }, { 0, B, AT, SIDE }, { 300, A, LANE, 8 }, { 300, B, LANE, -8 }, { 700, A, RUN, TOUCH }, { 1000, B, RUN, TOUCH }, { 5000, AB, HUG, 1 } };
  everyCast([](const DuoCast &c) {
    const Script s = play(NO, 6000);
    onStage(c, s);
    DuoFrame f;
    for (uint32_t t = 0; t < 6000; t += 50) {
      duoPlay(c, s, t, f);
      if (f.pass || overlap(c, f)) CHECK_MSG(false, say(c, t));
    }
  });
  for (int scene = DS_CHASE; scene <= DS_STROLL; scene++)  // en las que ya estaban nadie tiene permiso, ni se sale de la linea
    for (int step = 0; step < 4; step++)
      for (uint32_t t = 0; t < duoMs(scene, step); t += 100) {
        DuoCast c;
        c.step = step;
        DuoFrame f;
        duoAt(c, scene, t, f);
        if (f.pass || f.a[0].flash || f.a[1].flash || f.a[0].y != DUO_GROUND || f.a[1].y != DUO_GROUND) CHECK_MSG(false, "escena " + std::to_string(scene));
      }
}

// ---------- 2: dar vueltas y atacar ----------
TEST(duo_script, dar_vueltas) {
  static const Beat TURN[] = { { 0, A, AT, NEAR }, { 0, B, AT, NEAR }, { 1000, AB, SPIN, 2 }, { 4000, AB, LOOK, 0 } };
  everyCast([](const DuoCast &c) {
    const Script s = play(TURN, 5000);
    onStage(c, s);
    std::vector<int> seen;
    int last = 9, lean = 0;
    uint32_t since = 0;
    for (uint32_t t = 1000; t < 4000; t += 10) {
      DuoFrame f;
      duoPlay(c, s, t, f);
      const DuoActor &o = f.a[0];
      CHECK(f.a[1].face == -o.face);  // en espejo
      CHECK((c.a.acts >> o.act & 1) && o.act == (c.a.acts == STAND || !o.face ? PMD_IDLE : o.face > 0 ? PMD_WALKR : PMD_WALKL));
      if (c.a.acts == STAND && o.face) lean += o.lean * o.face > 0;  // sin dibujo de andar, se balancea
      if (o.face == last) continue;
      CHECK(!since || t - since >= 350);  // C2
      seen.push_back(last = o.face);
      since = t;
    }
    const int k = c.mirror ? -1 : 1;
    CHECK(seen == std::vector<int>({ -k, 0, k, -k, 0, k }));  // dos vueltas, y se queda mirando al otro
    if (c.a.acts == STAND) CHECK(lean > 100);
  });
}

TEST(duo_script, atacar_solo_hacia_la_pantalla) {
  static const Beat HIT[] = { { 0, A, AT, NEAR }, { 0, B, AT, NEAR }, { 1000, A, STRIKE, 1 }, { 2500, AB, STRIKE, 2 }, { 6000, AB, LOOK, 1 } };
  everyCast([](const DuoCast &cast) {
    DuoCast c = cast;
    c.b.atk = 1200;
    const Script s = play(HIT, 7000);
    onStage(c, s);
    const bool art = c.a.acts == FULL;
    std::set<int> flash[2];
    int hits[2] = {}, lift[2] = {};
    for (uint32_t t = 0; t < s.ms; t += 20) {
      DuoFrame f;
      duoPlay(c, s, t, f);
      for (int i = 0; i < 2; i++) {
        const DuoActor &o = f.a[i];
        const bool mine = t < 6000 && t >= (i ? 2500 : 1000);
        if (mine) CHECK(o.face == 0);
        if (o.act == PMD_ATTACK) { CHECK(art && mine && o.face == 0 && !o.flash && o.ms < (i ? c.b : c.a).atk); hits[i]++; }
        if (o.flash) { CHECK(!art && mine && o.act == PMD_IDLE && o.flash <= 100); flash[i].insert(o.flash); }
        lift[i] += o.lift > 0;
      }
    }
    if (art) CHECK(hits[0] == 3 * 840 / 20 && hits[1] == 2 * 1200 / 20 && !lift[0] && !lift[1]);  // enteros: ni uno a medias
    else CHECK(!hits[0] && !hits[1] && lift[0] > 20 && lift[1] > 20 && flash[0].size() > 20 && flash[1].size() > 20);  // un saltito y el destello
  });
}

// ---------- 3: condiciones ----------
static RelPet pet_(int dex) {
  RelPet p;
  p.dex = dex;
  p.born = 1700000000u + dex;
  return p;
}
TEST(duo_script, cuanto_hace_que_no_se_ven) {
  std::vector<RelRec> v(REL_MAX);
  RelTable t;
  t.rec = v.data();
  const RelPet a = pet_(1), b = pet_(25), c = pet_(4);
  CHECK_EQ(relApart(t, a, b, 100), 0);  // nunca
  relMeet(t, a, b, 100);
  auto lejos = [&](uint16_t day) { DuoNow n; n.apart = relApart(t, b, a, day); return duoLongTime(n); };  // da igual el orden
  CHECK(!lejos(100) && !lejos(101));
  CHECK(!lejos(102));  // 2 dias, no
  CHECK(lejos(103));   // 3, si
  CHECK(lejos(400));
  CHECK_EQ(relApart(t, a, b, 103), 3);
  CHECK(!lejos(99));  // el reloj ha ido hacia atras
  CHECK_EQ(relApart(t, a, c, 103), 0);  // con cada uno, lo suyo
  relMeet(t, a, b, 103);
  CHECK(!lejos(103));
}

TEST(duo_script, condiciones) {
  DuoNow n;
  CHECK(!duoFeast(n) && !duoLongTime(n) && !duoAutumn(n) && !duoJealous(n) && !n.ground);
  for (int h = HOL_NONE + 1; h < HOL_COUNT; h++) { n.holiday = h; CHECK(duoFeast(n)); }
  for (int s = 0; s < 4; s++)
    for (int g = 0; g < 8; g++) { n.season = s; n.ground = g; CHECK_EQ(duoAutumn(n), s == SEASON_AUTUMN && g & DG_TREES); }
  for (int g = -1; g <= GR_SKY; g++) {
    CHECK_EQ((duoGround(g) & DG_TREES) != 0, g == -1 || g == GR_FOREST);  // -1: en casa
    CHECK_EQ((duoGround(g) & DG_FLOWERS) != 0, g == GR_MEADOW);
    CHECK_EQ((duoGround(g) & DG_DIG) != 0, g == GR_SWAMP || g == GR_FARM || g == GR_SHORE || g == GR_CAVE);
  }
}

// ---------- 4: caricias ----------
TEST(duo_script, tres_caricias_seguidas) {
  DuoPets p;
  uint32_t t = 0xFFFFFF00u;  // y con millis() a punto de dar la vuelta
  auto celos = [&]() { DuoNow n; n.pets = duoPets(p, t); return duoJealous(n); };
  auto toca = [&](int who, uint32_t ms) { t += ms; duoPetted(p, who, t); };
  CHECK_EQ(duoPets(p, t), 0);
  toca(0, 0);
  toca(0, 1000);
  CHECK(!celos());  // con 2, no
  toca(0, 1000);
  CHECK(celos() && p.who == 0);  // con 3, si
  toca(1, 1000);
  CHECK(!celos() && duoPets(p, t) == 1 && p.who == 1);  // al otro: desde cero
  toca(0, 1000);
  CHECK_EQ(duoPets(p, t), 1);
  toca(0, 1000);
  toca(0, DUO_PETS_MS - 1);
  CHECK(celos());
  t += DUO_PETS_MS;  // un buen rato sin tocarlo
  CHECK(!celos() && duoPets(p, t) == 0);
  toca(0, 0);
  CHECK_EQ(duoPets(p, t), 1);
  for (int i = 0; i < 300; i++) toca(0, 10);
  CHECK(celos());  // ni da la vuelta
}

TEST(duo_script, tres_caricias_adelantan_la_escena) {
  for (uint32_t t : { 1000000u, 0xFFFFFF00u }) {  // y con millis() a punto de dar la vuelta
    const uint32_t next = t + 45000;
    DuoPets p;
    for (int i = 1; i <= 6; i++) {
      duoPetted(p, 1, t += 500);
      CHECK_EQ(duoPetsNext(p, t, next), i == DUO_PETS ? t + DUO_PETS_WAIT : next);  // y una vez: si no, seguir tocandolo los tendria siempre empezando
    }
    for (int i = 1; i <= 6; i++) {  // al otro, y al otro: se cuenta desde cero, pero la tanda es la misma y no adelanta mas
      duoPetted(p, i <= 3 ? 0 : 1, t += 500);
      CHECK_EQ(duoPets(p, t), (i - 1) % 3 + 1);
      CHECK_EQ(duoPetsNext(p, t, next), next);
    }
    t += DUO_PETS_MS;
    for (int i = 0; i < 4; i++) duoPetted(p, 0, t += 500);  // la tercera, cuando no podian (no se llama); la cuarta vale
    CHECK_EQ(duoPetsNext(p, t, next), t + DUO_PETS_WAIT);
    for (uint32_t antes : { t - 500, t + 500 }) {  // si ya iba a salir antes, no se retrasa
      DuoPets q;
      for (int i = 0; i < DUO_PETS; i++) duoPetted(q, 0, t);
      CHECK_EQ(duoPetsNext(q, t, antes), antes);
    }
    t += DUO_PETS_MS;  // un buen rato sin tocarlo: otra tanda
    for (int i = 1; i <= DUO_PETS; i++) {
      duoPetted(p, 0, t);
      CHECK_EQ(duoPetsNext(p, t, t + 45000), t + (i == DUO_PETS ? DUO_PETS_WAIT : 45000));
    }
    DuoNow n;
    n.pets = duoPets(p, t + DUO_PETS_WAIT + 3500);  // cuando sale, aun se acuerdan
    CHECK(duoJealous(n));
  }
}

// ---------- 5: una vez al dia con cada pareja ----------
TEST(duo_script, una_vez_al_dia_con_cada_pareja) {
  DuoOnce o;
  auto pesa = [&](uint16_t day, int a, int b, uint8_t scene = DS_CHASE) {  // como duNow
    DuoNow n;
    if (duoOnceDone(o, day, a, b, scene)) n.today[scene] = DUO_DONE;
    return duoWeight(n, scene);
  };
  CHECK(pesa(100, 1, 25) > 0);
  duoOnceMark(o, 100, 1, 25, DS_CHASE);
  CHECK_EQ(pesa(100, 1, 25), 0);  // la segunda, no
  CHECK_EQ(pesa(100, 25, 1), 0);  // ni cambiando de compañero
  CHECK(pesa(100, 1, 26) > 0 && pesa(100, 1, 25, DS_BERRY) > 0);  // otra pareja, u otra escena, si
  uint64_t v;
  memcpy(&v, &o, sizeof v);  // apagada y encendida
  o = DuoOnce();
  memcpy(&o, &v, sizeof v);
  CHECK_EQ(pesa(100, 1, 25), 0);
  CHECK(pesa(101, 1, 25) > 0);  // al dia siguiente, otra vez
  duoOnceMark(o, 100, 1, 26, DS_CHASE);
  duoOnceMark(o, 100, 1, 26, DS_CHASE);  // apuntarla dos veces no gasta dos sitios
  duoOnceMark(o, 100, 1, 27, DS_CHASE);
  CHECK(!pesa(100, 1, 25) && !pesa(100, 1, 26) && !pesa(100, 1, 27));
  duoOnceMark(o, 101, 1, 25, DS_CHASE);
  CHECK(!pesa(101, 1, 25) && pesa(101, 1, 26) > 0);
  for (int s = 0; s <= DS_STROLL; s++) CHECK(!duoOnceADay(s));  // las que ya estaban, como siempre
}

TEST(duo_script, una_vez_al_dia_solo_cabe_una) {  // tres marcas, tres amigos al dia: antes de apuntar otra hay que hacerle sitio (duo.h)
  int n = 0;
  for (int s = 0; s < DS_COUNT; s++) n += duoOnceADay(s);
  CHECK(n <= 1);
}

TEST(duo_script, hecha_no_sale_ni_aunque_no_quede_otra) {
  DuoNow n;
  for (uint8_t &v : n.today) v = 3;
  CHECK(duoPick(n, 1) != DS_NONE);
  for (uint8_t &v : n.today) v = DUO_DONE;
  for (uint32_t r = 0; r < 50; r++) CHECK_EQ(duoPick(n, r), (uint8_t)DS_NONE);
}

// ---------- las listas ----------
TEST(duo_script, cual_es_cual) {
  const std::set<int> DAILY = { DS_BALL, DS_NAP, DS_SKY, DS_SNOWMAN, DS_LEAF, DS_PUDDLE, DS_HUDDLE, DS_STROLL };
  for (int s = 0; s < DS_COUNT; s++) {
    if (s <= DS_STROLL) CHECK_EQ(duoDaily(s), DAILY.count(s) > 0);
    DuoCast c;
    c.step = 3;
    const bool swap = duoSet(DuoNow(), s, c);
    CHECK_EQ(c.step != 3, duoDaily(s));  // a las demas, duoSet ni las toca, tengan el numero que tengan
    CHECK(duoDaily(s) || (!swap && !c.trait));
    if (s <= DS_STROLL) CHECK(!duoReunion(s));
    for (int level = 0; level < 4; level++) {
      if (s <= DS_STROLL) CHECK_EQ(duoIsQuarrel(s, level), s == DS_QUARREL || (s == DS_BUTT && level < 2));
      CHECK_EQ(duoAfter(s, level, false) == DS_SULK, duoIsQuarrel(s, level));
    }
  }
  CHECK(!duoDaily(DS_NONE) && !duoIsQuarrel(DS_NONE, 0));
}

// ---------- 6: las paces, segun el caracter ----------
TEST(duo_script, las_paces_segun_el_caracter) {
  const std::set<int> SLOW = { TP_SHY, TP_CALM, TP_DREAMY, TP_LAZY }, GIFT = { TP_FOODIE, TP_GENTLE, TP_BRAVE, TP_EARNEST };
  auto way = [&](int t) { return SLOW.count(t) ? PEACE_SLOW : GIFT.count(t) ? PEACE_GIFT : PEACE_PLAY; };
  for (int a = 0; a < TP_COUNT; a++)
    for (int b = 0; b < TP_COUNT; b++) {
      std::set<int> got;
      for (uint32_t r = 0; r < 20; r++) got.insert(duoPeaceWay(DS_QUARREL, a, b, r));
      CHECK(got == std::set<int>({ way(a), way(b) }));  // la de uno o la del otro, y ninguna mas
    }
  for (int w = 0; w < PEACE_COUNT; w++) {
    CHECK(duoIsPeace(duoPeace(w)));
    for (int level = 0; level < 4; level++) CHECK_EQ(duoAfter(duoPeace(w), level, false), (uint8_t)DS_NONE);
  }
  CHECK(duoIsPeace(DS_SOOTHE) && duoIsPeace(DS_OVERNIGHT) && !duoIsPeace(DS_SULK) && !duoIsPeace(DS_QUARREL) && !duoIsPeace(DS_CHASE));
}

TEST(duo_script, la_elegida_es_la_que_sale) {  // otra cualquiera hace de escena nueva
  CHECK_EQ(duoAfter(DS_SULK, 1, false, DS_BERRY), (uint8_t)DS_BERRY);
  CHECK_EQ(duoAfter(DS_SULK, 1, true, DS_BERRY), (uint8_t)DS_SOOTHE);  // si ayuda el niño, la suya
  DuoNow n;
  n.sulk = DK_NOW;
  n.peace = DS_BERRY;
  for (uint32_t r = 0; r < 20; r++) CHECK_EQ(duoPick(n, r), (uint8_t)DS_BERRY);
  n.helped = true;
  CHECK_EQ(duoPick(n, 3), (uint8_t)DS_SOOTHE);
  n.sulk = DK_BEFORE;
  CHECK_EQ(duoPick(n, 3), (uint8_t)DS_OVERNIGHT);
}
