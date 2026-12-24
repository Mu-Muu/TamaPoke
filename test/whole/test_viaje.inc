// Viajes, mapa y sellos, granja y album, y la tarjeta: con cortes, fallos y ficheros rotos
#include "../trip_card.h"
#include "../../cardwait.h"
#ifdef __APPLE__
#include <malloc/malloc.h>
#else
#include <malloc.h>
#define malloc_size malloc_usable_size
#endif

// ---------- ayudas ----------
static void guarda(Placa &p, const Raw &ruta, const Raw &b) { p.sd.files[ruta] = { b, "" }; }
static void conTarjeta(Placa &p, const Juego &j) {
  guarda(p, "/mons/trips.bin", j.trips);
  for (int z = 1; z <= TRIP_ZONES_MAX; z++)
    if (!j.paq[z].empty()) guarda(p, "/mons" + Juego::nombre(z), j.paq[z]);
}
static void unPaquete() {
  gVigila = [] {
    if (mockSdOpen() > 1) testFail("vigila", 0, "ficheros sin cerrar");
    if (mockSdMisuse()) testFail("vigila", 0, "la tarjeta se usa mal");
  };
}
// despierta y quita la tarjeta del dia nuevo, que tapa la principal
static void despeja() {
  wakeUI();
  if (eggsAsking()) { eggUi = EU_NONE; pet.giftSeen(); }
}
static void salta(int64_t s) { consola("TIME " + std::to_string(pet.lastSeenEpoch + s)); }
static int bits(const uint8_t *b) { int n = 0; for (int i = 0; i < TRAVEL_MAX; i++) n += travelBit(b, i); return n; }
static void abreViaje() { despeja(); pasa(700); despeja(); pasa(700); int x, y; CHECK(tripButton(x, y)); toca(x, y); pasa(700); }
static void sal() {  // boton de salir y "si"
  abreViaje();
  CHECK_EQ((int)tripAsk, (int)TA_GO);
  toca(168, 278);
  pasa(300);
}
static void cierraTarjeta() {
  despeja();
  pasaHasta(6000, [] { return tripAsk == TA_CARD; });
  if (tripAsk == TA_CARD) { pasa(700); toca(233, 233); }
  pasa(100);
}
static bool sella() {  // toca lo que distingue al sitio, por donde no lo tape nadie
  const uint8_t *m = placeMap->landmark;
  for (int intento = 0; intento < 8; intento++, pasa(1500), despeja())
    for (int y = 2 * m[1]; y <= 2 * m[3] + 1; y += 12)
      for (int x = 2 * m[0]; x <= 2 * m[2] + 1; x += 12) {
        int bx, by;
        if (!yardOn() || inPetZone(x, y) || (tripButton(bx, by) && hypotf(x - bx, y - by) <= BTN_HIT) || hypotf(x - 233, y - 233) > 225) continue;
        bool boton = false;
        for (int i = 0; i < 4; i++) boton |= hypotf(x - buttons[i].cx, y - buttons[i].cy) <= BTN_HIT;
        if (boton) continue;
        toastMsg = nullptr;
        toca(x, y);
        if (travelBit(tripBook.stamp, tripNow) && (tripStampAt || toastMsg)) return true;
      }
  return false;
}
static void anda(int16_t i) {  // de viaje en ese sitio (se prepara; lo demas, jugando)
  trip.mode = TRIP_AWAY;
  trip.place = i;
  trip.day = trip.last = travelDayOf(pet.lastSeenEpoch);
  trip.seen[0] = trip.seen[1] = SCN_NONE;
  trip.card = 0;
  tripBook.been[i >> 3] |= 1 << (i & 7);  // como al llegar: sin visita no hay sello que guardar
  tripLoad();
  tripPut(true);
  despeja();
}

// ---------- viaje de ida y vuelta ----------
TEST(viaje, salir_sellar_dia_nuevo_y_volver) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK_EQ((int)tripPlace(), (int)TRAVEL_HOME);
    sal();
    CHECK(tripAway());
    const int16_t uno = tripPlace();
    CHECK(uno >= 0);
    cierraTarjeta();
    CHECK_EQ((int)tripAsk, (int)TA_NONE);
    CHECK(sella());
    pasa(3000);
    CHECK_STREQ(toastMsg, T(S_STAMP_NEW));
    sella();
    pasa(100);
    CHECK_STREQ(toastMsg, T(S_STAMP_HAD));
    CHECK_EQ(bits(tripBook.stamp), 1);
    salta(86400);  // otra mañana: otro sitio y su tarjeta
    pasa(300);
    CHECK(tripAway() && tripPlace() != uno);
    cierraTarjeta();
    CHECK(sella());
    // a casa: se arrepiente una vez y vuelve a pedirlo
    abreViaje();
    CHECK_EQ((int)tripAsk, (int)TA_HOME);
    toca(310, 278);  // quedarse
    CHECK_EQ((int)trip.mode, (int)TRIP_AWAY);
    abreViaje();
    toca(156, 278);
    CHECK_EQ((int)trip.mode, (int)TRIP_BACK);
    pasa(200);
    abreViaje();
    CHECK_EQ((int)tripAsk, (int)TA_BACK);
    toca(310, 278);  // seguir
    CHECK_EQ((int)trip.mode, (int)TRIP_AWAY);
    abreViaje();
    toca(156, 278);
    CHECK_EQ((int)trip.mode, (int)TRIP_BACK);
    abreViaje();  // la pregunta se cierra sola
    pasa(13000);
    CHECK_EQ((int)tripAsk, (int)TA_NONE);
    salta(86400);
    pasa(4000);
    CHECK_EQ((int)trip.mode, (int)TRIP_HOME);
    CHECK_EQ((int)tripPlace(), (int)TRAVEL_HOME);
    CHECK_EQ(bits(tripBook.stamp), 2);
    CHECK(consola("TRIP").find("en casa") != std::string::npos);
  });
  p.enciende([] {
    pasa(1000);
    CHECK_EQ(bits(tripBook.stamp), 2);
    CHECK_EQ(bits(tripBook.been), 2);
    CHECK_EQ((int)trip.mode, (int)TRIP_HOME);
    // antes de las 7 es "hoy"
    salta((86400 + 5 * 3600 - pet.lastSeenEpoch % 86400) % 86400);
    sal();
    cierraTarjeta();
    abreViaje();
    pasa(200);
    CHECK_EQ((int)tripAsk, (int)TA_HOME);
    toca(156, 278);
    abreViaje();
    pasa(200);
    CHECK_EQ((int)tripAsk, (int)TA_BACK);
  });
}

TEST(viaje, muchos_dias_sin_perder_un_sello) {
  Placa p;
  p.enciende([] {
    conCompa();
    sal();
    int16_t antes = TRAVEL_HOME;
    std::set<int> sellados;
    for (int d = 0; d < 14; d++) {
      if (d) { salta(86400); pasa(100); }
      CHECK(tripAway());
      CHECK(tripPlace() != antes);
      antes = tripPlace();
      cierraTarjeta();
      if (d % 3) {
        CHECK(sella());
        sellados.insert(antes);
      }
      for (int i : sellados) CHECK(travelBit(tripBook.stamp, i));
      CHECK_EQ(bits(tripBook.stamp), (int)sellados.size());
      CHECK_EQ((int)mapbookTotalStamps(tripBook), (int)sellados.size());
      CHECK(travelBit(tripBook.been, antes));
    }
  });
}

