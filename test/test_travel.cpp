// El viaje (travel.h): a donde va, la vuelta a casa, el tiempo de alli, lo que se ve, los sellos y los huevos.
#include "framework.h"
#include "../holiday.h"
#include "../persona.h"
#include "../places_data.h"
#include "../regions.h"
#include "../travel.h"
#include "../tripsave.h"
#include "../weather.h"
#include "shim/Preferences.h"
#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <set>
#include <time.h>
#include <vector>

static uint32_t hora(int y, int m, int d, int h = 12, int mi = 0) {
  struct tm t = {};
  t.tm_year = y - 1900, t.tm_mon = m - 1, t.tm_mday = d, t.tm_hour = h, t.tm_min = mi;
  return (uint32_t)timegm(&t);
}
static struct tm fecha(uint32_t e) {
  time_t t = e;
  struct tm r;
  gmtime_r(&t, &r);
  return r;
}
#define DIA 86400u
static const uint32_t LUNES = hora(2027, 1, 11, 7);  // sin fiestas cerca, a las 7:00

static std::vector<bool> gArte;
static bool arte(int16_t i) { return gArte[i]; }
static bool arteRoto(int16_t) { return false; }

struct Viaje {
  TravelState s;
  TravelBook b;
  TravelEnv e;
  uint8_t rs[sizeof(TravelState)] = {}, rb[sizeof(TravelBook)] = {};  // lo guardado: solo cuando travel.h dice que hay que guardar
  Viaje(uint8_t open = 4, uint32_t seed = 77) {
    gArte.assign(PLACES_N, true);
    e.local = LUNES + 3600;
    e.seed = seed;
    e.open = open;
    e.art = arte;
  }
  bool guarda(bool hayQue) {
    if (hayQue) memcpy(rs, &s, sizeof s), memcpy(rb, &b, sizeof b);
    return hayQue;
  }
  uint8_t tick(uint32_t local) {
    e.local = local;
    uint8_t ev = travelTick(s, b, e);
    guarda(ev != TV_NONE);
    return ev;
  }
  bool sale() { return guarda(travelDepart(s, b, e)); }
  bool aCasa(uint32_t local) { return guarda(travelGoHome(s, local)); }
  bool sigue() { return guarda(travelKeepGoing(s)); }
  bool sella() { return guarda(travelStamp(s, b, e)); }
  void vista(uint8_t sc) { travelSceneDone(s, sc); guarda(true); }
  void reinicia() { travelLoad(s, b, rs, sizeof rs, rb, sizeof rb, travelPlaces()); }  // apagar y encender
  int zona() const { return PLACES[s.place].zone; }
};

// ---------- la lista ----------
TEST(travel, la_lista_de_sitios_esta_completa) {
  CHECK_EQ(travelPlaces(), PLACES_N);
  CHECK(PLACES_N <= TRAVEL_MAX && PLACES_N >= 76);
  CHECK_STREQ(PLACES[PLACE_FIRST].zh, "晾帆村");
  CHECK(!travelPlace(-1) && !travelPlace(PLACES_N) && travelPlace(3) && !strcmp(travelPlace(3)->id, PLACES[3].id));
  static const uint8_t ABRE[] = { 0, 0, 1, 2, 3, 3, 4, 5, 6, 7, 8 };  // la zona 5, con la 4
  std::set<std::string> ids;
  for (const TravelPlace &p : PLACES) {
    ids.insert(p.id);
    CHECK(p.zone >= 1 && p.zone <= 10 && p.region == ABRE[p.zone]);
    CHECK(p.climate < CLI_COUNT && p.types[0] < TY_COUNT && *p.zh && *p.en);
  }
  CHECK_EQ((int)ids.size(), PLACES_N);
}

// ---------- G1: las 7 de la mañana ----------
TEST(travel, el_dia_empieza_a_las_siete) {
  uint16_t d = travelDayOf(hora(2026, 12, 19, 12));
  CHECK_EQ(travelDayOf(hora(2026, 12, 20, 0)), d);
  CHECK_EQ(travelDayOf(hora(2026, 12, 20, 6, 59)), d);
  CHECK_EQ(travelDayOf(hora(2026, 12, 20, 7)), (uint16_t)(d + 1));
  CHECK_EQ(travelDayOf(0), (uint16_t)0);
  CHECK_EQ(travelDayOf(25199), (uint16_t)0);
}

TEST(travel, cada_mañana_a_las_siete_un_sitio_nuevo) {
  Viaje v;
  CHECK(v.sale());
  for (int d = 1; d <= 20; d++) {
    int16_t antes = v.s.place;
    v.s.card = 0;
    for (uint32_t t = 3600; t < DIA; t += 1800) CHECK_EQ(v.tick(LUNES + (d - 1) * DIA + t), (uint8_t)TV_NONE);
    CHECK_EQ(v.tick(LUNES + d * DIA - 1), (uint8_t)TV_NONE);
    CHECK_EQ(v.s.place, antes);
    CHECK_EQ(v.tick(LUNES + d * DIA), (uint8_t)TV_PLACE);
    CHECK(v.s.place != antes && v.s.card == 1);
  }
}

TEST(travel, apagada_varios_dias_llega_una_sola_vez) {
  Viaje v;
  v.sale();
  int16_t antes = v.s.place;
  v.reinicia();
  CHECK_EQ(v.tick(LUNES + 9 * DIA + 5000), (uint8_t)TV_PLACE);
  CHECK(v.s.place != antes);
  int n = 0;
  for (int i = 0; i < PLACES_N; i++) n += travelBit(v.b.been, i);
  CHECK_EQ(n, 2);
  CHECK_EQ(v.tick(LUNES + 9 * DIA + 5001), (uint8_t)TV_NONE);
}

TEST(travel, reiniciar_el_mismo_dia_no_cambia_nada) {
  Viaje v;
  CHECK(v.sale());
  for (int d = 1; d < 10; d++) {
    Viaje corte = v;  // se apaga justo antes de guardar: al volver le toca el mismo sitio
    v.tick(LUNES + d * DIA);
    corte.reinicia();
    corte.tick(LUNES + d * DIA + 40000);
    CHECK_EQ(corte.s.place, v.s.place);
    TravelState igual = v.s;
    for (uint32_t t = 1; t < DIA; t += 7000) {
      v.reinicia();
      CHECK_EQ(v.tick(LUNES + d * DIA + t), (uint8_t)TV_NONE);
      CHECK(!memcmp(&igual, &v.s, sizeof igual));
    }
  }
}

TEST(travel, se_corta_entre_el_estado_y_el_libro) {
  Viaje v;
  v.sale();
  uint8_t viejo[sizeof v.rb];
  memcpy(viejo, v.rb, sizeof viejo);
  v.tick(LUNES + DIA);
  memcpy(v.rb, viejo, sizeof viejo);  // el libro no llego a guardarse
  v.reinicia();
  CHECK(travelBit(v.b.been, v.s.place));
}

