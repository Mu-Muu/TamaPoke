// Una tarjeta entera inventada: trips.bin y sus paquetes, con mapas que valen (test_tripdata.cpp, test_tripwait.cpp)
#pragma once
#include "trip_fixture.h"
#include "../places.h"
#include <SD_MMC.h>
#include <zlib.h>

// ---------- mapas pequeños que valen: el color 0 dice cual es ----------
struct Mapa { Raw z; uint32_t size, crc; };
static inline Mapa comprime(const Raw &raw) {
  uLongf n = compressBound(raw.size());
  Raw z(n, 0);
  compress2((Bytef *)&z[0], &n, (const Bytef *)raw.data(), raw.size(), 9);
  z.resize(n);
  return { z, (uint32_t)raw.size(), crcRaw(z) };
}
static inline Raw mapaRaw(int cual) {
  Raw r(offsetof(PlaceMap, run), 0);
  PlaceMap *p = (PlaceMap *)&r[0];
  const uint8_t caja[4] = { 61, 138, 163, 158 };
  memcpy(p->stage, caja, 4);
  memcpy(p->landmark, caja, 4);
  p->lane = 114;
  p->pal[0][0] = cual;
  p->occ[200 * PLACE_N + 5] = 200;
  return r;
}
static inline const Mapa &mapaDe(int cual) {
  static std::map<int, Mapa> hechos;
  if (!hechos.count(cual)) hechos[cual] = comprime(mapaRaw(cual));
  return hechos[cual];
}

typedef std::vector<std::pair<Raw, Mapa>> Lista;
static inline Raw paquete(const Lista &v) {
  Raw dir, data;
  for (auto &e : v) {
    dir += padTo(e.first, 20) + w32(16 + 36 * v.size() + data.size()) + w32(e.second.z.size()) + w32(e.second.size) + w32(e.second.crc);
    data += e.second.z;
  }
  return packSign("TPMP" + w16(1) + w16(v.size()) + w32(16 + dir.size() + data.size()) + w32(0) + dir + data);
}

// ---------- la tarjeta y la placa ----------
struct Juego {  // trips.bin y sus paquetes, que cuadran. El mapa del sitio i es mapaDe(i) (de 300 para arriba se repiten)
  TripsAt at;
  Raw trips, paq[TRIP_ZONES_MAX + 1];
  Lista lista[TRIP_ZONES_MAX + 1];
  Juego(int places = 76, int con = 1104, TripsSpec t = TripsSpec()) {  // con: solo hay mapa de los primeros
    t.places = places;
    trips = makeTrips(t, &at);
    for (int i = 0; i < places; i++) {
      const Mapa &m = mapaDe(i < 300 ? i : 300 + i % 20);
      set32(trips, fila(i) + 40, m.crc);
      if (i < con) lista[(int)trips[fila(i) + 24]].push_back({ Raw(&trips[fila(i)]), m });
    }
    trips = tripsSign(trips);
    for (int z = 1; z <= TRIP_ZONES_MAX; z++)
      if (!lista[z].empty()) paq[z] = paquete(lista[z]);
  }
  size_t fila(int i) const { return at.plac + 4 + get16(trips, at.plac) * i; }
  void pon(const Raw &dir = "/mons") const {
    mockSdPut(dir + "/trips.bin", trips);
    for (int z = 1; z <= TRIP_ZONES_MAX; z++)
      if (!paq[z].empty()) mockSdPut(dir + nombre(z), paq[z]);
  }
  static Raw nombre(int z) {
    char p[16];
    snprintf(p, sizeof p, "/trip%02d.bin", z);
    return p;
  }
};
static inline const Juego &viejo() { static const Juego j(76); return j; }
static inline const Juego &nuevo() { static const Juego j(201); return j; }
