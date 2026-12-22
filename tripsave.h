// El viaje en la NVS "tamapoke": "trip" (el estado), "tripbook" (el libro, sitios 0-255) y "tripbook2" (256-1103).
#pragma once
#include "travel.h"

// "tripbook" no se alarga nunca: un programa de antes leeria uno mas largo como vacio, y guardaria encima.
// "tripbook2" no sale hasta que hace falta (ocupa 12 entradas, y la NVS esta casi llena).
// En ese orden: un corte en medio solo toca la vuelta (lap).
// Si el sitio no esta en la tabla (travelKnown), solo el estado: el libro no se toca, y el numero del sitio va como se leyo.
// Un bloque que esta pero no se pudo leer al arrancar no se escribe hasta que tripReread lo lea.
// false: algo se ha quedado sin guardar, y vale la pena repetir (esos bloques sin leer no cuentan)
bool tripStore(const TravelState &s, const TravelBook &b, bool book);
bool tripFetch(TravelState &s, TravelBook &b);  // al arrancar. true: faltaba el sello de hoy (travelLoad), y hay que guardar

enum : uint8_t { NO_TRIP = 1, NO_UNO = 2, NO_DOS = 4, NO_NADA = 7 };
// otra vez los que no se pudieron leer: el estado, el guardado; el libro, la suma de los dos. Da los que siguen sin leerse
uint8_t tripReread(TravelState &s, TravelBook &b);