// ---------- lo que se ve ----------
static int16_t sitio(const std::function<bool(const TravelPlace &)> &f) {
  for (int16_t i = 0; i < travelPlaces(); i++)
    if (tripHas(i) && f(*travelPlace(i))) return i;
  return 0;
}
static int pintados(int x0, int y0, int x1, int y1) {
  int n = 0;
  const uint16_t *fb = gfx->getFramebuffer();
  for (int y = y0; y < y1; y++)
    for (int x = x0; x < x1; x++) n += fb[y * LCD_WIDTH + x] != 0;
  return n;
}
TEST(viaje, cada_cosa_se_ve_hasta_el_final_y_una_vez) {
  Placa p;
  p.enciende([] {
    conCompa();
    const int16_t agua = sitio([](const TravelPlace &t) { return t.water == WA_LAKE || t.water == WA_SEA; });
    const int16_t seco = sitio([](const TravelPlace &t) { return !t.water; });
    const int16_t cueva = sitio([](const TravelPlace &t) { return t.ground == GR_CAVE; });
    for (uint8_t sc = 0; sc < SCN_COUNT; sc++) {
      anda(sc == SCN_FISH ? agua : sc == SCN_ECHO ? cueva : seco);
      pasa(200);
      const uint32_t dur = travelSceneSecs(sc) * 1000u;
      auto mira = [&](bool arriba) {  // de principio a fin: se ve, y lo que cae no pasa por la hora ni los botones
        int algo = 0;
        for (uint32_t ms = 0; ms < dur + 400; ms += 130) {
          gfx->fillScreen(0);
          drawSight(sc, ms);
          const int n = pintados(0, 0, 466, 466);
          if (ms >= dur) CHECK_EQ(n, 0);
          algo += n > 0;
          if (arriba) {
            CHECK_EQ(pintados(156, 0, 310, 70), 0);
            CHECK_EQ(pintados(0, 380, 466, 466), 0);
          }
        }
        CHECK(algo > 5);
      };
      mira(sc == SCN_SNOW || sc == SCN_PETALS || sc == SCN_LEAVES || sc == SCN_BIRDS || sc == SCN_FIREFLIES || sc == SCN_LANDMARK);
      if (sc == SCN_FISH) {
        anda(seco);  // sin agua: brilla lo del sitio
        pasa(100);
        mira(false);
        anda(agua);
        pasa(100);
      }
      if (sc == SCN_ECHO) {
        strcpy(pet.nick, "ABCDEFGHIJK");
        beh.x = 320;
        mira(false);
        pet.nick[0] = 0;
      }
      despeja();
      tripSight = sc;  // y en el juego: acaba y queda vista
      tripSightAt = millis();
      pasa(600);
      tripSightAt = millis() - dur + 300;
      const bool visto = pasaHasta(3000, [sc] { return trip.seen[0] == sc || trip.seen[1] == sc; });
      if (!visto) fprintf(stderr, "sc=%d sight=%d seen=%d,%d yard=%d guest=%d banner=%d place=%d\n", sc, tripSight, trip.seen[0], trip.seen[1], yardOn(), guestMainVisible(), bannerOn(), tripPlace());
      CHECK(visto);
    }
    anda(sitio([](const TravelPlace &t) { return t.climate == CLI_RAINY && t.water; }));  // llueve: aros en el agua
    gWxForce = WX_RAIN;
    gPhase = PH_NIGHT;
    pasa(2500);
    CHECK(tripSeasons() || !placeSnowy);
    gWxForce = -1;
  });
}

TEST(viaje, la_del_dia_sale_sola_y_no_se_repite) {
  Placa p;
  p.enciende([] {
    conCompa();
    sal();
    cierraTarjeta();
    CHECK(pasaHasta(5000, [] { return tripSeeing(); }));
    apunta(0) = tripSight;
    tripSightAt -= travelSceneSecs(tripSight) * 1000u - 500;
    pasa(1500);
    CHECK_EQ((uint32_t)trip.seen[0], apunta(0));
    pet.flushSave();
  });
  p.enciende([] {
    pasa(5000);
    CHECK_EQ((uint32_t)trip.seen[0], apunta(0));
    CHECK(!tripSeeing() || tripSight != trip.seen[0]);
  });
}

TEST(viaje, evolucion_y_despedida_en_el_mapa_de_alli) {
  Placa p;
  p.enciende([] {
    conCompa(4, 30);
    anda(sitio([](const TravelPlace &t) { return !t.water; }));
    pasa(1000);
    evolucionaYa();
    CHECK(tripView());
    pasa(300);
    const uint8_t *m = placeMap->landmark;
    for (int y = 2 * m[1]; y <= 2 * m[3] + 1; y += 12) toca(m[0] + m[2], y);  // mientras, ni sello
    CHECK(pet.evolving() && !trip.inked && !tripSeeing());
    sinSalirDeAlli("evolucion de viaje", [] { return pet.evolving(); });
    pasa(1000);
    CHECK(tripView() && pet.speciesId == 5);
    pet.startFarewell();
    sinSalirDeAlli("despedida de viaje", [] { return pet.ceremony != CER_NONE; });
    pasa(1000);
    CHECK(pet.vacant);
  });
}

TEST(viaje, el_sello_de_cada_clase_cae_y_se_queda) {
  Placa p;
  p.enciende([] {
    for (uint8_t k = 0; k < 3; k++) {
      int antes = -1, cambios = 0;
      for (uint32_t ms = 0; ms <= 2200; ms += 100) {
        gfx->fillScreen(0);
        drawStamp(233, 233, k, ms);
        const int n = pintados(0, 0, 466, 466);
        CHECK(n > 0);
        cambios += n != antes;
        antes = n;
      }
      CHECK(cambios > 4);
      gfx->fillScreen(0);
      drawStamp(233, 233, k, 60000);
      CHECK_EQ(pintados(0, 0, 466, 466), antes);  // puesto, igual para siempre
      CHECK_EQ(pintados(0, 0, 466, 180), 0);
    }
  });
}

// ---------- cortes de luz ----------
TEST(viaje, un_corte_no_pierde_sellos_ni_deja_el_viaje_a_medias) {
  Placa base;
  base.enciende([] {
    conCompa();
    sal();
    cierraTarjeta();
    CHECK(sella());
    pet.flushSave();
    apunta(1) = tripPlace();
  });
  for (int n = 1; n < 40; n += n < 5 ? 1 : 7) {
    Placa p = base;
    apunta(2) = 0;
    const Fin f = p.enciendeYMira([n] {
      pasa(300);
      mockNvsCutAt(n);
      salta(86400);
      pasa(100);
      cierraTarjeta();
      sella();
      apunta(2) = tripPlace() + 1;
      abreViaje();
      toca(156, 278);
      pasa(100);
    });
    p.enciende([] {
      pasa(300);
      CHECK(travelBit(tripBook.stamp, apunta(1)));
      CHECK(trip.mode != TRIP_HOME);
      CHECK(tripAway());
      CHECK(travelBit(tripBook.been, trip.place));
      if (trip.inked) CHECK(travelBit(tripBook.stamp, trip.place));
    });
    if (f == F_BIEN) break;
  }
}

