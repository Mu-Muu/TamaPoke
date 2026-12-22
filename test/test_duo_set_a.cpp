// Las cinco de duo_set_a.h: que pasa en cada una. Lo que vale para todas (duran lo suyo, no se salen, no parpadea...) esta en
// test_duo.cpp, que las reproduce con las demas.
#include "framework.h"
#include "../duo.h"
#include "../holiday.h"
#include "../persona.h"
#include "../sport.h"
#include <map>
#include <set>
#include <vector>
class String;
#include "../sdmon.h"

static const uint16_t WALKS = 1 << PMD_IDLE | 1 << PMD_WALKL | 1 << PMD_WALKR;
static DuoBody body(int w, int h, int hand, uint16_t acts = WALKS) {
  DuoBody b;
  b.w = w; b.h = h; b.hand = hand; b.acts = acts;
  return b;
}
static const DuoBody SIZES[] = { body(28, 27, 12), body(68, 75, 30), body(180, 138, 78) };  // como en test_duo.cpp

static void everyCast(int from, int to, const std::function<void(const DuoCast &)> &f) {  // de nivel from a to
  for (const DuoBody &a : SIZES)
    for (const DuoBody &b : SIZES)
      for (int level = from; level <= to; level++)
        for (int v = 0; v < 8; v++) {
          DuoCast c;
          c.a = a; c.b = b;
          c.level = level;
          c.late = v & 1 ? 600 : 0;
          c.trait = v & 2;
          if (v & 4) c.a.acts = c.b.acts = 1 << PMD_IDLE;
          f(c);
        }
}
static DuoFrame at(const DuoCast &c, uint8_t scene, uint32_t t) {
  DuoFrame f;
  duoAt(c, scene, t, f);
  return f;
}
static int count(const DuoFrame &f, uint8_t id) {
  int n = 0;
  for (int i = 0; i < f.n; i++) n += f.p[i].id == id;
  return n;
}
static const DuoProp *find(const DuoFrame &f, uint8_t id) {
  for (int i = 0; i < f.n; i++)
    if (f.p[i].id == id) return &f.p[i];
  return nullptr;
}
static std::string say(const DuoCast &c, uint32_t t) {
  return "w " + std::to_string(c.a.w) + "+" + std::to_string(c.b.w) + " nivel " + std::to_string(c.level) + " tarde " + std::to_string(c.late) + " t " + std::to_string(t);
}
static const int APART_TAIL = 44;  // hasta donde cabe la cola: APART, donde los deja el enfado
static int apart(const DuoFrame &f) { return f.a[1].x - f.a[0].x; }

// ---------- lo que pasa ----------
TEST(duo_set_a, a_quiere_saludar_y_no_se_atreve) {
  everyCast(0, 1, [](const DuoCast &c) {
    int caught = 0, note = 0, seen = -1, nod = 0;
    for (uint32_t t = 0; t < duoMs(DS_SHY, 0); t += 20) {
      const DuoFrame f = at(c, DS_SHY, t);
      caught += t > 2600 && t < 3400 && f.a[1].face == -1 && f.a[0].face == -1;  // B lo mira, y A mira a otro lado
      if (count(f, DP_TUNE)) {
        if (!note++) CHECK(f.a[1].face == 0);  // canta bajito cuando B esta a lo suyo...
      }
      if (note && seen < 0 && f.a[1].face == -1) seen = t;  // ...y ahora si le oye
      nod += t > 7300 && t < 7900 && f.a[1].sink && f.a[1].face == -1;
    }
    CHECK_MSG(caught >= 35 && note > 50 && seen > 5200 && nod > 10, say(c, seen));
    if (c.a.w < 100) CHECK_MSG(apart(at(c, DS_SHY, 2000)) < apart(at(c, DS_SHY, 0)) && apart(at(c, DS_SHY, 5000)) < apart(at(c, DS_SHY, 2000)), say(c, 0));  // dos veces, dos pasos
    CHECK_EQ(at(c, DS_SHY, 0).a[1].x, at(c, DS_SHY, 9400).a[1].x);  // B no se mueve de su sitio
  });
}

