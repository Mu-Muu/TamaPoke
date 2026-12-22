// Ficheros de los viajes inventados, byte a byte como en el formato: trips.bin y tripNN.bin
#pragma once
#include "../mapbook_data.h"
#include "../travel.h"
#include "../tripfile.h"
#include <map>
#include <string>
#include <vector>

typedef std::string Raw;
static inline Raw w8(int v) { return Raw(1, (char)v); }
static inline Raw w16(uint32_t v) { return w8(v) + w8(v >> 8); }
static inline Raw w32(uint32_t v) { return w16(v) + w16(v >> 16); }
static inline Raw wbe(uint32_t v) { return w8(v >> 8) + w8(v); }
static inline Raw padTo(Raw s, size_t n) { s.resize(n); return s; }
static inline Raw pad4(const Raw &s) { return padTo(s, (s.size() + 3) / 4 * 4); }
static inline uint32_t crcRaw(const Raw &s) { return tripCrc(0, s.data(), s.size()); }
static inline void set32(Raw &b, size_t at, uint32_t v) { b.replace(at, 4, w32(v)); }
static inline void set16(Raw &b, size_t at, uint32_t v) { b.replace(at, 2, w16(v)); }
static inline uint32_t get32(const Raw &b, size_t at) { uint32_t v; memcpy(&v, b.data() + at, 4); return v; }
static inline uint32_t get16(const Raw &b, size_t at) { uint16_t v; memcpy(&v, b.data() + at, 2); return v; }

// ---- tripNN.bin: los datos de los mapas no hacen falta que valgan (solo se miran al cargarlos) ----
static inline Raw packSign(Raw b) {
  size_t dir = 36 * get16(b, 6);
  set32(b, 12, crcRaw(b.substr(0, 12) + b.substr(16, dir)));
  return b;
}
static inline Raw makeTripPack(int n, size_t zsize, int seed = 0) {
  Raw dir, data;
  for (int i = 0; i < n; i++) {
    Raw z;
    for (size_t k = 0; k < zsize; k++) z += (char)(k * 31 + k / 256 + i + seed);
    dir += padTo("place_" + Raw(1, 'a' + i % 26) + Raw(1, 'a' + i / 26 % 26) + Raw(1, 'a' + i / 676), 20);
    dir += w32(16 + 36 * n + data.size()) + w32(zsize) + w32(166468 + i) + w32(crcRaw(z));
    data += z;
  }
  return packSign("TPMP" + w16(1) + w16(n) + w32(16 + dir.size() + data.size()) + w32(0) + dir + data);
}

// ---- una fuente U8g2 minima: todas las letras, un bloque de 3x2; el espacio, vacio ----
static inline Raw miniGlyph(bool ink) {
  uint32_t bits = 0, n = 0;
  auto put = [&](uint32_t v, int cnt) { bits |= v << n; n += cnt; };
  put(ink ? 3 : 0, 4); put(ink ? 2 : 0, 4); put(8, 4); put(8, 4); put(8 + 4, 4);
  if (ink) { put(0, 2); put(3, 2); put(1, 1); put(0, 1); }  // tres puntos, otra vez, y fin
  Raw out;
  for (uint32_t i = 0; i < n; i += 8) out += (char)(bits >> i);
  return out;
}
static inline Raw miniFont(int uni) {  // uni: cuantas letras de 256 para arriba, en grupos de 64
  Raw low, table, body;
  size_t posA = 0, posa = 0;
  for (int c = 32; c < 127; c++) {
    if (c == 'A') posA = low.size();
    if (c == 'a') posa = low.size();
    Raw g = miniGlyph(c != 32);
    low += w8(c) + w8(g.size() + 2) + g;
  }
  low += w16(0);
  int groups = (uni + 63) / 64;
  size_t jump = 4 * (groups + 1);
  for (int g = 0; g < groups; g++) {
    Raw part;
    int last = 0;
    for (int i = g * 64; i < uni && i < g * 64 + 64; i++) {
      Raw d = miniGlyph(true);
      part += wbe(last = 0x4E00 + 7 * i) + w8(d.size() + 3) + d;
    }
    table += wbe(jump) + wbe(last);
    jump = part.size();
    body += part;
  }
  table += wbe(jump) + wbe(0xFFFF);
  Raw head;
  for (int v : { 165, 0, 2, 2, 4, 4, 4, 4, 4, 3, 2, 0, 0, 2, 0, 2, 0 }) head += w8(v);
  return head + wbe(posA) + wbe(posa) + wbe(low.size()) + low + table + body + w16(0);
}

// ---- trips.bin ----
struct TripsSpec {
  int places = 76;  // los de places_data.h; hasta el 200, los de la lista; y detras, inventados
  int zones = 6;
  Raw font16 = miniFont(70), font12 = miniFont(65);
  int plcRec = 44, zoneRec = 132;  // mas largo: campos que aun no existen
  bool extraSection = false;
  std::map<int, Raw> names;  // los bloques de otros idiomas (2-10), si hay
};
struct TripsAt { size_t plac, zone, name, glyf; };  // donde cayo cada parte

