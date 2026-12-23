// Recibir ficheros por USB (sdmon.cpp: PUT, SDCRC): pase lo que pase queda entero el de antes o el nuevo
#include "framework.h"
#include "trip_fixture.h"
#include "shim/Preferences.h"  // MockCut
#include "../sdmon.h"
#include <SD_MMC.h>
#if defined(__linux__) && defined(__SANITIZE_ADDRESS__)
#include <sanitizer/lsan_interface.h>
#else
static void __lsan_disable() {}
static void __lsan_enable() {}
#endif

bool placesBegin() { return false; }  // solo existe en la placa (la usa SDBENCH)

#define TMP "/mons/_put.tmp"
static const Raw OLD_PACK = makeTripPack(2, 1500, 1), NEW_PACK = makeTripPack(3, 1500, 2);

static Raw hex(uint32_t v) {
  char s[9];
  snprintf(s, sizeof(s), "%08x", v);
  return s;
}
static void begin() {
  mockSdReset();
  mockPsFailAt(0);
  mockSerialInput("");
  Serial.setTimeout(1000);
  sdReady = true;
  sdDirty = false;
  sdTripsIn = nullptr;  // lo de releer, en test_tripwait.cpp
}
// manda la linea y los datos; devuelve todo lo que contesta la placa
static Raw send(const Raw &line, const Raw &data = "") {
  mockSerialInput(data);
  mockSerialCapture(true);
  bool mine = sdSerialCommand(line);
  Raw out = mockSerialOutput();
  mockSerialCapture(false);
  CHECK(mine);
  CHECK_EQ(mockSdMisuse(), 0);
  CHECK_EQ(mockSdOpen(), 0);
  return out;
}
static Raw put(const Raw &path, const Raw &data) { return send("PUT " + path + " " + std::to_string(data.size()) + ":" + hex(crcRaw(data)), data); }
static Raw putOld(const Raw &path, const Raw &data) { return send("PUT " + path + " " + std::to_string(data.size()), data); }  // como el send_sd.py de antes
static Raw blocks(size_t bytes) {
  Raw s = "OK\n";
  for (size_t i = 0; i < bytes; i += 2048) s += "#\n";
  return s;
}
static Raw good(const Raw &data) { return blocks(data.size()) + "! crc " + hex(crcRaw(data)) + "\nDONE\n"; }
static bool endsWith(const Raw &s, const Raw &e) { return s.size() >= e.size() && s.substr(s.size() - e.size()) == e; }
static Raw readTrip(const Raw &path) {  // como lo leera el juego
  File f = sdOpenTrip(path.c_str());
  if (!f) return "(no esta)";
  Raw b(f.size(), 0);
  b.resize(f.read((uint8_t *)&b[0], b.size()));
  f.close();
  return b;
}

// ---------- las ordenes ----------
TEST(sdmon, put_con_crc_y_sin_el) {
  begin();
  Raw data(5000, 'a');
  CHECK_EQ(put("mons/p001.bin", data), good(data));
  CHECK(mockSdBytes("/mons/p001.bin") == data);
  CHECK(sdDirty);
  data = Raw(4096, 'b');
  CHECK_EQ(putOld("/mons/p001.bin", data), blocks(4096) + "! crc " + hex(crcRaw(data)) + "\nDONE\n");  // con barra o sin ella
  CHECK(mockSdBytes("/mons/p001.bin") == data);
  CHECK_EQ(putOld("voice/1a2b3c4d/00.wav", "RIFF"), good("RIFF"));  // las carpetas se crean solas
  CHECK(mockSdBytes("/voice/1a2b3c4d/00.wav") == "RIFF");
  CHECK_EQ(put("mons/trip03.bin", NEW_PACK), good(NEW_PACK));
  CHECK(mockSdBytes("/mons/trip03.bin") == NEW_PACK);
  Raw trips = makeTrips();
  CHECK_EQ(put("mons/trips.bin", trips), good(trips));
  CHECK(mockSdBytes("/mons/trips.bin") == trips);
  CHECK_EQ(mockSdCount(), (size_t)4);  // ni temporales ni .new
  CHECK_EQ(mockSerialTimeout(), 1000u);
}

