#include "framework.h"
#include "../sdbench.h"

TEST(sdbench, repeticiones_por_defecto_y_tope) {
  CHECK_EQ(benchReps(0), 24);
  CHECK_EQ(benchReps(-3), 24);
  CHECK_EQ(benchReps(1), 1);
  CHECK_EQ(benchReps(64), 64);
  CHECK_EQ(benchReps(1000), 64);
}

TEST(sdbench, mediana_y_maximo) {
  uint32_t impar[] = { 900, 100, 500 };
  CHECK_EQ(benchMedian(impar, 3), 500u);
  CHECK_EQ(impar[2], 900u);  // ordenado: el maximo, al final
  uint32_t par[] = { 40, 10, 30, 21 };
  CHECK_EQ(benchMedian(par, 4), 25u);  // (21 + 30) / 2
  CHECK_EQ(par[3], 40u);
  uint32_t uno[] = { 7 };
  CHECK_EQ(benchMedian(uno, 1), 7u);
  CHECK_EQ(benchMedian(uno, 0), 0u);
  uint32_t grandes[] = { 0xFFFFFFFFu, 0xFFFFFFFDu };  // la media no da la vuelta
  CHECK_EQ(benchMedian(grandes, 2), 0xFFFFFFFEu);
}

TEST(sdbench, los_desplazamientos_no_se_repiten_y_caben) {
  const uint32_t size = 1806248, len = 48 * 1024;
  uint32_t lo = size, hi = 0;
  for (int i = 0; i < BENCH_MAX; i++) {
    uint32_t a = benchOffset(i, size, len);
    CHECK(a + len <= size);
    for (int j = 0; j < i; j++) CHECK(benchOffset(j, size, len) != a);
    lo = a < lo ? a : lo;
    hi = a > hi ? a : hi;
  }
  CHECK_EQ(lo, 0u);
  CHECK_EQ(hi, size - len);  // de punta a punta
  // con las 24 de siempre ya llega a las dos mitades y a casi todo el fichero
  uint32_t hi24 = 0;
  for (int i = 0; i < BENCH_REPS; i++) hi24 = benchOffset(i, size, len) > hi24 ? benchOffset(i, size, len) : hi24;
  CHECK(hi24 > (size - len) / 10 * 9);
  CHECK_EQ(benchOffset(1, size, len), (uint32_t)((uint64_t)(size - len) * 32 / 63));  // la segunda, a la mitad
  CHECK_EQ(benchOffset(5, len, len), 0u);  // un fichero justo: desde el principio
  CHECK_EQ(benchOffset(5, 100, len), 0u);
}

TEST(sdbench, kb_por_segundo) {
  CHECK_EQ(benchKBps(24 * 1024, 1000000), 24u);
  CHECK_EQ(benchKBps(48 * 1024, 16000), 3000u);
  CHECK_EQ(benchKBps(48 * 1024, 0), 0u);
}
