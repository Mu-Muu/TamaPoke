#include "mapbook.h"

static_assert(MAPBOOK_PLACES <= TRAVEL_MAX, "no caben en el libro");

int mapbookZones() { return MAPBOOK_ZONES; }

const MapZone *mapbookZone(int page) {
  return page >= 0 && page < MAPBOOK_ZONES ? &MAPBOOK_ZONE[page] : nullptr;
}

const MapDot *mapbookDots(int page, uint16_t &count) {
  const MapZone *z = mapbookZone(page);
  if (!z) {
    count = 0;
    return nullptr;
  }
  count = z->count;
  return &MAPBOOK_DOTS[z->first];
}

bool mapbookZoneOpen(int page, uint8_t unlockedRegions) {
  const MapZone *z = mapbookZone(page);
  return z && z->region < unlockedRegions;
}

MapZoneCounts mapbookZoneCounts(int page, const TravelBook &b) {
  MapZoneCounts c = { 0, 0, 0 };
  const MapZone *z = mapbookZone(page);
  if (!z) return c;
  c.total = z->count;
  for (uint16_t k = 0; k < z->count; k++) {
    int16_t i = MAPBOOK_DOTS[z->first + k].place;
    if (i < 0 || i >= travelPlaces()) continue;
    if (travelBit(b.been, i)) c.been++;
    if (travelBit(b.stamp, i)) c.stamped++;
  }
  return c;
}

uint16_t mapbookTotalStamps(const TravelBook &b) {
  uint16_t n = 0;
  for (int i = 0; i < travelPlaces(); i++)
    if (travelBit(b.stamp, i)) n++;
  return n;
}

int mapbookPostcards(int page, const TravelBook &b, int16_t *out, int cap) {
  const MapZone *z = mapbookZone(page);
  if (!z || !out || cap <= 0) return 0;
  int n = 0;
  for (uint16_t k = 0; k < z->count && n < cap; k++) {
    int16_t i = MAPBOOK_DOTS[z->first + k].place;
    if (i >= 0 && i < travelPlaces() && travelBit(b.been, i)) out[n++] = i;
  }
  return n;
}

MapDotState mapbookDotState(int16_t place, const TravelBook &b) {
  if (place < 0 || place >= travelPlaces()) return MDOT_UNSEEN;
  if (travelBit(b.stamp, place)) return MDOT_STAMPED;
  if (travelBit(b.been, place)) return MDOT_BEEN;
  return MDOT_UNSEEN;
}

int mapbookPageOfZone(uint8_t zone) {
  for (int i = 0; i < MAPBOOK_ZONES; i++)
    if (MAPBOOK_ZONE[i].zone == zone) return i;
  return 0;
}
