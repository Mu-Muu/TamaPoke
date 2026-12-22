// Cuatro escenas de dos: el reencuentro, la baya robada, los celos y recogerlo todo juntos.
// Solo los guiones: los incluye duo.cpp, detras de los suyos (usa JOIN y TICKS). Sin dibujos nuevos.
#pragma once
#include "duo_script.h"

// ---------- ¡cuanto tiempo! ----------
// se ven a la vez. Los amigos corren los dos; si no, corre A y B lo saluda con la cabeza
static const Beat REUNION_B[] = {
  { 0, A, AT, SIDE }, { 0, B, AT, APART }, { 0, A, WALK, APART }, { 0, B, LOOK, 0 }, { 1300, A, GASP, 0 }, { 1300, B, LOOK, 1 },
  { 1900, A | WARM, RUN, 6 }, { 2250, B | WARM, RUN, 6 }, { 1900, A | COLD, RUN, -12 }, { 2250, B | COLD, NOD, 1 },
  { 3100, AB, SPIN, 2 }, { 5600, AB | WARM, STEP, TOUCH }, { 5600, B | COLD, WALK, BACK }, { 6200, AB, HUG, 1 }, { 7900, AB, LOOK, 0 },
};
static const Clip REUNION_C[] = {
  TICKS(1300, TA, 0), TICKS(1300, TB, 0), { 3100, 4300, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 },
  { 6200, 6500, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 6500, 7200, DP_HEART, PAIR, 1, 1, 0, 0, -24, CWARM }, { 7200, 8600, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP | CWARM },  // el grande, los amigos
  { 6500, 8600, DP_HEART, PAIR, 0, 1, 0, 0, -24, UP | CCOLD }, { 6500, 7700, FX_SPARKS, PAIR, 0, 0, 0, 0, -34, CWARM },
};

// ---------- ¡esa baya era mia! ----------
// acaba donde empieza DS_SULK: los dos en CHAT, de espaldas
static const Beat SNATCH_B[] = {
  { 0, A, AT, POLITE }, { 0, B, AT, CHAT }, { 0, A, LOOK, 1 }, { 0, B, EAT, 0 }, { 500, A, LEAN, 2 }, { 1000, A, SHRINK, 0 },  // le ha echado el ojo
  { 1400, A, RUN, -2 }, { 1900, B, LOOK, 1 }, { 2300, A, RUN, SIDE }, { 2300, B, GASP, 0 }, { 2750, B, RUN, -12 }, { 3250, B, SHAKE, 3 },
  { 3500, A, EAT, 0 }, { 3850, B, STOMP, 1 }, { 4550, B, SHAKE, 3 }, { 4700, A, LOOK, 0 },  // un bocado, y ya no le sabe tan bien
  { 5400, A, LOOK, -1 }, { 5800, A, STEP, CHAT }, { 6150, B, WALK, CHAT }, { 6900, B, LOOK, -1 },
};
static const Clip SNATCH_C[] = {
  // al volverse A, la baya le pasa por delante, a la altura de la boca
  { 0, 2300, DP_BERRY, HB, 0, 1, 0, 0, 0, 0 }, { 2300, 4100, DP_BERRY, HA, 0, 1, 0, 0, 0, CHAIN }, { 4100, 8200, DP_HALF, HA, 0, 1, 0, 0, 0, FLIP },
  { 4100, 4500, FX_CRUMBS, HA }, TICKS(2300, TB, 0), { 3300, 6100, DP_ANGRY, TB, 0, 2, 700, -22, 10, FIXED },
  { 4800, 5700, DP_THINK, TA, 0, 3, 250, 0, 0, ONCE }, { 7000, 7600, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE },
};

