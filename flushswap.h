#pragma once
#include <stdint.h>
#include <string.h>

// n pixeles 565 del lienzo a como los quiere el panel (el byte alto primero); n par. Primero la copia entera a la RAM
// interna y ahi el cambio: leyendo la PSRAM palabra a palabra tardaba el doble. Con el -Os del resto del programa el bucle
// tarda el triple: por eso su O2 (todo medido en la placa)
#ifdef __XTENSA__
__attribute__((optimize("O2"), noinline))
#endif
static void flushSwap(uint32_t *to, const uint16_t *from, uint32_t n) {
  memcpy(to, from, n * 2);
  for (uint32_t *end = to + n / 2; to < end; to++) {
    uint32_t v = *to;
    *to = (v & 0x00FF00FF) << 8 | (v >> 8 & 0x00FF00FF);
  }
}