// un corte justo entre el toque y el sello: al volver, puesto
TEST(viaje, el_sello_que_falto_se_pone_al_encender) {
  Placa base;
  base.enciende([] {
    conCompa();
    sal();
    cierraTarjeta();
    pet.flushSave();
  });
  for (int n = 1; n < 8; n++) {
    Placa p = base;
    const Fin fin = p.enciendeYMira([n] { pasa(300); mockNvsCutAt(n); sella(); });
    CHECK(fin == F_CORTE || (n > 1 && fin == F_BIEN));
    p.enciende([] {
      pasa(300);
      if (trip.inked) {
        CHECK(travelBit(tripBook.stamp, trip.place));
        apunta(3)++;
      }
    });
  }
  CHECK(apunta(3) > 0);
}

// sitios del 256 en adelante van en otro bloque
TEST(viaje, los_sitios_altos_se_guardan_y_sin_leer_no_se_pisan) {
  static const Juego j(300);
  Placa p;
  p.mapas = "";
  conTarjeta(p, j);
  p.enciende([] { unPaquete();
    conCompa();
    anda(280);
    pasa(300);
    CHECK_EQ((int)tripPlace(), 280);
    CHECK(sella());
    anda(5);
    pasa(300);
    CHECK(sella());
    pet.flushSave();
  });
  for (const char *clave : { "tripbook2", "tripbook", "trip" }) {
    Placa q = p;
    mockNvsFail(clave, 100000);  // sin poder leerlo, se juega y se guarda lo demas
    q.enciende([clave] { unPaquete();
      pasa(300);
      if (trip.mode != TRIP_HOME) { anda(7); pasa(200); anda(290); pasa(200); }
      mockNvsFail(nullptr, 0);
      pasa(31000);
      CHECK(travelBit(tripBook.stamp, 280));  // ya releido
    });
    mockNvsFail(nullptr, 0);
    q.enciende([] { unPaquete();
      pasa(300);
      CHECK(travelBit(tripBook.stamp, 280));
      CHECK(travelBit(tripBook.stamp, 5));
    });
  }
}

// no cabe: se intenta otra vez, sin parar el juego, hasta que quepa
TEST(viaje, si_no_cabe_se_guarda_mas_tarde) {
  Placa p;
  p.enciende([] {
    conCompa();
    sal();
    cierraTarjeta();
    mockNvsFull(true);
    CHECK(sella());
    for (int i = 0; i < 7; i++) { mockAdvanceMillis(i < 5 ? 30000 : 600000); pasa(60); }
    mockNvsFull(false);
    mockAdvanceMillis(600000);
    pasa(200);
  });
  p.enciende([] {
    pasa(300);
    CHECK_EQ(bits(tripBook.stamp), 1);
  });
}

// ---------- la tarjeta ----------
TEST(viaje, sin_tarjeta_o_con_otra_el_juego_sigue_y_no_pierde_nada) {
  static const Juego j(201);
  Placa p;
  p.mapas = "";
  conTarjeta(p, j);
  p.enciende([] { unPaquete();
    conCompa();
    sal();
    CHECK(tripAway());
    cierraTarjeta();
    CHECK(sella());
    anda(150);  // un sitio que solo sabe la tarjeta
    pasa(300);
    CHECK(sella());
    pet.flushSave();
    // se suelta: al ir al album falla la postal, avisa y se espera
    mockSdCard(false);
    anda(10);
    pasa(100);
    mockAdvanceMillis(31000);
    pasa(300);
    CHECK_EQ((int)gCard.st, (int)CARD_WAIT);
    mockSdCard(true);
    mockAdvanceMillis(301000);
    pasa(300);
    CHECK_EQ((int)gCard.st, (int)CARD_OK);
    CHECK_EQ((int)tripPlace(), 10);
    anda(150);
    pasa(200);
    pet.flushSave();
  });
  Placa sin = p;
  sin.enciende([] { unPaquete();  // al encender no esta: el viaje espera
    mockSdCard(false);
    CHECK(!sdBegin());
    tripBegin();
    pasa(2000);
    CHECK_EQ((int)gCard.st, (int)CARD_ABSENT);
    CHECK_EQ((int)trip.place, 150);
    salta(86400);
    pasa(2000);
    CHECK_EQ((int)trip.place, 150);
    CHECK_EQ((int)tripNotice(), (int)S_TRIP_RESTART);
    pet.flushSave();
  });
  sin.enciende([] { unPaquete();
    pasa(1000);
    CHECK(travelBit(tripBook.stamp, 150));
    CHECK(tripAway());
    mockSdCard(false);  // se saca, y ponen otra
    anda(20);
    pasa(100);
    mockSdCard(true, 0x9999);
    mockAdvanceMillis(31000);
    pasa(500);
    CHECK_EQ((int)gCard.st, (int)CARD_OTHER);
    CHECK_STREQ(toastMsg, T(S_TRIP_RESTART));
    CHECK(consola("TRIP").find("es otra") != std::string::npos);
    CHECK(travelBit(tripBook.stamp, 150));
  });
}

TEST(viaje, leer_a_medias_no_cuelga_ni_cambia_lo_guardado) {
  static const Juego j(201);
  Placa base;
  base.mapas = "";
  conTarjeta(base, j);
  base.enciende([] { unPaquete();
    conCompa();
    sal();
    cierraTarjeta();
    CHECK(sella());
    pet.flushSave();
  });
  Dado d(7);
  for (int v = 0; v < 6; v++) {
    Placa p = base;
    const uint32_t sem = d(1 << 30);
    p.enciende([sem] { unPaquete();
      Dado e(sem);
      for (int k = 0; k < 6; k++) {
        mockSdFaultAt(1 + e(40), SDF_FAIL, 1 + e(3));
        if (e(2)) salta(86400);
        else openMapbook(), mapbookZone(0), mapbookTap(233, 233), renderMapbook(), closeMapbook();
        pasa(200);
        mockSdFaultAt(0, SDF_FAIL);
        mockAdvanceMillis(301000);
        pasa(300);
      }
      pet.flushSave();
    });
    p.enciende([] { unPaquete();
      pasa(300);
      CHECK(bits(tripBook.stamp) >= 1);
      CHECK(tripAway());
    });
  }
}