TEST(travel, el_reloj_hacia_atras_ni_regala_viajes_ni_lo_para) {
  for (int atras = 1; atras <= 400; atras += atras < 10 ? 1 : 39) {
    Viaje v;
    v.sale();
    v.tick(LUNES + 500 * DIA);
    int16_t sitio = v.s.place;
    // atras, y otra vez a su hora: sigue donde estaba
    CHECK(v.tick(LUNES + (500 - atras) * DIA) != TV_PLACE);
    v.reinicia();
    CHECK(v.tick(LUNES + 500 * DIA + 60) != TV_PLACE);
    CHECK_EQ(v.s.place, sitio);
    CHECK_EQ(v.tick(LUNES + 501 * DIA), (uint8_t)TV_PLACE);
    // atras de verdad (iba adelantado), y se apaga cada noche: a la mañana siguiente, o a la otra, se mueve
    sitio = v.s.place;
    uint32_t t = LUNES + (501 - atras) * DIA;
    CHECK(v.tick(t) != TV_PLACE);
    int esperas = 0;
    do {
      v.reinicia();
      t += DIA;
      esperas++;
    } while (v.tick(t) != TV_PLACE && esperas < 5);
    CHECK(esperas <= (atras == 1 ? 2 : 1));
  }
  // a las 7:01 el reloj se corrige a las 6:59: a las 7:00 no se mueve otra vez
  Viaje v;
  v.sale();
  CHECK_EQ(v.tick(LUNES + DIA + 60), (uint8_t)TV_PLACE);
  CHECK(v.tick(LUNES + DIA - 60) != TV_PLACE);
  CHECK(v.tick(LUNES + DIA) != TV_PLACE);
  CHECK_EQ(v.tick(LUNES + 2 * DIA), (uint8_t)TV_PLACE);
}

TEST(travel, sin_hora_no_se_mueve_nadie) {
  Viaje v;
  v.e.local = 0;
  CHECK(!v.sale() && v.s.mode == TRIP_HOME);
  v.e.local = LUNES;
  CHECK(v.sale());
  TravelState antes = v.s;
  CHECK_EQ(v.tick(0), (uint8_t)TV_NONE);
  CHECK(!v.aCasa(0));
  CHECK(!memcmp(&antes, &v.s, sizeof antes));
}

// ---------- G2: a donde va ----------
TEST(travel, primero_el_pueblo_de_las_velas) {
  for (uint32_t seed = 0; seed < 50; seed++) {
    Viaje v(1 + seed % 9, seed);
    v.e.local = hora(2026, 12, 25, 10);  // ni la navidad lo cambia
    CHECK(v.sale());
    CHECK_EQ(v.s.place, (int16_t)PLACE_FIRST);
  }
  Viaje v;  // si falta su dibujo, a otro
  gArte[PLACE_FIRST] = false;
  CHECK(v.sale() && v.s.place != PLACE_FIRST);
}

TEST(travel, solo_regiones_abiertas_y_con_dibujo) {
  for (int open = 1; open <= 9; open++) {
    Viaje v(open, open * 31);
    for (int i = 0; i < PLACES_N; i++) gArte[i] = i % 3 != 1;
    v.sale();
    for (int d = 1; d < 150; d++) {
      v.tick(LUNES + d * DIA);
      CHECK(v.s.place >= 0 && PLACES[v.s.place].region < open && gArte[v.s.place]);
    }
  }
}

TEST(travel, primero_los_que_no_conoce_y_nunca_dos_dias_el_mismo) {
  for (int open = 1; open <= 5; open++) {
    Viaje v(open, 1000 + open);
    int hay = 0;
    for (const TravelPlace &p : PLACES) hay += p.region < open;
    std::set<int> vistos;
    v.sale();
    vistos.insert(v.s.place);
    for (int d = 1; d < hay; d++) {
      v.tick(LUNES + d * DIA);
      CHECK(vistos.insert(v.s.place).second);
    }
    CHECK_EQ((int)vistos.size(), hay);
    std::map<int, int> veces;
    for (int d = hay; d < hay + 600; d++) {
      int antes = v.s.place;
      CHECK_EQ(v.tick(LUNES + d * DIA), (uint8_t)TV_PLACE);
      CHECK(v.s.place != antes);
      veces[v.s.place]++;
    }
    CHECK((int)veces.size() >= hay * 9 / 10);  // y despues, a todos
    for (int d = hay + 600; d < hay + 800; d += 2) {  // ni pasando una noche por casa
      int antes = v.s.place;
      CHECK(v.aCasa(LUNES + d * DIA) && v.tick(LUNES + (d + 1) * DIA) == TV_HOME && v.sale());
      CHECK(v.s.place != antes);
    }
  }
}

// conocidos todos, otra vuelta entera: ninguno se repite hasta haber pasado por los demas, salvo en una
// fiesta, que vuelve a uno que le pegue
TEST(travel, cada_vuelta_pasa_por_todos_antes_de_repetir) {
  for (int open = 1; open <= 5; open++) {
    Viaje v(open, 2000 + open);
    size_t hay = 0;
    for (const TravelPlace &p : PLACES) hay += p.region < open;
    v.sale();
    std::set<int> vuelta = { v.s.place };
    int vueltas = 0;
    for (int d = 1; vueltas < 5; d++) {
      uint32_t t = LUNES + d * DIA;
      struct tm f = fecha(t);
      int antes = v.s.place;
      v.tick(t);
      CHECK(v.s.place != antes);
      if (vuelta.size() == hay) {
        vuelta = { antes };
        vueltas++;
      }
      if (!vuelta.insert(v.s.place).second) CHECK_MSG(holidayOn(f.tm_year + 1900, f.tm_mon + 1, f.tm_mday, 0, 0), "repite sin ser fiesta");
    }
  }
}

TEST(travel, la_mitad_de_los_dias_a_lo_ultimo_que_se_abrio) {
  for (int open = 2; open <= 5; open++) {
    int dias = 0, nueva = 0;
    for (uint32_t seed = 0; seed < 300; seed++) {
      Viaje v(open, seed);
      v.sale();
      int quedan[2] = { 0, 0 };
      for (const TravelPlace &p : PLACES)
        if (p.region < open) quedan[p.region == open - 1]++;
      quedan[0]--;  // la primera parada
      for (int d = 1; d < 40 && quedan[0] && quedan[1]; d++) {
        uint32_t t = LUNES + d * DIA;
        v.tick(t);
        bool n = PLACES[v.s.place].region == open - 1;
        quedan[n]--;
        struct tm f = fecha(t);
        if (holidayOn(f.tm_year + 1900, f.tm_mon + 1, f.tm_mday, 0, 0)) continue;
        dias++;
        nueva += n;
      }
    }
    CHECK_RANGE(nueva / (double)dias, 0.47, 0.53);
  }
  // se abre otra region con el viaje empezado, pero aun sin dibujos (la 6): lo ultimo sigue siendo la 5
  Viaje v(6, 5);
  v.sale();
  int zona6 = 0;
  for (int d = 1; d <= 20; d++) {
    v.tick(LUNES + d * DIA);
    zona6 += v.zona() == 6;
  }
  CHECK_RANGE(zona6, 5, 15);
}

TEST(travel, la_zona_cinco_se_abre_con_la_cuatro) {
  for (int open = 3; open <= 4; open++) {
    std::set<int> zonas;
    Viaje v(open);
    v.sale();
    for (int d = 1; d < 70; d++) {
      v.tick(LUNES + d * DIA);
      zonas.insert(v.zona());
    }
    CHECK_EQ((int)zonas.count(5), open == 4 ? 1 : 0);
    CHECK_EQ((int)zonas.count(4), open == 4 ? 1 : 0);
  }
}

TEST(travel, cada_placa_va_por_su_lado) {
  int iguales = 0, dias = 0;
  for (uint32_t p = 0; p < 100; p++) {
    Viaje a(4, 0xA1B2C300 + p), b(4, 0xA1B2C301 + p);  // MAC seguidas
    a.sale();
    b.sale();
    for (int d = 1; d < 60; d++) {
      a.tick(LUNES + d * DIA);
      b.tick(LUNES + d * DIA);
      iguales += a.s.place == b.s.place;
      dias++;
    }
  }
  CHECK(iguales < dias * 5 / 100);
}