TEST(sdmon, el_crc_de_la_orden_mal_escrito) {
  begin();
  mockSdPut("/mons/p001.bin", "viejo");
  for (const char *c : { ":", ":1a2b3c4", ":1a2b3c4d5", ":1a2b3c4g", ":0x1a2b3c", ":+1a2b3c4", ":1a2b:c4d" }) {
    CHECK_EQ(send(Raw("PUT mons/p001.bin 4") + c, "hola"), Raw("! crcfmt\nERR\n"));
    CHECK_EQ(mockSerialPending(), (size_t)4);  // ni empieza a recibir
  }
  CHECK_EQ(mockSdOps(), 0);
  CHECK(mockSdBytes("/mons/p001.bin") == "viejo");
}

TEST(sdmon, sin_tarjeta) {
  begin();
  sdReady = false;
  CHECK_EQ(put("mons/p001.bin", "hola"), Raw("! nocard\nERR\n"));
  CHECK_EQ(send("SDCRC mons/p001.bin"), Raw("ERR\n"));
  CHECK_EQ(mockSdOps(), 0);
}

TEST(sdmon, el_tamano) {
  begin();
  for (const char *n : { "0", "", "x", "-5", "8388609", "8388609:12345678", "4294967297" })
    CHECK_EQ(send(Raw("PUT mons/p001.bin ") + n), Raw("! size\nERR\n"));
  CHECK_EQ(send("PUT mons/p001.bin"), Raw("! size\nERR\n"));
  CHECK_EQ(mockSdOps(), 0);
  Raw data(8388608, 'z');  // justo el tope
  CHECK(put("mons/grande.bin", data) == good(data));
  CHECK(mockSdBytes("/mons/grande.bin") == data);
}

TEST(sdmon, las_rutas) {
  begin();
  for (const char *p : { "TamaPoke.ino", "farm/x.bin", "mons", "monsx/a.bin", "mons/", "voice/", "voice/a/", "mons/../farm.bin", "voice/../mons/trips.bin",
                         "mons/a..b", "mons/_put.tmp", "mons/a.tmp", "mons/trips.bin.new", "voice/a/00.wav.new", "voice/a/x.tmp",
                         "mons/TRIPS.BIN", "mons/Trip01.bin", "MONS/trips.bin", "mons/trips.bin.", "mons/trips.bin ", "mons/sub/a.bin",
                         "mons//trips.bin", "/mons/./trips.bin", "mons/tri ps.bin", "mons/trips~1.bin", "mons/ni\xC3\xB1o.bin" }) {
    CHECK_EQ(put(p, "hola"), Raw("! path\nERR\n"));
    CHECK_EQ(send(Raw("SDCRC ") + p), Raw("ERR\n"));
  }
  CHECK_EQ(put(Raw("mons/trips.bin\0x", 16), "hola"), Raw("! path\nERR\n"));
  CHECK_EQ(mockSdOps(), 0);
  CHECK_EQ(mockSdCount(), (size_t)0);
  for (const char *p : { "mons/p001.bin", "mons/ms006.bin", "mons/bg1.bin", "mons/thumbs.bin", "mons/places.bin", "mons/a-b_c.1", "voice/AB cd/00.wav" })
    CHECK_EQ(put(p, "hola"), good("hola"));
}

TEST(sdmon, los_de_los_viajes_sin_crc_no_entran) {
  begin();
  mockSdPut("/mons/trips.bin", "viejo");
  for (const char *p : { "mons/trips.bin", "/mons/trip01.bin", "mons/trip10.bin" })
    CHECK_EQ(putOld(p, NEW_PACK), Raw("! needcrc\nERR\n"));
  CHECK(mockSdBytes("/mons/trips.bin") == "viejo");
  CHECK_EQ(mockSdOps(), 0);
  CHECK_EQ(putOld("mons/trip11.bin", "hola"), good("hola"));  // no es de los viajes
}

TEST(sdmon, el_temporal_que_quedara_se_borra) {
  begin();
  mockSdPut(TMP, Raw(9000, 'x'));
  CHECK_EQ(put("mons/p001.bin", "corto"), good("corto"));
  CHECK(mockSdBytes("/mons/p001.bin") == "corto");
  CHECK(!mockSdHas(TMP));
}

TEST(sdmon, no_se_puede_crear_el_temporal) {
  begin();
  mockSdPut("/mons/p001.bin", "viejo");
  mockSdFaultAt(2, SDF_FAIL);  // mirar si hay temporal, y abrirlo
  CHECK_EQ(put("mons/p001.bin", "hola"), Raw("! open\nERR\n"));
  CHECK_EQ(mockSerialPending(), (size_t)4);
  CHECK(mockSdBytes("/mons/p001.bin") == "viejo");
}