// ---------- ¿y a mi? ----------
// A es el que se lleva las caricias. El callado (TRAIT) solo agacha la cabeza; los demas, a saltos. Acaba donde empieza DS_SORRY
static const Beat JEALOUS_B[] = {
  { 0, A, AT, CHAT }, { 0, B, AT, POLITE }, { 0, A, LOOK, 0 }, { 0, B, LOOK, 1 }, { 400, A, NOD, 2 }, { 1000, B, WALK, CHAT },
  { 1700, B | PLAIN, HOP, 2 }, { 1700, B | TRAIT, BOW, 0 }, { 3200, B, SHRINK, 0 }, { 4200, B, LOOK, -1 }, { 4600, B, SIT, -1 },  // nadie le hace caso
  { 4600, A, LOOK, 1 }, { 5100, A, WALK, -4 }, { 5700, A, HUG, 2 }, { 6300, B, SHAKE, 0 }, { 6900, B, WALK, APART }, { 7300, A, LOOK, 1 },
  { 7650, B, SIT, -1 }, { 7750, A, WALK, APART }, { 8900, A, SIT, -1 },
};
static const Clip JEALOUS_C[] = {
  { 200, 500, DP_HEART, TA, 2, 1, 0, 0, 0, 0 }, { 500, 4100, DP_HEART, TA, 0, 2, 500, 0, 0, UP }, { 3300, 4200, DP_THINK, TB, 0, 3, 250, 0, 0, ONCE },
  TICKS(4600, TA, 0), { 4800, 6300, DP_CLOUD, TB, 2, 2, 600, 0, -2, 0 }, { 6300, 8200, DP_CLOUD, TB, 4, 1, 0, 0, -2, 0 },
  { 8200, 9400, DP_CLOUD, TB, 4, 2, 600, 0, -2, 0 },
  { 4600, 5200, DP_HUFF, HB, 0, 3, 200, 4, 0, ONCE }, { 8900, 9400, DP_CLOUD, TA, 4, 1, 0, 0, -2, 0 },
};

// ---------- a recoger ----------
// empieza donde acaba DS_SULK. Van los dos a por lo mismo, se dan un cabezazo y les entra la risa
static const Beat TIDY_B[] = {
  { 0, AB, AT, APART }, { 0, AB, SIT, -1 }, { 350, A, LOOK, 1 }, { 750, B, LOOK, 1 }, { 1150, A, BOW, 0 }, { 1550, B, BOW, 0 },
  { 2000, A, WALK, HEADS }, { 2400, B, WALK, HEADS }, { 3400, AB, LEAN, 3 }, { 3800, AB, GASP, 0 }, { 4600, A, SHAKE, 1 }, { 5000, B, SHAKE, 1 },
  { 5900, A, LEAN, 3 }, { 6300, B, LEAN, 3 }, { 7000, AB, SPIN, 2 }, { 9400, AB, HUG, 1 }, { 10100, AB, LOOK, 0 },
};
#define THREAD(f, dx, dy, t) { 0, t, DP_STRAND, MID, f, 1, 0, dx, dy, 0 }, { t, t + 500, DP_STRAND, MID, f, 1, 0, 0, 0, CHAIN, 500 }
static const Clip TIDY_C[] = {
  THREAD(0, -42, 4, 5950), THREAD(4, -24, 0, 6100), THREAD(5, 26, 4, 6350), THREAD(2, 44, 0, 6500),  // las hebras, al ovillo
  { 0, 5950, DP_WOOL, MID, 0, 1, 0, 0, 2, 0 }, { 5950, 7150, DP_WOOL, MID, 0, 4, 300, 0, 2, 0 }, { 7150, 10800, DP_WOOL, MID, 0, 1, 0, 0, 2, 0 },
  { 0, 4600, DP_CLOUD, TA, 4, 2, 600, 0, -2, 0 }, { 0, 5000, DP_CLOUD, TB, 4, 2, 600, 0, -2, 0 },
  { 4600, 5800, FX_SPARKS, TA, 0, 0, 0, 0, -8, 0 }, { 5000, 6200, FX_SPARKS, TB, 0, 0, 0, 0, -8, 0 }, TICKS(3800, TA, 0), TICKS(3800, TB, 0),
  { 7100, 8300, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 }, { 8300, 9500, FX_SPARKS, PAIR, 0, 0, 0, 0, -10, 0 },
  { 9400, 9700, DP_HEART, PAIR, 2, 1, 0, 0, -24, 0 }, { 9700, 10800, DP_HEART, PAIR, 0, 2, 500, 0, -24, UP },
};
