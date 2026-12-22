// Los viajes de la tarjeta, ya en memoria (PSRAM): la lista de sitios, sus nombres y puntos (trips.bin) y donde esta el
// mapa de cada uno (tripNN.bin, o el paquete de la placa). Sin tarjeta, o si trips.bin no vale: lo de la placa.
// Se lee con tripReload(); lo demas mira la memoria, y solo tripMapLoad() vuelve a la tarjeta.
#pragma once
#include <stdint.h>
#include "cardwait.h"
#include "places.h"
#include "tripfile.h"

// ---- leerlo todo ----
enum : uint8_t { TF_NONE, TF_OK, TF_BAD, TF_READ, TF_MEM };  // no esta; vale; no vale; no se pudo leer; sin memoria
struct TripFile {
  uint8_t st = TF_NONE;
  bool root = false;   // el bueno es el de fuera de /mons
  uint16_t n = 0;      // sitios, o mapas
  uint32_t size = 0;
  bool other = false;  // de un paquete que no vale: es de otra version
  uint16_t want = 0, same = 0;  // de un paquete: mapas que dice trips.bin que hay en la zona, y cuantos estan tal cual
};
// Lee trips.bin y los paquetes y, si de todos se sabe a que atenerse, lo cambia todo de golpe (y olvida los mapas rotos).
// antes (o nullptr): se llama justo antes del cambio, para soltar lo que use la tabla vieja.
// TF_OK: cambiado. TF_READ, TF_MEM: sigue lo de antes y, hasta que salga bien, los mapas de la tarjeta dan PLG_READ sin
// tocarla. boot (al arrancar, que no hay nada de antes): se cambia igual, sin contar con lo que no se pudo leer
uint8_t tripReload(bool boot, void (*antes)());
void tripClose();                      // suelta el paquete que quede abierto
const TripFile &tripFileInfo(int z);   // 0: trips.bin; 1-10: el paquete de esa zona
// zonas completas, de las que hay. bad: la primera que no lo esta (0: ninguna). Sin trips.bin no se sabe: 0 de 0
int tripZonesOk(int &zones, int &bad);
bool tripFilesOld();                   // hay alguno que no vale por viejo o nuevo: trips.bin, o un paquete de otra version
// que trozo no se dejo leer (cardwait.h) la ultima vez que se dio PLG_READ o TF_READ, y se olvida. CARD_NOFAIL: ninguno, no se
// llego a tocar la tarjeta. Uno que falla tambien tras montarla otra vez no se da: hasta apagar es como si no estuviera
int16_t tripFail();
void tripDataInfo();                   // consola TRIP: que ficheros se usan

// ---- los mapas ----
bool tripHas(int16_t i);               // hay mapa de ese sitio, y no esta roto. Solo mira la memoria
// lo carga en placeMap; si no sale bien, sigue el que habia. PLG_BAD: roto (tampoco vale el de la placa), y queda apuntado
// con out, el cargado ni se toca (placeTake)
PlaceGet tripMapLoad(int16_t i, PlaceMap **out = nullptr);
int tripBadCount();                    // cuantos hay apuntados
// donde beber en la orilla, si el mapa cargado es el del sitio i y el punto se hizo para ese mapa: { x, y, x del agua, y del agua }
bool tripDrink(int16_t i, uint8_t out[4]);

// ---- los nombres ----
struct TripName {
  const char *s;               // nunca nullptr
  const uint8_t *f16, *f12;    // letras de trips.bin para pintarlo; f16 nullptr: las del idioma; f12 nullptr: a la de 12 le falta alguna
};
TripName tripName(int16_t i, uint8_t lang);  // en ese idioma (LANG_*) o, si no lo tiene, en ingles
bool tripGlyphHas(int set, uint32_t code);   // la fuente 0 (16 px) o 1 (12 px) de trips.bin tiene esa letra
