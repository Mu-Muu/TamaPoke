// Dificultad de gimnasios y ligas (gym.h): que parte de los intentos le gana una granja normal a
// cada rival, con las reglas del firmware (stats, tipos, suerte de +-15%, equipos de gyms.h).
// Calibra LEADER_EASE: a los rivales que pasan del minimo les quita genes, de 2 en 2, hasta que la
// granja de referencia les gane al menos el minimo. A los demas no los toca.
//   g++ -std=c++17 -O2 -I test/shim -o /tmp/difficulty_sim tools/difficulty_sim.cpp && /tmp/difficulty_sim
// test_gym.cpp usa las mismas funciones para comprobar la tabla del firmware.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <array>
#include <algorithm>
#include <random>
#include "../gym.h"
#include "../gyms.h"
#include "../regions.h"

namespace dsim {

const int FOES = GYMS_PER_REGION + LEAGUE_SIZE;  // los 8 gimnasios y los 5 de la liga
const int FARM = 12;

// minimo de intentos ganados a cada gimnasio y a cada uno de la liga; 1.5 puntos menos por region
inline float minWin(int region, int k) { return (k < GYMS_PER_REGION ? 0.80f : 0.85f) - 0.015f * region; }

// P(gana el jugador una prueba): rejilla sobre la suerte de los dos, con las marcas de verdad
// (redondeos incluidos; los empates, para el jugador)
inline float roundWin(uint8_t ev, float rMe, float rFoe) {
  const int N = 60;
  float fo[N];
  for (int j = 0; j < N; j++) fo[j] = eventMark(ev, performance(rFoe, (j + 0.5f) / N));
  int win = 0;
  for (int i = 0; i < N; i++) {
    float me = eventMark(ev, performance(rMe, (i + 0.5f) / N));
    for (int j = 0; j < N; j++) win += wonRound(ev, me, fo[j]);
  }
  return (float)win / (N * N);
}

// la serie: gana quien se lleve 2 de las 3
inline float series(float a, float b, float c) { return a * b + a * (1 - b) * c + (1 - a) * b * c; }

struct Foe { uint8_t ev[3]; float rating[3]; };  // sus pruebas y la capacidad de quien hace cada una

// los rivales de una region, como los pone gyms.ino
inline void foesOf(int region, const uint8_t ease[FOES], Foe out[FOES]) {
  for (int k = 0; k < FOES; k++) {
    bool lg = k >= GYMS_PER_REGION;
    const GymPerson &p = lg ? LEAGUE[region][k - GYMS_PER_REGION] : GYMS[region][k].leader;
    uint8_t d = lg ? leagueDifficulty(region, k - GYMS_PER_REGION) : gymDifficulty(region, k);
    gymEvents(p.type < TY_COUNT ? p.type : TY_NORMAL, out[k].ev);
    Athlete f[3];
    for (int i = 0; i < 3; i++) f[i] = leaderAthlete(p.team[i], d, ease[k]);
    uint8_t perm[3];
    bestAssign(f, out[k].ev, perm);
    for (int e = 0; e < 3; e++) out[k].rating[e] = athleteRating(f[perm[e]], out[k].ev[e]);
  }
}

inline bool isFinal(int16_t d) {
  if (DEX_TBL[d].evolvesTo != 0) return false;
  for (int i = 0; i < NUM_DEX_BRANCHES; i++)
    if (DEX_BRANCHES[i].from == d) return false;
  return true;
}

// granjas de referencia: 12 especies en su forma final, sin legendarios, de la region o de antes;
// genes al azar (90-110) y entrenamiento al azar que sube con la region (0-30 en Kanto, 20-60
// en Paldea). Solo rng() (igual en todas las plataformas) para que salgan las mismas en todas
typedef std::vector<Athlete> Farm;
inline std::vector<Farm> farms(int region, int n, unsigned seed = 777) {
  std::vector<int16_t> src;
  for (int16_t d = 1; d <= REGIONS[region].last; d++)
    if (DEX_TBL[d].rarity != R_LEGENDARIO && isFinal(d)) src.push_back(d);
  int lo = region * 20 / 8, hi = 30 + region * 30 / 8;
  std::mt19937 rng(seed + region);
  std::vector<Farm> out;
  for (int f = 0; f < n; f++) {
    Farm farm;
    for (int i = 0; i < FARM; i++) {
      std::swap(src[i], src[i + rng() % (src.size() - i)]);
      Athlete a = athleteOf(src[i]);
      a.geneAtk = 90 + rng() % 21;
      a.geneDef = 90 + rng() % 21;
      a.geneSpe = 90 + rng() % 21;
      a.trAtk = lo + rng() % (hi - lo + 1);
      a.trDef = lo + rng() % (hi - lo + 1);
      a.trSpe = lo + rng() % (hi - lo + 1);
      farm.push_back(a);
    }
    out.push_back(farm);
  }
  return out;
}

struct Curve { float win[FOES], league; };  // medianas: cada rival y la liga entera (los 5 seguidos)

inline float median(std::vector<float> v) {
  std::sort(v.begin(), v.end());
  return v[v.size() / 2];
}

// el jugador elige bien: para cada gimnasio su mejor trio, para la liga el mejor trio para los 5
// (no se cambia entre uno y otro), y en cada serie el mejor orden
inline Curve curve(int region, const uint8_t ease[FOES], const std::vector<Farm> &fs) {
  Foe foe[FOES];
  foesOf(region, ease, foe);
  std::vector<float> w[FOES], lg;
  for (const Farm &farm : fs) {
    std::vector<std::array<std::array<float, 3>, FOES>> t(FARM);  // t[i][k][e]: i gana la prueba e de k
    for (int i = 0; i < FARM; i++)
      for (int k = 0; k < FOES; k++)
        for (int e = 0; e < 3; e++)
          t[i][k][e] = roundWin(foe[k].ev[e], athleteRating(farm[i], foe[k].ev[e]), foe[k].rating[e]);
    auto trio = [&](int a, int b, int c, int k) {
      static const int P[6][3] = { { 0, 1, 2 }, { 0, 2, 1 }, { 1, 0, 2 }, { 1, 2, 0 }, { 2, 0, 1 }, { 2, 1, 0 } };
      int x[3] = { a, b, c };
      float best = 0;
      for (auto &p : P) best = std::max(best, series(t[x[p[0]]][k][0], t[x[p[1]]][k][1], t[x[p[2]]][k][2]));
      return best;
    };
    float gym[GYMS_PER_REGION] = {}, best = -1, per[LEAGUE_SIZE] = {};
    for (int a = 0; a < FARM; a++)
      for (int b = a + 1; b < FARM; b++)
        for (int c = b + 1; c < FARM; c++) {
          for (int k = 0; k < GYMS_PER_REGION; k++) gym[k] = std::max(gym[k], trio(a, b, c, k));
          float s[LEAGUE_SIZE], all = 1;
          for (int m = 0; m < LEAGUE_SIZE; m++) all *= s[m] = trio(a, b, c, GYMS_PER_REGION + m);
          if (all > best) {
            best = all;
            memcpy(per, s, sizeof(per));
          }
        }
    for (int k = 0; k < GYMS_PER_REGION; k++) w[k].push_back(gym[k]);
    for (int m = 0; m < LEAGUE_SIZE; m++) w[GYMS_PER_REGION + m].push_back(per[m]);
    lg.push_back(best);
  }
  Curve c;
  for (int k = 0; k < FOES; k++) c.win[k] = median(w[k]);
  c.league = median(lg);
  return c;
}

// a cada rival por debajo del minimo, 2 genes menos; otra vuelta hasta que todos lo cumplan
inline void calibrate(int region, const std::vector<Farm> &fs, uint8_t ease[FOES]) {
  memset(ease, 0, FOES);
  for (int vuelta = 0; vuelta < 40; vuelta++) {
    Curve c = curve(region, ease, fs);
    bool more = false;
    for (int k = 0; k < FOES; k++)
      if (c.win[k] < minWin(region, k) && ease[k] < 60) {
        ease[k] += 2;
        more = true;
      }
    if (!more) return;
  }
}

}  // namespace dsim

