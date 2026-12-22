// Cinco escenas de dos: saludar con verguenza, cada uno a lo suyo, la carta, la flor y volver poquito a poco.
// Solo lo incluye duo.cpp, despues de sus macros (TICKS, CLOUD, LOVE, THANKS).
#pragma once
#include "duo_props_a.h"
#include "duo_script.h"

// ---------- quiere saludar y no se atreve ----------
static const Beat SHY_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, POLITE }, { 0, A, LOOK, 1 }, { 0, B, LOOK, 0 }, { 500, A, WALK, POUR }, { 1300, A | TRAIT, SHRINK, 0 },
  { 2000, B, LOOK, 1 }, { 2350, A, LOOK, -1 }, { 3400, B, LOOK, 0 },  // B se vuelve, y A disimula
  { 3800, A, LOOK, 1 }, { 4300, A, WALK, BOND + 8 }, { 5200, A, LEAN, 2 }, { 5900, B | LATE, LOOK, 1 },
  { 6700, A, SHRINK, 0 }, { 7000, A | TRAIT, SHAKE, -2 }, { 7300, B, NOD, 1 }, { 8000, A, HOP, 1 }, { 8900, AB, LOOK, 0 },
};
static const Clip SHY_C[] = {
  { 2400, 3300, DP_ASK, TB, 0, 1, 0, 0, 0, 0 }, { 5200, 6500, DP_TUNE, TA, 0, 1, 0, 10, 0, UP },
  { 6700, 6700, DP_DROP, TA, 1, 1, 0, -14, 6, 0 }, { 6700, 7600, DP_DROP, TA, 1, 1, 0, -14, 20, CHAIN, 900 }, LOVE(8000, 9400, -24),
};

// ---------- cada uno a lo suyo: se miran a ratos, hasta que se pillan ----------
static const Beat ALONE_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, SIT, 0 }, { 0, B, LOOK, 0 }, { 900, B, HOP, 1 }, { 2200, A, LOOK, 1 }, { 3000, A, SIT, 0 },
  { 3600, B, LOOK, 1 }, { 4400, B, LOOK, 0 }, { 5000, AB, LOOK, 1 }, { 5900, AB, LOOK, -1 },
  { 6700, A, WALK, SIDE - 20 }, { 7100, B, WALK, SIDE - 20 }, { 7700, A, SIT, 0 }, { 8100, B, SIT, 0 },
};
static const Clip ALONE_C[] = {  // cada uno tararea lo suyo mientras el otro mira; al final, los dos a la vez
  { 200, 2000, DP_NOTE, TA, 0, 2, 600, 0, 0, UP }, { 2100, 3500, DP_NOTE, TB, 0, 2, 600, 0, 0, UP }, { 3800, 4800, DP_NOTE, TA, 0, 2, 600, 0, 0, UP },
  TICKS(5300, TA, 0), TICKS(5300, TB, 0), { 7700, 8700, DP_NOTE, TA, 0, 1, 0, 0, 0, UP }, { 7700, 8700, DP_NOTE, TB, 0, 1, 0, 0, 0, UP },
};

// ---------- una carta para ti ----------
static const Beat MAIL_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, BEDS }, { 0, A, WALK, BEDS }, { 0, B, LOOK, 0 }, { 1300, B | LATE, LOOK, 1 },
  { 2300, A | PLAIN, NOD, 1 }, { 1800, A | TRAIT, NOD, 2 },  // el formal, dos veces
  { 2900, A, LEAN, 3 }, { 3500, B, BOW, 0 }, { 3700, A, LOOK, 1 }, { 4200, B, SIT, 1 }, { 4500, A | PLAIN, SHAKE, 0 }, { 5500, A, LOOK, -1 },  // que nervios; el formal, ni se mueve
  { 6100, B, HOP, 1 }, { 7000, A, LOOK, 1 }, { 7400, A, HOP, 1 }, { 7900, B, WALK, BOND }, { 8300, A, STEP, BOND },
  { 8800, AB | WARM, HUG, 1 }, { 8800, B | COLD, NOD, 1 }, { 9700, AB, LOOK, 0 },
};
static const Clip MAIL_C[] = {
  { 0, 3600, DP_LETTER, HA, 0, 1, 0, 0, 0, 0 }, { 3600, 4300, DP_LETTER, HB, 0, 1, 0, 2, 0, CHAIN },
  { 4300, 7600, DP_SHEET, FB, 0, 1, 0, 4, 2, 0 }, { 1700, 2700, DP_ASK, TB, 0, 1, 0, 0, 0, CLATE },
  { 6100, 6400, DP_HEART, TB, 2, 1, 0, 0, -10, CWARM }, { 6400, 7600, DP_HEART, TB, 0, 2, 500, 0, -10, UP | CWARM }, { 6100, 7600, DP_HOLLOW, TB, 0, 1, 0, 0, -10, UP | CCOLD },
};

