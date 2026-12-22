#include "duo.h"
#include <math.h>
#include <stdlib.h>
#include "duo_props.h"
#include "duo_script.h"
#include "holiday.h"
#include "persona.h"
#include "sport.h"
#include "travel.h"
#include "weather.h"
#include "yard.h"
class String;
#include "sdmon.h"  // PMD_*

// corazon de a medias: media de cada cabeza, se juntan en medio y sube
#define JOIN(t, end) \
  { t, t + 400, DP_HALVES, TA, 0, 1, 0, 0, -2, 0 }, { t + 400, t + 800, DP_HALVES, PAIR, 0, 1, 0, -8, -24, CHAIN }, \
  { t, t + 400, DP_HALVES, TB, 1, 1, 0, 0, -2, 0 }, { t + 400, t + 800, DP_HALVES, PAIR, 1, 1, 0, 8, -24, CHAIN }, \
  { t + 800, t + 1200, DP_HEART, PAIR, 1, 1, 0, 0, -24, 0 }, { t + 1200, end, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP }, \
  { t + 1200, t + 2400, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, 0 }
#define TICKS(t, at, dy) { t, t + 550, DP_TICKS, at, 0, 1, 0, 0, dy, FIXED }  // dy: si ademas salta

// ---------- te persigo, me persigues ----------
static const Beat CHASE_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, CHAT }, { 0, A, WALK, CHAT }, { 0, B, LOOK, 0 }, { 600, B, LOOK, 1 },
  { 1700, A, HOP, 1 }, { 2100, B, HOP, 1 },
  { 2800, B, RUN, SIDE }, { 3200, A, CATCH, 8 }, { 3800, B, LOOK, 1 },        // huye, y se vuelve a ver si viene
  { 4300, A, LEAN, 3 }, { 4600, B, GASP, 0 }, { 4900, A, RUN, SIDE }, { 5300, B, CATCH, 8 },  // ¡pillado! ahora al reves
  { 6900, A, LOOK, 1 }, { 7500, AB, CHEER, 2 }, { 9000, AB, HUG, 0 }, { 9900, AB, LOOK, 0 },
};
static const Clip CHASE_C[] = { TICKS(1700, TA, -12), TICKS(4600, TB, 0), JOIN(8200, 10500) };

// ---------- el bancal: cada vez, un paso ----------
// llegan los dos, uno por cada lado: A avisa agachandose y B le contesta
#define TO_BED(b) { 0, A, AT, SIDE }, { 0, B, AT, SIDE }, { 0, A, LOOK, 1 }, { 0, B, LOOK, 0 }, { 350, A, BOW, 0 }, { 750, A, WALK, BEDS }, \
  { 750, B, LOOK, 1 }, { 1150, B, BOW, 0 }, { 1550, B, WALK, b }
static const Beat SOW_B[] = {
  TO_BED(BEDS), { 2300, A, DIG, 3 }, { 3000, B, LEAN, 1 }, { 3700, A, LOOK, 1 }, { 4000, B, LEAN, 3 },  // B suelta la semilla
  { 4700, B, LOOK, 1 }, { 5000, A, DIG, 2 }, { 5900, A, LOOK, 1 }, { 6300, AB, BOW, 0 }, { 6900, AB, LOOK, 1 },
  { 7300, A, HOP, 1 }, { 7700, B, HOP, 1 }, { 8500, AB, HUG, 1 }, { 9300, AB, LOOK, 0 },
};
static const Clip SOW_C[] = {
  { 2300, 2750, DP_BED, SOIL, 0, 1, 0, -14, 6, 0 }, { 2750, 3200, DP_BED, SOIL, 1, 1, 0, -6, 6, 0 },
  { 3200, 5000, DP_BED, SOIL, 2, 1, 0, 0, 10, 0 }, { 5000, 5450, DP_BED, SOIL, 3, 1, 0, 0, 10, 0 },
  { 5450, 10000, DP_BED, SOIL, 4, 1, 0, 0, 8, 0 },
  { 3000, 4000, DP_SEED, HB, 0, 1, 0, 0, 0, 0 }, { 4000, 4400, DP_SEED, SOIL, 0, 2, 100, 2, -8, CHAIN | ARC }, { 4400, 5000, DP_SEED, SOIL, 0, 1, 0, 2, -8, 0 },
  { 2300, 2800, FX_CLODS, FA }, { 2750, 3250, FX_CLODS, FA, 0, 0, 0, 14 }, { 3200, 3700, FX_CLODS, FA, 0, 0, 0, 28 },
  { 7900, 8300, DP_HEART, MID, 2, 1, 0, 0, -52, 0 }, { 8300, 9900, DP_HEART, MID, 0, 2, 500, 0, -54, UP },
};
static const Beat WATER_B[] = {  // B deja sitio a la regadera
  TO_BED(POUR), { 2300, A, STEP, APART }, { 3100, B, LEAN, 3 }, { 3700, A, LEAN, 2 }, { 5400, A, STEP, BEDS }, { 5400, B, LOOK, 1 },
  { 6300, AB, BOW, 0 }, { 6900, AB, LOOK, 1 }, { 7300, A, HOP, 1 }, { 7700, B, HOP, 1 }, { 8500, AB, HUG, 1 }, { 9300, AB, LOOK, 0 },
};
static const Clip WATER_C[] = {
  { 0, 4300, DP_BED, SOIL, 4, 1, 0, 0, 8, 0 }, { 4300, 4700, DP_BED, SOIL, 5, 1, 0, 0, 8, 0 }, { 4700, 10000, DP_BED, SOIL, 6, 1, 0, 0, 8, 0 },
  { 3900, 5200, DP_WATER, SOIL, 0, 3, 200, 5, 4, 0 },
  { 0, 3100, DP_CAN, SOIL, 0, 1, 0, 21, 16, 0 }, { 3100, 5200, DP_CAN, SOIL, 0, 3, 350, 21, -12, CHAIN | ONCE },
  { 5200, 10000, DP_CAN, SOIL, 0, 1, 0, 21, 16, CHAIN },
  { 7900, 8300, DP_HEART, MID, 2, 1, 0, 0, -52, 0 }, { 8300, 9900, DP_HEART, MID, 0, 2, 500, 0, -54, UP },
};
static const Beat SPROUT_B[] = {
  TO_BED(BEDS), { 2300, A, BOW, 0 }, { 2900, B, BOW, 0 }, { 4300, A, GASP, 0 }, { 4700, B, GASP, 0 }, { 5200, A, CHEER, 1 }, { 5600, B, CHEER, 1 },
  { 6500, AB, HUG, 1 }, { 8500, AB, LOOK, 0 },
};
static const Clip SPROUT_C[] = {
  { 0, 3300, DP_BED, SOIL, 6, 1, 0, 0, 8, 0 }, { 3300, 3550, DP_BED, SOIL, 6, 1, 0, 2, 8, 0 }, { 3550, 3900, DP_BED, SOIL, 6, 1, 0, 0, 8, 0 },
  { 3900, 9300, DP_BED, SOIL, 7, 1, 0, 0, 8, 0 },
  { 4100, 4700, DP_SPROUT, SOIL, 0, 3, 200, 2, -8, ONCE }, { 4700, 9300, DP_SPROUT, SOIL, 3, 3, 450, 2, -8, 0 },
  TICKS(4300, TA, 0), TICKS(4700, TB, 0), { 5300, 6500, FX_SPARKS, SOIL, 0, 0, 0, 0, -40, 0 },
  { 6600, 7000, DP_HEART, MID, 2, 1, 0, 0, -52, 0 }, { 7000, 9100, DP_HEART, MID, 0, 2, 500, 0, -54, UP },
};
static const Beat HARVEST_B[] = {
  TO_BED(BEDS), { 2300, A, BOW, 0 }, { 2900, B, BOW, 0 }, { 3300, A, SHAKE, -2 }, { 3700, B, LEAN, 3 },  // A tira, B anima
  { 4700, A, GASP, 0 }, { 5000, B, GASP, 0 }, { 5700, A, LOOK, 1 }, { 6000, B, LOOK, 1 }, { 6500, A, LEAN, 3 },  // "primero tu"
  { 7200, A, LOOK, 1 }, { 7900, B, BOW, 0 }, { 8500, B, LOOK, 1 }, { 8800, A, HOP, 1 }, { 9600, AB, HUG, 1 }, { 10400, AB, LOOK, 0 },
};
static const Clip HARVEST_C[] = {
  { 0, 4700, DP_BED, SOIL, 6, 1, 0, 0, 8, 0 }, { 4700, 9900, DP_BED, SOIL, 2, 1, 0, 0, 10, 0 }, { 9900, 10400, DP_BED, SOIL, 1, 1, 0, -6, 6, 0 },
  { 10400, 10900, DP_BED, SOIL, 0, 1, 0, -14, 6, 0 },
  { 0, 3300, DP_VEG, SOIL, 0, 1, 0, 0, -8, 0 }, { 3300, 4700, DP_VEG, SOIL, 0, 2, 500, 0, -8, 0 },
  { 4700, 6500, DP_VEG, HA, 2, 1, 0, 6, 24, CHAIN | ARC }, { 6500, 11100, DP_VEG, HB, 2, 1, 0, 6, 24, CHAIN },
  { 4700, 5200, FX_CLODS, FA, 0, 0, 0, 24 }, TICKS(5000, TB, 0),
  { 8900, 10900, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
};

// ---------- una baya para los dos ----------
#define BITES(t, at, dx, how) { t, t + 600, DP_HALF, at, 0, 1, 0, dx, 0, how }, { t + 600, t + 1200, DP_HALF, at, 1, 1, 0, dx, 0, how }, \
  { t + 1200, t + 1800, DP_HALF, at, 2, 1, 0, dx, 0, how }, { t + 600, t + 1000, FX_CRUMBS, at }, { t + 1200, t + 1600, FX_CRUMBS, at }, \
  { t + 1800, t + 2200, FX_CRUMBS, at }
static const Beat BERRY_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, BEDS }, { 0, A, WALK, BEDS }, { 900, B, LEAN, 2 }, { 1700, A, LEAN, -1 },  // duda...
  { 2100, B, LOOK, 1 }, { 2900, A, LEAN, 3 }, { 3300, B, BOW, 0 }, { 3700, A, LOOK, 1 }, { 4100, B, HOP, 1 },  // ...y la parte
  { 5200, A, EAT, 0 }, { 5600, B, EAT, 0 }, { 7000, A, LOOK, 1 }, { 7400, B, LOOK, 1 }, { 7800, AB, STEP, TOUCH }, { 8700, AB, HUG, 2 },
  { 9900, AB, LOOK, 0 },
};
static const Clip BERRY_C[] = {
  { 0, 2900, DP_BERRY, HA, 0, 1, 0, 0, 0, 0 }, { 2900, 3700, DP_BERRY, MID, 0, 1, 0, 0, 0, CHAIN },
  { 2100, 3000, DP_THINK, TB, 0, 3, 250, 0, 0, ONCE },
  { 3700, 4100, DP_HALF, MID, 0, 1, 0, -10, 0, 0 }, { 4100, 5200, DP_HALF, HA, 0, 1, 0, 0, 0, CHAIN },
  { 3700, 4900, DP_HALF, MID, 0, 1, 0, 10, 0, FLIP }, { 4900, 5600, DP_HALF, HB, 0, 1, 0, 0, 0, CHAIN | FLIP },
  { 3700, 4900, FX_SPARKS, MID, 0, 0, 0, 0, -20, 0 }, BITES(5200, HA, 0, 0), BITES(5600, HB, 0, FLIP), JOIN(7900, 10500),
};

// ---------- cuidando del huevo ----------
static const Beat EGG_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, SIDE }, { 0, A, WALK, EGGS }, { 0, B, LOOK, 0 }, { 400, B, WALK, EGGS },
  { 1900, A, LEAN, 3 }, { 2300, B, BOW, 0 }, { 4100, AB, HOP, 1 }, { 4900, AB, LOOK, 1 }, { 5300, A, HUG, 2 }, { 5700, B, HUG, 2 },
  { 8400, AB, LOOK, 1 }, { 8800, A, BOW, 0 }, { 9200, B, BOW, 0 }, { 9700, AB, LOOK, 0 },
};
#define ROCK(t) { t, t + 250, DP_EGG, MID, 1, 1, 0, 0, 4, 0 }, { t + 250, t + 500, DP_EGG, MID, 2, 1, 0, 0, 4, 0 }
static const Clip EGG_C[] = {
  { 0, 3900, DP_EGG, MID, 0, 1, 0, 0, 4, 0 }, ROCK(3900), { 4400, 7000, DP_EGG, MID, 0, 1, 0, 0, 4, 0 }, ROCK(7000), { 7500, 10500, DP_EGG, MID, 0, 1, 0, 0, 4, 0 },
  { 2300, 3800, DP_HUM, MID, 0, 2, 500, 12, -38, 0 }, { 2300, 3800, DP_HUM, MID, 0, 2, 500, -12, -38, FLIP }, TICKS(4100, TA, -12), TICKS(4100, TB, -12),
  { 8900, 9200, DP_HEART, MID, 2, 1, 0, 0, -52, 0 }, { 9200, 10400, DP_HEART, MID, 0, 2, 500, 0, -54, UP },
};

// ---------- la primera vez que se ven ----------
static const Beat FIRST_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, SIDE }, { 0, A, WALK, POLITE }, { 0, B, LOOK, 0 }, { 1200, B, LOOK, 1 }, { 1600, B, SHRINK, 0 },
  { 2200, A, BOW, 0 }, { 2700, A, LOOK, 1 }, { 3000, B | LATE, LOOK, 1 }, { 4000, B, WALK, APART }, { 5400, A, HOP, 1 },
  { 5900, B | WARM, HOP, 1 }, { 5900, B | COLD, LOOK, -1 }, { 7000, B | COLD, LOOK, 1 }, { 7600, A, LEAN, 2 }, { 8200, AB, LOOK, 0 },
};
static const Clip FIRST_C[] = {
  TICKS(1200, TB, 0), { 4600, 5600, DP_THINK, TB, 0, 3, 250, 0, 0, ONCE }, { 7000, 8600, DP_HOLLOW, PAIR, 0, 1, 0, 0, -20, UP },
};