// ficheros rotos: se quedan los de la placa (o lo que valga), y todo sigue
TEST(viaje, ficheros_de_viajes_rotos) {
  static const Juego j(76);
  Dado d(3);
  for (int v = 0; v < 14; v++) {
    Placa p;
    p.mapas = v % 2 ? "" : p.mapas;
    conTarjeta(p, j);
    Raw &t = p.sd.files["/mons/trips.bin"].bytes;
    for (int k = 0; k < 1 + v % 3; k++) {
      const size_t at = v < 7 ? 32 + d(4000) : d(t.size());
      t[at] ^= 1 << d(8);
    }
    t = tripsSign(t);
    Raw &q = p.sd.files["/mons/trip01.bin"].bytes;
    if (v % 3 == 0) q[d(16 + 36 * 8)] ^= 255;
    if (v % 4 == 1) q = packSign(q.substr(0, 16) + Raw(36, 'x') + q.substr(52));
    if (v % 5 == 2) q.resize(q.size() / 2);
    if (v == 9) t.resize(20);
    p.enciende([] { unPaquete();
      conCompa();
      pasa(1500);
      int x, y;
      if (tripButton(x, y)) sal();  // si no queda ningun sitio al que ir, no hay boton
      pasa(300);
      openMapbook();
      pasa(100);
      closeMapbook();
      CHECK(consola("TRIP").find("sitios") != std::string::npos);
      drawTripFiles();
      CHECK_EQ(bits(tripBook.been), tripAway() ? 1 : 0);
    });
  }
}

// la linea de ajustes dice cuantas zonas van al dia y que fichero falta
TEST(viaje, ajustes_dicen_que_paquete_falta) {
  static const Juego j(201);
  for (int caso = 0; caso < 4; caso++) {
    Placa p;
    conTarjeta(p, j);
    if (caso == 1) p.sd.files.erase("/mons/trip03.bin");
    if (caso == 2) p.sd.files["/mons/trip03.bin"].bytes = "TPMP" + w16(9) + Raw(40, 0);
    if (caso == 3) p.sd.files["/mons/trips.bin"].bytes = "TPTR" + w16(9) + Raw(60, 0);
    p.enciende([caso] { unPaquete();
      conCompa();
      const char *l = tripFilesLine(2000);
      if (caso == 3) { CHECK(l && strstr(l, "trips.bin")); return; }
      CHECK(l != nullptr);
      CHECK(!l || (strstr(l, "trip03.bin") != nullptr) == (caso > 0));
      const char *corta = tripFilesLine(10);
      CHECK(corta && strlen(corta) < 24);
      for (int lang : { 0, 1, 8 }) {
        consola("LANG " + std::to_string(lang));
        drawTripFiles();
      }
    });
  }
}

// ---------- el mapa de viajes ----------
TEST(viaje, el_album_de_postales_enseña_lo_visitado) {
  static const Juego j(201);
  for (int v = 0; v < 2; v++) {
    Placa p;
    if (v) p.mapas = "";
    conTarjeta(p, j);
    p.enciende([v] { unPaquete();
      conCompa();
      for (int d = 1; d <= 500; d++) pet.registerSpecies(d, false);  // varias regiones abiertas
      if (!v) { yardView = false; }
      else { anda(3); pasa(200); CHECK(sella()); pasa(3000); }
      for (int i = 0; i < 150; i += 7) travelBit(tripBook.been, i) || (tripBook.been[i >> 3] |= 1 << (i & 7));
      tripBook.stamp[0] |= 1;
      const uint32_t crc = placeCrc;
      desliza(380, 233, 60, 233);
      CHECK(hubOpen);
      toca(233, 76 + HUB_MAPBOOK * 53 + 20);
      CHECK(mapbookOpen);
      for (int k = 0; k < 8; k++) desliza(380, 233, 60, 233);  // hasta la primera o la ultima
      for (int k = 0; k < 8 && mapbookOpen; k++) {
        const int z = mbZone;
        pasa(200);
        toca(233, 233);
        pasa(500);
        const int visto = mapbookZoneCounts(z, tripBook).been;
        if (!mapbookZoneOpen(z, pet.unlockedRegions())) {
          CHECK_EQ((int)mbStage, (int)MB_MAP);
          CHECK_STREQ(toastMsg, T(S_MAP_LOCKED));
        } else if (!visto) {
          CHECK_EQ((int)mbStage, (int)MB_MAP);
        } else {
          CHECK_EQ((int)mbStage, (int)MB_CARD);
          CHECK_EQ(mbCardN, visto);
          for (int c = 0; c < visto + 1; c++) {
            desliza(380, 233, 60, 233);
            pasa(100);
          }
          CHECK_EQ(mbCard, visto - 1);
          desliza(60, 233, 380, 233);
          if (k % 2 && visto > 1) { pasa(600); toca(233, 40); CHECK_EQ((int)mbStage, (int)MB_MAP); }
          else for (int c = 1; c < visto; c++) desliza(60, 233, 380, 233);
          CHECK_EQ((int)mbStage, (int)MB_MAP);
        }
        desliza(60, 233, 380, 233);  // la zona de antes; desde la primera, fuera
        pasa(100);
      }
      for (int k = 0; k < 10; k++) desliza(60, 233, 380, 233);
      CHECK(!mapbookOpen);
      CHECK_EQ(placeCrc, crc);  // mirar postales no cambia el mapa de donde se esta
    });
  }
}

// ---------- la granja ----------
// cada individuo se reconoce por su gen de ataque
static PetRec otroMon(int dex, int gen) {
  PetRec r;
  pet.exportRec(r);
  r.speciesId = dex;
  r.geneAtk = gen;
  r.bornEpoch = pet.lastSeenEpoch - 1000 * gen;
  return r;
}
static uint32_t quienes() {
  uint32_t m = 0;
  PetRec r;
  for (int i = 0; i < farmCount(); i++)
    if (farmPeek(farmAt(i).speciesId, r)) m |= 1u << r.geneAtk;
  if (!pet.isEgg() && !pet.vacant) pet.exportRec(r), m |= 1u << r.geneAtk;
  return m;
}
static void granja(int dex) {
  conCompa(dex);
  pet.geneAtk = 1;
  salta(120);  // SPEC no guarda solo: el guardado de cada rato
  pasa(2000);
  despeja();
  for (int i = 0; i < 3; i++) {
    static const int D[3] = { 4, 7, 133 };
    CHECK(farmPut(pet, otroMon(D[i], 2 + i)));
  }
}
static void abreGranja() {
  despeja();
  pasa(700);
  if (farmOpen) closeFarm();
  if (!hubOpen) desliza(380, 233, 60, 233);
  toca(233, 96);
  CHECK(farmOpen);
  pasa(700);  // recien abierta, el toque no cuenta
}
static int16_t saca(int casilla) {  // la ficha de esa casilla y "cambiar"
  abreGranja();
  pasa(100);
  toca(74 + 106 * (casilla % 3) + 53, 70 + 106 * (casilla / 3) + 53);
  pasa(800);
  CHECK(farmDetail >= 0);
  const int16_t dex = farmDetail >= 0 ? farmAt(farmDetail).speciesId : 0;
  toca(233, 376);
  pasa(700);
  return dex;
}