#ifndef DIFFICULTY_SIM_NO_MAIN
static void show(const char *name, const char *tag, const dsim::Curve &c) {
  printf("%-7s %-8s gyms", name, tag);
  for (int k = 0; k < GYMS_PER_REGION; k++) printf(" %3.0f", 100 * c.win[k]);
  printf(" | league");
  for (int k = GYMS_PER_REGION; k < dsim::FOES; k++) printf(" %3.0f", 100 * c.win[k]);
  printf(" | 5 in a row %5.1f%%\n", 100 * c.league);
}

int main(int argc, char **argv) {
  static const char *NAME[REGION_COUNT] = { "Kanto", "Johto", "Hoenn", "Sinnoh", "Unova",
                                            "Kalos", "Alola", "Galar", "Paldea" };
  int n = argc > 1 ? atoi(argv[1]) : 400;
  uint8_t table[REGION_COUNT][dsim::FOES];
  printf("%% of tries a reference farm wins (median of %d farms)\n", n);
  for (int r = 0; r < REGION_COUNT; r++) {
    std::vector<dsim::Farm> fs = dsim::farms(r, n);
    dsim::calibrate(r, fs, table[r]);
    const uint8_t none[dsim::FOES] = {};
    show(NAME[r], "no ease", dsim::curve(r, none, fs));
    show(NAME[r], "gym.h", dsim::curve(r, LEADER_EASE[r], fs));
    show(NAME[r], "new", dsim::curve(r, table[r], fs));
  }
  printf("\nstatic const uint8_t LEADER_EASE[9][GYMS_PER_REGION + LEAGUE_SIZE] = {\n");
  for (int r = 0; r < REGION_COUNT; r++) {
    printf("  {");
    for (int k = 0; k < dsim::FOES; k++) printf("%s%2u", k ? ", " : " ", table[r][k]);
    printf(" },  // %s\n", NAME[r]);
  }
  printf("};\n");
  return 0;
}
#endif