// ---------- enfadados, de espaldas ----------
#define CLOUD(t, t1, t2, end, at) { t, t1, DP_CLOUD, at, 0, 2, 600, 0, -2, 0 }, { t1, t2, DP_CLOUD, at, 2, 2, 600, 0, -2, 0 }, \
  { t2, end, DP_CLOUD, at, 4, 2, 600, 0, -2, 0 }
static const Beat SULK_B[] = {
  { 0, AB, AT, CHAT }, { 0, AB, LOOK, -1 }, { 350, A, WALK, APART }, { 750, B, WALK, APART }, { 1500, A, SIT, -1 }, { 1900, B, SIT, -1 },
  { 3600, A, LOOK, 1 }, { 4300, A, SIT, -1 }, { 5000, B, LOOK, 1 }, { 5700, B, SIT, -1 },  // se miran, pero nunca a la vez
  { 6400, A, SHRINK, 0 }, { 6800, B, SHRINK, 0 }, { 7500, AB, SIT, -1 },
};
static const Clip SULK_C[] = {
  CLOUD(1700, 6600, 7400, 8200, TA), CLOUD(2100, 7000, 7800, 8200, TB),
  { 1500, 2100, DP_HUFF, HA, 0, 3, 200, 4, 0, ONCE | FLIP }, { 1900, 2500, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE },
  { 6500, 7100, DP_HUFF, HA, 0, 3, 200, 4, 0, ONCE | FLIP }, { 6900, 7500, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE },
};

// ---------- discuten: cada uno con su garabato, hasta que se enredan ----------
static const Beat QUARREL_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, CHAT }, { 0, A, WALK, CHAT }, { 0, B, LOOK, 0 }, { 1000, B, LOOK, 1 }, { 1500, A, SHRINK, 0 }, { 1900, A, LEAN, 3 },
  { 2400, B, GASP, 0 }, { 2900, B, LEAN, 3 }, { 3300, B, SHAKE, 3 }, { 3700, A, LEAN, -2 }, { 4500, AB, LEAN, 3 },
  { 4900, AB, STOMP, 1 }, { 5600, AB, LEAN, 3 }, { 6000, AB, STOMP, 1 }, { 6700, AB, GASP, 0 }, { 7400, AB, LOOK, 1 },
  { 8000, A, LOOK, -1 }, { 8400, B, LOOK, -1 },
};
static const Clip QUARREL_C[] = {
  { 6900, 8700, FX_STRANDS, PAIR, 0, 0, 0, 0, -24, BEHIND },
  { 2700, 4500, DP_TALK, HA, 0, 1, 0, -2, -38, FIXED }, { 2900, 4500, DP_TALK, HA, 1, 1, 0, -6, -50, FIXED },
  { 3700, 4500, DP_TALK, HB, 0, 1, 0, 0, -42, FIXED }, { 3900, 4500, DP_TALK, HB, 1, 1, 0, 0, -54, FIXED },
  { 2050, 2500, DP_YARNA, HA, 0, 1, 0, 4, -14, 0 }, { 2500, 4500, DP_YARNA, TA, 1, 1, 0, 12, -2, CHAIN | FIXED, 300 }, { 4500, 4900, DP_YARNA, PAIR, 1, 1, 0, -10, 6, CHAIN, 300 },
  { 3100, 3600, DP_YARNB, HB, 0, 1, 0, 4, -14, 0 }, { 3600, 3850, DP_YARNB, TB, 1, 1, 0, 10, -2, CHAIN | FIXED, 250 }, { 3850, 4500, DP_YARNB, TB, 2, 1, 0, 12, -2, FIXED },
  { 4500, 4900, DP_YARNB, PAIR, 2, 1, 0, 10, 6, CHAIN, 300 },
  { 4900, 5400, DP_TANGLE, PAIR, 0, 1, 0, 0, 0, 0 }, { 5400, 6000, DP_TANGLE, PAIR, 1, 1, 0, 0, 4, 0 }, { 6000, 6700, DP_TANGLE, PAIR, 2, 1, 0, 0, 8, 0 },
  { 6700, 6950, DP_BURST, PAIR, 0, 1, 0, 0, 4, 0 },
  { 3400, 6400, DP_ANGRY, TB, 0, 2, 700, -22, 10, FIXED }, { 4900, 6400, DP_ANGRY, TA, 0, 2, 700, -22, 10, FIXED },
  TICKS(2400, TB, 0), TICKS(6700, TA, 0), TICKS(6700, TB, 0),
  { 8200, 8800, DP_HUFF, HA, 0, 3, 200, 4, 0, ONCE | FLIP }, { 8550, 9000, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE },
};

// ---------- a ver quien empuja mas ----------
static const Beat BUTT_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, HEADS }, { 350, B, WALK, HEADS }, { 2300, AB, LEAN, 3 }, { 2700, AB, SHAKE, 3 },
  { 3400, A, PUSH, HEADS - SHOVE }, { 3400, B, PUSH, HEADS + SHOVE }, { 4300, A, PUSH, HEADS + SHOVE }, { 4300, B, PUSH, HEADS - SHOVE }, { 5400, AB, SHAKE, 3 },
  { 6200, AB, STEP, CHAT }, { 7300, AB, SIT, 1 }, { 9000, A | WARM, LOOK, 1 }, { 9000, A | COLD, LOOK, -1 },
  { 9400, B | WARM, LOOK, 1 }, { 9400, B | COLD, LOOK, -1 }, { 9800, AB | WARM, CHEER, 1 },
};
static const Clip BUTT_C[] = {
  { 5600, 7700, FX_BRAWL, PAIR }, { 5900, 7100, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, 0 }, { 7100, 8300, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, 0 },
  { 7900, 8500, DP_HUFF, HA, 0, 3, 200, 10, 0, ONCE }, { 8300, 8900, DP_HUFF, HB, 0, 3, 200, 10, 0, ONCE | FLIP },
  { 9000, 9600, DP_HUFF, HA, 0, 3, 200, 4, 0, ONCE | FLIP | CCOLD }, { 9400, 10000, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE | CCOLD },
  { 9900, 11000, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP | CWARM },
};

// ---------- una baya, y perdona ----------
static const Beat SORRY_B[] = {
  { 0, AB, AT, APART }, { 0, AB, SIT, -1 }, { 350, A, WALK, SIDE }, { 1000, A, LOOK, 1 }, { 1350, A, BOW, 0 }, { 2400, A, WALK, NEAR },
  { 3800, A, LEAN, 3 }, { 4100, B, SHAKE, 0 }, { 4400, A, STEP, BACK }, { 4700, B, SIT, -1 }, { 5000, A, NOD, 1 }, { 5400, B, LOOK, 1 },
  { 5900, A, NOD, 1 }, { 6300, B, BOW, 0 }, { 6700, A, LOOK, 1 }, { 7000, B, WALK, NEAR }, { 7900, B, LEAN, 3 }, { 8300, A, GASP, 0 },
  { 8700, B, LOOK, 1 }, { 9100, A, LEAN, 1 }, { 9500, AB, EAT, 0 }, { 11300, AB, LOOK, 1 }, { 11700, AB, WALK, TOUCH }, { 12400, AB, HUG, 2 },
  { 13500, AB, LOOK, 0 },
};
static const Clip SORRY_C[] = {
  { 0, 350, DP_CLOUD, TA, 4, 1, 0, 0, -2, 0 }, { 350, 1550, FX_SPARKS, TA, 0, 0, 0, 0, -8, 0 },
  { 0, 5600, DP_CLOUD, TB, 4, 2, 600, 0, -2, 0 }, { 5600, 6800, FX_SPARKS, TB, 0, 0, 0, 0, -8, 0 },
  { 1000, 1400, DP_BERRY, FA, 0, 1, 0, 6, 2, 0 }, { 1400, 3800, DP_BERRY, HA, 0, 1, 0, 0, 0, CHAIN, 300 }, { 3800, 8000, DP_BERRY, MID, 0, 1, 0, 0, 0, CHAIN },
  { 1000, 2200, FX_SPARKS, FA, 0, 0, 0, 0, -28, 0 },
  { 8000, 8300, DP_HALF, MID, 0, 1, 0, -10, 0, 0 }, { 8300, 9100, DP_HALF, FA, 0, 1, 0, 0, 2, CHAIN }, { 9100, 9500, DP_HALF, HA, 0, 1, 0, 0, 0, CHAIN },
  { 8000, 8700, DP_HALF, MID, 0, 1, 0, 10, 0, FLIP }, { 8700, 9500, DP_HALF, HB, 0, 1, 0, 0, 0, CHAIN | FLIP }, TICKS(8300, TA, 0),
  BITES(9500, HA, 0, 0), BITES(9500, HB, 0, FLIP), JOIN(12000, 14000),
};

// ---------- el niño los consuela ----------
static const Beat SOOTHE_B[] = {
  { 0, AB, AT, APART }, { 0, AB, SIT, -1 }, { 400, AB, LOOK, 0 }, { 1300, A, WALK, TOUCH }, { 1700, B, WALK, TOUCH }, { 3000, AB, BOW, 0 },
  { 3500, AB, LOOK, 1 }, { 3900, AB, CHEER, 2 }, { 5300, AB, LOOK, 0 }, { 5900, AB, NOD, 1 }, { 6400, AB, LOOK, 0 },
};
static const Clip SOOTHE_C[] = {
  { 0, 500, DP_CLOUD, TA, 4, 2, 600, 0, -2, 0 }, { 0, 500, DP_CLOUD, TB, 4, 2, 600, 0, -2, 0 },
  { 500, 1700, FX_SPARKS, TA, 0, 0, 0, 0, -8, 0 }, { 500, 1700, FX_SPARKS, TB, 0, 0, 0, 0, -8, 0 },
  { 300, 800, DP_HEART, TAP, 2, 1, 0, 0, 0, 0 }, { 800, 3900, DP_HEART, PAIR, 2, 1, 0, 0, -24, CHAIN | ARC, 1600 },
  { 3900, 4400, DP_HEART, PAIR, 1, 1, 0, 0, -24, 0 }, { 4400, 7200, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP }, { 3900, 5100, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, 0 },
};

