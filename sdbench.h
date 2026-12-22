// Las cuentas de SDBENCH (sdmon.cpp): donde lee cada repeticion y el resumen. Solo cuentas: se prueban en el PC.
#pragma once
#include <stdint.h>

#define BENCH_REPS 24  // si no se dice cuantas
#define BENCH_MAX 64

static inline int benchReps(int n) { return n <= 0 ? BENCH_REPS : n > BENCH_MAX ? BENCH_MAX : n; }

// los 6 bits de i al reves (0, 32, 16, 48, 8...): salta por todo el rango y no repite antes de 64
static inline uint32_t benchSpread(int i) {
  uint32_t r = 0;
  for (int b = 0; b < 6; b++) r |= (uint32_t)(i >> b & 1) << (5 - b);
  return r;
}

// donde empieza la lectura i (len bytes) en un fichero de size bytes
static inline uint32_t benchOffset(int i, uint32_t size, uint32_t len) {
  return size <= len ? 0 : (uint32_t)((uint64_t)(size - len) * benchSpread(i) / 63);
}

// ordena v y devuelve la mediana (con n par, la media de las dos del centro). El maximo queda en v[n - 1]
static inline uint32_t benchMedian(uint32_t *v, int n) {
  for (int i = 1; i < n; i++) {
    uint32_t x = v[i];
    int j = i;
    for (; j > 0 && v[j - 1] > x; j--) v[j] = v[j - 1];
    v[j] = x;
  }
  return n <= 0 ? 0 : n & 1 ? v[n / 2] : (uint32_t)(((uint64_t)v[n / 2 - 1] + v[n / 2]) / 2);
}

static inline uint32_t benchKBps(uint32_t bytes, uint32_t us) {
  return us ? (uint32_t)((uint64_t)bytes * 1000000 / 1024 / us) : 0;
}