TEST(travel, con_un_solo_dibujo_se_queda) {
  Viaje v;
  gArte.assign(PLACES_N, false);
  gArte[7] = true;
  CHECK(v.sale());
  CHECK_EQ(v.s.place, (int16_t)7);
  CHECK(v.tick(LUNES + DIA) != TV_PLACE);
  CHECK_EQ(travelAt(v.s, v.e), (int16_t)7);
  CHECK_EQ(v.s.card, (uint8_t)1);  // la tarjeta, si no la cerro, sigue
  v.vista(SCN_LANDMARK);
  CHECK(v.tick(LUNES + 2 * DIA) != TV_PLACE);
  CHECK(v.s.seen[0] == SCN_NONE);  // pero es otro dia
  CHECK(v.aCasa(LUNES + 2 * DIA) && v.tick(LUNES + 3 * DIA) == TV_HOME && v.sale());
  CHECK_EQ(v.s.place, (int16_t)7);
  gArte[9] = true;  // llega un paquete con otro mas
  CHECK_EQ(v.tick(LUNES + 4 * DIA), (uint8_t)TV_PLACE);
  CHECK_EQ(v.s.place, (int16_t)9);
}

// ---------- G3: volver a casa ----------
TEST(travel, se_empieza_en_casa) {
  Viaje v;
  for (int d = 0; d < 5; d++) CHECK_EQ(v.tick(LUNES + d * DIA), (uint8_t)TV_NONE);
  CHECK_EQ(travelAt(v.s, v.e), (int16_t)TRAVEL_HOME);
  CHECK(!v.aCasa(v.e.local) && !v.sigue());
  CHECK(v.sale());  // en el acto
  CHECK(travelAt(v.s, v.e) >= 0 && v.s.card == 1);
  CHECK(!v.sale());  // ya esta de viaje
}

TEST(travel, a_casa_a_las_siete_de_la_mañana_siguiente) {
  const int HORAS[][2] = { { 7, 0 }, { 12, 0 }, { 23, 59 }, { 24, 5 }, { 30, 59 } };  // 24-30: de madrugada
  for (const auto &h : HORAS) {
    Viaje v;
    v.sale();
    v.tick(LUNES + DIA);
    int16_t sitio = v.s.place;
    uint32_t t = LUNES - 7 * 3600 + DIA + h[0] * 3600 + h[1] * 60;
    v.tick(t);
    CHECK(v.aCasa(t));
    CHECK(!v.aCasa(t));
    for (; t < LUNES + 2 * DIA; t += 900) {  // hasta entonces sigue alli, aunque se apague
      v.reinicia();
      CHECK_EQ(v.tick(t), (uint8_t)TV_NONE);
      CHECK(v.s.mode == TRIP_BACK && travelAt(v.s, v.e) == sitio);
    }
    CHECK_EQ(v.tick(LUNES + 2 * DIA), (uint8_t)TV_HOME);
    CHECK(travelAt(v.s, v.e) == TRAVEL_HOME && !v.s.card);
    CHECK_EQ(v.tick(LUNES + 5 * DIA), (uint8_t)TV_NONE);
    CHECK(v.sale());  // y al salir otra vez no vuelve al de ayer
    CHECK(v.s.place != sitio);
  }
}

TEST(travel, se_puede_arrepentir_antes_de_llegar) {
  Viaje v;
  v.sale();
  int16_t sitio = v.s.place;
  CHECK(v.aCasa(LUNES + 5000));
  v.reinicia();
  CHECK(v.sigue() && v.s.mode == TRIP_AWAY && v.s.place == sitio);
  CHECK(!v.sigue());
  CHECK_EQ(v.tick(LUNES + DIA - 1), (uint8_t)TV_NONE);
  CHECK_EQ(v.tick(LUNES + DIA), (uint8_t)TV_PLACE);
}

TEST(travel, a_casa_nada_mas_encender) {  // pulsado un dia nuevo, antes del primer tick: tampoco es en el acto
  Viaje v;
  v.sale();
  v.reinicia();
  CHECK(v.aCasa(LUNES + 3 * DIA + 10));
  CHECK_EQ(v.tick(LUNES + 3 * DIA + 11), (uint8_t)TV_NONE);
  CHECK_EQ(v.tick(LUNES + 4 * DIA), (uint8_t)TV_HOME);
}

TEST(travel, volviendo_con_el_reloj_loco) {
  Viaje v;
  v.sale();
  v.tick(LUNES + 10 * DIA);
  CHECK(v.aCasa(LUNES + 10 * DIA + 100));
  CHECK(v.tick(LUNES - 300 * DIA) != TV_HOME);      // se va a otro año
  CHECK(v.tick(LUNES + 10 * DIA + 200) != TV_HOME);  // y vuelve el mismo dia: aun no ha pasado la noche
  CHECK_EQ(v.s.mode, (uint8_t)TRIP_BACK);
  CHECK(v.tick(LUNES + 3 * DIA) != TV_HOME);  // iba adelantado una semana: en casa a la mañana siguiente
  v.reinicia();
  CHECK_EQ(v.tick(LUNES + 4 * DIA), (uint8_t)TV_HOME);
}

// muchas partidas al azar: nunca mas de un viaje por dia, y a casa siempre a la mañana siguiente
TEST(travel, partidas_al_azar) {
  std::mt19937 g(5);
  int viajes = 0, vueltas = 0;
  for (int p = 0; p < 400; p++) {
    Viaje v(1 + g() % 9, g());
    uint32_t t = LUNES + g() % (300 * DIA), sale = 0, casa = 0;
    std::map<int, int> llegadas;
    for (int paso = 0; paso < 300; paso++) {
      t += g() % 4 ? g() % 20000 : g() % (3 * DIA);
      uint8_t ev = v.tick(t), antes = v.s.mode;
      int dia = travelDayOf(t);
      if (ev == TV_PLACE) CHECK(++llegadas[dia] == 1 && dia > (int)sale);
      if (casa) CHECK_EQ(ev == TV_HOME, dia > (int)casa);
      else CHECK(ev != TV_HOME);
      viajes += ev == TV_PLACE;
      vueltas += ev == TV_HOME;
      if (ev == TV_HOME) casa = 0;
      if (g() % 5 == 0) v.reinicia();
      switch (g() % 12) {
        case 0: if (v.sale()) { CHECK_EQ(antes, (uint8_t)TRIP_HOME); sale = dia; } break;
        case 1: if (v.aCasa(t)) { CHECK_EQ(antes, (uint8_t)TRIP_AWAY); casa = dia; } break;
        case 2: if (v.sigue()) { CHECK_EQ(antes, (uint8_t)TRIP_BACK); casa = 0; } break;
      }
      CHECK((v.s.mode == TRIP_HOME) == (travelAt(v.s, v.e) == TRAVEL_HOME));
    }
  }
  CHECK(viajes > 5000 && vueltas > 1000);
}

// ---------- G4: el tiempo ----------
// clima / estacion: sol, nubes, niebla, lluvia, nieve, tormenta (%)
static const uint8_t TIEMPO[CLI_COUNT][4][6] = {
  { { 45, 22, 5, 24, 0, 4 }, { 52, 20, 2, 14, 0, 12 }, { 42, 24, 10, 22, 0, 2 }, { 32, 26, 6, 8, 28, 0 } },
  { { 22, 24, 34, 18, 0, 2 }, { 28, 24, 28, 14, 0, 6 }, { 20, 22, 38, 18, 0, 2 }, { 16, 24, 32, 6, 22, 0 } },
  { { 52, 18, 2, 22, 0, 6 }, { 46, 16, 2, 22, 0, 14 }, { 50, 18, 2, 24, 0, 6 }, { 58, 22, 4, 14, 0, 2 } },
  { { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 }, { 66, 34, 0, 0, 0, 0 } },
  { { 60, 20, 12, 6, 0, 2 }, { 66, 16, 12, 3, 0, 3 }, { 60, 20, 14, 5, 0, 1 }, { 54, 26, 12, 2, 6, 0 } },
  { { 34, 28, 8, 14, 16, 0 }, { 44, 26, 8, 18, 0, 4 }, { 32, 28, 12, 18, 10, 0 }, { 26, 24, 6, 2, 42, 0 } },
  { { 34, 22, 6, 0, 38, 0 }, { 42, 24, 8, 0, 26, 0 }, { 32, 22, 6, 0, 40, 0 }, { 26, 20, 4, 0, 50, 0 } },
  { { 54, 20, 14, 8, 0, 4 }, { 58, 16, 12, 6, 0, 8 }, { 54, 20, 14, 8, 0, 4 }, { 52, 26, 14, 8, 0, 0 } },
  { { 16, 22, 10, 44, 0, 8 }, { 20, 20, 6, 42, 0, 12 }, { 14, 22, 14, 44, 0, 6 }, { 14, 24, 12, 36, 14, 0 } },
  { { 18, 24, 6, 30, 0, 22 }, { 18, 20, 4, 28, 0, 30 }, { 16, 24, 8, 32, 0, 20 }, { 16, 28, 8, 26, 12, 10 } },
};
static const int TRAMOS[] = { 7, 12, 17, 20 };  // horas en que puede cambiar

