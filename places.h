// Los mapas de los viajes. El paquete lo hace tools/make_places_pack.py y va en la particion "ffat"
// (0x610000), que nadie usaba. Si algo no cuadra, todo devuelve false y el juego se queda en casa.
//   cabecera: "TPMP", u16 version, u16 cuantos, u32 tamaño total, u32 CRC32 (de lo anterior y del indice)
//   indice: un PlaceEntry por mapa, con el CRC32 de lo suyo; y cada mapa, un PlaceMap comprimido con zlib
#pragma once
#include <stdint.h>

#define PLACES_VERSION 1
#define PLACE_N 233  // lado en celdas (cada una, 2x2 en pantalla)
#define PLACE_CELLS (PLACE_N * PLACE_N)
#define PLACE_FRAMES 16
#define PLACE_FRAME_MS 200

enum : uint8_t { LOOK_DAY, LOOK_DUSK, LOOK_NIGHT, LOOK_RAIN, LOOK_WINTER, LOOK_WINTER_DUSK, LOOK_WINTER_NIGHT, LOOK_COUNT };
enum : uint8_t { PLF_WALK = 1, PLF_MOVE = 2, PLF_LIGHT1 = 4, PLF_LIGHT2 = 8, PLF_RINGS = 16 };

struct PlaceEntry {
  char id[20];  // con el 0 final
  uint32_t off, zsize, size, crc;  // donde esta, comprimido, descomprimido y CRC32 del comprimido
};

// un mapa ya descomprimido (en PSRAM). Coordenadas en celdas
struct PlaceMap {
  uint8_t stage[4];     // x0, y0, x1, y1 (incluidos): para las escenas
  uint8_t slot[2][2];   // los adornos de fiesta: x del centro y linea de apoyo
  uint8_t landmark[4];  // x0, y0, x1, y1 (incluidos): tocarlo pone el sello
  uint8_t lane;         // por donde pasan las visitas
  uint8_t nights;       // 1: de noche se mueve de otra manera
  uint16_t runs;        // cuantos tramos de celdas se mueven
  uint16_t pal[LOOK_COUNT][256];  // RGB565
  uint8_t idx[PLACE_CELLS];    // color de cada celda
  uint8_t occ[PLACE_CELLS];    // linea de apoyo de lo que hay delante (0: nada)
  uint8_t flags[PLACE_CELLS];  // PLF_*
  // los tramos: primera celda y cuantas. Detras, por cada una de esas celdas, su color en los 16
  // fotogramas y, si hay nights, en los 16 de noche (asi ocupa un tercio menos que por fotogramas)
  uint16_t run[1][2];
};

extern const PlaceMap *placeMap;  // el que esta cargado, o nullptr

typedef bool (*PlaceRead)(uint32_t off, void *dst, uint32_t n);
// como acabo una lectura. No son lo mismo: solo PLG_BAD es algo malo (leido entero, y no vale)
enum PlaceGet : uint8_t { PLG_OK, PLG_READ, PLG_MEM, PLG_BAD };

// el paquete de la particion
bool placesOpen(PlaceRead read, uint32_t size);  // size: lo que cabe (la particion o el archivo)
bool placesBegin();                              // en la placa
bool placesHas(const char *id);
bool placeLoad(const char *id);  // suelta el anterior aunque falle
int placesFind(const char *id);  // su numero en el indice, o -1
PlaceGet placesTake(int i, PlaceMap **out = nullptr);  // carga el mapa i del indice, como placeTake

// de cualquier paquete (tripdata.h: los de la tarjeta)
#define PLACES_MAX 1104  // mapas en un paquete
// lee y comprueba cabecera e indice. exact: el fichero mide justo lo que dice. dir es de quien llama (free)
PlaceGet placesDir(PlaceRead read, uint32_t size, bool exact, PlaceEntry *&dir, uint16_t &n);
// carga ese mapa. Si no sale bien, sigue el que habia. Con out, el cargado no se toca: el mapa queda en *out, y es de
// quien llama (free)
PlaceGet placeTake(PlaceRead read, const PlaceEntry &e, PlaceMap **out = nullptr);
extern uint32_t placeCrc;  // el del indice del mapa cargado (0: ninguno)
void placeUnload();

// lo que se prepara al cargar el mapa
struct PlaceSpan { uint8_t x, y, n, base; };  // n celdas seguidas de una fila con la misma linea de apoyo
extern const PlaceSpan *placeFront;  // lo que puede tapar a quien anda (todos, en la senda o mas abajo)
extern int placeFronts;
#define PLACE_RINGS 40
extern uint16_t placeRing[2 * PLACE_RINGS];  // celdas donde caen los aros de la lluvia: dos por aro, se turnan
extern int placeRings;
extern bool placeSnowy;  // alli cuaja la nieve; si no, sus inviernos son iguales que el resto del año

uint8_t placeLook(bool snowy, bool winter, uint8_t light, uint8_t wx);  // light: PH_*; wx: WX_*

void placeBase(uint8_t look, uint16_t *px, const PlaceMap *p = placeMap);  // px: PLACE_CELLS colores
void placeFrame(uint8_t look, int n, uint16_t *px);  // sobre lo anterior: lo que se mueve, en el fotograma n (0-15)