// ---------- al dia siguiente, como si nada ----------
static const Beat OVERNIGHT_B[] = {
  { 0, AB, AT, POLITE }, { 0, A, LOOK, 1 }, { 0, B, LOOK, 0 }, { 900, A, LEAN, 3 }, { 1500, A, LOOK, -1 },  // la deja y disimula
  { 2000, B | LATE, LOOK, 1 }, { 3100, B, WALK, CHAT }, { 3700, B, BOW, 0 }, { 4300, A, LOOK, 1 }, { 4700, B, HOP, 1 }, { 5100, A, HOP, 1 },
  { 5900, AB, HUG, 1 }, { 6600, AB, LOOK, 0 },
};
static const Clip OVERNIGHT_C[] = {
  { 0, 900, DP_FLOWER, FA, 0, 1, 0, 0, 2, 0 }, { 900, 7200, DP_FLOWER, MID, 0, 1, 0, 0, 0, CHAIN }, { 2000, 2900, DP_ASK, TB, 0, 1, 0, 0, 0, CLATE },
  { 5200, 5500, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 5500, 7200, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
};

// ---------- el bebe: se conocen, se lo enseña todo y se despide ----------
static const Beat BABY_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, POLITE }, { 0, A, LOOK, 1 }, { 0, B, LOOK, 0 }, { 800, B, HOP, 1 }, { 1900, A, GASP, 0 }, { 2400, B, LOOK, 1 },
  { 2900, A, LOOK, 1 }, { 3300, B, SHRINK, 0 }, { 3800, A, WALK, POLITE }, { 5000, A, BOW, 0 }, { 5500, A, LOOK, 1 }, { 5900, B, LOOK, 1 },
  { 6500, B, BOW, 0 }, { 7000, B, LOOK, 1 }, { 7400, A, HOP, 1 }, { 7800, B, HOP, 1 },
  // se huelen
  { 9000, B, WALK, NEAR }, { 9900, A, LEAN, 2 }, { 10400, B, LEAN, 2 }, { 10900, AB, STEP, TOUCH }, { 12100, AB, HUG, 2 }, { 13500, AB, LOOK, 1 },
  // la primera baya: A le enseña a comer
  { 13900, A, STEP, BACK }, { 13900, B, STEP, NEAR }, { 15000, A, BOW, 0 }, { 15700, A, LOOK, 1 }, { 16600, A, LEAN, 3 }, { 17000, B, BOW, 0 }, { 17300, A, LOOK, 1 },
  { 17700, B, HOP, 1 }, { 18300, A, EAT, 0 }, { 18700, B, EAT, 0 }, { 20100, A, LOOK, 1 }, { 20500, B, LOOK, 1 }, { 20900, B, CHEER, 1 },
  // ven conmigo; ahora, yo delante
  { 22000, A, BOW, 0 }, { 22500, A, WALK, SIDE }, { 23000, B, FOLLOW, 10 }, { 24900, A, LOOK, 1 }, { 25300, A, HOP, 1 }, { 25700, B, HOP, 1 },
  { 26800, B, WALK, SIDE }, { 27300, A, FOLLOW, 10 }, { 30500, B, LOOK, 1 }, { 30900, B, HOP, 1 }, { 31300, A, HOP, 1 },
  // una flor: para ti
  { 32400, A, WALK, POLITE }, { 32800, B, WALK, NEAR }, { 34700, A, LOOK, 1 }, { 35200, A, BOW, 0 }, { 35900, A, LEAN, 3 }, { 36400, A, LOOK, 1 },
  { 36700, B, BOW, 0 }, { 37400, B, HOP, 1 }, { 38500, AB, WALK, TOUCH }, { 39400, AB, HUG, 2 }, { 42300, AB, STEP, BACK }, { 43500, AB, CHEER, 1 },  // sitio para darse la vuelta
  // adios
  { 45000, AB, LOOK, 1 }, { 45500, A, BOW, 0 }, { 46000, B, BOW, 0 }, { 46600, AB, LOOK, 1 }, { 47200, A, WALK, SIDE }, { 48000, B, LEAN, 2 },
  { 49200, A, LOOK, 1 }, { 49700, A, SWAY, 2 }, { 50200, B, HOP, 2 }, { 52000, B, SWAY, 2 }, { 52400, A, HOP, 1 }, { 54000, AB, LOOK, 0 },
  { 55800, A, LOOK, 1 }, { 56200, B, LOOK, 1 }, { 56700, A, BOW, 0 }, { 57300, A, LOOK, -1 }, { 57700, B, LEAN, 3 }, { 58400, B, LOOK, 0 },
};
static const Clip BABY_C[] = {
  TICKS(1900, TA, 0), TICKS(3300, TB, 0), { 5900, 6500, DP_ASK, TB, 0, 1, 0, 0, 0, 0 }, { 8200, 9400, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 },
  { 11900, 12200, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 12200, 13500, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
  { 15000, 15400, DP_BERRY, FA, 0, 1, 0, 6, 2, 0 }, { 15400, 16600, DP_BERRY, HA, 0, 1, 0, 0, 0, CHAIN, 300 }, { 16600, 17200, DP_BERRY, MID, 0, 1, 0, 0, 0, CHAIN, 300 },
  { 15000, 16200, FX_SPARKS, FA, 0, 0, 0, 0, -28, 0 },
  { 17200, 17700, DP_HALF, MID, 0, 1, 0, -10, 0, 0 }, { 17700, 18300, DP_HALF, HA, 0, 1, 0, 0, 0, CHAIN },
  { 17200, 18200, DP_HALF, MID, 0, 1, 0, 10, 0, FLIP }, { 18200, 18700, DP_HALF, HB, 0, 1, 0, 0, 0, CHAIN | FLIP },
  BITES(18300, HA, 0, 0), BITES(18700, HB, 0, FLIP), { 21000, 22200, FX_SPARKS, TB, 0, 0, 0, 0, -8, 0 },
  { 31000, 32200, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 },
  { 35200, 35900, DP_FLOWER, FA, 0, 1, 0, 0, 2, 0 }, { 35900, 59000, DP_FLOWER, MID, 0, 1, 0, 0, 4, CHAIN }, { 35200, 36400, FX_SPARKS, FA, 0, 0, 0, 0, -28, 0 },
  JOIN(38800, 42000), { 43600, 44800, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 },
  { 54200, 54500, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 54500, 56000, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
};
// aun queda otro huevo por abrir: solo se asoma
static const Beat PEEK_B[] = {
  { 0, AB, AT, POLITE }, { 0, A, LOOK, 1 }, { 0, B, LOOK, 0 }, { 500, B, HOP, 1 }, { 900, A, GASP, 0 }, { 1600, B, LOOK, 1 }, { 2000, A, LOOK, 1 },
  { 2400, A, HOP, 1 }, { 2800, B, HOP, 1 }, { 4000, A, BOW, 0 }, { 4500, A, WALK, SIDE }, { 4900, B, LEAN, 2 }, { 5700, A, LOOK, 1 }, { 6100, A, SWAY, 2 },
  { 6500, B, SWAY, 2 }, { 7800, A, LOOK, -1 }, { 8200, B, LOOK, 0 },
};
static const Clip PEEK_C[] = { TICKS(900, TA, 0), { 3000, 3300, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 3300, 4600, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP } };

// ---------- las de cada dia: salen con cualquier nivel (BOND, WARM, COLD) y cada una con su toque (TRAIT) ----------
#define LOVE(t, end, dy) { t, t + 300, DP_HEART, PAIR, 2, 1, 0, 0, dy, CWARM }, { t + 300, end, DP_HEART, PAIR, 0, 2, 500, 0, dy, UP | CWARM }
#define THANKS(t) { t, A | COLD, NOD, 1 }, { t + 400, B | COLD, NOD, 1 }

// ---------- el ovillo: tuya, mia ----------
static const Beat BALL_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, APART }, { 0, A, WALK, APART }, { 0, B, LOOK, 0 }, { 700, B | LATE, LOOK, 1 },
  { 1700, A | PLAIN, HOP, 1 }, { 2100, B | PLAIN, HOP, 1 },  // ¿jugamos? ¡si!
  { 1400, A | TRAIT, SHRINK, 0 }, { 1750, A | TRAIT, LEAN, 3 }, { 2100, B | TRAIT, HOP, 1 }, { 2500, A | TRAIT, CHEER, 1 },  // el travieso amaga
  { 3300, A, SHRINK, 0 }, { 3700, A, LEAN, 3 }, { 4100, A, LOOK, 1 }, { 4400, B, HOP, 1 },
  { 5200, B, SHRINK, 0 }, { 5600, B, LEAN, 3 }, { 6000, B, LOOK, 1 }, { 6300, A, HOP, 1 },
  { 7100, A, SHRINK, 0 }, { 7500, A, LEAN, 3 }, { 7900, A, LOOK, 1 }, { 8300, AB, WALK, BOND + NEAR },
  { 9100, AB | WARM, CHEER, 2 }, THANKS(9100), { 10900, AB, LOOK, 0 },
};
static const Clip BALL_C[] = {
  { 0, 600, DP_WOOL, FA, 0, 4, 200, 6, 4, 0 }, { 600, 3700, DP_WOOL, FA, 0, 1, 0, 6, 4, 0 }, { 3700, 4500, DP_WOOL, FB, 0, 4, 200, 6, 4, CHAIN, 800 },
  { 4500, 5600, DP_WOOL, FB, 0, 1, 0, 6, 4, 0 }, { 5600, 6400, DP_WOOL, FA, 0, 4, 400, 6, 4, CHAIN | ARC | CWARM, 800 },  // los amigos, por el aire
  { 5600, 5600, DP_WOOL, FB, 0, 1, 0, 6, 4, 0 }, { 5600, 6400, DP_WOOL, FA, 0, 4, 200, 6, 4, CHAIN | CCOLD, 800 },
  { 6400, 7500, DP_WOOL, FA, 0, 1, 0, 6, 4, 0 }, { 7500, 8500, DP_WOOL, MID, 0, 4, 250, 0, 2, CHAIN, 1000 }, { 8500, 11500, DP_WOOL, MID, 0, 1, 0, 0, 2, 0 },
  { 2800, 3600, DP_ASK, TB, 0, 1, 0, 0, 0, CTRAIT }, { 9100, 10600, DP_NOTE, PAIR, 0, 2, 750, 0, -16, UP | CCOLD }, LOVE(9100, 11000, -24),
};

// ---------- la siesta ----------
static const Beat NAP_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, LIE }, { 0, B, LOOK, 0 }, { 1300, B | LATE, LOOK, 1 },
  { 1900, A | PLAIN, SIT, 1 }, { 2300, A | PLAIN, NOD, 2 }, { 3300, A | PLAIN, DOZE, 0 }, { 1900, A | TRAIT, DOZE, 0 },  // cabecea; el perezoso, ni eso
  { 3800, B, WALK, LIE }, { 5600, B, BOW, 0 }, { 6100, B, SIT, 1 }, { 6500, B, DOZE, 0 },
  { 10900, A | PLAIN, HOP, 1 }, { 11700, A | PLAIN, LOOK, 1 }, { 12100, B | PLAIN, LOOK, 1 },
  { 10900, B | TRAIT, HOP, 1 }, { 11700, B | TRAIT, LOOK, 1 }, { 12100, B | TRAIT, BOW, 0 }, { 12500, AB | TRAIT, LOOK, 1 },  // y no hay quien lo despierte
  { 13000, AB, LOOK, 0 },
};
static const Clip NAP_C[] = {
  { 3600, 10900, FX_ZEDS, TA, 0, 0, 0, 0, 0, CPLAIN }, { 2200, 12500, FX_ZEDS, TA, 0, 0, 0, 0, 0, CTRAIT },
  { 7200, 12100, FX_ZEDS, TB, 0, 0, 0, 0, 0, CPLAIN }, { 7200, 10900, FX_ZEDS, TB, 0, 0, 0, 0, 0, CTRAIT }, LOVE(12200, 13600, -24),
};

// ---------- mirando el cielo: A ve algo y llama a B ----------
static const Beat SKY_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, APART }, { 0, A, WALK, BOND }, { 0, B, LOOK, 0 }, { 2000, A, LEAN, -3 }, { 2600, A, HOP, 1 },
  { 3100, B | LATE, LOOK, 1 }, { 3500, A, LEAN, -3 }, { 4200, B, WALK, BOND }, { 5400, B, LEAN, -3 }, { 6900, AB, HOP, 1 }, { 7700, AB, LEAN, -3 },
  { 8400, A, LOOK, 1 }, { 8800, B, LOOK, 1 }, { 9200, AB | WARM, HUG, 2 }, THANKS(9200), { 11000, AB, LOOK, 0 },
};
static const Clip SKY_C[] = {  // una nube que acaba siendo un conejo; o una baya, si uno es goloso
  TICKS(2600, TA, -12), { 1800, 2100, DP_PUFF, SKY, 0, 1, 0, -44, 0, 0 }, { 2100, 2400, DP_PUFF, SKY, 1, 1, 0, -44, 2, 0 },
  { 2400, 2400, DP_PUFF, SKY, 2, 1, 0, -44, 6, 0 }, { 2400, 6600, DP_PUFF, SKY, 2, 1, 0, -6, 6, CHAIN, 4200 }, { 6600, 6900, DP_PUFF, SKY, 1, 1, 0, -6, 2, 0 },
  { 6900, 6900, DP_PUFF, SKY, 3, 1, 0, -4, 8, 0 }, { 6900, 10800, DP_PUFF, SKY, 3, 1, 0, 34, 8, CHAIN | CPLAIN, 3900 },
  { 6900, 6900, DP_PUFF, SKY, 4, 1, 0, -4, 8, 0 }, { 6900, 10800, DP_PUFF, SKY, 4, 1, 0, 34, 8, CHAIN | CTRAIT, 3900 },
  { 10800, 11100, DP_PUFF, SKY, 1, 1, 0, 34, 2, 0 }, { 11100, 11400, DP_PUFF, SKY, 0, 1, 0, 34, 0, 0 },
  { 6900, 8100, FX_SPARKS, SKY, 0, 0, 0, 0, -8, 0 }, TICKS(6900, TA, -12), TICKS(6900, TB, -12), LOVE(9200, 11600, -24),
};
static const Clip STARS_C[] = {  // de noche, las estrellas, y una que cae
  TICKS(2600, TA, -12), { 1500, 1750, DP_MOON, SKY, 0, 1, 0, 60, 0, 0 }, { 1750, 11350, DP_MOON, SKY, 1, 1, 0, 60, 0, 0 }, { 11350, 11600, DP_MOON, SKY, 0, 1, 0, 60, 0, 0 },
  { 1800, 11600, FX_STARS, SKY }, { 6300, 6300, DP_METEOR, SKY, 0, 1, 0, 96, -34, 0 }, { 6300, 7200, DP_METEOR, SKY, 0, 1, 0, -60, 34, CHAIN, 900 },
  { 7200, 8400, FX_SPARKS, SKY, 0, 0, 0, -60, 34, 0 }, TICKS(6900, TA, -12), TICKS(6900, TB, -12), LOVE(9200, 11600, -24),
};
// nevando, un copo enorme baja despacio hasta la cabeza de B: ahora es A quien se acerca
static const Beat FLAKE_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, BOND }, { 0, A, WALK, APART }, { 0, B, LOOK, 0 }, { 2000, A, LEAN, -3 }, { 2600, A, HOP, 1 },
  { 3100, B | LATE, LOOK, 1 }, { 3900, B, LEAN, -3 }, { 4300, A, WALK, BOND }, { 5500, A, LEAN, -3 }, { 6900, A, HOP, 1 }, { 7300, B, HOP, 1 },
  { 8400, A, LOOK, 1 }, { 8800, B, LOOK, 1 }, { 9200, AB | WARM, HUG, 2 }, THANKS(9200), { 11000, AB, LOOK, 0 },
};
static const Clip FLAKE_C[] = {
  TICKS(2600, TA, -12), { 1500, 1500, DP_FLAKE, TB, 0, 1, 0, 24, -66, 0 }, { 1500, 6900, DP_FLAKE, TB, 0, 1, 0, 0, 6, CHAIN, 5400 },
  { 6900, 8700, DP_FLAKE, TB, 0, 1, 0, 0, 6, 0 }, { 8700, 9900, FX_SPARKS, TB, 0, 0, 0, 0, -8, 0 }, TICKS(6900, TA, -12), LOVE(9200, 11600, -24),
};

// ---------- el muñeco de nieve: A trae el cuerpo y los brazos; B, la cabeza y el gorro ----------
enum : int8_t { MAN = -44, NECK = MAN - 36, TOP = MAN - 60 };  // por detras de los dos, donde no estorba a las demas escenas
enum : uint16_t { MAN_1 = 2800, MAN_2 = 4300, MAN_3 = 6550 };  // cuando esta el cuerpo, la cabeza y la cara
static const Beat SNOWMAN_B[] = {
  { 0, AB, AT, SIDE }, { 0, A | PLAIN, SHAKE, 0 }, { 0, A | TRAIT, HOP, 1 },  // el de hielo no tiene frio
  { 800, A, PUSH, BEDS }, { 1200, B, PUSH, POUR }, { 3000, A, LOOK, 1 }, { 3400, B, SHRINK, 0 }, { 3700, B, HOP, 1 }, { 4500, B, STEP, BEDS },
  { 4700, A, DIG, 2 }, { 5100, B, DIG, 2 }, { 5600, A, LOOK, 1 }, { 6000, B, LOOK, 1 }, { 6200, A, LEAN, 3 }, { 6700, A, LOOK, 1 },
  { 6750, B, SHRINK, 0 }, { 7000, B, HOP, 1 }, { 7900, AB, STEP, BOND + NEAR }, { 8800, AB | WARM, CHEER, 2 }, THANKS(8900), { 10600, AB, LOOK, 0 },
};
#define SNOW_BODY { 0, 1300, DP_SNOWBALL, FA, 0, 1, 0, -2, 2, BEHIND }, { 1300, 2000, DP_SNOWBALL, FA, 1, 1, 0, 4, 2, BEHIND }, \
  { 2000, MAN_1, DP_SNOWBALL, FA, 2, 1, 0, 10, 2, BEHIND }, { MAN_1, MAN_2, DP_SNOWMAN, MID, 0, 1, 0, 0, MAN, CHAIN | BEHIND, 500 }