TEST(viaje, granja_cambiar_recoger_y_favoritos_sin_que_falte_nadie) {
  Placa p;
  p.enciende([] {
    granja(25);
    const uint32_t todos = quienes();
    CHECK_EQ(__builtin_popcount(todos), 4);
    Dado d(11);
    for (int k = 0; k < 12; k++) {
      const int cas0 = d(farmCount());
      const int16_t pedido = saca(cas0);
      CHECK_EQ((int)pet.speciesId, (int)pedido);
      CHECK_EQ(quienes(), todos);
      if (testFailures().size()) return;
      if (k % 5 == 0) {  // corazon: ese pasa a la primera casilla
        abreGranja();
        const int cas = d(farmCount());
        toca(74 + 106 * (cas % 3) + 53, 70 + 106 * (cas / 3) + 53);
        pasa(800);
        const int16_t dex = farmAt(farmDetail).speciesId;
        const bool era = pet.isFav(dex);
        toca(FAV_X, FAV_Y);
        CHECK_EQ(pet.isFav(dex), !era);
        desliza(60, 233, 380, 233);
        pasa(100);
        if (!era) CHECK(pet.isFav(farmAt(farmGridAt(0)).speciesId));
        desliza(60, 233, 380, 233);
        CHECK(!farmOpen);
      }
    }
    // recoger (pulsacion larga): queda el hueco, y de el se saca a otro
    closeFarm();
    hubOpen = false;
    actionUntil = millis() + 8000;
    toca(168, 278);
    CHECK(pasaHasta(30000, [] { return !pet.ceremony; }));
    pasa(1000);
    CHECK_EQ(quienes(), todos);
    CHECK_EQ(farmCount(), 4);
    apunta(0) = todos;
    pet.flushSave();
  });
  p.enciende([] {
    pasa(1000);
    CHECK_EQ(quienes(), apunta(0));
    if (pet.vacant) {
      saca(1);
      CHECK(!pet.vacant);
      CHECK_EQ(quienes(), apunta(0));
      CHECK_EQ(farmCount(), 3);
    }
  });
}

// de la misma especie que el compañero, de otra, y sin compañero: la luz se va en cualquier momento
static void cortesAlCambiar(int caso, bool tarjeta) {
  Placa base;
  base.enciende([caso] {
    granja(caso == 0 ? 4 : 25);
    if (caso == 2) {  // hueco: el 1 ya en la granja
      collectCurrent();
      pasaHasta(30000, [] { return !pet.ceremony; });
    }
    pasa(500);
    apunta(0) = quienes();
    pet.flushSave();
  });
  for (int n = 1; n < 90; n += n < 10 || !tarjeta ? 1 : 4) {
    Placa p = base;
    const Fin f = p.enciendeYMira([n, tarjeta, caso] {
      pasa(60);
      int i = 0;  // la casilla del 4
      while (i < farmCount() && farmAt(i).speciesId != 4) i++;
      if (tarjeta) mockSdFaultAt(n, SDF_CUT_AFTER);
      else mockNvsCutAt(n);
      farmSwapIn(i);
      pasa(100);
    });
    p.enciende([] {
      pasa(100);
      CHECK_EQ(quienes() & apunta(0), apunta(0));
    });
    if (f == F_BIEN) break;
  }
}
TEST(viaje, corte_al_cambiar_por_otro_de_su_especie) {
  cortesAlCambiar(0, false);
  cortesAlCambiar(0, true);
}
TEST(viaje, corte_al_cambiar_o_al_sacar_del_hueco) {
  cortesAlCambiar(1, true);
  cortesAlCambiar(2, false);
}

// la tarjeta falla en cualquier operacion, sin cortar la luz: nadie se pierde
TEST(viaje, fallos_de_tarjeta_al_cambiar_no_pierden_a_nadie) {
  Placa base;
  base.enciende([] {
    granja(4);
    apunta(0) = quienes();
    pet.flushSave();
  });
  for (int modo : { (int)SDF_FAIL, (int)SDF_FAIL_DONE }) {
    for (int veces : { 1, 3, 12 }) {
      Placa p = base;
      p.enciende([modo, veces] {
        for (int n = 1; n < 60; n += veces == 1 ? 1 : 3) {
          int i = 0;
          while (i < farmCount() && farmAt(i).speciesId != (n % 2 ? 4 : 7)) i++;
          mockSdFaultAt(n, (MockSdFault)modo, veces);
          if (i < farmCount()) farmSwapIn(i);
          mockSdFaultAt(0, SDF_FAIL);
          CHECK(farmSettled(pet));
          CHECK_EQ(quienes() & apunta(0), apunta(0));
          if (testFailures().size()) break;
        }
      });
    }
  }
}

// la tarjeta llena o sin poder guardar al compañero: el de la granja sigue alli
TEST(viaje, si_no_se_guarda_el_cambio_la_ficha_sigue_en_la_granja) {
  Placa base;
  base.enciende([] {
    granja(25);
    collectCurrent();
    pasaHasta(30000, [] { return !pet.ceremony; });
    CHECK(pet.vacant);
    apunta(0) = quienes();
    pet.flushSave();
  });
  Placa p = base;
  p.enciende([] {
    pasa(500);
    mockNvsFail("+dexn", 1000);  // no se puede guardar quien es
    farmSwapIn(0);
    pasa(200);
  });
  p.enciende([] {
    pasa(1500);
    CHECK_EQ(quienes() & apunta(0), apunta(0));
  });
}

// al encender, una ficha que no se deja leer no se pisa; y la tarjeta que falla un momento no vacia la granja
TEST(viaje, una_ficha_que_no_se_lee_al_encender_no_se_pisa) {
  Placa base;
  base.enciende([] {
    granja(25);
    apunta(0) = quienes();
    pet.flushSave();
  });
  Placa p = base;
  p.enciende([] {
    mockSdBad("/farm/f0004.bin", 0, 4096);
    farmLoad(pet);
    CHECK_EQ(farmCount(), 2);
    mockSdPaste(mockSdCopy());  // vuelve a leerse
    consola("SPEC 4");  // otro de esa especie, a la granja
    pet.geneAtk = 9;
    collectCurrent();
    pasaHasta(30000, [] { return !pet.ceremony; });
    pasa(300);
    PetRec r;
    CHECK(farmPeek(4, r));
    CHECK_EQ((int)r.geneAtk, 2);
  });
  Placa mala = base;
  mala.enciende([] {  // la unica copia quedo a medio guardar y al encender no se deja leer
    std::string ficha;
    File f = SD_MMC.open("/farm/f0004.bin", FILE_READ);
    uint8_t b[64];
    for (size_t n; (n = f.read(b, sizeof(b))) > 0;) ficha.append((char *)b, n);
    f.close();
    SD_MMC.remove("/farm/f0004.bin");
    mockSdPut("/farm.tmp", ficha);
    mockSdBad("/farm.tmp", 0, 4096);
    farmLoad(pet);
    CHECK(SD_MMC.exists("/farm.tmp"));  // no se borra
    mockSdPaste(mockSdCopy());
    farmLoad(pet);
    PetRec r;
    CHECK(farmPeek(4, r));
    CHECK_EQ((int)r.geneAtk, 2);
  });
  Placa q = base;
  q.enciende([] {
    for (int n = 1; n < 30; n++)
      for (int veces : { 1, 2 }) {
        mockSdFaultAt(n, SDF_FAIL, veces);
        const bool ok = farmLoad(pet);
        mockSdFaultAt(0, SDF_FAIL);
        if (ok && veces == 1) CHECK(farmCount() >= 2);  // como mucho se salta la que no abre
        CHECK(farmLoad(pet));
        CHECK_EQ(farmCount(), 3);  // y en la tarjeta no se ha perdido
      }
  });
}

