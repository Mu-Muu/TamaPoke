// Las pildoras de los ajustes (screens.ino) y la fila de las monedas del patio (yard.ino).
// Solo medidas y reglas, sin nada de la placa: se prueban en el PC (test/test_hud.cpp).
#pragma once
#include <stdint.h>
#include "i18n.h"
#include "species.h"  // UI_*

// cuatro pildoras bajo la hora: grados (C/F), reloj (24 h / 12 h), la principal (paisaje / patio) y la bateria en el patio
#define TEMP_PILL_X 47
#define H12_PILL_X 137
#define VIEW_PILL_X 227
#define VIEW_PILL_W 112
#define BAT_PILL_X 349
#define BAT_PILL_W 70
#define TEMP_PILL_W 80
#define TEMP_PILL_Y 155
#define TEMP_PILL_H 28

enum : uint8_t { PILL_TEMP, PILL_H12, PILL_VIEW, PILL_BAT, PILL_N };
struct Pill { int16_t x, w; };
static const Pill PILLS[PILL_N] = {
  { TEMP_PILL_X, TEMP_PILL_W }, { H12_PILL_X, TEMP_PILL_W }, { VIEW_PILL_X, VIEW_PILL_W }, { BAT_PILL_X, BAT_PILL_W }
};

// la pildora tocada (4 px de mas arriba y abajo), o PILL_N
inline uint8_t pillAt(int x, int y) {
  if (y < TEMP_PILL_Y - 4 || y >= TEMP_PILL_Y + TEMP_PILL_H + 4) return PILL_N;
  uint8_t i = 0;
  while (i < PILL_N && (x < PILLS[i].x || x >= PILLS[i].x + PILLS[i].w)) i++;
  return i;
}

// al elegir el paisaje cuando de todos modos se ve el patio (yardOn), por que; STR_COUNT: nada que decir
inline StrId viewHint(bool yard, bool eggs, bool trip) {
  return yard ? STR_COUNT : eggs ? S_VIEW_EGGS : trip ? S_VIEW_TRIP : STR_COUNT;
}

// el porcentaje de la bateria en el patio
#define BAT_PC_CHARGE 0xB7F0  // #b0ff80: el verde de las barras se perdia en la hierba
inline uint16_t batPcColor(int pc, bool charging) {
  return charging ? BAT_PC_CHARGE : pc < 15 ? UI_BAR_BAD : pc < 20 ? UI_BAR_WARN : UI_WHITE;
}

// lo que ocupa la bateria delante de las monedas, con su hueco: siempre el numero (textoW), o el icono solo si
// se carga o le queda poca; 0 si no sale
inline int hudBatW(bool always, int pc, bool charging, int textoW) {
  return pc < 0 ? 0 : always ? textoW + 12 : charging || pc < 20 ? 38 : 0;
}
// donde empieza la fila para que quede centrada
inline int hudRowX(int batW, int ptsW) { return 233 - (ptsW + batW) / 2; }