#define SNOW_HEAD { 0, 1700, DP_SNOWBALL, FB, 0, 1, 0, -2, 2, BEHIND }, { 1700, 3800, DP_SNOWBALL, FB, 1, 1, 0, 4, 2, BEHIND }, \
  { 3800, MAN_2, DP_SNOWBALL, MID, 1, 1, 0, 0, NECK, CHAIN | ARC | BEHIND, 500 }, { MAN_2, MAN_3, DP_SNOWMAN, MID, 1, 1, 0, 0, MAN, BEHIND }
#define SNOW_FACE { MAN_3, 7500, DP_SNOWMAN, MID, 2, 1, 0, 0, MAN, BEHIND }, { 7500, 11200, DP_SNOWMAN, MID, 3, 1, 0, 0, MAN, BEHIND }, \
  { 5500, 6250, DP_TWIG, HA, 0, 1, 0, 0, 0, 0 }, { 6250, MAN_3, DP_TWIG, MID, 0, 1, 0, -22, NECK, CHAIN, 300 }, \
  { 5900, 7100, DP_HAT, HB, 0, 1, 0, 0, 0, 0 }, { 7100, 7500, DP_HAT, MID, 0, 1, 0, 0, TOP, CHAIN | ARC, 400 }, \
  { 100, 700, DP_HUFF, HA, 0, 3, 200, 4, 0, ONCE | CPLAIN }, { 7500, 8700, FX_SPARKS, MID, 0, 0, 0, 0, TOP, 0 }, LOVE(8900, 11000, -46)
static const Clip SNOWMAN0_C[] = { SNOW_BODY, SNOW_HEAD, SNOW_FACE };
static const Clip SNOWMAN1_C[] = { { 0, MAN_2, DP_SNOWMAN, MID, 0, 1, 0, 0, MAN, BEHIND }, SNOW_HEAD, SNOW_FACE };
static const Clip SNOWMAN2_C[] = { { 0, MAN_3, DP_SNOWMAN, MID, 1, 1, 0, 0, MAN, BEHIND }, SNOW_FACE };
// ya esta hecho: van a verlo, y se le cae el gorro
static const Beat VISIT_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, BEDS }, { 400, B, WALK, BEDS }, { 1700, A, HOP, 1 }, { 2100, B, HOP, 1 }, { 3100, A, GASP, 0 }, { 3500, B, GASP, 0 },
  { 4200, B, BOW, 0 }, { 4700, B, LOOK, 1 }, { 5000, A, LOOK, 1 }, { 5350, B, SHRINK, 0 }, { 5600, B, HOP, 1 }, { 6600, A, HOP, 1 },
  { 7400, AB, STEP, BOND + NEAR }, { 8300, AB | WARM, CHEER, 1 }, THANKS(8300), { 9600, AB, LOOK, 0 },
};
static const Clip VISIT_C[] = {
  { 0, 3000, DP_SNOWMAN, MID, 3, 1, 0, 0, MAN, BEHIND }, { 3000, 6100, DP_SNOWMAN, MID, 2, 1, 0, 0, MAN, BEHIND }, { 6100, 10000, DP_SNOWMAN, MID, 3, 1, 0, 0, MAN, BEHIND },
  { 3000, 3000, DP_HAT, MID, 0, 1, 0, 0, TOP, 0 }, { 3000, 4500, DP_HAT, FB, 0, 1, 0, 4, 2, CHAIN | ARC, 500 }, { 4500, 5700, DP_HAT, HB, 0, 1, 0, 0, 0, CHAIN, 300 },
  { 5700, 6100, DP_HAT, MID, 0, 1, 0, 0, TOP, CHAIN | ARC, 400 }, TICKS(3100, TA, 0), TICKS(3500, TB, 0), { 6100, 7300, FX_SPARKS, MID, 0, 0, 0, 0, TOP, 0 },
  LOVE(8300, 9900, -46),
};

// ---------- una hoja de paraguas ----------
static const Beat LEAF_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, BOND }, { 0, A, LOOK, 0 }, { 0, B, SHAKE, 0 }, { 500, A, LOOK, 1 }, { 1600, B, GASP, 0 }, { 2000, B, LOOK, 1 },
  // los amigos, corriendo a meterse los dos debajo
  { 1100, A | WARM, RUN, BOND }, { 3100, AB | WARM, HUG, 1 }, { 4400, AB | WARM, SWAY, 2 }, { 6100, AB | WARM, HUG, 2 },
  // si no, va a darsela a B y se aparta; hasta que B ve que se esta mojando y le hace sitio
  { 1100, A | COLD, WALK, -4 }, { 3300, A | COLD, LEAN, 3 }, { 4100, A | COLD, STEP, BOND }, { 4500, B | COLD, NOD, 1 }, { 5000, A | COLD, SHAKE, 0 },
  { 5700, B | COLD, GASP, 0 }, { 6500, B | COLD, STEP, 10 }, { 6900, A | COLD, STEP, 10 }, { 7700, A | COLD, LOOK, 1 }, THANKS(8100),
  { 9200, A, SHAKE, 0 }, { 9600, B, SHAKE, 0 }, { 10500, AB, LOOK, 0 },
};
enum : int8_t { STEM = 28 };  // el rabo, por detras de la cabeza
static const Clip LEAF_C[] = {
  { 0, 3000, DP_FROND, TA, 2, 1, 0, 0, STEM, BEHIND | CPLAIN },
  { 0, 350, DP_FROND, TA, 0, 1, 0, 0, STEM - 10, BEHIND | CTRAIT }, { 350, 700, DP_FROND, TA, 1, 1, 0, 0, STEM - 4, BEHIND | CTRAIT },  // al de planta le crece
  { 100, 1300, FX_SPARKS, TA, 0, 0, 0, 0, -20, CTRAIT }, { 700, 3000, DP_FROND, TA, 2, 1, 0, 0, STEM, BEHIND | CTRAIT },
  { 3000, 3400, DP_FROND, TA, 2, 1, 0, 0, STEM, BEHIND | CCOLD }, { 3400, 7100, DP_FROND, TB, 2, 1, 0, 0, STEM, CHAIN | BEHIND | FIXED | CCOLD, 500 },
  { 7100, 11200, DP_FROND, ROOF, 2, 1, 0, 0, STEM, CHAIN | BEHIND | FIXED | CCOLD, 500 },
  { 3000, 3000, DP_FROND, TA, 2, 1, 0, 0, STEM, 0 }, { 3000, 11200, DP_FROND, ROOF, 2, 1, 0, 0, STEM, CHAIN | BEHIND | FIXED | CWARM, 500 },
  { 700, 2000, FX_DRIPS, TA, 0, 0, 0, 0, STEM }, { 4800, 5600, FX_DRIPS, TB, 0, 0, 0, 0, STEM, FIXED | CCOLD },
  { 4000, 7700, FX_DRIPS, ROOF, 0, 0, 0, 0, STEM, FIXED | CWARM }, { 7700, 11000, FX_DRIPS, ROOF, 0, 0, 0, 0, STEM, FIXED },
  { 0, 2200, FX_DRIPS, TB, 1 }, { 4000, 7300, FX_DRIPS, TA, 1, 0, 0, 0, 0, CCOLD },
  { 5700, 6250, DP_TICKS, TB, 0, 1, 0, 0, 0, CCOLD }, LOVE(6200, 9000, -46),
};

// ---------- a saltar en el charco ----------
#define RAINBOW(t, end) { t, end - 400, DP_RAINBOW, PAIR, 0, 3, 250, 0, 0, ONCE }, { end - 400, end - 200, DP_RAINBOW, PAIR, 1, 1, 0, 0, 0, 0 }, \
  { end - 200, end, DP_RAINBOW, PAIR, 0, 1, 0, 0, 0, 0 }
static const Beat PUDDLE_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, BOND }, { 0, B, LOOK, 0 }, { 700, B, WALK, APART }, { 1700, A, BOW, 0 }, { 2200, A, HOP, 1 },
  { 2900, B, GASP, 0 }, { 3300, A, SHRINK, 0 }, { 3700, B | COLD, BOW, 0 }, { 4200, B | COLD, WALK, BOND }, { 3900, B | WARM, RUN, BOND },  // ¿se ha enfadado? ¡que va!
  { 4900, B, HOP, 1 }, { 5600, A, GASP, 0 }, { 6400, AB | WARM, HOP, 3 }, { 6400, A | COLD, HOP, 1 }, { 7100, B | COLD, HOP, 1 },
  { 8700, A, SHAKE, 0 }, { 9000, B, SHAKE, 0 }, { 9600, AB | WARM, HUG, 1 }, THANKS(9600), { 10900, AB, LOOK, 0 },
};
#define SPLASHED(t, at, f, how) { t, t + 700, FX_SPLASH, at, f, 0, 0, 12, 8, how }
static const Clip PUDDLE_C[] = {
  { 0, 250, DP_PUDDLE, MID, 0, 1, 0, 0, 8, BEHIND }, { 250, 500, DP_PUDDLE, MID, 1, 1, 0, 0, 8, BEHIND }, { 500, 2760, DP_PUDDLE, MID, 2, 1, 0, 0, 8, BEHIND },
  { 2760, 3500, DP_PUDDLE, MID, 3, 1, 0, 0, 8, BEHIND }, { 3500, 5460, DP_PUDDLE, MID, 2, 1, 0, 0, 8, BEHIND }, { 5460, 9000, DP_PUDDLE, MID, 3, 1, 0, 0, 8, BEHIND },
  { 9000, 10900, DP_PUDDLE, MID, 2, 1, 0, 0, 8, BEHIND }, { 10900, 11150, DP_PUDDLE, MID, 1, 1, 0, 0, 8, BEHIND }, { 11150, 11400, DP_PUDDLE, MID, 0, 1, 0, 0, 8, BEHIND },
  SPLASHED(2760, UA, 0, CPLAIN), SPLASHED(2760, UA, 1, CTRAIT), SPLASHED(5460, UB, 0, 0),  // el de agua salpica mas
  SPLASHED(6960, UA, 1, 0), SPLASHED(6960, UB, 2, CWARM), SPLASHED(7660, UA, 2, CWARM), SPLASHED(7660, UB, 1, 0), SPLASHED(8360, UA, 1, CWARM), SPLASHED(8360, UB, 2, CWARM),
  TICKS(2900, TB, 0), TICKS(5600, TA, 0), { 2900, 4100, FX_DRIPS, TB, 1 }, { 8700, 9600, FX_DRIPS, TA, 1 }, { 9000, 9900, FX_DRIPS, TB, 1 },
  RAINBOW(8700, 11300), LOVE(9700, 11000, -4),
};
// con uno de fuego, desde la orilla: a tirar piedras
static const Beat PEBBLES_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, BOND + 40 }, { 400, B, WALK, BOND + 40 }, { 1500, A, BOW, 0 }, { 2100, A, LOOK, 1 }, { 2900, A, LEAN, 3 },
  { 3300, A, LOOK, 1 }, { 3600, B, GASP, 0 }, { 4100, B, HOP, 1 }, { 4900, B, BOW, 0 }, { 5500, B, LOOK, 1 }, { 6200, B, LEAN, 3 }, { 6600, B, LOOK, 1 },
  { 6900, A, GASP, 0 }, { 7400, AB | WARM, CHEER, 2 }, { 7400, A | COLD, HOP, 1 }, { 7800, B | COLD, HOP, 1 }, THANKS(8900), { 10150, AB, LOOK, 0 },
};
static const Clip PEBBLES_C[] = {
  { 0, 250, DP_PUDDLE, MID, 0, 1, 0, 0, 4, BEHIND }, { 250, 10450, DP_PUDDLE, MID, 1, 1, 0, 0, 4, BEHIND }, { 10450, 10700, DP_PUDDLE, MID, 0, 1, 0, 0, 4, BEHIND },
  { 1200, 1800, DP_PEBBLE, FA, 0, 1, 0, -10, 2, 0 }, { 1800, 2900, DP_PEBBLE, HA, 0, 1, 0, 0, 0, CHAIN, 300 }, { 2900, 3400, DP_PEBBLE, MID, 0, 1, 0, 0, -4, CHAIN | ARC, 500 },
  { 4600, 5200, DP_PEBBLE, FB, 0, 1, 0, -10, 2, 0 }, { 5200, 6200, DP_PEBBLE, HB, 0, 1, 0, 0, 0, CHAIN, 300 }, { 6200, 6700, DP_PEBBLE, MID, 0, 1, 0, 0, -4, CHAIN | ARC, 500 },
  { 3400, 4100, FX_SPLASH, MID }, { 6700, 7400, FX_SPLASH, MID, 1 }, TICKS(3600, TB, 0), TICKS(6900, TA, 0), RAINBOW(7500, 10600), LOVE(8400, 10000, -4),
};

// ---------- arrimados, que hace frio ----------
#define HUDDLED { 900, B | LATE, LOOK, 1 }, { 2000, B, WALK, BOND }, { 2400, A, WALK, BOND }, \
  { 3800, AB | WARM, HUG, 2 }, { 4300, A | COLD, STEP, NEAR }, { 4700, B | COLD, STEP, NEAR }, { 5600, AB | COLD, HUG, 0 }, THANKS(8600), { 9900, AB, LOOK, 0 }
static const Beat HUDDLE_B[] = { { 0, A, AT, POLITE }, { 0, B, AT, SIDE }, { 0, A, SHAKE, 0 }, { 0, B, LOOK, 0 }, HUDDLED };
static const Beat FROST_B[] = { { 0, A, AT, POLITE }, { 0, B, AT, SIDE }, { 0, A, HOP, 2 }, { 0, B, LOOK, 0 }, HUDDLED };  // al de hielo, el frio le encanta
#define BREATH(t, at, how) { t, t + 600, DP_HUFF, at, 0, 3, 200, 6, 0, ONCE | how }
#define COSY TICKS(1500, TB, 0), BREATH(5600, PAIR, CPLAIN), BREATH(7000, PAIR, CPLAIN), \
  { 3800, 9900, FX_GLOW, TB, 0, 0, 0, 0, 0, CTRAIT }, LOVE(7900, 10300, -24)  // el de fuego es la estufa