TEST(travel, el_tiempo_sigue_al_clima_y_a_la_estacion) {
  static double n[CLI_COUNT][4][7], total[CLI_COUNT][4];
  memset(n, 0, sizeof n);
  memset(total, 0, sizeof total);
  bool sale[CLI_COUNT] = {};
  int raro = 0;
  for (int i = 0; i < PLACES_N; i++) {
    int c = PLACES[i].climate;
    if ((sale[c] && i % 5) || PLACES[i].ground == GR_DESERT) continue;  // con unos pocos de cada clima basta
    sale[c] = true;
    for (uint32_t t = hora(2027, 1, 1, 7); t < hora(2067, 1, 1); t += DIA) {
      int e = seasonOf(fecha(t).tm_mon + 1);
      for (int h : TRAMOS) {
        uint8_t w = travelWeather(i, t + (h - 7) * 3600);
        raro += w < WX_CLEAR || w > WX_STORM;
        n[c][e][w]++;
        total[c][e]++;
      }
    }
  }
  CHECK_EQ(raro, 0);
  for (int c = 0; c < CLI_COUNT; c++)
    for (int e = 0; e < 4; e++) {
      CHECK(total[c][e] > 0);
      for (int w = 0; w < 6; w++) {
        double pct = 100 * n[c][e][w + 1] / total[c][e];
        CHECK_MSG(std::fabs(pct - TIEMPO[c][e][w]) < 3 && (TIEMPO[c][e][w] || pct == 0),
                  "clima " + std::to_string(c) + " estacion " + std::to_string(e) + " tiempo " + std::to_string(w) + ": " + std::to_string(pct));
      }
    }
}

// en las cuevas no cae nada, y en la arena no nieva: ni muñecos de nieve donde no cuaja
TEST(travel, donde_no_llueve_ni_nieva) {
  int mal = 0, cuevas = 0, arena = 0;
  for (int i = 0; i < PLACES_N; i++) {
    bool c = PLACES[i].climate == CLI_INDOOR, d = PLACES[i].ground == GR_DESERT;
    cuevas += c;
    arena += d;
    if (!c && !d) continue;
    for (uint32_t t = hora(2026, 12, 20, 7); t < hora(2028, 12, 20); t += DIA)
      for (int h : TRAMOS) {
        uint8_t w = travelWeather(i, t + (h - 7) * 3600);
        mal += c ? w != WX_CLEAR && w != WX_CLOUDY : w == WX_SNOW;
      }
  }
  CHECK_EQ(mal, 0);
  CHECK_EQ(cuevas, 5);
  CHECK_EQ(arena, 12);
}

TEST(travel, el_tiempo_es_el_mismo_todo_el_tramo) {
  int cambia = 0, dias = 0;
  for (int i = 0; i < PLACES_N; i += 7)
    for (uint32_t t = hora(2026, 11, 1, 7); t < hora(2027, 6, 1); t += DIA) {
      bool uno = true;
      for (int s = 7 * 60; s < 31 * 60; s += 20) {
        int h = s / 60, k = h >= 20 ? 20 : h >= 17 ? 17 : h >= 12 ? 12 : 7;
        uint8_t w = travelWeather(i, t + (k - 7) * 3600);
        CHECK_EQ(travelWeather(i, t + (s - 7 * 60) * 60 + 59), w);
        uno &= w == travelWeather(i, t);
      }
      cambia += !uno;
      dias++;
    }
  CHECK_RANGE(cambia / (double)dias, 0.3, 0.8);  // ni siempre igual ni siempre distinto
  CHECK_EQ(travelWeather(TRAVEL_HOME, LUNES), (uint8_t)WX_UNKNOWN);
  CHECK_EQ(travelWeather(PLACES_N, LUNES), (uint8_t)WX_UNKNOWN);
}

// ---------- G5: las fiestas ----------
static bool pega(uint8_t fiesta, const TravelPlace &p) {
  auto vive = [&](int t) { return p.types[0] == t || p.types[1] == t || p.types[2] == t; };
  bool agua = p.water == WA_SEA || p.water == WA_LAKE || p.water == WA_RIVER;
  switch (fiesta) {
    case HOL_NEWYEAR: case HOL_CNY: return p.kind == PLK_TOWN;
    case HOL_LANTERN: return p.kind == PLK_TOWN && (agua || p.fountain);
    case HOL_VALENTINE: return vive(TY_FAIRY);
    case HOL_EASTER: case HOL_MOTHER: return p.ground == GR_MEADOW || p.ground == GR_FARM || p.ground == GR_FOREST;
    case HOL_DRAGONBOAT: case HOL_FATHER: case HOL_MIDAUTUMN: return agua;
    case HOL_CANADA: return p.kind == PLK_NATURE;
    case HOL_THANKSGIVING: return p.ground == GR_FARM;
    case HOL_HALLOWEEN: return vive(TY_GHOST) || vive(TY_DARK);
    case HOL_CHRISTMAS: return p.ground == GR_SNOW;
    case HOL_BIRTHDAY: return p.fountain;
  }
  return false;
}

TEST(travel, en_las_catorce_fiestas_va_a_un_sitio_que_le_pega) {
  std::map<int, int> dias;
  for (uint32_t t = hora(2026, 12, 20, 9); t < hora(2036, 12, 20); t += DIA) {
    struct tm f = fecha(t);
    uint8_t fiesta = holidayOn(f.tm_year + 1900, f.tm_mon + 1, f.tm_mday, 8, 9);
    if (!fiesta) continue;
    dias[fiesta]++;
    Viaje v(5, f.tm_yday * 7 + f.tm_year);
    v.e.bdayM = 8, v.e.bdayD = 9;
    v.b.been[0] = 1;  // la primera parada ya esta hecha
    v.e.local = t;
    CHECK(v.sale());
    if (v.s.place < 0) return;
    CHECK_MSG(pega(fiesta, PLACES[v.s.place]), "fiesta " + std::to_string(fiesta) + " en " + PLACES[v.s.place].id);
    if (fiesta == HOL_CHRISTMAS) CHECK_EQ(PLACES[v.s.place].kind, (uint8_t)PLK_TOWN);  // primero, un pueblo nevado
    // si ya conoce todos los que le pegan, gana uno que no conozca
    Viaje w(5, v.e.seed);
    w.e = v.e;
    for (int i = 0; i < PLACES_N; i++)
      if (pega(fiesta, PLACES[i])) w.b.been[i >> 3] |= 1 << (i & 7);
    TravelBook antes = w.b;
    CHECK(w.sale() && !travelBit(antes.been, w.s.place));
    // y si los conoce todos, vuelve a uno que le pegue
    memset(w.b.been, 0xFF, sizeof w.b.been);
    w.s = TravelState();
    CHECK(w.sale() && pega(fiesta, PLACES[w.s.place]));
  }
  CHECK_EQ((int)dias.size(), HOL_COUNT - 1);
}