TEST(sdmon, si_dejan_de_llegar_datos) {
  begin();
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  Raw line = "PUT mons/trip01.bin " + std::to_string(NEW_PACK.size()) + ":" + hex(crcRaw(NEW_PACK));
  uint32_t t = millis();
  CHECK_EQ(send(line), Raw("OK\n! timeout\nERR\n"));
  CHECK_EQ(millis() - t, 5000u);
  CHECK_EQ(send(line, NEW_PACK.substr(0, 2048)), Raw("OK\n#\n! timeout\nERR\n"));
  CHECK_EQ(send(line, NEW_PACK.substr(0, 3000)), Raw("OK\n#\n#\n! timeout\nERR\n"));
  CHECK_EQ(mockSerialTimeout(), 1000u);
  CHECK(mockSdBytes("/mons/trip01.bin") == OLD_PACK);
  CHECK_EQ(mockSdCount(), (size_t)1);
  CHECK(!sdDirty);
}

TEST(sdmon, la_tarjeta_llena) {
  begin();
  mockSdPut("/mons/p001.bin", Raw(3000, 'v'));
  mockSdRoom(3000 + 5000);
  CHECK_EQ(putOld("mons/p001.bin", Raw(6000, 'n')), Raw("OK\n#\n#\n! write\nERR\n"));
  CHECK(mockSdBytes("/mons/p001.bin") == Raw(3000, 'v'));
  CHECK_EQ(mockSdCount(), (size_t)1);
}

TEST(sdmon, lo_que_quedo_en_la_tarjeta_se_vuelve_a_leer) {
  begin();
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  mockSdPut("/mons/p001.bin", "viejo");
  Raw size = std::to_string(NEW_PACK.size());
  // el crc de la orden no es el de lo que llega
  CHECK_EQ(send("PUT mons/trip01.bin " + size + ":00000000", NEW_PACK), blocks(NEW_PACK.size()) + "! verify " + hex(crcRaw(NEW_PACK)) + "\nERR\n");
  Raw wrong = NEW_PACK;
  wrong[3000] ^= 1;
  CHECK_EQ(send("PUT mons/trip01.bin " + size + ":" + hex(crcRaw(NEW_PACK)), wrong), blocks(wrong.size()) + "! verify " + hex(crcRaw(wrong)) + "\nERR\n");
  // al cerrar se pierde el final sin que nadie avise: tambien sin crc se nota, por el tamaño
  Raw data(5000, 'n');
  mockSdFaultAt(1 + 1 + 3 + 1, SDF_FAIL);
  CHECK_EQ(putOld("mons/p001.bin", data), blocks(5000) + "! verify " + hex(crcRaw(data.substr(0, 904))) + "\nERR\n");
  // y una lectura que falla
  mockSdFaultAt(1 + 1 + 3 + 1 + 1 + 2, SDF_FAIL);
  CHECK_EQ(putOld("mons/p001.bin", data), blocks(5000) + "! verify " + hex(crcRaw(data.substr(0, 2048))) + "\nERR\n");
  CHECK(mockSdBytes("/mons/trip01.bin") == OLD_PACK && mockSdBytes("/mons/p001.bin") == "viejo");
  CHECK_EQ(mockSdCount(), (size_t)2);
  Raw up = hex(crcRaw(data));
  for (char &c : up) c = toupper(c);  // las cifras hex, como sea
  CHECK_EQ(send("PUT mons/p001.bin 5000:" + up, data), good(data));
}

TEST(sdmon, los_de_los_viajes_tienen_que_valer) {
  begin();
  const Raw trips = makeTrips();
  mockSdPut("/mons/trips.bin", trips);
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  Raw v2 = trips;
  v2[4] = 2;
  Raw fp = trips;
  TripsAt at;
  makeTrips(TripsSpec(), &at);
  fp[at.plac + 4 + 7 * 44 + 1] = 'z';  // otro id en el sitio 7
  auto refused = [&](const Raw &path, const Raw &b) { return put(path, b) == blocks(b.size()) + "! invalid\nERR\n"; };
  CHECK(refused("mons/trips.bin", tripsSign(v2)));
  CHECK(refused("mons/trips.bin", tripsSign(fp)));
  CHECK(refused("mons/trips.bin", trips.substr(0, 3000)));
  CHECK(refused("mons/trips.bin", NEW_PACK));  // el uno por el otro
  CHECK(refused("mons/trip01.bin", trips));
  CHECK(refused("mons/trip01.bin", makeTripPack(0, 0)));  // sin ningun mapa
  CHECK(refused("mons/trip01.bin", "hola"));
  CHECK(mockSdBytes("/mons/trips.bin") == trips && mockSdBytes("/mons/trip01.bin") == OLD_PACK);
  CHECK_EQ(mockSdCount(), (size_t)2);
  CHECK_EQ(put("mons/p001.bin", v2), good(v2));  // en los demas no se mira
  // sin memoria para mirarlo no es que sea malo: se dice aparte, y tampoco entra
  mockPsFailAt(1);
  CHECK_EQ(put("mons/trips.bin", trips), blocks(trips.size()) + "! nomem\nERR\n");
  CHECK(mockSdBytes("/mons/trips.bin") == trips);
}

