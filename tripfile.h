// Los ficheros de los viajes en la tarjeta: /mons/trips.bin (los sitios) y /mons/trip01.bin ... trip10.bin
// (los mapas de cada zona, como places.bin). Aqui solo se mira si uno vale; si algo no cuadra, no vale entero.
#pragma once
#include <FS.h>
#include <stddef.h>
#include <stdint.h>

#define TRIP_PLACES_MAX 1104
#define TRIP_ZONES_MAX 10
#define TRIPS_MAX_SIZE 1048576  // trips.bin entero

enum TripKind : uint8_t { TRIPK_NONE, TRIPK_TABLE, TRIPK_PACK };
TripKind tripKind(const char *path);  // la ruta entera, tal cual: "/mons/trips.bin"

// no son lo mismo: solo TRIPF_BAD es un fichero malo (leido entero, y no cuadra)
enum TripCheck : uint8_t { TRIPF_OK, TRIPF_READ, TRIPF_MEM, TRIPF_BAD };
TripCheck tripFileCheck(TripKind kind, File &f);  // f, abierto para leer. De un paquete solo lee cabecera e indice
bool tripsOk(const uint8_t *b, uint32_t n);       // trips.bin ya en memoria, justo n bytes

// los primeros n numeros de sitio no cambian nunca (tools/places.lock): el CRC de sus id, cada uno con '\n'.
// Cada actualizacion añade la suya
struct TripsFp { uint16_t n; uint32_t crc; };
#define TRIPS_FPS 2
extern const TripsFp TRIPS_FP[TRIPS_FPS];

uint32_t tripCrc(uint32_t crc, const void *p, size_t n);  // CRC-32 de siempre (zlib); se empieza con 0