static const Clip HUDDLE_C[] = { BREATH(300, HA, 0), BREATH(1500, HA, 0), COSY };
static const Clip FROST_C[] = { { 100, 1500, FX_SPARKS, TA }, COSY };
// ---------- un trueno: A se pone del lado de la tormenta ----------
static const Beat STORM_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, BOND }, { 0, A, LOOK, 0 }, { 900, B, GASP, 0 }, { 1300, B, SHAKE, -2 }, { 1300, A, LOOK, 1 }, { 1700, A, RUN, BOND }, { 3000, A, HUG, 1 },
  { 3700, B | PLAIN, LOOK, 1 }, { 4500, A, STOMP, 1 }, { 4500, B | PLAIN, GASP, 0 }, { 4500, B | TRAIT, SHAKE, -3 },  // el segundo, A ni se inmuta
  { 5300, A | WARM, HUG, 2 }, { 5700, B | WARM, HUG, 2 }, { 5300, A | COLD, STEP, NEAR }, { 5700, B | COLD, STEP, NEAR }, THANKS(6600),
  { 8200, AB, LEAN, -3 }, { 8800, B, HOP, 1 }, { 9200, A, HOP, 1 }, { 10000, AB, LOOK, 0 },  // y el tercero ya no asusta
};
static const Clip STORM_C[] = {
  { 0, 300, DP_CLOUD, SKY, 4, 1, 0, -108, -8, 0 }, { 300, 600, DP_CLOUD, SKY, 2, 1, 0, -108, -4, 0 }, { 600, 9300, DP_CLOUD, SKY, 0, 2, 600, -108, 0, 0 },
  { 9300, 9600, DP_CLOUD, SKY, 2, 2, 600, -108, -4, 0 }, { 9600, 9900, DP_CLOUD, SKY, 4, 2, 600, -108, -8, 0 },
  { 750, 1200, DP_BOLT, SKY, 0, 1, 0, -108, 24, 0 }, { 4300, 4750, DP_BOLT, SKY, 0, 1, 0, -108, 24, 0 }, { 8000, 8450, DP_BOLT, SKY, 0, 1, 0, -108, 24, 0 },
  TICKS(900, TB, 0), TICKS(4500, TB, 0), LOVE(6000, 8000, -24),
};

// ---------- de paseo: a un lado, media vuelta y al otro ----------
static const Beat STROLL_B[] = {
  { 0, A, AT, SIDE }, { 0, B, BESIDE, BOND + 6 }, { 0, B, LOOK, 0 }, { 500, B, LOOK, 1 }, { 1000, B, WALK, SIDE },
  { 1000, A | WARM, FOLLOW, BOND + 6 }, { 1500, A | COLD, FOLLOW, BOND + 6 },  // los amigos, al mismo paso
  { 5000, B, LOOK, 1 }, { 5400, A, HOP, 1 }, { 5800, B, HOP, 1 }, { 6700, A, WALK, SIDE }, { 6700, B | WARM, FOLLOW, BOND + 6 }, { 7200, B | COLD, FOLLOW, BOND + 6 },
  { 10700, A, LOOK, 1 }, { 11100, AB | WARM, HUG, 1 }, THANKS(11100), { 12350, AB, LOOK, 0 },
};
static const Clip STROLL_C[] = {
  { 1600, 4200, DP_NOTE, PAIR, 0, 2, 650, 0, -16, UP | CWARM }, { 7300, 9900, DP_NOTE, PAIR, 0, 2, 650, 0, -16, UP | CWARM }, LOVE(11100, 12700, -24),
};

#include "duo_set_a.h"

#include "duo_set_c.h"

#define SCRIPT(scene, step, b, c, ms) { scene, step, b##_B, c##_C, sizeof(b##_B) / sizeof(Beat), sizeof(c##_C) / sizeof(Clip), ms }
static const Script SCRIPTS[] = {
  SCRIPT(DS_CHASE, 0, CHASE, CHASE, 10500), SCRIPT(DS_GARDEN, 0, SOW, SOW, 10000), SCRIPT(DS_GARDEN, 1, WATER, WATER, 10000), SCRIPT(DS_GARDEN, 2, SPROUT, SPROUT, 9300),
  SCRIPT(DS_GARDEN, 3, HARVEST, HARVEST, 11100), SCRIPT(DS_BERRY, 0, BERRY, BERRY, 10500), SCRIPT(DS_EGG, 0, EGG, EGG, 10500), SCRIPT(DS_BABY, 0, BABY, BABY, 59000),
  SCRIPT(DS_BABY, 1, PEEK, PEEK, 8800), SCRIPT(DS_FIRST, 0, FIRST, FIRST, 8800), SCRIPT(DS_SULK, 0, SULK, SULK, 8200), SCRIPT(DS_QUARREL, 0, QUARREL, QUARREL, 9000),
  SCRIPT(DS_BUTT, 0, BUTT, BUTT, 11000), SCRIPT(DS_SORRY, 0, SORRY, SORRY, 14000), SCRIPT(DS_SOOTHE, 0, SOOTHE, SOOTHE, 7400),
  SCRIPT(DS_OVERNIGHT, 0, OVERNIGHT, OVERNIGHT, 7200),
  SCRIPT(DS_BALL, 0, BALL, BALL, 11500), SCRIPT(DS_NAP, 0, NAP, NAP, 13600), SCRIPT(DS_SKY, 0, SKY, SKY, 11600), SCRIPT(DS_SKY, 1, SKY, STARS, 11600),
  SCRIPT(DS_SKY, 2, FLAKE, FLAKE, 11600), SCRIPT(DS_SNOWMAN, 0, SNOWMAN, SNOWMAN0, 11200), SCRIPT(DS_SNOWMAN, 1, SNOWMAN, SNOWMAN1, 11200),
  SCRIPT(DS_SNOWMAN, 2, SNOWMAN, SNOWMAN2, 11200), SCRIPT(DS_SNOWMAN, 3, VISIT, VISIT, 10000), SCRIPT(DS_LEAF, 0, LEAF, LEAF, 11200),
  SCRIPT(DS_PUDDLE, 0, PUDDLE, PUDDLE, 11400), SCRIPT(DS_PUDDLE, 1, PEBBLES, PEBBLES, 10700), SCRIPT(DS_HUDDLE, 0, HUDDLE, HUDDLE, 10500),
  SCRIPT(DS_HUDDLE, 1, STORM, STORM, 10600), SCRIPT(DS_HUDDLE, 2, FROST, FROST, 10500), SCRIPT(DS_STROLL, 0, STROLL, STROLL, 13000),
  SCRIPT(DS_SHY, 0, SHY, SHY, 9500), SCRIPT(DS_ALONE, 0, ALONE, ALONE, 8800), SCRIPT(DS_MAIL, 0, MAIL, MAIL, 10300), SCRIPT(DS_PETALS, 0, PETALS, PETALS, 9800), SCRIPT(DS_INCH, 0, INCH, INCH, 11000),
  SCRIPT(DS_REUNION, 0, REUNION, REUNION, 8600), SCRIPT(DS_SNATCH, 0, SNATCH, SNATCH, 8200), SCRIPT(DS_JEALOUS, 0, JEALOUS, JEALOUS, 9400),
  SCRIPT(DS_TIDY, 0, TIDY, TIDY, 10800),
};
static const Script &script(uint8_t scene, uint8_t step) {
  if (scene == DS_GARDEN) step &= 3;
  if (scene == DS_BABY && step) step = 1;
  const Script *base = SCRIPTS;
  for (const Script &s : SCRIPTS) {
    if (s.scene != scene) continue;
    if (s.step == step) return s;
    if (!s.step) base = &s;
  }
  return *base;
}
static bool warm(const DuoCast &c, uint8_t scene) { return scene == DS_FIRST ? c.match >= 0 : c.level >= 2; }

// ---------- cada uno, en el instante t ----------
#define HOP_MS 700   // se encoge, salta y cae: a 10 fotogramas por segundo, se ve cada parte
#define LAND_MS 560  // cuando toca el suelo
#define EASE_MS 120  // en inclinarse o encogerse

static int gapOf(const DuoCast &c, int v) {
  static const uint8_t BY[4] = { 30, 16, 6, 0 };
  return v < BOND ? v : v - BOND + BY[min<int>(c.level, 3)];
}
static int spot(const DuoCast &c, int who, int v, bool right) {
  const DuoBody &me = who ? c.b : c.a;
  int gap = gapOf(c, v);
  if (v == LIE) gap = max<int>(gap, me.nap[right == c.mirror]);  // que no tape al otro
  if (v <= BACKS + APART) gap = min<int>(APART, max<int>(v - BACKS, me.tail));
  int d = min((me.w + 1) / 2 - 3 + gap, DUO_REACH);
  return DUO_CX + (right ? d : -d);
}

struct Pose {
  int x = 0, y = DUO_GROUND, dir = 1, side = 1;  // dir: a donde mira (0, al niño); side: de lado, a donde miraba
  int lean = 0, sink = 0, lift = 0;
  int dx = 0, dip = 0;  // tiembla; respira o mastica: es solo suyo, lo que lleva no se mueve
  uint8_t act = PMD_IDLE;
  uint32_t ms = 0;
  bool moving = false;
  bool right = false;  // su lado del escenario: cambia al cruzar (PASS)
  uint8_t flash = 0;
};
struct Way { int in; bool right; };  // hacia donde tiene al otro, y cual es el lado del otro
static bool crosses(const Beat &e) { return e.who & PASS && (e.op == AT || e.op == WALK || e.op == RUN || e.op == STEP); }

// el gesto e, dt despues de empezar; p es como estaba al empezarlo
static Pose gesture(const DuoCast &c, int who, const Pose &p, const Beat &e, uint32_t dt, uint32_t t, const Way &w) {
  const DuoBody &me = who ? c.b : c.a, &you = who ? c.a : c.b;
  const int in = w.in;
  const bool walks = me.acts >> PMD_WALKL & me.acts >> PMD_WALKR & 1;
  Pose q;
  q.x = p.x;
  q.dir = p.dir;
  q.side = p.side;
  q.right = p.right != crosses(e);
  int lean = 0, sink = 0, own = -1;  // own: la accion suya que lo hace mejor (y mira al niño)
  bool still = false, raw = false;   // still: de pie, respira; raw: ya se mueve solo, sin suavizar
  switch (e.op) {
    case AT: q.x = spot(c, who, e.v, q.right); q.dir = in; break;
    case LOOK: q.dir = e.v * in; still = true; break;
    case SIT: q.dir = e.v * in; sink = 3; still = true; break;
    case HUG: q.dir = in; lean = e.v; sink = 1; still = true; break;
    case DOZE: own = PMD_SLEEP; q.dir = 0; q.ms = dt; sink = 3; still = true; break;
    case WALK: case RUN: case FOLLOW: case CATCH: case STEP: case PUSH: case BESIDE: {
      int to = spot(c, who, e.v, q.right);
      if (e.op == FOLLOW || e.op == CATCH || e.op == BESIDE) {
        const int out = w.right ? 1 : -1;  // va detras: hacia la orilla del otro
        to = spot(c, !who, SIDE, w.right) - out * ((me.w + 1) / 2 + (you.w + 1) / 2 - 6 + max(me.tail, you.tail) + gapOf(c, e.v));
        if (e.op == BESIDE) { q.x = max(DUO_CX - DUO_REACH, min(DUO_CX + DUO_REACH, to)); q.dir = in; break; }
        if ((to - p.x) * out < 0) to = p.x;  // con mucha cola ya esta a esa distancia
      }
      int d = to - p.x, go = (int)(dt * (e.op == RUN || e.op == CATCH ? 74 : e.op >= STEP ? 26 : 44) / 1000);
      q.moving = go < abs(d);
      q.x = q.moving ? p.x + (d > 0 ? go : -go) : to;
      if (!q.dir) q.dir = in;
      if (e.op < STEP && abs(d) > 2) q.dir = d > 0 ? 1 : -1;
      if (e.op == PUSH) lean = 3;
      still = !q.moving && e.op != PUSH;
      break;
    }
    case SPIN: {
      const int k = (int)(dt / SPIN_MS);
      if (k < e.v * 3) q.dir = (k % 3 - 1) * in;
      else { q.dir = in; still = true; }
      break;
    }
    case HOP: case CHEER: case STOMP: case STRIKE: {
      const bool art = e.op == STRIKE && me.acts >> PMD_ATTACK & 1;
      const uint32_t one = art ? max<int>(me.atk, 1) : HOP_MS;
      int k = (int)(dt % one);
      if (e.op == STRIKE) q.dir = 0;
      if (dt >= e.v * one) { still = true; break; }
      raw = true;
      if (art) { own = PMD_ATTACK; q.ms = k; break; }
      if (e.op == STRIKE) q.flash = 1 + k * 99 / HOP_MS;
      if (e.op == CHEER) { own = PMD_POSE; q.ms = k; }
      if (k < 100 || k >= LAND_MS) sink = k < 100 ? 2 : 3;
      else {
        const float u = (k - 100) / (float)(LAND_MS - 100);
        q.lift = (int)lroundf((e.op == STOMP ? 6 : max(13 - me.w / 24, 7)) * 4 * u * (1 - u));
      }
      break;
    }
    case NOD:
      if (dt >= (uint32_t)e.v * 500) { still = true; break; }
      own = PMD_NOD;
      if (dt % 500 < 300) lean = sink = 3;
      q.ms = dt;
      break;
    case BOW: lean = sink = 3; break;
    case LEAN: lean = e.v; break;
    case SHAKE: lean = e.v; q.dx = dt / 200 & 1 ? 2 : -2; break;
    case SHRINK: lean = -2; sink = 3; break;
    case GASP: lean = -3; break;
    case DIG:
      if (dt >= (uint32_t)e.v * 450) { still = true; break; }
      if (dt % 450 < 250) { lean = 3; sink = 4; }
      raw = true;
      break;
    case EAT:
      own = PMD_EAT;
      if (dt % 600 >= 100 && dt % 600 < 400) q.dip = 3;
      raw = true;
      q.ms = dt;
      break;
    case SWAY:
      q.dir = in;
      if (dt < (uint32_t)e.v * 800) lean = dt / 400 & 1 ? -2 : 2;
      else still = true;
      break;
  }
  if (q.dir) q.side = q.dir;
  if (own >= 0 && me.acts >> own & 1) {  // la tiene dibujada
    q.act = own;
    q.dir = q.dip = 0;
    return q;
  }
  q.ms = 0;
  lean *= q.dir;
  if (!raw && dt < EASE_MS) {
    lean = p.lean + (lean - p.lean) * (int)dt / EASE_MS;
    sink = p.sink + (sink - p.sink) * (int)dt / EASE_MS;
  }
  if (!q.dir || !walks) q.ms = walks ? dt : t;  // PMD_IDLE ya respira
  else {
    q.act = q.dir > 0 ? PMD_WALKR : PMD_WALKL;
    if (q.moving) q.ms = dt + 190;  // empieza ya con el paso dado
    else if (still && dt > 300 && (t + (who && c.level < 2 ? 375 : 0)) % 1500 >= 750) q.dip = 1;  // los amigos respiran a la vez
  }
  if (q.dir && !walks) {  // sin dibujo de andar: se echa hacia donde mira y va a saltitos
    lean = max(-3, min(3, lean + 2 * q.dir));
    if (q.moving) q.lift = (int)lroundf(8 * fabsf(sinf(dt * 0.0075f)));
  }
  q.lean = lean;
  q.sink = sink;
  return q;
}