// fichas de versiones de antes: se leen, pasan a la de ahora y crecen desde ahora
TEST(viaje, fichas_viejas_se_ponen_al_dia_y_las_shiny_cuentan) {
  Placa p;
  p.enciende([] {
    conCompa();
    PetRec r = otroMon(7, 3);
    r.ver = 2;
    mockSdPut("/farm/f0007.bin", std::string((char *)&r, PET_REC_V2_SIZE));
    r = otroMon(133, 4);
    r.shiny = 1;
    mockSdPut("/farm/f0133.bin", std::string((char *)&r, sizeof(r)));
    mockSdPut("/farm/f0001.bin", "basura");
    pet.registerSpecies(4, false);
    salta(120);  // el guardado de cada rato
    pasa(2000);
  });
  p.enciende([] {
    pasa(500);
    CHECK_EQ(farmCount(), 2);
    CHECK(pet.isRegistered(7) && pet.isShinyRegistered(133));
    PetRec r;
    CHECK(farmPeek(7, r));
    CHECK_EQ((int)r.ver, (int)PET_REC_VER);
    CHECK(r.farmEpoch > 0 && r.geneAtk == 3);
    CHECK_EQ((int)mockSdBytes("/farm/f0007.bin").size(), (int)sizeof(PetRec));
  });
}

// ---------- la granja llena: paginas, frutas y avisos ----------
TEST(viaje, granja_paginas_frutas_y_sin_tarjeta) {
  Placa p;
  p.enciende([] {
    conCompa();
    for (int i = 0; i < 20; i++) {
      PetRec r = otroMon(1 + i * 3, i);
      r.shiny = i % 4 == 0;
      if (i == 3) strcpy(r.nick, "MOTE");
      CHECK(farmPut(pet, r));
    }
    abreGranja();
    pasa(200);
    for (int k = 0; k < 5; k++) desliza(380, 233, 60, 233);
    CHECK_EQ(farmPage, 2);
    pasa(100);
    toca(74 + 106 * 2 + 53, 70 + 106 * 2 + 53);  // casilla vacia: nada
    CHECK_EQ(farmDetail, -1);
    toca(74 + 53, 70 + 53);
    pasa(800);
    CHECK(farmDetail >= 0);
    // frutas: se gastan de la mochila solo si le sirven, con tope al dia
    for (int k = 0; k < 4; k++) pet.bag[ITEM_FRUIT_STA + k] = 9;
    const int16_t dex = farmAt(farmDetail).speciesId;
    PetRec antes, r;
    CHECK(farmPeek(dex, antes));
    int gastadas = 0;
    for (int k = 0; k < 14; k++) {
      pasa(100);
      const int b = pet.bag[ITEM_FRUIT_STA + 1 + k % 3];
      toca(233 - 96 + (1 + k % 3) * 64, FF_Y);
      gastadas += b - pet.bag[ITEM_FRUIT_STA + 1 + k % 3];
    }
    CHECK(gastadas >= 1 && gastadas <= FRUITS_PER_DAY);
    CHECK(farmPeek(dex, r));
    CHECK(r.trAtk + r.trDef + r.trSpe > antes.trAtk + antes.trDef + antes.trSpe);
    const int suma = r.trAtk + r.trDef + r.trSpe;
    CHECK(consola("FARMUNDO").find("=1") != std::string::npos);
    CHECK(farmPeek(dex, r));
    CHECK(r.trAtk + r.trDef + r.trSpe < suma);
    pet.bag[ITEM_FRUIT_STA] = 0;
    toca(233 - 96, FF_Y);
    CHECK_STREQ(toastMsg, T(S_NONE_LEFT));
    toca(233, 160);  // fuera: a la rejilla
    CHECK_EQ(farmDetail, -1);
    // sin tarjeta no se saca ni se guarda a nadie
    const int n = farmCount();
    const int16_t yo = pet.speciesId;
    sdReady = false;
    CHECK(!farmSwapIn(0));
    collectCurrent();
    CHECK(!pet.ceremony);
    CHECK_STREQ(toastMsg, T(S_NEED_SD));
    farmDirty = true;
    pasa(200);
    farewellToFarm();
    CHECK(!pet.ceremony && pet.speciesId == yo);
    sdReady = true;
    mockSdCard(false);
    CHECK(!farmSwapIn(0));
    mockSdCard(true);
    CHECK_EQ(farmCount(), n);
    CHECK_EQ((int)pet.speciesId, (int)yo);
    toca(233, 40);
    CHECK(!farmOpen);
  });
}

// otro de la misma especie ya vive alli: ni se le pisa ni se va el compañero
TEST(viaje, uno_por_especie) {
  Placa p;
  p.enciende([] {
    granja(4);
    collectCurrent();
    CHECK(!pet.ceremony);
    CHECK_STREQ(toastMsg, T(S_FARM_HAS_ONE));
    farewellToFarm();
    CHECK(!pet.ceremony);
    PetRec r;
    CHECK(farmPeek(4, r) && r.geneAtk == 2);
    consola("SPEC 9");
    farewellToFarm();
    CHECK(pet.ceremony);
    CHECK(farmPeek(9, r) && r.geneAtk == 1);
  });
}

// ---------- el album de recuerdos ----------
TEST(viaje, el_album_guarda_cada_recuerdo_y_aguanta_un_fichero_roto) {
  Placa p;
  p.enciende([] {
    conCompa();
    abreGranja();
    toca(233, 410);  // album vacio
    CHECK(albumOpen);
    pasa(200);
    toca(233, 40);
    CHECK(!albumOpen);
    MemRec r = {};
    r.ver = MEM_REC_VER;
    for (int i = 0; i < 11; i++) {
      r.speciesId = 1 + i;
      r.level = 10 + i;
      r.endType = CER_FAREWELL + i % 4;
      r.medals = i;
      r.bornEpoch = i ? 1700000000 + i : 0;
      memset(r.nick, i == 10 ? 'Z' : 0, sizeof(r.nick));  // el ultimo, sin el 0 final
      CHECK(memoirAdd(r));
    }
    // uno a medias (tarjeta llena): los de despues se leen enteros
    mockSdRoom(1);
    r.speciesId = 100;
    mockSdRoom(0x7fffffff);
    mockSdPut("/memoir.bin", mockSdBytes("/memoir.bin") + std::string(7, 'x'));
    r.speciesId = 25;
    r.level = 77;
    CHECK(memoirAdd(r));
    MemRec q;
    CHECK_EQ(memoirCount(), 13);
    CHECK(memoirGet(0, q));
    CHECK_EQ((int)q.speciesId, 25);
    CHECK_EQ((int)q.level, 77);
    CHECK(memoirGet(2, q));
    CHECK_EQ((int)q.speciesId, 11);
    CHECK(strlen(q.nick) < sizeof(q.nick));
    CHECK(!memoirGet(13, q));
    CHECK(!memoirGet(-1, q));
    toca(233, 410);
    for (int k = 0; k < 6; k++) { pasa(200); desliza(380, 233, 60, 233); }
    CHECK_EQ(albumPage, 3);
    for (int k = 0; k < 3; k++) desliza(60, 233, 380, 233);
    CHECK_EQ(albumPage, 0);
    desliza(60, 233, 380, 233);
    CHECK(!albumOpen && farmOpen);
  });
}