TEST(sdmon, un_fallo_no_quita_el_aviso_de_los_que_si_llegaron) {
  begin();
  CHECK(endsWith(put("mons/p001.bin", "hola"), "DONE\n"));
  CHECK(sdDirty);
  CHECK(endsWith(send("PUT mons/p002.bin 9"), "ERR\n"));
  CHECK(sdDirty);
}

TEST(sdmon, sdcrc) {
  begin();
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  mockSdPut("/mons/trip02.bin.new", NEW_PACK);
  mockSdPut("/mons/vacio.bin", "");
  CHECK_EQ(send("SDCRC mons/trip01.bin"), hex(crcRaw(OLD_PACK)) + " " + std::to_string(OLD_PACK.size()) + "\nDONE\n");
  CHECK_EQ(send("SDCRC /mons/trip01.bin"), hex(crcRaw(OLD_PACK)) + " " + std::to_string(OLD_PACK.size()) + "\nDONE\n");
  CHECK_EQ(send("SDCRC mons/vacio.bin"), Raw("00000000 0\nDONE\n"));
  CHECK_EQ(send("SDCRC mons/nada.bin"), Raw("ERR\n"));
  CHECK_EQ(send("SDCRC mons/trip02.bin"), Raw("ERR\n"));  // solo lee: no arregla nada
  CHECK(mockSdHas("/mons/trip02.bin.new"));
  SD_MMC.mkdir("/voice");
  SD_MMC.mkdir("/voice/ab");
  CHECK_EQ(send("SDCRC voice/ab"), Raw("ERR\n"));  // una carpeta
  mockSdFaultAt(2, SDF_FAIL);
  CHECK_EQ(send("SDCRC mons/trip01.bin"), Raw("ERR\n"));  // no se pudo leer
}

TEST(sdmon, las_otras_ordenes_siguen_igual) {
  begin();
  mockSdPut("/mons/p001.bin", "hola");
  CHECK_EQ(send("LS"), Raw("p001.bin 4\nDONE\n"));
  CHECK_EQ(send("SDINFO"), Raw("total=0 used=0\nDONE\n"));
  CHECK(!sdSerialCommand("HATCH") && !sdSerialCommand("PUT") && !sdSerialCommand("SDCRC"));
}

// ---------- lo que queda en la tarjeta si se corta ----------
TEST(sdmon, se_corta_recibiendo) {
  begin();
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  mockSdFaultAt(4, SDF_CUT_BEFORE);  // mirar, abrir, un bloque y, a mitad del segundo, se va la luz
  bool cut = false;
  try { put("mons/trip01.bin", NEW_PACK); } catch (const MockCut &) { cut = true; }
  mockSdPowerOn();
  CHECK(cut && mockSdHas(TMP));
  CHECK(mockSdBytes(TMP) != NEW_PACK);
  CHECK(readTrip("/mons/trip01.bin") == OLD_PACK);
  CHECK_EQ(put("mons/trip01.bin", NEW_PACK), good(NEW_PACK));
  CHECK(!mockSdHas(TMP));
}

TEST(sdmon, quedan_el_viejo_y_el_nuevo_sale_el_viejo) {
  begin();
  mockSdPut("/mons/trip01.bin", OLD_PACK);
  mockSdPut("/mons/trip01.bin.new", NEW_PACK);
  CHECK(readTrip("/mons/trip01.bin") == OLD_PACK);
  CHECK(mockSdHas("/mons/trip01.bin.new"));
}