TEST(travel, la_semana_de_navidad_entre_la_nieve) {
  Viaje v(4, 99);
  v.e.local = hora(2026, 12, 19, 15);
  v.sale();
  for (int d = 20; d <= 26; d++) {
    CHECK_EQ(v.tick(hora(2026, 12, d, 7)), (uint8_t)TV_PLACE);
    if (v.s.place < 0) return;
    const TravelPlace &p = PLACES[v.s.place];
    CHECK(p.ground == GR_SNOW && (d > 23 || p.kind == PLK_TOWN));  // hay cuatro pueblos
  }
}

// ---------- G5: las cosas que se ven ----------
static int diasALunaLlena(uint32_t t) {
  static const uint32_t LLENA[] = { hora(2026, 1, 3), hora(2026, 2, 1), hora(2026, 3, 3), hora(2026, 4, 2), hora(2026, 5, 1), hora(2026, 5, 31),
                                    hora(2026, 6, 29), hora(2026, 7, 29), hora(2026, 8, 28), hora(2026, 9, 26), hora(2026, 10, 26),
                                    hora(2026, 11, 24), hora(2026, 12, 24), hora(2027, 1, 22), hora(2027, 2, 20), hora(2027, 3, 22) };
  int m = 99;
  for (uint32_t l : LLENA) m = std::min(m, abs((int)(l / DIA) - (int)(t / DIA)));
  return m;
}

// la condicion de cada una, dicha aqui otra vez
static bool seCumple(uint8_t sc, int i, uint32_t t, uint8_t fase) {
  const TravelPlace &p = PLACES[i];
  uint32_t d7 = (t - 25200) / DIA * DIA + 25200;
  int h = (t - d7) / 3600, tramo = h < 5 ? 0 : h < 10 ? 1 : h < 13 ? 2 : 3;
  uint8_t w = travelWeather(i, t), antes = tramo ? travelWeather(i, d7 + (TRAMOS[tramo - 1] - 7) * 3600) : (uint8_t)WX_UNKNOWN;
  int mes = fecha(d7).tm_mon + 1;
  bool luz = fase != PH_NIGHT, fuera = p.ground != GR_CAVE && p.ground != GR_INDOOR, sereno = w == WX_CLEAR || w == WX_CLOUDY;
  bool arboles = p.ground == GR_MEADOW || p.ground == GR_TOWN || p.ground == GR_FOREST || p.ground == GR_FARM;
  bool frio = p.climate == CLI_COLD || p.climate == CLI_SNOWY;
  switch (sc) {
    case SCN_RAINBOW: return fuera && luz && sereno && (antes == WX_RAIN || antes == WX_STORM);
    case SCN_SNOW: return fuera && w == WX_SNOW;
    case SCN_AURORA: return fuera && !luz && w == WX_CLEAR && frio;
    case SCN_METEOR: return fuera && !luz && w == WX_CLEAR;
    case SCN_MOON: return fuera && !luz && w == WX_CLEAR && diasALunaLlena(d7) <= 2;
    case SCN_FIREFLIES: return !luz && sereno && mes >= 6 && mes <= 8 && (p.ground == GR_MEADOW || p.ground == GR_FOREST || p.ground == GR_FARM || p.ground == GR_SWAMP);
    case SCN_PETALS: return luz && sereno && (mes == 4 || mes == 5) && arboles;
    case SCN_LEAVES: return luz && sereno && mes >= 9 && mes <= 11 && arboles;
    case SCN_FISH: return luz && w != WX_STORM && !frio && (p.water == WA_SEA || p.water == WA_LAKE || p.water == WA_RIVER || p.water == WA_POND) && fuera;
    case SCN_BIRDS: return fuera && luz && sereno;
    case SCN_ECHO: return p.ground == GR_CAVE;
    case SCN_LANDMARK: return true;
  }
  return false;
}

TEST(travel, doce_cosas_que_ver_de_diez_a_cuarenta_segundos) {
  CHECK_EQ((int)SCN_COUNT, 12);
  for (int s = 0; s < SCN_COUNT; s++) CHECK_RANGE((int)travelSceneSecs(s), 10, 40);
  CHECK_EQ((int)travelSceneSecs(SCN_NONE), 0);
}

TEST(travel, una_o_dos_cosas_al_dia_y_solo_cuando_toca) {
  std::map<int, int> plan, salen;
  int dias = 0, dos = 0;
  for (int i = 0; i < PLACES_N; i++)
    for (uint32_t t = hora(2026, 2, 1, 7); t < hora(2027, 3, 1); t += DIA * (1 + i % 2)) {
      uint8_t hoy[2] = { SCN_NONE, SCN_NONE };
      int n = travelScenes(i, travelDayOf(t), hoy);
      CHECK((n == 1 && hoy[0] < SCN_COUNT) || (n == 2 && hoy[0] < SCN_COUNT && hoy[1] < SCN_COUNT && hoy[0] != hoy[1]));
      dias++;
      dos += n == 2;
      CHECK(hoy[1] != SCN_LANDMARK);
      Viaje v(9);
      v.s.mode = TRIP_AWAY;
      v.s.place = i;
      bool deDia = false;
      std::set<int> vistas;
      for (int h = 7; h < 31; h++) {
        uint8_t fase = h < 17 ? PH_DAY : h < 19 ? PH_TWILIGHT : PH_NIGHT;
        v.e.local = t + (h - 7) * 3600;
        uint8_t sc = travelScene(v.s, v.e, fase);
        if (sc == SCN_NONE) continue;
        CHECK_MSG(seCumple(sc, i, v.e.local, fase), std::string(PLACES[i].id) + " cosa " + std::to_string(sc) + " hora " + std::to_string(h));
        CHECK(sc == hoy[0] || sc == hoy[1]);
        deDia |= h < 20;
        vistas.insert(sc);
        v.vista(sc);
      }
      CHECK(deDia);  // todos los dias hay algo que ver antes de acostarse
      CHECK_EQ(travelScene(v.s, v.e, PH_NIGHT) != SCN_NONE && (int)vistas.size() == n, false);  // vistas ya, no se repiten
      for (int k = 0; k < n && k < 2; k++) plan[hoy[k]]++;
      for (int s : vistas) salen[s]++;
    }
  CHECK_RANGE(dos / (double)dias, 0.35, 0.50);
  for (int s = 0; s < SCN_COUNT; s++) CHECK_MSG(plan[s] > 0 && salen[s] > 0, "nunca sale la " + std::to_string(s));
  CHECK(plan[SCN_LANDMARK] < dias / 3);  // la de relleno, solo cuando no hay otra
  CHECK(plan[SCN_RAINBOW] > dias / 50 && plan[SCN_MOON] > dias / 100);  // las raras, que se vean alguna vez
}

TEST(travel, lo_visto_se_acuerda_hasta_mañana) {
  Viaje v(1, 3);
  v.sale();
  int vistas = 0;
  for (int h = 0; h < 24; h++) {
    uint32_t t = LUNES + DIA + h * 3600;
    v.tick(t);
    v.reinicia();
    uint8_t sc;
    while ((sc = travelScene(v.s, v.e, h < 12 ? PH_DAY : PH_NIGHT)) != SCN_NONE && vistas < 9) {
      v.vista(sc);
      v.reinicia();
      vistas++;
    }
  }
  CHECK_RANGE(vistas, 1, 2);
  CHECK(v.s.seen[0] != SCN_NONE);
  v.tick(LUNES + 2 * DIA);
  CHECK(v.s.seen[0] == SCN_NONE && v.s.seen[1] == SCN_NONE);
  Viaje casa;
  CHECK_EQ(travelScene(casa.s, casa.e, PH_DAY), (uint8_t)SCN_NONE);
}

