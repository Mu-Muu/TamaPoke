#pragma once
#include <Arduino.h>
#include "pet.h"

// Granja: los compañeros guardados en la SD (alli siguen creciendo, sanos y mas
// despacio, sin evolucionar: ver farmAge). Un fichero por
// individuo, /farm/fNNNN.bin con su PetRec, nombrado por especie: como no puede
// haber dos de la misma especie, el nombre ya garantiza que no se repiten.
// Sin SD no hay granja (farmReady() false).

struct FarmEntry {
  int16_t speciesId;
  bool shiny;
  uint32_t ageMinutes, farmEpoch;  // edad al entrar y cuando entro (crece alli, ver farmAge)
  char nick[12];
  uint8_t evoCount;  // veces que ha evolucionado (para su nivel)
  uint32_t bornEpoch;  // con la especie, quien es (amistades, rel.h); 0 = no se sabe
};
// nivel de hoy (a la hora local `now`): en la granja tambien sube, mas despacio
static inline uint16_t farmLevel(const FarmEntry &e, uint32_t now) {
  return levelOf(e.speciesId, e.evoCount, farmAge(e.speciesId, e.evoCount, e.ageMinutes, e.farmEpoch, now));
}
// orden para mostrar la granja: favoritos primero y luego el resto (cada grupo en orden de Pokedex)
static inline int farmOrder(const Pet &p, const FarmEntry *entries, int n, int16_t *dex, int *order) {
  for (int i = 0; i < n; i++) dex[i] = entries[i].speciesId;
  return favFirst(p, dex, n, order);
}

bool farmLoad(Pet &p);                 // lee el indice de la SD y rellena p.farmReg
bool farmReady();                      // hay SD (y por tanto granja)
int farmCount();
const FarmEntry &farmAt(int i);        // ordenada por especie
bool farmPut(Pet &p, const PetRec &r); // guarda (o reemplaza) y lo marca en p.farmReg
bool farmTake(Pet &p, int16_t dex, PetRec &out);  // lo lee, lo borra y lo desmarca
bool farmSettled(Pet &p);              // no queda ningun cambio de compañero a medias (o se acaba ahora)
bool farmPeek(int16_t dex, PetRec &out);          // solo lo lee (los gimnasios: genes y entrenamiento)