// ---------- la flor hace cosquillas ----------
#define PETAL(at, f, dx, dy, tw, how) { 4100, 4100, DP_PETAL, MID, f, 1, 0, 0, -22, 0 }, { 4100, 8900, DP_PETAL, at, f, 1, 0, dx, dy, CHAIN | ARC | how, tw }
static const Beat PETALS_B[] = {
  { 0, AB, AT, SIDE }, { 0, A, WALK, NEAR }, { 0, B, LOOK, 0 }, { 500, B, LOOK, 1 }, { 1000, B, WALK, APART },
  { 2400, A, BOW, 0 }, { 2900, B, LEAN, 2 }, { 3500, A, LEAN, -3 }, { 4100, A, LEAN, 3 }, { 4500, B, HOP, 1 }, { 4600, A, GASP, 0 },  // aaa... ¡chis!
  { 5300, A, SHRINK, 0 }, { 5400, B, LOOK, 1 }, { 5900, B, SHAKE, 0 }, { 6200, A, LOOK, 1 }, { 6600, AB, STEP, BOND + NEAR },
  { 7800, AB, HOP, 2 }, { 9200, AB, LOOK, 0 },
};
static const Clip PETALS_C[] = {
  { 0, 4100, DP_FLOWER, MID, 0, 1, 0, 0, 0, 0 }, { 4100, 4350, DP_FLOWER, MID, 1, 1, 0, 2, 0, 0 }, { 4350, 9800, DP_FLOWER, MID, 1, 1, 0, 0, 0, 0 },  // se queda pelada
  { 3300, 4050, DP_THINK, TA, 0, 3, 250, 0, 0, ONCE }, { 4100, 4700, DP_HUFF, HA, 0, 3, 200, 6, 0, ONCE },
  { 4100, 4100, DP_PETAL, MID, 0, 1, 0, 0, -22, 0 }, { 4100, 9800, DP_PETAL, TB, 0, 1, 0, 0, 6, CHAIN | ARC, 1500 },  // la que le cae a B en la cabeza
  PETAL(MID, 1, 26, 4, 900, 0), PETAL(MID, 0, -28, 2, 1000, 0), PETAL(MID, 1, 44, 8, 1200, 0), PETAL(MID, 0, -46, 8, 1300, 0),
  PETAL(MID, 1, -16, 10, 1100, CTRAIT), PETAL(MID, 0, 62, 4, 1400, CTRAIT), PETAL(MID, 1, -64, 4, 1500, CTRAIT),  // con uno de planta o de hada, muchos mas
  TICKS(4500, TB, -12), LOVE(7800, 9500, -24),
};

// ---------- poquito a poco ----------
static const Beat INCH_B[] = {
  { 0, AB, AT, APART }, { 0, AB, SIT, -1 }, { 1400, A, STEP, BACKS + 32 }, { 1900, A, LEAN, -3 }, { 2300, B, LOOK, 1 }, { 2900, B, SIT, -1 }, { 2900, A, SIT, -1 },
  { 3400, A, STEP, BACKS + 20 }, { 3800, B, STEP, BACKS + 32 }, { 4200, A, LEAN, -3 }, { 4600, B, SIT, -1 },
  { 5200, A, STEP, BACKS }, { 5600, B, STEP, BACKS }, { 6900, AB, GASP, 0 }, { 7300, AB, LOOK, 1 }, { 7800, AB, WALK, TOUCH }, { 8900, AB, HUG, 2 }, { 10300, AB, LOOK, 0 },
};
#define THAWS(at, dx) { 7450, 8200, DP_THAW, at, 0, 1, 0, 0, -2, 0 }, { 8200, 9300, DP_THAW, PAIR, 0, 1, 0, dx, -24, CHAIN, 600 }
static const Clip INCH_C[] = {
  { 0, 3400, DP_CLOUD, TA, 4, 2, 600, 0, -2, 0 }, { 0, 3400, DP_CLOUD, TB, 4, 2, 600, 0, -2, 0 },
  { 3400, 7450, DP_CLOUD, TA, 4, 1, 0, 0, -2, FIXED }, { 3400, 7450, DP_CLOUD, TB, 4, 1, 0, 0, -2, FIXED }, TICKS(6900, PAIR, -28),
  THAWS(TA, -14), THAWS(TB, 14), { 9300, 9700, DP_HEART, PAIR, 1, 1, 0, 0, -24, 0 }, { 9700, 10900, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
  { 9700, 10900, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, 0 },
};