// ---------- ficheros de la tarjeta ----------
TEST(viaje, miniaturas_rotas_no_se_usan) {
  Placa p;
  p.enciende([] {
    auto pon = [](const Raw &b) { mockSdPut("/mons/thumbs.bin", b); return thumbs.load(); };
    CHECK(!pon("TPTH" + w16(0)));                                     // demasiado corto
    CHECK(!pon(padTo("TPTH" + w16(2), 3 * 1024 * 1024)));             // enorme
    CHECK(!pon(padTo("TPTH" + w16(60000), 64)));                      // la tabla no cabe
    CHECK(!pon(padTo("XXXX" + w16(1), 64)));
    Raw uno = "TPTH" + w16(1) + w32(10) + w8(2) + w8(2) + w8(1) + w16(0xFFFF) + w8(0) + w8(0) + w8(0) + w8(0xFF);
    CHECK(pon(uno));
    CHECK(thumbs.get(1) != nullptr);
    CHECK(!thumbs.get(0) && !thumbs.get(2));
    for (size_t n = 12; n < uno.size(); n++) {  // cortado en cualquier sitio: esa no sale
      if (pon(uno.substr(0, n))) CHECK(!thumbs.get(1));
    }
  });
}

TEST(viaje, un_sprite_con_tiempos_a_cero_se_mueve) {
  Placa p;
  p.enciende([] {
    Raw act = w8(PMD_IDLE) + w8(2) + w8(2) + w8(3) + w16(0) + w16(0) + w16(0) + Raw(4, 0) + Raw(4, 1) + Raw(4, 0);
    mockSdPut("/mons/p900.bin", "TPK2" + w8(1) + w16(2) + w16(0xF800) + w16(0x07E0) + act);
    PmdMon m;
    CHECK(m.load(900));
    std::set<uint16_t> vistos;
    for (uint32_t t = 0; t < 700; t += 40) {
      gfx->fillScreen(0);
      drawPmdActM(m, PMD_IDLE, 233, 300, t, true, false, 6);
      for (int y = 280; y < 300; y++) {
        const uint16_t c = gfx->getFramebuffer()[y * LCD_WIDTH + 233];
        if (c) vistos.insert(c);
      }
    }
    CHECK_EQ((int)vistos.size(), 2);
    m.unload();
    // sprites rotos o cortados: no se cargan
    const Raw bueno = mockSdBytes("/mons/p900.bin");
    for (size_t n = 0; n < bueno.size(); n += 3) {
      mockSdPut("/mons/p900.bin", bueno.substr(0, n));
      if (m.load(900)) CHECK(!m.has(PMD_IDLE));
      m.unload();
    }
    Raw v1 = "TPK1" + w16(2) + w16(2) + w16(2) + w16(100) + w16(1) + w16(0xF800) + Raw(8, 0);
    mockSdPut("/mons/901.bin", v1);
    SdMon s;
    CHECK(s.load(901, true) && s.scale >= 2 && s.scale <= 5);
    for (size_t n = 0; n < v1.size(); n++) {
      mockSdPut("/mons/901.bin", v1.substr(0, n));
      CHECK(!s.load(901));
    }
    s.unload();
  });
}

// el fondo: tras una lectura que falla, el bufer sigue siendo tan grande como lo que pinta
TEST(viaje, el_fondo_nunca_pinta_fuera_de_lo_reservado) {
  Placa p;
  p.enciende([] {
    auto pon = [](int r, int w, int h) {
      mockSdPut("/mons/bg" + std::to_string(r + 1) + ".bin", "TPBG" + w16(w) + w16(h) + Raw((size_t)w * h * 2, 7));
    };
    pon(0, 466, 200);
    pon(1, 40, 20);
    pon(2, 0, 0);
    pon(3, 500, 10);
    mockSdPut("/mons/bg5.bin", "TPBG" + w16(40) + w16(40) + Raw(10, 0));
    auto cabe = [] { CHECK(!bg.w || (bg.px && malloc_size(bg.px) >= (size_t)bg.w * bg.h * 2)); };
    CHECK(bg.load(0, BG_DAY));
    mockSdBad("/mons/bg2.bin", 8, 4096);
    CHECK(!bg.load(1, BG_DAY));
    mockSdPaste(mockSdCopy());  // vuelve a leerse
    CHECK(bg.load(0, BG_NIGHT));
    cabe();
    CHECK_EQ((int)bg.w, 466);
    CHECK(!bg.load(2, BG_DAY) && !bg.load(3, BG_DAY) && !bg.load(4, BG_DAY) && !bg.load(20, BG_DAY) && !bg.load(-1, BG_DAY));
    CHECK(bg.load(1, BG_TWILIGHT));
    cabe();
    CHECK_EQ((int)bg.w, 40);
  });
}