static inline Raw tripsSign(Raw b) {
  set32(b, 12, crcRaw(b.substr(0, 12) + b.substr(16)));
  return b;
}
static inline Raw nameBlock(const std::vector<Raw> &names) {
  Raw off, text;
  for (const Raw &n : names) {
    off += w16(n.empty() ? 0 : 2 * names.size() + text.size());
    if (!n.empty()) text += n + w8(0);
  }
  return off + (text.empty() ? w8(0) : text);
}
struct ListaDot { Raw id; int zone, x, y; };
static inline const std::vector<ListaDot> &listaDots() {  // los sitios con numero fijo y su punto
  static const std::vector<ListaDot> v = [] {
    std::vector<ListaDot> out;
    char id[32];
    ListaDot d;
    FILE *f = fopen("../tools/mapbook_dots.csv", "r");
    while (f && fscanf(f, " %31[^,],%d,%d,%d", id, &d.zone, &d.x, &d.y) == 4) d.id = id, out.push_back(d);
    if (f) fclose(f);
    return out;
  }();
  return v;
}
static inline Raw makeTrips(const TripsSpec &t = TripsSpec(), TripsAt *at = nullptr) {
  static const uint8_t REG[10] = { 0, 1, 2, 3, 3, 4, 5, 6, 7, 8 };
  int perZone[11] = {};
  std::vector<Raw> en, zh;
  std::map<int, MapPoint> dots;
  for (const MapDot &d : MAPBOOK_DOTS) dots[d.place] = { d.x, d.y };
  Raw plac = w16(t.plcRec) + w16(t.places);
  for (int i = 0; i < t.places; i++) {
    int board;
    const TravelPlace *p = travelBoard(board);
    p = i < board ? p + i : nullptr;
    const ListaDot *l = !p && i < (int)listaDots().size() ? &listaDots()[i] : nullptr;
    int zone = p ? p->zone : l ? l->zone : 1 + i % t.zones;
    Raw id = p ? p->id : l ? l->id : "extra_" + Raw(1, 'a' + i % 26) + Raw(1, 'a' + i / 26 % 26) + Raw(1, 'a' + i / 676);
    perZone[zone]++;
    en.push_back(p ? p->en : "Extra");
    zh.push_back(p ? p->zh : "外");
    Raw e = padTo(id, 20) + w16(p ? dots[i].x : l ? l->x : 465) + w16(p ? dots[i].y : l ? l->y : 100) + w8(zone) + w8(REG[zone - 1]);
    if (p) e += w8(p->kind) + w8(p->ground) + w8(p->climate) + w8(p->water) + w8(p->fountain) + Raw((const char *)p->types, 3);
    else e += w8(2) + w8(15) + w8(9) + w8(8) + w8(1) + w8(17) + w8(0xFF) + w8(0xFF);
    e += w8(232) + w8(0) + w8(232) + w8(1) + w16(0) + w32(0x1234 + i);
    plac += padTo(e, t.plcRec);
  }
  Raw zone = w16(t.zoneRec) + w16(t.zones);
  for (int z = 1; z <= t.zones; z++) {
    Raw e = w8(z) + w8(REG[z - 1]) + w16(perZone[z]);
    for (int k = 0; k < 32; k++) {
      MapPoint v = z <= MAPBOOK_ZONES ? MAPBOOK_ZONE[z - 1].poly[k] : MapPoint{ 465, (uint16_t)k };
      e += w16(v.x) + w16(v.y);
    }
    zone += padTo(e, t.zoneRec);
  }
  Raw dir, body;
  for (int l = 0; l < 11; l++) {
    Raw b = l == 0 ? nameBlock(en) : l == 1 ? nameBlock(zh) : t.names.count(l) ? t.names.at(l) : Raw();
    bool cjk = l == 1 || l == 7 || l == 8;
    dir += w32(b.empty() ? 0 : 4 + 12 * 11 + body.size()) + w32(b.size()) + w8(cjk || l == 9) + w8(cjk) + w16(0);
    body += pad4(b);
  }
  Raw name = w32(11) + dir + body;
  Raw f16 = pad4(t.font16);
  Raw glyf = w32(2) + w32(28) + w32(t.font16.size()) + w32(16) + w32(28 + f16.size()) + w32(t.font12.size()) + w32(12) + f16 + t.font12;

  std::vector<std::pair<Raw, Raw>> secs = { { "PLAC", plac }, { "ZONE", zone }, { "NAME", name }, { "GLYF", glyf } };
  if (t.extraSection) secs.insert(secs.begin() + 1, { "NUEV", "abc" });
  Raw toc, data;
  size_t first = 32 + 12 * secs.size(), where[4] = {}, k = 0;
  for (auto &s : secs) {
    if (s.first != "NUEV") where[k++] = first + data.size();
    toc += s.first + w32(first + data.size()) + w32(s.second.size());
    data += pad4(s.second);
  }
  if (at) *at = { where[0], where[1], where[2], where[3] };
  Raw rest = w16(t.places) + w8(t.zones) + w8(11) + w32(3) + w32(0) + w32(0) + toc + data;
  return tripsSign("TPTR" + w16(1) + w16(secs.size()) + w32(16 + rest.size()) + w32(0) + rest);
}