TEST(duo_set_a, a_cada_uno_a_lo_suyo) {
  everyCast(0, 1, [](const DuoCast &c) {
    int peek[2] = {}, both = 0, first = -1, away = 0;
    for (uint32_t t = 0; t < duoMs(DS_ALONE, 0); t += 20) {
      const DuoFrame f = at(c, DS_ALONE, t);
      const bool a = f.a[0].face == 1, b = f.a[1].face == -1;
      CHECK(t < 7700 ? count(f, DP_NOTE) <= 1 : t >= 8700 || count(f, DP_NOTE) == 2);  // cada uno tararea a solas, y al final los dos
      if (t < 5000) {  // antes, nunca a la vez
        CHECK(!(a && b));
        peek[0] += a; peek[1] += b;
      } else if (t < 6700) {
        both += a && b;
        if (a && b && first < 0) first = t;
        away += f.a[0].face == -1 && f.a[1].face == 1;
      }
    }
    CHECK_MSG(peek[0] >= 30 && peek[1] >= 30 && both >= 40 && away >= 30, say(c, both));  // 0,6 s cada uno; se pillan, y los dos disimulan
    const int was = apart(at(c, DS_ALONE, 0)), now = apart(at(c, DS_ALONE, 8700));
    CHECK_MSG(now <= was, say(c, now));
    if (c.a.w < 100 && c.b.w < 100) CHECK_RANGE(was - now, 30, 42);  // un poco mas cerca los dos
    CHECK_EQ(count(at(c, DS_ALONE, 8700), DP_HEART), 0);
  });
}

TEST(duo_set_a, a_una_carta_para_ti) {
  everyCast(1, 3, [](const DuoCast &c) {
    int letters = 0, sheet = 0, shy = 0, love = 0;
    for (uint32_t t = 0; t < duoMs(DS_MAIL, 0); t += 20) {
      const DuoFrame f = at(c, DS_MAIL, t);
      CHECK(count(f, DP_LETTER) + count(f, DP_SHEET) <= 1);  // la misma: o cerrada, o abierta
      if (const DuoProp *p = find(f, DP_LETTER)) {
        letters++;
        if (t < 2900) CHECK(abs(p->x - f.a[0].x) < abs(p->x - f.a[1].x) || c.a.w > c.b.w);  // la trae A
      }
      if (const DuoProp *p = find(f, DP_SHEET)) {
        sheet++;
        CHECK_MSG(f.a[1].x - p->x == c.b.w / 2 + 12 || f.a[1].x - p->x == c.b.w / 2 + 13, say(c, t));  // y la lee B, delante de el
        shy += f.a[0].face == -1;
      }
      const bool heart = count(f, DP_HEART), hollow = count(f, DP_HOLLOW);
      love += heart || hollow;
      if (c.level < 2 ? heart : hollow) CHECK_MSG(false, say(c, t));  // los amigos, un corazon entero
    }
    CHECK_MSG(letters > 150 && sheet > 100 && shy > 60 && love > 50, say(c, 0));
    CHECK(apart(at(c, DS_MAIL, 9400)) <= apart(at(c, DS_MAIL, 6000)));
  });
}

TEST(duo_set_a, a_la_flor_hace_cosquillas) {
  everyCast(1, 3, [](const DuoCast &c) {
    int head = 0, most = 0, hops = 0;
    for (uint32_t t = 0; t < duoMs(DS_PETALS, 0); t += 20) {
      const DuoFrame f = at(c, DS_PETALS, t);
      CHECK_EQ(count(f, DP_FLOWER), 1);
      CHECK_EQ(find(f, DP_FLOWER)->frame, t < 4100 ? 0 : 1);  // luego, sin petalos
      if (t < 4100) CHECK_EQ(count(f, DP_PETAL), 0);  // hasta que estornuda
      most = std::max(most, count(f, DP_PETAL));
      if (t > 5700 && t < 7700) {
        bool on = false;
        for (int i = 0; i < f.n; i++)
          on |= f.p[i].id == DP_PETAL && abs(f.p[i].x - f.a[1].x) <= 10 && abs(f.p[i].y - (DUO_GROUND - c.b.h)) <= 14;
        head += on;
      }
      hops += t > 7800 && f.a[0].lift && f.a[1].lift;
    }
    CHECK_MSG(head == 99 && hops > 40, say(c, head));  // la lleva puesta, y se rien a la vez
    CHECK_EQ(most, c.trait ? 8 : 5);
    for (int who = 0; who < 2; who++) {  // la flor cabe entre los dos
      const DuoFrame f = at(c, DS_PETALS, 3000);
      CHECK_MSG(abs(f.a[who].x - DUO_CX) - (who ? c.b : c.a).w / 2 >= duoSprite(DP_FLOWER, 0).w - 4, say(c, 3000));
    }
  });
}

