// Mapa de viajes (mapbook.h): conteo por zona, lista de postales, zonas abiertas y estado de puntos.
#include "framework.h"
#include "../mapbook.h"
#include "../places_data.h"
#include <set>
#include <vector>

static void setBit(uint8_t *bits, int i) { bits[i >> 3] |= (uint8_t)(1u << (i & 7)); }

TEST(mapbook, zonas_y_sitios_cuadran_con_places_data) {
  CHECK_EQ(mapbookZones(), MAPBOOK_ZONES);
  CHECK(mapbookZones() >= 6);
  CHECK(!mapbookZone(-1) && !mapbookZone(mapbookZones()));
  uint16_t cnt = 99;
  CHECK(!mapbookDots(-1, cnt) && cnt == 0);

  std::set<int16_t> vistos;
  for (int p = 0; p < mapbookZones(); p++) {
    const MapZone *z = mapbookZone(p);
    CHECK(z != nullptr);
    CHECK_EQ(mapbookPageOfZone(z->zone), p);
    uint16_t n = 0;
    const MapDot *dots = mapbookDots(p, n);
    CHECK(dots != nullptr && n == z->count && n > 0);
    for (uint16_t k = 0; k < n; k++) {
      const TravelPlace *pl = travelPlace(dots[k].place);
      CHECK(pl != nullptr);
      CHECK_EQ(pl->zone, z->zone);
      CHECK_EQ(pl->region, z->region);
      CHECK(vistos.insert(dots[k].place).second);
    }
  }
  CHECK_EQ((int)vistos.size(), travelPlaces());
  CHECK_EQ(mapbookPageOfZone(99), 0);
}

TEST(mapbook, conteo_por_zona_y_total_de_sellos) {
  TravelBook b;
  CHECK_EQ(mapbookTotalStamps(b), (uint16_t)0);

  // libro vacio: total coincide con places_data, visitados y sellos a 0
  for (int p = 0; p < mapbookZones(); p++) {
    uint16_t esperado = 0;
    uint8_t zid = mapbookZone(p)->zone;
    for (int i = 0; i < travelPlaces(); i++)
      if (travelPlace(i)->zone == zid) esperado++;
    MapZoneCounts c = mapbookZoneCounts(p, b);
    CHECK_EQ(c.total, esperado);
    CHECK_EQ(c.been, (uint16_t)0);
    CHECK_EQ(c.stamped, (uint16_t)0);
  }

  // marca 3 visitados y 2 sellos en zona 1, y 1 visita + 1 sello en zona 6
  setBit(b.been, 0);
  setBit(b.been, 4);
  setBit(b.been, 11);
  setBit(b.stamp, 0);
  setBit(b.stamp, 11);
  setBit(b.been, 60);
  setBit(b.stamp, 60);

  MapZoneCounts c0 = mapbookZoneCounts(0, b);
  CHECK_EQ(c0.total, (uint16_t)12);
  CHECK_EQ(c0.been, (uint16_t)3);
  CHECK_EQ(c0.stamped, (uint16_t)2);

  MapZoneCounts c5 = mapbookZoneCounts(mapbookPageOfZone(6), b);
  CHECK_EQ(c5.total, (uint16_t)16);
  CHECK_EQ(c5.been, (uint16_t)1);
  CHECK_EQ(c5.stamped, (uint16_t)1);

  CHECK_EQ(mapbookTotalStamps(b), (uint16_t)3);

  MapZoneCounts bad = mapbookZoneCounts(-1, b);
  CHECK_EQ(bad.total, (uint16_t)0);
  CHECK_EQ(bad.been, (uint16_t)0);
  CHECK_EQ(bad.stamped, (uint16_t)0);
}

TEST(mapbook, lista_de_postales_por_zona_desde_los_bitsets) {
  TravelBook b;
  int16_t out[TRAVEL_MAX];
  CHECK_EQ(mapbookPostcards(0, b, out, TRAVEL_MAX), 0);

  // zona 1: 0, 5, 10 visitados; zona 2: 12, 23 visitados
  setBit(b.been, 10);
  setBit(b.been, 0);
  setBit(b.been, 5);
  setBit(b.been, 12);
  setBit(b.been, 23);
  setBit(b.stamp, 5);

  int n1 = mapbookPostcards(0, b, out, TRAVEL_MAX);
  CHECK_EQ(n1, 3);
  CHECK_EQ(out[0], (int16_t)0);
  CHECK_EQ(out[1], (int16_t)5);
  CHECK_EQ(out[2], (int16_t)10);

  // el tope cap no se sobrepasa
  int16_t corto[2] = { -1, -1 };
  CHECK_EQ(mapbookPostcards(0, b, corto, 2), 2);
  CHECK_EQ(corto[0], (int16_t)0);
  CHECK_EQ(corto[1], (int16_t)5);

  int n2 = mapbookPostcards(1, b, out, TRAVEL_MAX);
  CHECK_EQ(n2, 2);
  CHECK_EQ(out[0], (int16_t)12);
  CHECK_EQ(out[1], (int16_t)23);

  // zona 3 sin visitas
  CHECK_EQ(mapbookPostcards(2, b, out, TRAVEL_MAX), 0);
  // parametros invalidos
  CHECK_EQ(mapbookPostcards(-1, b, out, TRAVEL_MAX), 0);
  CHECK_EQ(mapbookPostcards(0, b, nullptr, TRAVEL_MAX), 0);
  CHECK_EQ(mapbookPostcards(0, b, out, 0), 0);
}

TEST(mapbook, regla_de_zona_bloqueada) {
  // con 1 region abierta (Kanto = 0): solo zona 1
  CHECK(mapbookZoneOpen(0, 1));
  CHECK(!mapbookZoneOpen(1, 1));
  CHECK(!mapbookZoneOpen(2, 1));

  // con 3 regiones abiertas (0, 1, 2): zonas 1, 2, 3 abiertas; zonas 4 y 5 (region 3) cerradas
  CHECK(mapbookZoneOpen(2, 3));
  CHECK(!mapbookZoneOpen(3, 3));
  CHECK(!mapbookZoneOpen(4, 3));

  // con 4 regiones abiertas (0..3): tanto zona 4 como zona 5 (ambas region 3) se abren; zona 6 sigue cerrada
  CHECK(mapbookZoneOpen(3, 4));
  CHECK(mapbookZoneOpen(4, 4));
  CHECK(!mapbookZoneOpen(5, 4));

  // con 5 regiones abiertas: zona 6 (region 4) abierta
  CHECK(mapbookZoneOpen(5, 5));

  // 0 regiones o pagina fuera de rango: cerrada
  CHECK(!mapbookZoneOpen(0, 0));
  CHECK(!mapbookZoneOpen(-1, 9));
  CHECK(!mapbookZoneOpen(mapbookZones(), 9));
}

TEST(mapbook, estado_de_cada_punto) {
  TravelBook b;
  CHECK_EQ((int)mapbookDotState(0, b), (int)MDOT_UNSEEN);
  setBit(b.been, 0);
  CHECK_EQ((int)mapbookDotState(0, b), (int)MDOT_BEEN);
  setBit(b.stamp, 0);
  CHECK_EQ((int)mapbookDotState(0, b), (int)MDOT_STAMPED);
  // fuera de rango
  CHECK_EQ((int)mapbookDotState(-1, b), (int)MDOT_UNSEEN);
  CHECK_EQ((int)mapbookDotState(travelPlaces(), b), (int)MDOT_UNSEEN);
}