TEST(sdmon, queda_solo_el_new) {
  begin();
  mockSdPut("/mons/trip01.bin.new", NEW_PACK);
  mockSdFaultAt(3, SDF_FAIL);  // no se deja renombrar: se lee donde esta
  CHECK(readTrip("/mons/trip01.bin") == NEW_PACK);
  CHECK(!mockSdHas("/mons/trip01.bin"));
  mockSdFaultAt(0, SDF_FAIL);
  CHECK(readTrip("/mons/trip01.bin") == NEW_PACK);
  CHECK(mockSdHas("/mons/trip01.bin") && !mockSdHas("/mons/trip01.bin.new"));
  CHECK(readTrip("/mons/trip02.bin") == "(no esta)");
}

TEST(sdmon, si_el_new_es_lo_unico_que_hay_no_se_borra) {
  int ops = 0;
  for (int pass = 0; pass < 2; pass++) {
    begin();
    mockSdPut("/mons/trip01.bin.new", OLD_PACK);
    // el cambio son las ocho ultimas: mirar los dos, devolverle el nombre, mirar los dos, renombrar, borrar y renombrar
    mockSdFaultAt(pass ? ops - 5 : 0, SDF_FAIL);
    Raw out = put("mons/trip01.bin", NEW_PACK);
    ops = mockSdOps();
    if (!pass) CHECK_EQ(out, good(NEW_PACK));
    else CHECK(endsWith(out, "! rename\nERR\n"));
  }
  CHECK(!mockSdHas("/mons/trip01.bin"));
  CHECK(mockSdBytes("/mons/trip01.bin.new") == OLD_PACK);
  CHECK(readTrip("/mons/trip01.bin") == OLD_PACK);
}

// Todas las operaciones con la tarjeta de un PUT, una a una: se va la luz antes o despues de cada una, o falla
// (habiendose hecho o no). Tiene que quedar entero el viejo o el nuevo, y otro PUT tiene que poder
struct Sweep {
  Raw path, before, after;
  int start;  // 0: esta el viejo; 1: y ademas restos de otras veces; 2: solo en .new; 3: no habia nada
  void setup() const {
    begin();
    if (start < 2) mockSdPut("/" + path, before);
    if (start == 1) mockSdPut("/" + path + ".new", after);
    if (start == 1) mockSdPut(TMP, "restos");
    if (start == 2) mockSdPut("/" + path + ".new", before);
  }
  // true: la operacion n no llego a hacerse (ya no quedan)
  bool hit(int n, MockSdFault f) const {
    mockSdFaultAt(n, f);
    bool cut = false;
    Raw out;
    // al irse la luz (una excepcion) no se llega a los free(): en la placa se borra toda la RAM, no es una fuga
    bool power = f != SDF_FAIL && f != SDF_FAIL_DONE;
    if (power) __lsan_disable();
    try { out = put(path, after); } catch (const MockCut &) { cut = true; }
    if (power) __lsan_enable();
    bool over = mockSdOps() < n;
    mockSerialCapture(false);
    mockSdPowerOn();
    if (!cut) CHECK(endsWith(out, "\nDONE\n") != endsWith(out, "\nERR\n"));
    if (cut || !endsWith(out, "DONE\n")) CHECK(!over);
    else CHECK(mockSdBytes("/" + path) == after);
    return over;
  }
  void whole(const std::string &what) const {
    const Raw p = "/" + path;
    bool name = mockSdHas(p), spare = mockSdHas(p + ".new");
    if (name) CHECK_MSG(mockSdBytes(p) == before || mockSdBytes(p) == after, what);
    if (spare) CHECK_MSG(mockSdBytes(p + ".new") == before || mockSdBytes(p + ".new") == after, what);
    if (start != 3) CHECK_MSG(name || spare, what);
  }
  void again(const std::string &what) const {  // se lee, y otra vez se manda y entra
    if (mockSdHas("/" + path) || mockSdHas("/" + path + ".new")) {
      Raw got = readTrip("/" + path);
      CHECK_MSG(got == before || got == after, what);
      whole(what);
    }
    CHECK_MSG(put(path, after) == good(after), what);
    CHECK_MSG(mockSdBytes("/" + path) == after, what);
    CHECK_MSG(mockSdCount() == 1, what);
  }
};