// ---------- G6: los huevos ----------
// el reparto, calculado aqui otra vez y por otro camino
static std::vector<double> reparto(const EggAsk &q) {
  std::vector<double> p(DEX_COUNT + 1, 0.0);
  const TravelPlace *s = q.place >= 0 ? &PLACES[q.place] : nullptr;
  std::vector<int> grupo[3];
  auto vive = [&](int d) { return s && (typeOf(d) == s->types[0] || typeOf(d) == s->types[1] || typeOf(d) == s->types[2]); };
  auto peso = [&](int d) {
    const Persona &f = personaOf(d);
    return (vive(d) ? 2 : 1) * (f.wx + 1 == q.wx ? 2 : 1) * (f.hour == q.hour ? 2 : 1);
  };
  for (int d = 1; d <= REGIONS[q.open - 1].last; d++) {
    int r = DEX_TBL[d].rarity;
    if (r < R_COMUN || r > R_LEGENDARIO || (q.tier && r != q.tier) || (q.can && !q.can(d, q.ctx))) continue;
    if (vive(d)) grupo[0].push_back(d);
    if (s && d >= REGIONS[s->region].first && d <= REGIONS[s->region].last) grupo[1].push_back(d);
    grupo[2].push_back(d);
  }
  double parte = 0;
  static const double PARTE[] = { .5, .3, .2 };
  for (int g = 0; g < 3; g++) {
    parte += PARTE[g];
    if (grupo[g].empty()) continue;
    double suma = 0;
    for (int d : grupo[g]) suma += peso(d);
    for (int d : grupo[g]) p[d] += parte * peso(d) / suma;
    parte = 0;
  }
  return p;
}

static bool pocas(int16_t d, void *ctx) { return d % 7 == (int)(intptr_t)ctx; }
static bool una(int16_t d, void *ctx) { return d == *(int *)ctx; }
static bool deAgua(int16_t d, void *) { return typeOf(d) == TY_WATER; }

// calculado, no probado al azar: las 9 regiones, todos los sitios y en casa, los 7 tiempos, las 4 horas, las 3 rarezas
TEST(travel, todas_las_que_salen_de_huevo_pueden_salir_en_cualquier_sitio) {
  double minimo = 1;
  long casos = 0, mal = 0;
  std::set<int> especies;
  for (int open = 1; open <= REGION_COUNT; open++)
    for (int i = TRAVEL_HOME; i < PLACES_N; i++) {
      if (i >= 0 && PLACES[i].region >= open) continue;
      for (int wx = WX_UNKNOWN; wx <= WX_STORM; wx++)
        for (int h = 0; h < TM_COUNT; h++)
          for (int t = R_COMUN; t <= R_LEGENDARIO; t++) {
            EggAsk q = { (uint8_t)t, (int16_t)i, (uint8_t)wx, (uint8_t)h, (uint8_t)open, nullptr, nullptr };
            EggRings r = travelEggRings(q);
            double suma = 0;
            for (int d = 1; d <= DEX_COUNT; d++) {
              float p = travelEggOdds(q, r, d);
              bool puede = DEX_TBL[d].rarity == t && d <= REGIONS[open - 1].last;
              mal += puede != (p > 0);
              suma += p;
              if (puede) {
                minimo = std::min(minimo, (double)p);
                especies.insert(d);
                casos++;
              }
            }
            mal += std::fabs(suma - 1) > 1e-4;
          }
    }
  CHECK_EQ(mal, 0L);
  CHECK_EQ((int)especies.size(), 522);
  CHECK(casos > 5000000);
  CHECK(minimo > 1 / 50000.);  // y no solo en teoria
  printf("        %ld casos; la que menos, 1 de cada %.0f\n", casos, 1 / minimo);
}

TEST(travel, el_reparto_es_la_mitad_tres_decimas_y_dos) {
  std::mt19937 g(3);
  for (int k = 0; k < 3000; k++) {
    int open = 1 + g() % 9, i;
    do i = (int)(g() % (PLACES_N + 1)) - 1; while (i >= 0 && PLACES[i].region >= open);
    EggAsk q = { (uint8_t)(g() % 4), (int16_t)i, (uint8_t)(g() % 7), (uint8_t)(g() % 4), (uint8_t)open, nullptr, (void *)(intptr_t)(g() % 7) };
    if (g() % 3 == 0) q.can = pocas;
    if (g() % 9 == 0) q.can = deAgua;
    std::vector<double> p = reparto(q);
    EggRings r = travelEggRings(q);
    double peor = 0;
    for (int d = 1; d <= DEX_COUNT; d++) peor = std::max(peor, std::fabs(p[d] - travelEggOdds(q, r, d)));
    CHECK(peor < 1e-5);
  }
}

TEST(travel, lo_que_le_va_dobla_y_en_casa_no_cuenta_el_sitio) {
  EggAsk q = { R_COMUN, TRAVEL_HOME, WX_RAIN, TM_NIGHT, 4, nullptr, nullptr };
  EggRings r = travelEggRings(q);
  CHECK(r.pct[0] == 0 && r.pct[1] == 0 && r.pct[2] == 100);
  float base = 0;
  for (int d = 1; d <= 493; d++)
    if (DEX_TBL[d].rarity == R_COMUN && personaOf(d).wx + 1 != WX_RAIN && personaOf(d).hour != TM_NIGHT) base = travelEggOdds(q, r, d);
  CHECK(base > 0);
  for (int d = 1; d <= 493; d++) {
    if (DEX_TBL[d].rarity != R_COMUN) continue;
    int veces = (personaOf(d).wx + 1 == WX_RAIN ? 2 : 1) * (personaOf(d).hour == TM_NIGHT ? 2 : 1);
    CHECK(std::fabs(travelEggOdds(q, r, d) / base - veces) < 1e-3);
  }
  q.place = PLACE_FIRST;  // fuera, los tres grupos
  r = travelEggRings(q);
  CHECK(r.pct[0] == 50 && r.pct[1] == 30 && r.pct[2] == 20);
  // sin legendarios de los que viven alli (agua, volador, normal en la primera region), su mitad pasa al siguiente
  q.tier = R_LEGENDARIO;
  q.open = 1;
  r = travelEggRings(q);
  CHECK(r.pct[0] == 0 && r.pct[1] == 80 && r.pct[2] == 20);
}

// cada papeleta, una a una: el sorteo da justo el reparto, y los tres retratos estan entre lo que sale
TEST(travel, el_sorteo_y_los_tres_retratos_salen_del_reparto) {
  std::mt19937 g(11);
  for (int k = 0; k < 60; k++) {
    int open = 1 + g() % 6, i;
    do i = (int)(g() % (PLACES_N + 1)) - 1; while (i >= 0 && PLACES[i].region >= open);
    EggAsk q = { (uint8_t)(1 + k % 3), (int16_t)i, (uint8_t)(g() % 7), (uint8_t)(g() % 4), (uint8_t)open, k % 2 ? pocas : nullptr, (void *)(intptr_t)(g() % 7) };
    EggRings r = travelEggRings(q);
    std::vector<double> sale(DEX_COUNT + 1, 0.0);
    uint32_t a = 0;
    for (int c = 0; c < 3; a += r.pct[c++])
      for (uint32_t n = 0; r.pct[c] && n < r.sum[c]; n++) {
        int16_t d = travelEggPick(q, n * 100 + a);
        CHECK(d >= 1 && d == travelEggPick(q, n * 100 + a + r.pct[c] - 1));
        sale[d] += r.pct[c] / 100. / r.sum[c];
      }
    double peor = 0, tercera = 0;
    for (int d = 1; d <= DEX_COUNT; d++) peor = std::max(peor, std::fabs(sale[d] - travelEggOdds(q, r, d)));
    CHECK(peor < 1e-5);
    int16_t ve[3] = { 0, 0, 0 };
    int n = travelEggPreview(q, g(), ve), hay = DEX_COUNT + 1 - (int)std::count(sale.begin(), sale.end(), 0.0);
    CHECK_EQ(n, std::min(3, hay));
    CHECK(q.can || n == 3);
    std::vector<double> orden = sale;
    std::sort(orden.rbegin(), orden.rend());
    if (n) tercera = orden[n - 1];
    for (int x = 0; x < n; x++) CHECK(sale[ve[x]] > 0 && sale[ve[x]] > tercera - 1e-6);  // de verdad, y de las mas faciles
    CHECK(n < 2 || (ve[0] != ve[1] && ve[1] != ve[2] && ve[0] != ve[2]));
  }
}