// ---------- ficheros por el cable ----------
static Raw orden(const Raw &linea, const Raw &datos = "") { return consola(linea + (datos.empty() ? "" : "\n" + datos)); }
static Raw put(const Raw &ruta, const Raw &b, uint32_t crc) {
  char h[12];
  snprintf(h, sizeof(h), ":%08x", crc);
  return orden("PUT " + ruta + " " + std::to_string(b.size()) + h, b);
}
TEST(viaje, por_el_cable_o_entra_entero_o_no_entra) {
  static const Juego j(76);
  Placa p;
  conTarjeta(p, j);
  p.enciende([] { unPaquete();
    conCompa();
    Dado d(5);
    const char *rutas[] = { "/mons/a.bin", "mons/b.bin", "/voice/1f/0.wav", "/mons/A.bin", "/mons/a.bin.", "/otro/a", "/mons/../x",
                            "/mons/x.tmp", "/mons/x.new", "/mons/" };
    std::map<Raw, Raw> hay;
    for (int k = 0; k < 120; k++) {
      const int r = d(10);
      Raw ruta = rutas[r], b(1 + d(5000), 'a' + k % 26);
      const Raw full = ruta[0] == '/' ? ruta : "/" + ruta;
      const bool malo = !d(4);
      const Raw s = put(ruta, b, crcRaw(b) ^ malo);
      const bool vale = r < 3 && !malo;
      CHECK_EQ(s.find("DONE") != Raw::npos, vale);
      CHECK_EQ(s.find("ERR") != Raw::npos, !vale);
      if (vale) hay[full] = b;
      for (auto &e : hay) CHECK(mockSdBytes(e.first) == e.second);
      CHECK(!mockSdHas("/mons/_put.tmp"));
      if (testFailures().size()) return;
    }
    for (auto &e : hay) {
      char t[40];
      snprintf(t, sizeof(t), "%08x %u", crcRaw(e.second), (unsigned)e.second.size());
      CHECK(orden("SDCRC " + e.first).find(t) != Raw::npos);
    }
    CHECK(orden("SDCRC /mons/nada").find("ERR") != Raw::npos);
    CHECK(orden("LS").find("a.bin ") != Raw::npos);
    CHECK(orden("LS /voice/1f").find("0.wav ") != Raw::npos);
    CHECK(orden("LS /voice/..").find("DONE") == Raw::npos);
    CHECK(orden("SDINFO").find("total=") != Raw::npos);
    // ordenes mal puestas: nada cambia
    for (const char *mala : { "PUT /mons/a.bin 5:12", "PUT /mons/a.bin 0", "PUT /mons/a.bin 99999999", "PUT /mons/trips.bin 5" })
      CHECK(orden(mala, "hola!").find("ERR") != Raw::npos);
    CHECK(orden("PUT /mons/a.bin 50", "corto").find("! timeout") != Raw::npos);
    CHECK(mockSdBytes("/mons/a.bin") == hay["/mons/a.bin"]);
    mockSdRoom(1);
    CHECK(put("/mons/a.bin", Raw(3000, 'z'), crcRaw(Raw(3000, 'z'))).find("ERR") != Raw::npos);
    mockSdRoom(0x7fffffff);
    CHECK(mockSdBytes("/mons/a.bin") == hay["/mons/a.bin"]);
    // los de viajes se miran por dentro, y al llegar se releen
    const Raw t = mockSdBytes("/mons/trips.bin");
    CHECK(put("/mons/trips.bin", Raw(200, 'q'), crcRaw(Raw(200, 'q'))).find("! invalid") != Raw::npos);
    CHECK(put("/mons/trip01.bin", Raw(200, 'q'), crcRaw(Raw(200, 'q'))).find("! invalid") != Raw::npos);
    CHECK(mockSdBytes("/mons/trips.bin") == t);
    const Juego n(201);
    CHECK(put("/mons/trips.bin", n.trips, crcRaw(n.trips)).find("DONE") != Raw::npos);
    CHECK_EQ(travelPlaces(), 201);
    CHECK(put("/mons/trip01.bin", n.paq[1], crcRaw(n.paq[1])).find("DONE") != Raw::npos);
    sdReady = false;
    CHECK(orden("PUT /mons/a.bin 5", "hola!").find("! nocard") != Raw::npos);
    CHECK(orden("LS").find("DONE") != Raw::npos);
    CHECK(orden("SDBENCH").find("no hay tarjeta") != Raw::npos);
  });
}

// la luz se va (o la tarjeta falla) en cualquier paso de un PUT: queda el viejo o el nuevo, y repetirlo lo arregla
TEST(viaje, corte_o_fallo_a_mitad_de_un_envio) {
  static const Juego j(76), n(201);
  for (int modo : { (int)SDF_CUT_AFTER, (int)SDF_CUT_SHARED, (int)SDF_FAIL }) {
    for (int k = 1; k < 45; k += k < 10 ? 1 : 6) {
      Placa p;
      const Fin fin = p.enciendeYMira([modo, k] { unPaquete();
        mockSdPut("/mons/trips.bin", j.trips);
        mockSdFaultAt(k, (MockSdFault)modo);
        put("/mons/trips.bin", n.trips, crcRaw(n.trips));
        mockSdFaultAt(0, SDF_FAIL);
      });
      CHECK(fin == F_BIEN || (fin == F_CORTE && modo != SDF_FAIL));
      p.enciende([] { unPaquete();
        pasa(100);
        const int s = travelPlaces();
        CHECK(s == 201 || s == 76);
        File f = sdOpenTrip("/mons/trips.bin");
        CHECK(f && (f.size() == j.trips.size() || f.size() == n.trips.size()));
        f.close();
        CHECK(put("/mons/trips.bin", n.trips, crcRaw(n.trips)).find("DONE") != Raw::npos);
        CHECK(mockSdBytes("/mons/trips.bin") == n.trips);
        CHECK_EQ(travelPlaces(), 201);
      });
      if (testFailures().size()) return;
    }
  }
}

TEST(viaje, medir_la_tarjeta_solo_lee) {
  Placa p;
  p.enciende([] {
    conCompa();
    CHECK(consola("SDBENCH 2").find("no esta") != Raw::npos);
    mockSdHost("/mons/places.bin", MAPS_FILE);
    const size_t n = mockSdCount();
    const Raw s = consola("SDBENCH 2");
    CHECK(s.find("open n=2") != Raw::npos);
    CHECK(s.find("map=ERR") == Raw::npos);
    CHECK_EQ(mockSdCount(), n);
    sal();
    CHECK(consola("SDBENCH 1").find("sin map") != Raw::npos);
    CHECK(tripAway());
    mockSdPut("/mons/places.bin", "corto");
    CHECK(consola("SDBENCH 1").find("48 KB") != Raw::npos);
  });
}

TEST(viaje, la_pokedex_llega_a_todos_en_cada_pagina) {
  Placa p;
  p.enciende([] {
    conCompa(4);
    const auto der = [] { desliza(120, 230, 350, 230); pasa(60); };
    const auto arriba = [] { desliza(233, 360, 233, 120); pasa(60); };
    der();
    CHECK(galleryOpen);
    der();  // la region 2, aun cerrada: no se entra
    toca(233, 233);
    pasa(300);
    CHECK(!galleryGrid);
    desliza(350, 230, 120, 230);
    pasa(120);
    galleryShowAll = true;
    int vistos = 0, sigue = 1;
    for (int r = 0; r < REGION_COUNT; r++) {
      CHECK_EQ((int)galleryRegion, r);
      toca(233, 233);
      pasa(300);
      CHECK(galleryGrid);
      for (int pag = 0;; pag++) {
        CHECK_EQ((int)galleryPage, pag);
        const int n = std::min(16, REGIONS[r].last - REGIONS[r].first + 1 - pag * 16);
        // la ficha se redibuja sin parar: solo en la primera pagina y en la ultima de cada region
        for (int i : { 0, n - 1 }) {
          if (pag && REGIONS[r].first + pag * 16 + n <= REGIONS[r].last) break;
          toca(73 + 80 * (i % 4) + 40, 84 + 80 * (i / 4) + 40);
          pasa(120);
          CHECK_EQ((int)galleryDetail, REGIONS[r].first + pag * 16 + i);
          toca(233, 233);
          pasa(120);
          CHECK_EQ((int)galleryDetail, 0);
        }
        sigue = REGIONS[r].first + pag * 16 + n;
        vistos += n;
        arriba();
        if (galleryPage == pag) break;
      }
      CHECK_EQ(sigue, REGIONS[r].last + 1);  // no se queda ninguno sin pagina
      toca(233, 30);  // cabecera: la portada
      pasa(300);
      der();
    }
    CHECK_EQ(vistos, (int)PET_DEX_MAX);
    for (int r = 0; r < REGION_COUNT; r++) {  // y de vuelta a casa
      desliza(350, 230, 120, 230);
      pasa(120);
    }
    CHECK(!galleryOpen);
  });
}