static bool applies(const DuoCast &c, const Beat &b, int who, bool ok) {
  return b.who & 1 << who && !(b.who & WARM && !ok) && !(b.who & COLD && ok) && !(b.who & TRAIT && !c.trait) && !(b.who & PLAIN && c.trait);
}
static uint32_t startOf(const DuoCast &c, const Beat &b) { return b.t + (b.who & LATE ? c.late : 0); }

static bool sideOf(const DuoCast &c, const Script &s, int who, bool ok, uint32_t t) {  // true: el suyo es el derecho
  bool right = who;
  for (int k = 0; k < s.nb; k++)
    if (crosses(s.b[k]) && applies(c, s.b[k], who, ok) && startOf(c, s.b[k]) <= t) right = !right;
  return right;
}
static int walked(const DuoCast &c, const Script &s, int who, bool ok, uint32_t t) {  // solo su x, que no depende de adonde mire
  Pose p;
  p.right = who;
  const Beat *e = nullptr;
  uint32_t t0 = 0;
  for (int k = 0; k <= s.nb; k++) {
    const Beat *next = k < s.nb ? &s.b[k] : nullptr;
    if (next && (next->op == LANE || !applies(c, *next, who, ok))) continue;
    const uint32_t t1 = next ? startOf(c, *next) : UINT32_MAX;
    if (e) p = gesture(c, who, p, *e, min(t, t1) - t0, t, { 1, sideOf(c, s, !who, ok, t0) });
    if (t1 > t) break;
    e = next;
    t0 = t1;
  }
  return p.x;
}
static Way wayOf(const DuoCast &c, const Script &s, int who, bool ok, bool cross, uint32_t t) {
  if (!cross) return { who ? -1 : 1, !who };
  return { walked(c, s, !who, ok, t) > walked(c, s, who, ok, t) ? 1 : -1, sideOf(c, s, !who, ok, t) };
}

// LANE: cuanto pisa por delante (o por detras) de la linea
static int laneOf(const DuoCast &c, const Script &s, int who, bool ok, uint32_t t) {
  int y = 0, to = 0;
  uint32_t t0 = 0;
  auto go = [&](uint32_t dt) {
    const int k = min<int>(abs(to - y), dt * 26 / 1000);
    y += to > y ? k : -k;
  };
  for (int k = 0; k < s.nb; k++) {
    const Beat &b = s.b[k];
    if (b.op != LANE || !applies(c, b, who, ok)) continue;
    const uint32_t t1 = startOf(c, b);
    if (t1 > t) break;
    go(t1 - t0);
    to = max(-LANE_MAX, min<int>(LANE_MAX, b.v));
    if (!t1) y = to;
    t0 = t1;
  }
  go(t - t0);
  return y;
}
static int laneRoom(int x) {  // lo que cabe por delante de la linea: el patio es una elipse (yardClamp)
  const float u = (x - YARD_CX) / (float)YARD_RX;
  return max(0, (int)(YARD_CY + YARD_RY * sqrtf(1 - u * u)) - DUO_GROUND);
}

// ---------- las cosas, en el instante t ----------
struct Stage { const DuoCast &c; Pose p[2]; bool swap; };  // swap: A esta a la derecha de B

static void place(const Stage &s, const Clip &k, int &x, int &y) {
  int at = k.at, dx = k.dx;
  const int dy = k.dy;
  const DuoBody &a = s.c.a, &b = s.c.b;
  if (at == MID || at == SOIL) { x = DUO_CX + dx; y = DUO_GROUND + (at == SOIL ? 32 : 4) + dy; return; }
  if (at == TAP) { x = (s.c.mirror ? 2 * DUO_CX - s.c.tapX : s.c.tapX) + dx; y = s.c.tapY + dy; return; }
  if (at == SKY) { x = DUO_CX + dx; y = 132 + dy; return; }
  if (at == PAIR) {
    const int in = s.swap ? -1 : 1;
    x = (s.p[0].x + in * (a.w / 2) + s.p[1].x - in * (b.w / 2)) / 2 + in * dx;
    y = min(s.p[0].y - a.h, s.p[1].y - b.h) - 4 + dy;
    return;
  }
  if (at == ROOF) {  // la sujeta B, o A si es bastante mas alto; echada hacia el otro
    at = a.h > b.h + 20 ? TA : TB;
    dx = min((at == TB ? b : a).w / 3, 20);
  }
  const int who = (at - HA) & 1;
  const DuoBody &m = who ? b : a;
  const Pose &p = s.p[who];
  const int lean = k.how & FIXED ? 0 : p.lean * 2, sink = k.how & FIXED ? 0 : p.sink;
  x = p.x;
  if (at >= TA) { x += lean + (who != s.swap ? -dx : dx); y = p.y - m.h + sink * 3 - 4 + dy; return; }  // sin dar saltos con el
  if (at >= UA) { x = max(DUO_CX - 40, min(DUO_CX + 40, x + p.side * dx)); y = p.y + 2 + dy; return; }  // los grandes solo meten las patas de delante
  if (at >= FA) { x += p.side * (m.w / 2 + 8 + dx); y = p.y + 2 + dy; return; }
  x += p.side * (m.hand + 6 + dx) + lean;
  y = min(p.y + 4, p.y - m.h * 42 / 100 + 12 + sink * 3 + dy) - p.lift;
}

static void put(DuoFrame &f, uint8_t id, uint8_t frame, int x, int y, bool flip, bool front) {
  if (f.n >= DUO_MAX_PROPS) return;
  f.p[f.n++] = { id, frame, (int16_t)(x & ~1), (int16_t)(y & ~1), flip, front };
}

// polvo de una caida o de una carrera, a un lado (dir) de x
static void dust(DuoFrame &f, int x, int y, int dir, int dt) {
  if (dt >= 0 && dt < 500) put(f, DP_DUST, dt < 100 ? 0 : dt < 300 ? 1 : 2, x + dir * dt / 40, y + 2, false, true);
}

// lo que vuela: sale de (x, y) a (vx, vy) pixeles por segundo y cae hasta floor
static void toss(DuoFrame &f, uint8_t id, uint8_t frame, int x, int y, int vx, int vy, int g, int floor, int dt, bool front) {
  float u = dt / 1000.0f, yy = y + vy * u + g * u * u / 2;
  if (yy > floor && vy * 1000 + g * dt > 0) {  // ya ha caido: se queda donde dio
    u = (-vy + sqrtf((float)vy * vy + 2.0f * g * max(floor - y, 0))) / g;
    yy = floor;
  }
  put(f, id, frame, x + (int)(vx * u), (int)yy, false, front);
}

static void effect(DuoFrame &f, const Stage &s, const Clip &k, int dt) {
  int x, y;
  place(s, k, x, y);
  const int who = k.at == HB || k.at == FB, d = s.p[who].side, suelo = k.at >= HA && k.at <= FB ? s.p[who].y : DUO_GROUND;
  switch (k.id) {
    case FX_SPARKS: {
      static const int8_t AT_[5][2] = { { -22, -8 }, { 24, -16 }, { -30, 14 }, { 28, 12 }, { 4, -26 } };
      static const uint8_t F[4] = { 1, 2, 2, 0 };
      for (int i = 0; i < 5; i++) {
        int u = dt - i * 190;
        if (u >= 0 && u < 440) put(f, DP_SPARK, F[u / 110], x + AT_[i][0], y + AT_[i][1], false, true);
      }
      break;
    }
    case FX_CLODS: {  // unos hacia delante y los otros, por detras de el
      int back = s.p[who].x - d * ((who ? s.c.b : s.c.a).w / 2 - 12 + k.dx);
      toss(f, DP_CLOD, 0, x, y - 6, d * 34, -112, 340, y + 6, dt, true);
      toss(f, DP_CLOD, 1, x + d * 8, y - 4, d * 58, -88, 340, y + 8, dt, true);
      toss(f, DP_CLOD, 0, back, y - 6, -d * 70, -96, 340, y, dt, false);
      toss(f, DP_CLOD, 1, back + d * 8, y - 4, -d * 46, -124, 340, y, dt, false);
      break;
    }
    case FX_CRUMBS:
      toss(f, DP_CRUMB, 0, x - 4, y + 4, -14, -10, 340, suelo, dt, true);
      toss(f, DP_CRUMB, 1, x + 4, y + 4, 14, -10, 340, suelo, dt, true);
      break;
    case FX_STRANDS: {
      static const int8_t V[10][4] = { { -19, -7, -125, -44 }, { -14, -20, -58, -94 }, { -9, -18, -49, -91 }, { -10, -26, 12, -85 }, { 9, -20, 34, -97 },
                                       { 9, -24, 56, -125 }, { 16, -12, 109, -100 }, { 25, -9, 125, -82 }, { -21, 6, -95, -17 }, { -18, 18, -48, -12 } };
      for (int i = 0; i < 10; i++)
        if (dt < 1200 + i * 60) toss(f, DP_STRAND, (i & 1 ? 3 : 0) + i * 2 % 3, x + V[i][0], y + V[i][1], V[i][2], V[i][3], 520, 284 + i * 7 % 10 * 2, dt, false);
      break;
    }
    case FX_BRAWL: {  // los tapa: mas polvaredas cuanto mas grandes son
      int ms = k.end - k.t, fr = dt < 250 ? 0 : dt < ms - 400 ? 1 : 2;
      int hw = min(s.c.a.w, s.c.b.w) / 2 + 10, h = min(s.c.a.h, s.c.b.h);
      int nx = max(1, min(3, (hw + 44) / 60)), ny = h > 60 ? 2 : 1;
      for (int r = ny - 1; r >= 0; r--)
        for (int i = -(nx - 1); i <= nx - 1; i += 2)
          put(f, DP_POOF, fr, x + (nx > 1 ? i * hw / nx : 0) + (r ? 10 : 0) + (dt / 800 + i + r & 1 ? 2 : -2), DUO_GROUND + 8 - r * h / 2, i > 0, true);
      break;
    }
    case FX_ZEDS:
      for (int i = 0; i < 2; i++) {
        int u = dt % 1300 + i * 1300;
        if (u <= dt && u < 1900) put(f, DP_ZED, u < 650 ? 0 : 1, x + (u < 650 ? 8 : 18), y + (u < 650 ? 8 : -2) - u / 160, false, true);
      }
      break;
    case FX_STARS: {
      static const int8_t P[6][2] = { { -92, 12 }, { -60, -16 }, { -32, 6 }, { -2, -22 }, { 24, 8 }, { 98, 20 } };
      for (int i = 0; i < 6; i++) {
        int u = dt - i * 250;
        if (u >= 0) put(f, DP_SPARK, u < 250 || dt > k.end - k.t - 250 ? 0 : (u / 900 + i) & 1 ? 2 : 1, x + P[i][0], y + P[i][1], false, true);
      }
      break;
    }
    case FX_SPLASH: {  // f: 1, el grande; 2, solo la espuma
      static const int16_t V[4][2] = { { -78, -80 }, { 82, -72 }, { -24, -190 }, { 30, -176 } };
      if (dt < 480) put(f, DP_SPLASH, k.f == 1 ? dt < 260 ? 1 : 2 : 0, x, y, false, true);
      for (int i = 0; i < (k.f == 2 ? 0 : 3 + k.f); i++)
        if (dt < 640) toss(f, DP_DROP, i & 1, x + V[i][0] / 4, y - 8, V[i][0], V[i][1], 480, y, dt, true);
      break;
    }
    case FX_DRIPS: {  // gotas que rebotan en la hoja; f: 1, en la cabeza
      static const int8_t OFF[7] = { -30, 18, -8, 40, -44, 6, 28 };
      for (int i = 0; i < 2; i++) {
        int n = dt / 400 - i, u = dt - n * 400, o = n < 0 ? 0 : OFF[n % 7] / (k.f ? 4 : 1);
        if (n >= 0 && u < 420) toss(f, DP_DROP, 0, x + o, y + (k.f ? 6 : o * o / 90 - 54), o * (k.f ? 4 : 1), -70, 420, y + 60, u, true);
      }
      break;
    }
    case FX_GLOW:
      for (int i = 0; i < 3; i++) {
        int u = dt - i * 500;
        if (u >= 0) put(f, DP_GLOW, u / 700 & 1, x + (i - 1) * 22, y - u / 700 % 3 * 4, false, true);
      }
      break;
  }
}

// las pisadas del gesto e, que empezo en t0; al de planta le brota la hierba por donde pasa
static void tracks(DuoFrame &f, const DuoCast &c, int who, const Pose &p, const Beat &e, uint32_t t0, uint32_t t, const Way &w) {
  const bool green = c.trait && !who;
  const int every = green ? 600 : 400, life = green ? 3000 : 1600;
  for (uint32_t b = 200; t0 + b <= t; b += every) {
    const Pose q = gesture(c, who, p, e, b, t, w);
    const int age = t - t0 - b;
    if (!q.moving) break;
    if (age >= life) continue;
    if (green) put(f, DP_SPROUT, min(min(age, life - age) / 150, 3), q.x, DUO_GROUND + 2, false, false);
    else put(f, DP_STEP, age < 900 ? 0 : 1, q.x, DUO_GROUND + (b / every & 1 ? 2 : -2), false, false);
  }
}