TEST(duo_set_a, a_poquito_a_poco) {
  everyCast(0, 3, [](const DuoCast &cast) {
    for (int tail : { 0, 24, 51 }) {
      DuoCast c = cast;
      c.a.tail = c.b.tail = tail;
      int was = 9999;
      std::set<int> stops;
      const int touch = (c.a.w + c.b.w) / 2 - 6;
      for (uint32_t t = 0; t < 7300; t += 20) {  // de espaldas, y cada vez mas cerca
        const DuoFrame f = at(c, DS_INCH, t);
        CHECK(!(f.a[0].face == 1 && f.a[1].face == -1));  // aun no se han mirado los dos
        CHECK(apart(f) <= was);
        was = apart(f);
        if (c.a.w + c.b.w < 200 && tail <= APART_TAIL && apart(f) - touch < 2 * tail - 2) CHECK_MSG(false, say(c, t) + " se pisan la cola");
        stops.insert(at(c, DS_INCH, t + 200).a[0].x - f.a[0].x ? 0 : f.a[0].x);
      }
      stops.erase(0);
      if (!tail && c.a.w < 150) CHECK_MSG(stops.size() >= 4, say(c, stops.size()));  // tres pasitos, parando entre uno y otro
      if (c.a.w + c.b.w < 200 && tail <= APART_TAIL) CHECK_RANGE(was - touch, 2 * tail, 2 * tail + 2);  // y se tocan
      const DuoFrame turn = at(c, DS_INCH, 7500), end = at(c, DS_INCH, 10200);
      CHECK(turn.a[0].face == 1 && turn.a[1].face == -1);
      CHECK(count(at(c, DS_INCH, 7200), DP_CLOUD) == 2 && !count(turn, DP_CLOUD) && count(turn, DP_THAW) == 2);  // las nubes...
      CHECK(!count(end, DP_THAW) && count(end, DP_HEART) == 1);                                                  // ...se vuelven un corazon
      CHECK_RANGE(apart(end) - touch, 0, 2);
    }
  });
}

// ---------- cuando salen ----------
TEST(duo_set_a, cuando_salen) {
  for (int level = 0; level < 4; level++)
    for (int ta = 0; ta < TP_COUNT; ta++)
      for (int season = 0; season < 4; season++)
        for (int ground : { 0, (int)DG_FLOWERS, DG_DIG | DG_TREES }) {
          DuoNow n;
          n.level = level; n.temperA = ta; n.temperB = TP_BRAVE; n.season = season; n.ground = ground;
          CHECK_EQ(duoWeight(n, DS_SHY) > 0, level < 2 && (ta == TP_SHY || ta == TP_DREAMY || ta == TP_CALM));
          CHECK_EQ(duoWeight(n, DS_ALONE) > 0, level < 2);
          CHECK_EQ(duoWeight(n, DS_MAIL) > 0, level > 0);
          CHECK_EQ(duoWeight(n, DS_PETALS) > 0, level > 0 && (season == SEASON_SPRING || ground == DG_FLOWERS));
          CHECK_EQ(duoWeight(n, DS_INCH), 0);  // solo detras de una riña
          for (uint8_t s : { DS_SHY, DS_ALONE, DS_MAIL, DS_PETALS }) {  // y no se repite
            DuoNow m = n;
            for (uint8_t &id : m.log.id) {
              id = s;
              CHECK_EQ(duoWeight(m, s), 0);
              id = DS_NONE;
            }
          }
        }
  DuoNow n;
  n.level = 0;
  const int plain = duoWeight(n, DS_ALONE);
  n.match = -1;
  CHECK_EQ(duoWeight(n, DS_ALONE), plain);
  n.match = -2;  // los que no congenian
  CHECK(duoWeight(n, DS_ALONE) > plain);
}

TEST(duo_set_a, el_timido_es_quien_quiere_saludar) {  // sea quien sea el que suele empezar
  for (int a = 0; a < TP_COUNT; a++)
    for (int b = 0; b < TP_COUNT; b++) {
      DuoNow n;
      n.temperA = a; n.temperB = b; n.level = 0;
      if (!duoWeight(n, DS_SHY)) continue;
      DuoCast c;
      const int who = duoSet(n, DS_SHY, c) ? b : a, other = who == a ? b : a;
      CHECK(who == TP_SHY || who == TP_DREAMY || who == TP_CALM);
      if (other == TP_SHY) CHECK_EQ(who, (int)TP_SHY);
      CHECK_EQ(c.trait, who == TP_SHY);
    }
}

TEST(duo_set_a, las_paces_de_los_tranquilos) {
  for (int t : { TP_SHY, TP_CALM, TP_DREAMY, TP_LAZY }) {
    DuoNow n;
    n.sulk = DK_NOW;
    n.peace = duoPeace(duoPeaceWay(DS_QUARREL, t, t, 0));
    CHECK_EQ(n.peace, (uint8_t)DS_INCH);
    CHECK_EQ(duoPick(n, 7), (uint8_t)DS_INCH);
    CHECK_EQ(duoAfter(DS_SULK, 1, false, n.peace), (uint8_t)DS_INCH);
  }
  CHECK_EQ(duoPeace(duoPeaceWay(DS_QUARREL, TP_GENTLE, TP_GENTLE, 0)), (uint8_t)DS_SORRY);
  CHECK_EQ(duoPeace(duoPeaceWay(DS_QUARREL, TP_LIVELY, TP_LIVELY, 0)), (uint8_t)DS_TIDY);
  CHECK(duoIsPeace(DS_INCH) && !duoDaily(DS_INCH));
  CHECK_EQ(duoAfter(DS_INCH, 1, false), (uint8_t)DS_NONE);
}