TEST(travel, huevos_raros) {
  int cual = 92;
  EggAsk q = { 0, PLACE_FIRST, WX_FOG, TM_NIGHT, 1, una, &cual };
  int16_t ve[3];
  CHECK_EQ(travelEggPick(q, 4000000007u), (int16_t)92);  // una sola: siempre esa
  CHECK_EQ(travelEggPreview(q, 1, ve), 1);
  cual = 25;  // solo por evolucion: ni aunque quien pregunta diga que si
  CHECK_EQ(travelEggPick(q, 123456), (int16_t)0);
  CHECK_EQ(travelEggPreview(q, 1, ve), 0);
  cual = 600;  // region sin abrir
  CHECK_EQ(travelEggPick(q, 99), (int16_t)0);
  q = { R_RARO, 5, WX_RAIN, TM_NOON, 4, deAgua, nullptr };  // de agua
  for (uint32_t n = 0; n < 500; n++) CHECK_EQ(typeOf(travelEggPick(q, n * 7919)), (uint8_t)TY_WATER);
  // los empates no enseñan siempre las tres primeras de la lista
  q = { R_COMUN, TRAVEL_HOME, WX_UNKNOWN, TM_NOON, 4, nullptr, nullptr };
  std::set<int> caras;
  for (uint32_t n = 0; n < 20; n++) {
    CHECK_EQ(travelEggPreview(q, n, ve), 3);
    caras.insert(ve, ve + 3);
  }
  CHECK(caras.size() > 15);
}

// ---------- G7: los sellos ----------
TEST(travel, un_sello_por_sitio) {
  Viaje v(5);
  CHECK(!v.sella());  // en casa, no
  v.sale();
  int sellos = 0, dias = 200;
  for (int d = 1; d <= dias; d++) {
    if (d % 3) {  // uno de cada tres dias se olvida
      bool tenia = travelBit(v.b.stamp, v.s.place);
      CHECK_EQ(v.sella(), !tenia);
      sellos += !tenia;
      CHECK(!v.sella());
      v.reinicia();
      CHECK(travelBit(v.b.stamp, v.s.place));
    }
    v.tick(LUNES + d * DIA);
  }
  int n = 0;
  for (int i = 0; i < (int)sizeof(v.b.stamp) * 8; i++) n += travelBit(v.b.stamp, i);
  CHECK_EQ(n, sellos);
  CHECK(n > 60);
  CHECK(sizeof(v.b.stamp) * 8 >= TRAVEL_MAX && sizeof(v.b.been) * 8 >= TRAVEL_MAX);
}

// ---------- G8: lo guardado y los dibujos que faltan ----------
TEST(travel, cada_dia_se_puede_volver_a_tocar) {
  Viaje v;
  v.sale();
  v.s.inked = 1;
  CHECK_EQ((int)v.tick(LUNES + 7200), (int)TV_NONE);  // el mismo dia
  CHECK_EQ((int)v.s.inked, 1);
  CHECK_EQ((int)v.tick(LUNES + DIA), (int)TV_PLACE);
  CHECK_EQ((int)v.s.inked, 0);
}

TEST(travel, lo_guardado_roto_empieza_en_casa) {
  Viaje v;
  v.sale();
  v.sella();
  uint8_t rs[64] = {}, rb[500] = {};
  memcpy(rs, &v.s, sizeof v.s);
  memcpy(rb, &v.b, sizeof v.b);
  TravelState s;
  TravelBook b;
  auto carga = [&](size_t ns, size_t nb) {
    memset((void *)&s, 0xEE, sizeof s);
    memset((void *)&b, 0xEE, sizeof b);
    travelLoad(s, b, ns ? rs : nullptr, ns, nb ? rb : nullptr, nb, travelPlaces());
  };
  auto enCasa = [&] { return s.ver == TRAVEL_VER && s.mode == TRIP_HOME && s.place == TRAVEL_HOME && !s.day && !s.last && !s.card && s.seen[0] == SCN_NONE && s.seen[1] == SCN_NONE; };
  for (size_t n = 0; n < sizeof v.s; n++) {
    carga(n, sizeof v.b);
    CHECK(enCasa() && travelBit(b.stamp, v.s.place));  // y los sellos, intactos
  }
  for (size_t n = 0; n < sizeof v.b; n += 37) {
    carga(sizeof v.s, n);
    CHECK(s.place == v.s.place && s.mode == TRIP_AWAY && b.ver == TRAVEL_VER && !travelBit(b.stamp, v.s.place) && travelBit(b.been, v.s.place));
  }
  rs[0] = 0;
  carga(sizeof v.s, sizeof v.b);
  CHECK(enCasa());
  rs[0] = 7;  // de un firmware mas nuevo, con mas campos detras: lo conocido vale
  rb[0] = 7;
  carga(sizeof rs, sizeof rb);
  CHECK(s.place == v.s.place && s.mode == TRIP_AWAY && s.ver == TRAVEL_VER && b.ver == TRAVEL_VER && travelBit(b.stamp, v.s.place));
  // basura: nunca sale de la tabla
  std::mt19937 g(9);
  for (int k = 0; k < 20000; k++) {
    for (size_t i = 0; i < sizeof v.s; i++) rs[i] = g();
    rs[0] = 1;
    if (k % 2) rs[1] = g() % 3, rs[3] = 0;
    carga(sizeof v.s, sizeof v.b);
    CHECK(s.mode <= TRIP_BACK && s.place >= TRAVEL_HOME && s.place < PLACES_N && (s.mode == TRIP_HOME || s.place >= 0));
    Viaje w;
    w.s = s;
    w.b = b;
    w.tick(LUNES);
    travelScene(w.s, w.e, PH_DAY);
    w.sella();
    CHECK(travelAt(w.s, w.e) < PLACES_N);
    bool mueve = false;  // y en dos mañanas ya anda bien
    for (int d = 1; d <= 2 && !mueve; d++) mueve = w.tick(LUNES + d * DIA) >= TV_PLACE;
    CHECK(mueve || w.s.mode == TRIP_HOME);
  }
}

TEST(travel, sin_dibujos_se_queda_en_casa) {
  for (int k = 0; k < 2; k++) {
    Viaje v;
    v.e.art = k ? arteRoto : nullptr;
    CHECK(!v.sale());
    CHECK_EQ(v.s.mode, (uint8_t)TRIP_HOME);
    // se estropean con el viaje empezado: en casa mientras falten, y sin perder nada
    v.e.art = arte;
    CHECK(v.sale());
    int16_t sitio = v.s.place;
    v.e.art = k ? arteRoto : nullptr;
    CHECK_EQ(travelAt(v.s, v.e), (int16_t)TRAVEL_HOME);
    CHECK(!v.sella());
    CHECK_EQ(travelScene(v.s, v.e, PH_DAY), (uint8_t)SCN_NONE);
    CHECK(v.tick(LUNES + DIA) != TV_PLACE);
    v.e.art = arte;
    CHECK_EQ(v.tick(LUNES + DIA + 50), (uint8_t)TV_PLACE);
    CHECK(v.s.place != sitio);
    // y se puede volver aunque falten
    v.aCasa(LUNES + DIA + 60);
    v.e.art = nullptr;
    CHECK_EQ(v.tick(LUNES + 2 * DIA), (uint8_t)TV_HOME);
  }
}