void duoAt(const DuoCast &c, uint8_t scene, uint32_t t, DuoFrame &f) { duoPlay(c, script(scene, c.step), t, f); }

void duoPlay(const DuoCast &c, const Script &s, uint32_t t, DuoFrame &f) {
  const uint8_t scene = s.scene;
  const bool ok = warm(c, scene);
  t = min<uint32_t>(t, s.ms - 1);
  f.n = 0;
  f.pass = false;
  Stage st = { c, {}, false };
  bool cross = false, lanes = false;  // si el guion usa PASS y LANE
  for (int k = 0; k < s.nb; k++) { cross |= crosses(s.b[k]); lanes |= s.b[k].op == LANE; }
  int y[2] = { DUO_GROUND, DUO_GROUND };
  if (lanes) {
    int over = 0;
    for (int i = 0; i < 2; i++) {
      const int v = laneOf(c, s, i, ok, t);
      y[i] += v;
      over = max(over, v - laneRoom(walked(c, s, i, ok, t)));
    }
    y[0] -= over;  // si uno no cabe, los dos hacia atras: sigue delante el mismo
    y[1] -= over;
  }
  int turned[2];  // ms desde que se giro
  for (int i = 0; i < 2; i++) {
    const DuoBody &me = i ? c.b : c.a;
    Pose p;
    p.right = i;
    const Beat *e = nullptr;
    uint32_t t0 = 0;
    for (int k = 0; k <= s.nb; k++) {  // cada gesto empieza como acabo el anterior
      const Beat *next = k < s.nb ? &s.b[k] : nullptr;
      if (next && (next->op == LANE || !applies(c, *next, i, ok))) continue;
      uint32_t t1 = next ? startOf(c, *next) : UINT32_MAX;
      if (e) {
        const Way w = wayOf(c, s, i, ok, cross, t0);
        if ((e->op == HOP || e->op == CHEER) && scene != DS_PUDDLE)  // en el agua, no
          dust(f, p.x - w.in * me.w * 2 / 5, y[i], -w.in, (int)(t - t0) - (e->v - 1) * HOP_MS - LAND_MS);
        Pose q = gesture(c, i, p, *e, min(t, t1) - t0, t, w);
        if (q.moving && q.act != PMD_IDLE && (e->op == RUN || e->op == CATCH))
          for (uint32_t b = (t - t0) % 250; b < 500 && b <= t - t0; b += 250)
            dust(f, gesture(c, i, p, *e, t - t0 - b, t, w).x - q.dir * me.w * 2 / 5, y[i], -q.dir, b);
        if (scene == DS_STROLL && (e->op == WALK || e->op == FOLLOW)) tracks(f, c, i, p, *e, t0, t, w);
        p = q;
      }
      if (t1 > t) break;
      e = next;
      t0 = t1;
    }
    p.y = y[i];
    f.pass |= (e->who & PASS) != 0;
    st.p[i] = p;
    DuoActor &o = f.a[i];
    o = { (int16_t)max(DUO_CX - DUO_REACH, min(DUO_CX + DUO_REACH, p.x + p.dx)), (int16_t)p.y, p.act, p.ms, (int8_t)p.dir, (uint8_t)p.lift, (int8_t)p.lean, (uint8_t)(p.sink + p.dip), DP_NONE, p.flash };
    turned[i] = e->op == LOOK && p.dir && p.act == PMD_IDLE ? t - t0 : 0;
  }
  st.swap = st.p[0].x > st.p[1].x;
  const bool close = abs(st.p[1].x - st.p[0].x) < (c.a.w + c.b.w) / 2 + 44;
  for (int i = 0; i < 2; i++) {  // sin dibujo de perfil: salen tres puntitos hacia donde mira (por encima de el, si tiene al otro pegado)
    const Pose &p = st.p[i];
    const DuoBody &me = i ? c.b : c.a;
    for (int k = 0; k < 3 && k * 150 + 150 <= turned[i] && turned[i] < 1050; k++)
      if (close && p.dir == (i != st.swap ? -1 : 1)) put(f, DP_TALK, 0, p.x + p.dir * (k * 10 - 10), p.y - me.h - 6, false, true);
      else put(f, DP_TALK, 0, p.x + p.dir * (me.w / 2 + 8 + k * 10), p.y - me.h * 3 / 5, false, true);
  }
  for (int i = 0; i < s.nc; i++) {
    const Clip &k = s.c[i];
    const int late = k.how & CLATE ? c.late : 0, dt = (int)t - k.t - late;
    if (dt < 0 || (int)t >= k.end + late || (k.how & CWARM && !ok) || (k.how & CCOLD && ok) ||
        (k.how & CTRAIT && !c.trait) || (k.how & CPLAIN && c.trait)) continue;
    if (k.id >= FX_SPARKS) { effect(f, st, k, dt); continue; }
    int x, y;
    place(st, k, x, y);
    if (k.how & CHAIN && dt < k.tw) {
      int px, py;
      place(st, s.c[i - 1], px, py);
      float u = dt / (float)k.tw;
      x = px + (int)((x - px) * u);
      y = py + (int)((y - py) * u - (k.how & ARC ? 72 * u * (1 - u) : 0));
    }
    if (k.how & UP) y -= min(dt / 150, 10);
    int n = k.per ? dt / k.per : 0;
    const int half = k.id == DP_HALVES && st.swap ? 1 - 2 * k.f : 0;  // cruzados, cada uno pone la otra mitad
    put(f, k.id, k.f + half + (k.how & ONCE ? min(n, k.n - 1) : k.n ? n % k.n : 0), x, y, k.how & FLIP, !(k.how & BEHIND));
    if (k.at == TA || k.at == TB) f.a[k.at - TA].emote = k.id;
  }
  if (!c.mirror) return;
  for (DuoActor &o : f.a) {
    o.x = 2 * DUO_CX - o.x;
    o.face = -o.face;
    o.lean = -o.lean;
    if (o.act == PMD_WALKL || o.act == PMD_WALKR) o.act = PMD_WALKL + PMD_WALKR - o.act;
  }
  for (int i = 0; i < f.n; i++) {
    f.p[i].x = 2 * DUO_CX - f.p[i].x;
    const uint8_t id = f.p[i].id;
    const bool snow = id >= DP_SNOWBALL && id <= DP_HAT;  // el muñeco se queda luego en el patio, tal cual
    if (id != DP_ASK && id != DP_ZED && id != DP_NOTE && id != DP_TUNE && !snow) f.p[i].flip = !f.p[i].flip;  // al reves no se lee
  }
}

uint32_t duoMs(uint8_t scene, uint8_t step) { return script(scene, step).ms; }
bool duoDone(uint8_t scene, uint8_t step, uint32_t t) { return t * 10 >= duoMs(scene, step) * 6; }

void duoStop(DuoFrame &f) {
  for (DuoActor &o : f.a) o = { o.x, o.y, PMD_IDLE, o.ms, 0, 0, 0, 0, DP_NONE };
  f.n = 0;
}

bool duoDaily(uint8_t scene) {
  switch (scene) {  // las nuevas de cada dia, aqui
    case DS_BALL: case DS_NAP: case DS_SKY: case DS_SNOWMAN: case DS_LEAF: case DS_PUDDLE: case DS_HUDDLE: case DS_STROLL: return true;
    case DS_SHY: case DS_MAIL: case DS_PETALS: return true;
    default: return false;
  }
}
bool duoIsQuarrel(uint8_t scene, uint8_t level) {
  switch (scene) {  // las riñas nuevas, aqui: case DS_...: return true;
    case DS_QUARREL: case DS_SNATCH: return true;
    case DS_BUTT: return level < 2;  // entre amigos, empujarse es jugar
    default: return false;
  }
}

uint8_t duoAfter(uint8_t scene, uint8_t level, bool helped, uint8_t peace) {
  if (duoIsQuarrel(scene, level)) return DS_SULK;
  if (scene == DS_SULK) return helped ? DS_SOOTHE : peace;
  if (scene == DS_JEALOUS) return helped ? DS_SOOTHE : DS_SORRY;
  return DS_NONE;
}

// la escena de cada manera (PEACE_*), en su orden
static const uint8_t PEACE[PEACE_COUNT] = { DS_INCH, DS_SORRY, DS_TIDY };

uint8_t duoPeaceWay(uint8_t quarrel, uint8_t temperA, uint8_t temperB, uint32_t rnd) {
  static const uint8_t WAY[TP_COUNT] = { PEACE_PLAY, PEACE_SLOW, PEACE_SLOW, PEACE_GIFT, PEACE_GIFT, PEACE_SLOW, PEACE_PLAY, PEACE_PLAY, PEACE_GIFT, PEACE_PLAY, PEACE_GIFT, PEACE_SLOW };
  switch (quarrel) {  // las riñas que se arreglan siempre igual, aqui: case DS_...: return PEACE_GIFT;
    case DS_SNATCH: return PEACE_GIFT;  // una baya por otra
    default: break;
  }
  return WAY[(rnd & 1 ? temperB : temperA) % TP_COUNT];
}
uint8_t duoPeace(uint8_t way) { return PEACE[way % PEACE_COUNT]; }
bool duoIsPeace(uint8_t scene) {
  for (uint8_t s : PEACE)
    if (s == scene) return true;
  return scene == DS_SOOTHE || scene == DS_OVERNIGHT;
}

uint8_t duoGardenNext(uint8_t step, uint32_t t) { return duoDone(DS_GARDEN, step, t) ? (step + 1) & 3 : step & 3; }

int duoGardenBed(uint8_t step, bool grown, DuoProp *p) {
  // lo que se ve al empezar ese paso; recien brotada, aun no hay zanahoria
  DuoFrame f;
  DuoCast c;
  c.step = step & 3;
  const bool sprout = c.step == 3 && !grown;
  if (sprout) c.step = 2;
  duoAt(c, DS_GARDEN, sprout ? duoMs(DS_GARDEN, 2) - 1 : 0, f);
  int n = 0;
  for (int i = 0; i < f.n && n < 2; i++)
    if (f.p[i].id == DP_BED || f.p[i].id == DP_SPROUT || f.p[i].id == DP_VEG) p[n++] = f.p[i];
  return n;
}

uint8_t duoSnowmanNext(uint8_t step, uint32_t t) {
  return max<int>(step & 3, t >= MAN_3 ? 3 : t >= MAN_2 ? 2 : t >= MAN_1 ? 1 : 0);
}
int duoSnowman(uint8_t step, DuoProp *p) {
  static const uint8_t FRAME[4] = { 0, 0, 1, 3 };
  if (step & 3) *p = { DP_SNOWMAN, FRAME[step & 3], DUO_CX, DUO_GROUND + 4 + MAN, false, false };
  return step & 3 ? 1 : 0;
}

const DuoSprite &duoSprite(uint8_t id, uint8_t frame) {
  if (id >= DP_COUNT) id = 0;
  if (id >= DP_LETTER && id <= DP_THAW) {
    const uint8_t *first = DUO_FIRST_A + id - DP_LETTER;
    return DUO_SPRITES_A[first[0] + min<int>(frame, first[1] - first[0] - 1)];
  }
  return DUO_SPRITES[DUO_FIRST[id] + min<int>(frame, DUO_FIRST[id + 1] - DUO_FIRST[id] - 1)];
}

DuoBody duoBody(const uint8_t *idle, int iw, int ih, const uint8_t *walk, int ww, int wh, int scale, uint16_t acts, const uint8_t *nap, int nw, int nh) {
  int x0 = iw, x1 = 0;
  for (int i = 0; i < iw * ih; i++)
    if (idle[i] != 0xFF) { x0 = min(x0, i % iw); x1 = max(x1, i % iw + 1); }
  const uint8_t *px = walk ? walk : idle;
  const int w = walk ? ww : iw, h = walk ? wh : ih;
  int top = h, low = 0, back = w, front = 0, hand = 0;
  for (int i = 0; i < w * h; i++)
    if (px[i] != 0xFF) { top = min(top, i / w); low = i / w + 1; back = min(back, i % w); front = max(front, i % w + 1); }
  const int mouth = low - (low - top) * 42 / 100;
  for (int r = max(top, mouth - 3); r < min(low, mouth + 4); r++)
    for (int x = 0; x < w; x++)
      if (px[r * w + x] != 0xFF) hand = max(hand, x + 1);
  DuoBody b;
  b.w = max((2 * front - w) * scale, (x1 - x0) * scale * 85 / 100);  // se tocan de perfil, pero de frente tampoco caben menos
  b.h = (low - top) * scale;
  b.hand = (2 * hand - w) * scale / 2;
  b.tail = max(0, ((w - 2 * back) * scale - b.w) / 2);
  b.acts = acts;
  for (int i = 0; nap && i < nw * nh; i++)
    if (nap[i] != 0xFF) {
      b.nap[0] = max<int>(b.nap[0], ((nw - 2 * (i % nw)) * scale - b.w) / 2);
      b.nap[1] = max<int>(b.nap[1], ((2 * (i % nw + 1) - nw) * scale - b.w) / 2);
    }
  return b;
}

// ---------- cual toca ----------
// iniciativa y lo que tarda en reaccionar (decimas de segundo), por caracter (TP_*)
static const uint8_t START[TP_COUNT] = { 5, 1, 0, 4, 3, 0, 4, 1, 3, 5, 3, 1 };
static const uint8_t REACT[TP_COUNT] = { 3, 9, 14, 4, 6, 16, 4, 10, 6, 3, 5, 15 };

bool duoLeads(uint8_t ta, int16_t da, uint8_t tb, int16_t db) {
  int a = START[ta % TP_COUNT], b = START[tb % TP_COUNT];
  return a != b ? a > b : da < db;
}

uint16_t duoLate(uint8_t temper, uint8_t level) {  // de 0 a 600 ms: lo que cabe en las escenas
  static const uint8_t BY[4] = { 15, 10, 7, 4 };
  return max(0, min(600, REACT[temper % TP_COUNT] * 10 * BY[min<int>(level, 3)] - 300));
}

void duoPlayed(DuoLog &log, uint8_t scene) {
  for (int i = 3; i > 0; i--) log.id[i] = log.id[i - 1];
  log.id[0] = scene;
}

