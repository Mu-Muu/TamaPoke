// Mapa de viajes: zonas, conteo de sellos, lista de postales y zonas abiertas.
// Solo cuentas: ni pantalla, ni flash, ni red.
#pragma once
#include <stdint.h>
#include "mapbook_data.h"
#include "travel.h"

enum MapDotState : uint8_t { MDOT_UNSEEN = 0, MDOT_BEEN, MDOT_STAMPED };

struct MapZoneCounts {
  uint16_t total;    // sitios de la zona
  uint16_t been;     // visitados
  uint16_t stamped;  // con sello
};

// otras zonas y puntos (tripdata.h), que siguen siendo de quien llama; nullptr: los de mapbook_data.h
void mapbookUse(const MapZone *zonas, int n, const MapDot *puntos);
int mapbookZones();                                              // cuantas zonas hay
const MapZone *mapbookZone(int page);                            // nullptr si no existe
const MapDot *mapbookDots(int page, uint16_t &count);            // puntos de la zona
bool mapbookZoneOpen(int page, uint8_t unlockedRegions);         // region abierta en la Pokedex
MapZoneCounts mapbookZoneCounts(int page, const TravelBook &b);  // conteo por zona
uint16_t mapbookTotalStamps(const TravelBook &b);                // total de sellos del libro
int mapbookPostcards(int page, const TravelBook &b, int16_t *out, int cap);  // visitados de una zona
MapDotState mapbookDotState(int16_t place, const TravelBook &b);             // estado del punto
int mapbookPageOfZone(uint8_t zone);                                         // pagina de esa zona, o 0