TEST(sdmon, un_corte_o_un_fallo_en_cada_operacion) {
  Raw trips = makeTrips();
  TripsSpec t;
  t.places = 80;
  std::vector<Sweep> all;
  for (int start = 0; start < 4; start++) {
    all.push_back({ "mons/trip03.bin", OLD_PACK, NEW_PACK, start });
    all.push_back({ "mons/trips.bin", trips, makeTrips(t), start });
    all.push_back({ "mons/p001.bin", Raw(3000, 'v'), Raw(5000, 'n'), start });
  }
  for (const Sweep &s : all)
    for (int f = 0; f < SDF_COUNT; f++) {
      int n = 1;
      for (;; n++) {
        std::string what = s.path + " desde " + std::to_string(s.start) + " fallo " + std::to_string(f) + " en " + std::to_string(n);
        s.setup();
        if (s.hit(n, (MockSdFault)f)) break;
        s.whole(what);
        s.again(what);
      }
      CHECK_RANGE(n, 15, 60);  // de verdad se han ido probando todas
    }
}

TEST(sdmon, dos_cortes_o_fallos_seguidos) {
  const Raw a = makeTripPack(1, 900, 1), b = makeTripPack(1, 900, 2);
  for (int start = 0; start < 4; start++) {
    Sweep s = { "mons/trip03.bin", a, b, start };
    for (int ff = 0; ff < SDF_COUNT * SDF_COUNT; ff++)
      for (int n = 1, end = 0; !end; n++)
        for (int m = 1;; m++) {
          std::string what = "desde " + std::to_string(start) + " fallos " + std::to_string(ff) + " en " + std::to_string(n) + " y " + std::to_string(m);
          s.setup();
          if (s.hit(n, (MockSdFault)(ff / SDF_COUNT))) { end = 1; break; }
          bool over = s.hit(m, (MockSdFault)(ff % SDF_COUNT));
          s.whole(what);
          s.again(what);
          if (over) break;
        }
  }
}

TEST(sdmon, se_corta_al_devolverle_el_nombre) {
  for (int f = 0; f < SDF_COUNT; f++)
    for (int n = 1; n <= 3; n++) {
      begin();
      mockSdPut("/mons/trip01.bin.new", NEW_PACK);
      mockSdFaultAt(n, (MockSdFault)f);
      try { sdOpenTrip("/mons/trip01.bin").close(); } catch (const MockCut &) {}
      mockSdPowerOn();
      CHECK(readTrip("/mons/trip01.bin") == NEW_PACK);
    }
}

TEST(sdmon, el_ultimo_cambio_de_nombre_se_reintenta) {
  const Raw data(5000, 'n');
  for (int fails = 0, ops = 0; fails <= 3; fails++) {
    begin();
    mockSdPut("/mons/p001.bin", "viejo");
    mockSdFaultAt(ops, SDF_FAIL, fails);  // la ultima operacion
    Raw out = put("mons/p001.bin", data);
    if (!fails) ops = mockSdOps();
    if (fails < 3) CHECK_EQ(out, good(data));
    else CHECK(endsWith(out, "! rename\nERR\n"));
    CHECK(mockSdBytes(fails < 3 ? "/mons/p001.bin" : "/mons/p001.bin.new") == data);
    CHECK_EQ(mockSdCount(), (size_t)1);
  }
}

TEST(sdmon, si_el_nombre_cambia_pero_dice_que_no_se_lee_igual) {
  begin();
  mockSdPut("/mons/trip01.bin.new", NEW_PACK);
  mockSdFaultAt(3, SDF_FAIL_DONE);
  CHECK(readTrip("/mons/trip01.bin") == NEW_PACK);
}

// ---------- el que tiene el nombre esta mal, y .new bien ----------
TEST(sdmon, si_el_del_nombre_esta_mal_se_lee_el_new) {
  const Raw trips = makeTrips();
  for (const Raw &bad : { Raw(), OLD_PACK.substr(0, 3000), Raw(OLD_PACK.size(), 'x') }) {
    begin();
    mockSdPut("/mons/trip01.bin", bad);
    mockSdPut("/mons/trip01.bin.new", NEW_PACK);
    CHECK(readTrip("/mons/trip01.bin") == NEW_PACK);
    mockSdPut("/mons/trips.bin", bad);
    mockSdPut("/mons/trips.bin.new", trips);
    CHECK(readTrip("/mons/trips.bin") == trips);
  }
  mockSdPut("/mons/trip02.bin", "mal");  // los dos mal: no se borra ninguno
  mockSdPut("/mons/trip02.bin.new", "peor");
  CHECK(readTrip("/mons/trip02.bin") == "mal");
  CHECK(mockSdHas("/mons/trip02.bin.new"));
}