// a oscuras de verdad: por la luz del patio, y si no se sabe, por la hora
static bool dark(const DuoNow &n) { return n.phase == 0xFF ? n.hour >= 20 || n.hour < 6 : n.phase == PH_NIGHT; }

uint8_t duoGround(int ground) {
  switch (ground) {
    case -1: case GR_FOREST: return DG_TREES;
    case GR_MEADOW: return DG_FLOWERS;
    case GR_SWAMP: case GR_FARM: case GR_SHORE: case GR_CAVE: return DG_DIG;
    default: return 0;
  }
}
bool duoFeast(const DuoNow &n) { return n.holiday != HOL_NONE; }
bool duoLongTime(const DuoNow &n) { return n.apart >= DUO_APART_DAYS; }
bool duoAutumn(const DuoNow &n) { return n.season == SEASON_AUTUMN && n.ground & DG_TREES; }
bool duoJealous(const DuoNow &n) { return n.pets >= DUO_PETS; }

uint8_t duoPets(const DuoPets &p, uint32_t now) { return now - p.at < DUO_PETS_MS ? p.n : 0; }
void duoPetted(DuoPets &p, uint8_t who, uint32_t now) {
  const uint8_t n = duoPets(p, now);
  p = { who, (uint8_t)min((p.who == who ? n : 0) + 1, 255), now, n && p.used };  // al pasar al otro no se adelanta otra vez
}
uint32_t duoPetsNext(DuoPets &p, uint32_t now, uint32_t next) {
  if (p.used || duoPets(p, now) < DUO_PETS) return next;
  p.used = true;
  return (int32_t)(next - now) > DUO_PETS_WAIT ? now + DUO_PETS_WAIT : next;
}

static uint16_t onceMark(int16_t a, int16_t b, uint8_t scene) {  // la pareja (da igual el orden) y la escena, en 16 bits; nunca 0
  uint32_t h = ((uint32_t)min(a, b) << 16 | (uint16_t)max(a, b)) * 2654435761u ^ scene * 40503u;
  h = (h ^ h >> 15) * 2246822519u;
  return max<uint16_t>(h >> 16, 1);
}
bool duoOnceDone(const DuoOnce &o, uint16_t day, int16_t a, int16_t b, uint8_t scene) {
  const uint16_t m = onceMark(a, b, scene);
  return o.day == day && (o.mark[0] == m || o.mark[1] == m || o.mark[2] == m);
}
void duoOnceMark(DuoOnce &o, uint16_t day, int16_t a, int16_t b, uint8_t scene) {
  if (duoOnceDone(o, day, a, b, scene)) return;
  if (o.day != day) o = { day, {} };
  o = { day, { onceMark(a, b, scene), o.mark[0], o.mark[1] } };
}
bool duoOnceADay(uint8_t scene) {
  switch (scene) {  // la que sale una vez al dia con cada pareja, aqui: case DS_...: return true; (solo cabe una: duo.h)
    default: return false;
  }
}
bool duoReunion(uint8_t scene) {
  switch (scene) {  // la de cuando hace mucho que no se ven, aqui: case DS_...: return true;
    case DS_REUNION: return true;
    default: return false;
  }
}

// las ganas que tienen de esa escena, sin mirar lo que ya han hecho hoy; 0: no puede salir
static int keen(const DuoNow &n, uint8_t scene) {
  if (n.sulk) return scene == (n.sulk == DK_BEFORE ? DS_OVERNIGHT : n.helped ? DS_SOOTHE : n.peace);  // lo primero, las paces
  if (!n.met) return scene == DS_FIRST;
  static const struct { uint8_t scene, by[4]; } BASE[] = {  // por nivel
    { DS_CHASE, { 1, 4, 4, 3 } }, { DS_GARDEN, { 2, 4, 4, 4 } }, { DS_BERRY, { 2, 3, 4, 5 } }, { DS_EGG, { 2, 3, 4, 5 } },
    { DS_BALL, { 2, 3, 4, 4 } }, { DS_NAP, { 1, 2, 3, 4 } }, { DS_SKY, { 2, 3, 4, 4 } }, { DS_SNOWMAN, { 3, 4, 5, 5 } },
    { DS_LEAF, { 4, 4, 5, 5 } }, { DS_PUDDLE, { 2, 4, 5, 5 } }, { DS_HUDDLE, { 3, 3, 4, 5 } }, { DS_STROLL, { 1, 2, 4, 5 } },
    { DS_SHY, { 4, 3, 0, 0 } }, { DS_ALONE, { 3, 3, 0, 0 } }, { DS_MAIL, { 0, 3, 4, 4 } }, { DS_PETALS, { 0, 4, 5, 5 } },
  };
  static const uint8_t ROW[][4] = { { 16, 12, 8, 4 }, { 0, 8, 8, 4 } };  // QUARREL, BUTT
  static const uint8_t SNATCH[4] = { 8, 6, 4, 0 };
  const int lv = min<int>(n.level, 3);
  const bool night = n.hour >= 20 || n.hour < 6, rains = n.wx == WX_RAIN || n.wx == WX_STORM;
  auto any = [&](uint16_t set) { return (set >> n.temperA | set >> n.temperB) & 1; };
  auto type = [&](uint8_t t) { return n.typeA == t || n.typeB == t; };
  auto both = [&](uint8_t a, uint8_t b) { return (n.temperA == a && n.temperB == b) || (n.temperA == b && n.temperB == a); };
  int w = 0;
  for (const auto &b : BASE)
    if (b.scene == scene) w = b.by[lv] * 10;
  switch (scene) {
    case DS_CHASE:
      if (any(1 << TP_LIVELY | 1 << TP_NAUGHTY | 1 << TP_BRAVE | 1 << TP_CURIOUS)) w *= 2;
      if (any(1 << TP_LAZY)) w = w * 3 / 10;
      if (night || n.wx == WX_STORM) w /= 2;
      break;
    case DS_GARDEN:
      if (n.wx >= WX_RAIN || n.today[DS_GARDEN]) return 0;  // llueve o nieva, o ya esta hecho el paso de hoy
      if (night) w /= 2;
      if (any(1 << TP_EARNEST | 1 << TP_GENTLE)) w *= 2;
      break;
    case DS_BERRY:
      if (n.fed) w *= 3;
      if (any(1 << TP_FOODIE | 1 << TP_GENTLE)) w *= 2;
      break;
    case DS_EGG:
      if (!n.egg) return 0;
      if (night) w *= 2;
      if (any(1 << TP_GENTLE | 1 << TP_CURIOUS)) w *= 2;
      break;
    case DS_QUARREL:
    case DS_BUTT:
      if (!n.quarrelOk) return 0;
      w = ROW[scene - DS_QUARREL][lv];
      if (scene == DS_BUTT ? any(1 << TP_BRAVE | 1 << TP_PROUD | 1 << TP_NAUGHTY | 1 << TP_LIVELY)
                           : n.match <= -2 || both(TP_EARNEST, TP_NAUGHTY) || both(TP_PROUD, TP_PROUD) || both(TP_BRAVE, TP_BRAVE)) w *= 2;
      break;
    case DS_BALL:
      if (n.wx >= WX_RAIN || n.wet || n.snow) return 0;  // rueda por el suelo seco
      if (night) w /= 2;
      if (any(1 << TP_LIVELY | 1 << TP_NAUGHTY | 1 << TP_CURIOUS)) w *= 2;
      break;
    case DS_NAP:
      if (n.wx >= WX_RAIN) return 0;
      if (night || (n.hour >= 13 && n.hour < 16)) w *= 2;
      if (any(1 << TP_LAZY | 1 << TP_DREAMY)) w *= 2;
      break;
    case DS_SKY:
      if (n.roof || (n.wx >= WX_FOG && n.wx != WX_SNOW)) return 0;  // nevando, miran un copo
      if (dark(n)) w *= 2;
      if (any(1 << TP_DREAMY | 1 << TP_CURIOUS | 1 << TP_FOODIE)) w *= 2;
      break;
    case DS_SNOWMAN:
      if (rains || (n.wx != WX_SNOW && !n.snow)) return 0;
      if (type(TY_ICE)) w *= 2;
      break;
    case DS_LEAF:
      if (!rains) return 0;
      if (type(TY_WATER) || type(TY_GRASS)) w *= 2;
      break;
    case DS_PUDDLE:
      if (!rains && (!n.wet || n.wx == WX_SNOW)) return 0;
      if (type(TY_WATER)) w *= 2;
      if (type(TY_FIRE)) w /= 2;
      break;
    case DS_HUDDLE:  // con niebla y con lluvia tambien hace fresco
      if (n.wx < WX_FOG && !n.snow && n.season != SEASON_WINTER) return 0;
      if (n.wx >= WX_SNOW) w *= 2;
      if (type(TY_FIRE) || (n.wx == WX_STORM && any(1 << TP_SHY))) w *= 2;
      if (type(TY_ICE) && (n.typeA == n.typeB || type(TY_FIRE))) w /= 4;  // ninguno tiene frio
      break;
    case DS_STROLL:
      if (n.wx == WX_STORM) return 0;
      break;
    case DS_SHY:
      if (!any(1 << TP_SHY | 1 << TP_DREAMY | 1 << TP_CALM)) return 0;
      break;
    case DS_ALONE:
      if (n.match <= -2) w *= 2;
      break;
    case DS_MAIL:
      if (any(1 << TP_EARNEST | 1 << TP_PROUD)) w *= 2;
      break;
    case DS_PETALS:
      if (n.season != SEASON_SPRING && !(n.ground & DG_FLOWERS)) return 0;
      if (any(1 << TP_GENTLE | 1 << TP_DREAMY)) w *= 2;
      if (type(TY_GRASS) || type(TY_FAIRY)) w *= 2;
      break;
    case DS_SNATCH:
      if (!n.quarrelOk) return 0;
      w = SNATCH[lv];
      if (any(1 << TP_FOODIE | 1 << TP_NAUGHTY)) w *= 2;
      break;
    // cuando tocan salen seguro (duoPick); entre desconocidos, ni se echan de menos ni tienen celos
    case DS_REUNION: return lv && duoLongTime(n) ? 50 : 0;
    case DS_JEALOUS: return lv && duoJealous(n) ? 50 : 0;
    default: return 0;  // las demas no se sortean: van detras de otra o las trae el huevo
  }
  return w;
}

#define DAY_MAX 3  // las veces que sale una el mismo dia, si queda otra
uint16_t duoWeight(const DuoNow &n, uint8_t scene) {
  const int w = scene < DS_COUNT ? keen(n, scene) : 0;
  if (!w || n.sulk || !n.met) return w;
  auto rests = [&](uint8_t s) { return s == n.log.id[0] || s == n.log.id[1] || s == n.log.id[2] || s == n.log.id[3]; };
  if (rests(scene) || n.today[scene] == DUO_DONE) return 0;
  const int times = n.today[scene];
  if (times < DAY_MAX) return w * 4 >> times;  // cada vez menos
  for (int i = 0; i < DS_COUNT; i++)
    if (n.today[i] < DAY_MAX && !rests(i) && keen(n, i)) return 0;
  return w;
}

bool duoSet(const DuoNow &n, uint8_t scene, DuoCast &c) {
  const bool storm = n.wx == WX_STORM;
  // lo que le va a cada uno el papel de A; en DS_HUDDLE el suyo es el de B: el que da calor, o el miedoso
  auto suits = [&](uint8_t temper, uint8_t type) -> int {
    switch (scene) {
      case DS_BALL: return temper == TP_NAUGHTY || temper == TP_CURIOUS;
      case DS_NAP: return temper == TP_LAZY || temper == TP_DREAMY;
      case DS_SKY: return temper == TP_FOODIE;
      case DS_SNOWMAN: return type == TY_ICE;
      case DS_LEAF: return type == TY_GRASS ? 2 : type == TY_WATER;
      case DS_PUDDLE: return type == TY_WATER;
      case DS_HUDDLE: return storm ? -(temper == TP_SHY) : type == TY_FIRE ? -2 : -(type == TY_ICE);
      case DS_STROLL: return type == TY_GRASS;
      case DS_SHY: return temper == TP_SHY ? 2 : temper == TP_DREAMY || temper == TP_CALM;
      case DS_MAIL: return temper == TP_EARNEST;
      case DS_PETALS: return type == TY_GRASS || type == TY_FAIRY;
      default: return 0;
    }
  };
  auto quiet = [](uint8_t t) { return t == TP_GENTLE || t == TP_CALM; };
  auto greedy = [](uint8_t t) { return t == TP_FOODIE || t == TP_NAUGHTY; };
  if (scene == DS_SNATCH) return greedy(n.temperB) && !greedy(n.temperA);
  if (scene == DS_JEALOUS) { c.trait = quiet(n.petsB ? n.temperA : n.temperB); return n.petsB; }
  if (!duoDaily(scene)) return false;
  const int a = suits(n.temperA, n.typeA), b = suits(n.temperB, n.typeB);
  c.trait = scene == DS_HUDDLE ? min(a, b) == (storm ? -1 : -2) : max(a, b) == (scene == DS_LEAF || scene == DS_SHY ? 2 : 1);
  c.step = scene == DS_SKY ? n.wx == WX_SNOW ? 2 : dark(n)
         : scene == DS_SNOWMAN ? n.snowman & 3
         : scene == DS_PUDDLE ? n.typeA == TY_FIRE || n.typeB == TY_FIRE
         : scene == DS_HUDDLE ? storm ? 1 : max(a, b) == -1 ? 2 : 0 : 0;  // -1: uno de hielo, y el otro tampoco tiene frio
  return b > a;
}

uint8_t duoPick(const DuoNow &n, uint32_t rnd) {
  for (uint8_t s : { DS_JEALOUS, DS_REUNION })  // lo que acaba de pasar, sin sorteo
    if (duoWeight(n, s)) return s;
  uint32_t sum = 0;
  for (int i = 0; i < DS_COUNT; i++) sum += duoWeight(n, i);
  if (!sum) return DS_NONE;
  rnd %= sum;
  for (int i = 0; i < DS_COUNT; i++) {
    uint32_t w = duoWeight(n, i);
    if (rnd < w) return i;
    rnd -= w;
  }
  return DS_NONE;
}