// ---------- la tabla de sitios, corta (no se pudo leer): la de aqui tiene 76, y lo guardado es del 300 ----------
static std::vector<uint8_t> bloque(const char *k) {
  Preferences p;
  p.begin("tamapoke", true);
  std::vector<uint8_t> v(p.getBytesLength(k));
  if (!v.empty()) p.getBytes(k, v.data(), v.size());
  return v;
}

struct Corta {  // de viaje, con sellos en el 7 y en el 300
  TravelState s;
  TravelBook b;
  std::vector<uint8_t> trip, uno, dos;
  Corta(uint8_t mode, int16_t place) {
    mockNvsReset();
    mockNvsCutAt(0);
    mockNvsFailOnce(nullptr);
    s.mode = mode, s.place = place, s.day = s.last = travelDayOf(LUNES), s.card = 1, s.inked = 1;
    trip.assign((uint8_t *)&s, (uint8_t *)&s + sizeof s);
    uno.assign(97, 0), dos.assign(319, 0);
    uno[0] = dos[0] = TRAVEL_VER;
    for (int g = 0; g < 3; g++) uno[1 + g * 32] = 1 << 7, dos[1 + g * 106 + (300 - 256) / 8] = 1 << (300 & 7);
    Preferences p;
    p.begin("tamapoke");
    p.putBytes("trip", trip.data(), trip.size());
    p.putBytes("tripbook", uno.data(), uno.size());
    p.putBytes("tripbook2", dos.data(), dos.size());
    mockNvsCutAt(0);
    tripFetch(s, b);
  }
  bool igual() const { return trip.size() == sizeof s && !memcmp(trip.data(), &s, sizeof s); }
  bool libros() const { return bloque("tripbook") == uno && bloque("tripbook2") == dos; }
  bool intacto() const { return !mockNvsWrites() && bloque("trip") == trip && libros(); }
  bool sellos() const { return travelBit(b.stamp, 7) && travelBit(b.stamp, 300); }
};

TEST(travel, sin_la_tabla_de_sitios_el_viaje_ni_cambia_ni_se_guarda) {
  Viaje v(9);  // su entorno: todas las regiones abiertas y con dibujos
  for (int16_t sitio : { (int16_t)PLACES_N, (int16_t)300, (int16_t)(TRAVEL_MAX - 1) })
    for (uint8_t mode : { TRIP_HOME, TRIP_AWAY, TRIP_BACK }) {
      Corta c(mode, sitio);
      CHECK(c.igual() && !travelKnown(c.s) && c.sellos());
      CHECK_EQ(travelAt(c.s, v.e), (int16_t)TRAVEL_HOME);  // en pantalla, como si faltara su mapa
      CHECK(!travelStamp(c.s, c.b, v.e));
      CHECK_EQ(travelScene(c.s, v.e, PH_DAY), (uint8_t)SCN_NONE);
      tripStore(c.s, c.b, true);
      CHECK(c.intacto());
      if (mode == TRIP_BACK) continue;
      for (int d = -2; d <= 9; d++) {  // pasan las mañanas, y tampoco
        v.e.local = LUNES + d * DIA + 60;
        CHECK_EQ(travelTick(c.s, c.b, v.e), (uint8_t)TV_NONE);
        tripStore(c.s, c.b, true);
      }
      CHECK(c.igual() && c.intacto() && c.sellos());
    }
  // lo que no cabe en el libro no vale nunca
  for (int sitio : { TRAVEL_MAX, 30000 }) {
    Corta c(TRIP_AWAY, sitio);
    CHECK(c.s.mode == TRIP_HOME && c.s.place == TRAVEL_HOME && c.sellos());
  }
}

// si la tabla no vuelve, se puede volver a casa (y se guarda) y salir otra vez; los sellos del otro lado siguen ahi
TEST(travel, sin_la_tabla_se_puede_volver_a_casa) {
  Viaje v(9);
  Corta c(TRIP_AWAY, 300);
  auto guardado = [&](uint8_t mode) {  // el estado si, con el mismo sitio; los libros, ni un byte
    CHECK(tripStore(c.s, c.b, true) && c.libros());
    tripFetch(c.s, c.b);
    CHECK(c.s.mode == mode && c.s.place == 300 && c.sellos());
  };
  CHECK(travelGoHome(c.s, LUNES + 3600));
  guardado(TRIP_BACK);
  v.e.local = LUNES + DIA;
  CHECK_EQ(travelTick(c.s, c.b, v.e), (uint8_t)TV_HOME);
  guardado(TRIP_HOME);
  CHECK(travelDepart(c.s, c.b, v.e) && travelKnown(c.s));
  tripStore(c.s, c.b, true);
  tripFetch(c.s, c.b);
  CHECK(c.s.mode == TRIP_AWAY && travelKnown(c.s) && c.sellos());
}

// como en "lo guardado roto", pero con el limite del arranque: un sitio fuera de la tabla no lee fuera
TEST(travel, basura_con_el_limite_del_arranque) {
  std::mt19937 g(9);
  int fuera = 0;
  for (int k = 0; k < 20000; k++) {
    Viaje w(9);
    uint8_t rs[sizeof(TravelState)];
    for (uint8_t &x : rs) x = g();
    rs[0] = 1, rs[1] %= 3, rs[3] %= 6;
    travelLoad(w.s, w.b, rs, sizeof rs, nullptr, 0, TRAVEL_MAX);
    CHECK(w.s.mode <= TRIP_BACK && w.s.place >= TRAVEL_HOME && w.s.place < TRAVEL_MAX && (w.s.mode == TRIP_HOME || w.s.place >= 0));
    fuera += !travelKnown(w.s);
    for (int d = 0; d <= 2; d++) w.tick(LUNES + d * DIA);
    travelScene(w.s, w.e, PH_DAY);
    w.sella();
    CHECK(travelAt(w.s, w.e) < PLACES_N);
    if (w.s.mode == TRIP_HOME) CHECK(w.sale() && travelKnown(w.s));
  }
  CHECK(fuera > 5000);
}

// otra vuelta con la tabla corta: de los que no estan en ella no se sabe si quedaban, y siguen como estaban
TEST(travel, otra_vuelta_no_toca_los_que_no_estan_en_la_tabla) {
  Viaje v(9);
  CHECK(v.sale());
  auto marca = [](uint8_t *bits, int i) { bits[i >> 3] |= 1 << (i & 7); };
  for (int i = 0; i < PLACES_N; i++) marca(v.b.been, i), marca(v.b.lap, i);
  for (int i : { PLACES_N, PLACES_N + 1, 255, 256, 300, TRAVEL_MAX - 1 }) marca(v.b.been, i), marca(v.b.lap, i), marca(v.b.stamp, i);
  const TravelBook b0 = v.b;
  const int de = v.s.place;
  CHECK_EQ(v.tick(LUNES + DIA), (uint8_t)TV_PLACE);
  CHECK(v.s.place != de);
  for (int i = 0; i < TRAVEL_MAX; i++)
    CHECK(travelBit(v.b.lap, i) == (i < PLACES_N ? i == de || i == v.s.place : travelBit(b0.lap, i)));
  CHECK(!memcmp(v.b.been, b0.been, sizeof b0.been) && !memcmp(v.b.stamp, b0.stamp, sizeof b0.stamp));
}