TEST(sdmon, una_lectura_que_falla_o_la_falta_de_memoria_no_es_un_fichero_malo) {
  const Raw trips = makeTrips();
  TripsSpec t;
  t.places = 80;
  for (int n = 0; n <= 8; n++) {
    begin();
    mockSdPut("/mons/trips.bin", trips);
    mockSdPut("/mons/trips.bin.new", makeTrips(t));
    if (n) mockSdFaultAt(n, SDF_FAIL);
    else mockPsFailAt(1);
    sdOpenTrip("/mons/trips.bin").close();
    CHECK(mockSdBytes("/mons/trips.bin") == trips);
  }
}

// lo unico bueno es .new, queda un temporal, falla una cosa y encima el nuevo no llega entero
TEST(sdmon, un_fallo_y_un_envio_que_no_llega_no_tiran_el_new_bueno) {
  const Raw trips = makeTrips();
  struct { Raw path, bad, spare; } all[] = {
    { "mons/trip03.bin", OLD_PACK.substr(0, 3000), OLD_PACK },
    { "mons/trips.bin", trips.substr(0, 3000), trips },
    { "mons/p001.bin", "", Raw(3000, 'v') },
  };
  for (auto &s : all)
    for (int start = 0; start < 2; start++)  // el del nombre: mal, o no esta
      for (int f : { SDF_FAIL, SDF_FAIL_DONE })
        for (int n = 0, over = 0; !over; n++) {
          std::string what = s.path + " desde " + std::to_string(start) + " fallo " + std::to_string(f) + " en " + std::to_string(n);
          begin();
          if (!start) mockSdPut("/" + s.path, s.bad);
          mockSdPut("/" + s.path + ".new", s.spare);
          mockSdPut(TMP, "restos");
          if (n) mockSdFaultAt(n, (MockSdFault)f);
          else mockPsFailAt(1);
          send("PUT " + s.path + " 5000:00000000", Raw(100, 'n'));
          over = n && mockSdOps() < n;
          mockPsFailAt(0);
          mockSdFaultAt(0, SDF_FAIL);
          CHECK_MSG(readTrip("/" + s.path) == s.spare, what);
        }
}

TEST(sdmon, un_put_no_tira_el_new_bueno_si_el_del_nombre_esta_mal) {
  struct { Raw path, bad, spare, after; } all[] = {
    { "mons/trip03.bin", OLD_PACK.substr(0, 3000), OLD_PACK, NEW_PACK },
    { "mons/p001.bin", "", Raw(3000, 'v'), Raw(5000, 'n') },
  };
  for (auto &s : all)
    for (int tmp = 0; tmp < 2; tmp++)
      for (int f = 0; f <= SDF_CUT_SHARED; f++)
        for (int n = 1, over = 0; !over; n++) {
          std::string what = s.path + " temporal " + std::to_string(tmp) + " fallo " + std::to_string(f) + " en " + std::to_string(n);
          begin();
          mockSdPut("/" + s.path, s.bad);
          mockSdPut("/" + s.path + ".new", s.spare);
          if (tmp) mockSdPut(TMP, "restos");
          mockSdFaultAt(n, (MockSdFault)f);
          try { put(s.path, s.after); } catch (const MockCut &) {}
          over = mockSdOps() < n;
          mockSerialCapture(false);
          mockSdPowerOn();
          Raw got = readTrip("/" + s.path);
          CHECK_MSG(got == s.spare || got == s.after, what);
          CHECK_MSG(put(s.path, s.after) == good(s.after), what);
          CHECK_MSG(mockSdBytes("/" + s.path) == s.after && mockSdCount() == 1, what);
        }
}

// ---------- se va la luz a mitad de un renombrado: dos nombres con los mismos datos ----------
static std::vector<Sweep> sharedCases() {
  std::vector<Sweep> all;
  for (int start = 0; start < 4; start++) {
    const Raw a = makeTripPack(1, 900, 1), b = makeTripPack(1, 900, 2);  // igual de grandes
    all.push_back({ "mons/trip03.bin", a, b, start });
    all.push_back({ "mons/trip03.bin", a, makeTripPack(2, 900, 3), start });
    all.push_back({ "mons/trip03.bin", b, b, start });  // el mismo otra vez
    all.push_back({ "mons/p001.bin", Raw(1000, 'v'), Raw(3000, 'n'), start });
  }
  return all;
}

TEST(sdmon, un_corte_a_mitad_de_renombrar) {
  for (const Sweep &s : sharedCases())
    for (int n = 1;; n++) {
      std::string what = s.path + " desde " + std::to_string(s.start) + " en " + std::to_string(n);
      s.setup();
      if (s.hit(n, SDF_CUT_SHARED)) break;
      s.whole(what);
      s.again(what);
    }
}

// si el que quedo se vaciara con "w", el nuevo caeria en el mismo hueco, que puede ser aun de otro .new
TEST(sdmon, el_temporal_que_quedo_se_quita_y_no_se_vacia) {
  int seen = 0;
  for (const Sweep &s : sharedCases())
    for (int f : { SDF_CUT_BEFORE, SDF_CUT_AFTER, SDF_CUT_SHARED })
      for (int n = 1;; n++) {
        std::string what = s.path + " desde " + std::to_string(s.start) + " corte " + std::to_string(f) + " en " + std::to_string(n);
        s.setup();
        if (s.hit(n, (MockSdFault)f)) break;
        seen += mockSdHas(TMP);
        s.again(what);
        CHECK_MSG(mockSdEmptied() == 0, what);
      }
  CHECK(seen > 100);
}

// no se pudo cambiar el nombre: el temporal puede compartir los datos con .new, y lo arregla el siguiente
TEST(sdmon, si_falla_el_cambio_de_nombre_el_temporal_se_queda) {
  begin();
  put("mons/p001.bin", OLD_PACK);
  int ops = mockSdOps();  // lo ultimo, sin nada antes: renombrar a .new y ponerle su nombre
  begin();
  mockSdFaultAt(ops - 1, SDF_FAIL);
  CHECK(endsWith(put("mons/p001.bin", OLD_PACK), "! rename\nERR\n"));
  CHECK(mockSdHas(TMP));
  mockSdFaultAt(0, SDF_FAIL);
  CHECK_EQ(put("mons/p001.bin", NEW_PACK), good(NEW_PACK));
  CHECK(mockSdBytes("/mons/p001.bin") == NEW_PACK && mockSdCount() == 1);
}

TEST(sdmon, tras_ese_corte_un_envio_que_no_llega_no_estropea_lo_que_hay) {
  for (const Sweep &s : sharedCases())
    for (int n = 1;; n++) {
      std::string what = s.path + " desde " + std::to_string(s.start) + " en " + std::to_string(n);
      s.setup();
      if (s.hit(n, SDF_CUT_SHARED)) break;
      bool any = mockSdHas("/" + s.path) || mockSdHas("/" + s.path + ".new");
      CHECK_MSG(endsWith(send("PUT " + s.path + " 9000:00000000", Raw(2048, 'z')), "! timeout\nERR\n"), what);
      Raw got = readTrip("/" + s.path);
      CHECK_MSG(any ? got == s.before || got == s.after : got == "(no esta)", what);
      s.again(what);
    }
}

// el primer corte es a mitad de un renombrado; el segundo, donde sea
TEST(sdmon, ese_corte_y_otro_despues) {
  int total = 0, limit = 0;
  for (const Sweep &s : sharedCases())
    for (int f : { SDF_CUT_BEFORE, SDF_CUT_AFTER, SDF_CUT_SHARED })
      for (int n = 1, end = 0; !end; n++)
        for (int m = 1;; m++) {
          std::string what = s.path + " desde " + std::to_string(s.start) + " fallo " + std::to_string(f) + " en " + std::to_string(n) + " y " + std::to_string(m);
          s.setup();
          if (s.hit(n, SDF_CUT_SHARED)) { end = 1; break; }
          bool over = s.hit(m, (MockSdFault)f);
          total++;
          int whole = 0, broken = 0;
          for (const Raw &p : { "/" + s.path, "/" + s.path + ".new", Raw(TMP) }) {
            Raw b = mockSdBytes(p);
            whole += b == s.before || b == s.after;
            broken += b == "(roto)" && p != TMP;
          }
          if (s.start != 3) CHECK_MSG(whole, what);
          // limite conocido: el segundo corte es entre borrar uno de los dos nombres y arreglar el otro, o deja tres
          // nombres con los mismos datos. Sigue habiendo uno entero, pero el siguiente PUT puede no salir bien
          bool odd = broken || mockSdNames(TMP) == 3;
          limit += odd;
          if (odd && !over) continue;
          CHECK_MSG(put(s.path, s.after) == good(s.after), what);
          CHECK_MSG(mockSdBytes("/" + s.path) == s.after && mockSdCount() == 1, what);
          if (over) break;
        }
  CHECK_MSG(limit * 100 < total, std::to_string(limit) + " de " + std::to_string(total));
}
