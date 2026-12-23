#include "farm.h"
#include "sdmon.h"
#include <FS.h>
#include <SD_MMC.h>

// ~24 KB: en PSRAM (se reserva en farmLoad), la RAM interna la necesitan TLS y Wi-Fi
static FarmEntry *entries = nullptr;
static int count = 0;

static void farmPath(char *buf, size_t n, int16_t dex) {
  snprintf(buf, n, "/farm/f%04d.bin", dex);
}

static void setBit(Pet &p, int16_t dex, bool on) {
  uint8_t &b = p.farmReg[(dex - 1) >> 3];
  uint8_t m = (uint8_t)(1 << ((dex - 1) & 7));
  b = on ? (b | m) : (b & ~m);
}

// otro intento, si no se ha ido ya mucho tiempo: con la tarjeta suelta cada uno puede tardar
#define RETRY(n) for (uint32_t t0 = millis(), i = 0; i < n && (!i || millis() - t0 < 300); i++)

// seguro que no esta: exists tambien dice que no si la tarjeta falla
static bool missing(const char *path) { return !SD_MMC.exists(path) && SD_MMC.exists("/farm") && !SD_MMC.exists(path); }

// De v1 a v5, el largo identifica la version. Lo que falta queda en 0.
// 1: leida. 0: seguro que ahi no hay ninguna. -1: no se ha podido leer (que no se borre ni se pise)
static int readRec(const char *path, PetRec &r) {
  RETRY(3) {
    File f = SD_MMC.open(path, FILE_READ);
    if (!f) {
      if (missing(path)) return 0;
      continue;
    }
    memset(&r, 0, sizeof(r));
    size_t n = f.size();
    uint8_t ver = n == sizeof(PetRec) ? PET_REC_VER : n == PET_REC_V4_SIZE ? 4 : n == PET_REC_V3_SIZE ? 3
                : n == PET_REC_V2_SIZE ? 2 : n == PET_REC_V1_SIZE ? 1 : 0;
    bool leida = ver && f.read((uint8_t *)&r, n) == n;
    f.close();
    if (!ver || leida) return ver && r.ver == ver && r.speciesId >= 1 && r.speciesId <= PET_DEX_MAX;
  }
  return -1;
}

// y leer lo escrito: lo que no se llega a guardar al cerrar no lo dice nadie
static bool writeFile(const char *path, const PetRec &r) {
  RETRY(3) {
    File f = SD_MMC.open(path, FILE_WRITE);
    if (!f) continue;
    bool ok = f.write((const uint8_t *)&r, sizeof(r)) == sizeof(r);
    f.close();
    PetRec l;
    if (ok && readRec(path, l) == 1 && !memcmp(&l, &r, sizeof(r))) return true;
  }
  return false;
}
static bool removed(const char *path) { return SD_MMC.remove(path) || missing(path); }

// primero a un fichero aparte (fuera de /farm: farmLoad no lo ve) y luego en su sitio: si la escritura
// falla (tarjeta llena, un corte), siempre queda una entera. Sin renombrar: un corte ahi deja dos nombres con
// los mismos datos, y borrar uno estropea el otro
#define FARM_TMP "/farm.tmp"
// el de la granja que se cambia por otro de su especie, hasta que se sabe que es el compañero
#define FARM_OLD "/farm.old"
#define TRIES 5  // si no se leen nunca, no dejan la granja sin guardar para siempre
static bool tmp = true, old = true;  // puede que esten
static int tries = 0;

// lo que dejo un writeRec cortado: la nueva, si esta entera, se pone en su sitio (falta, o es la de antes del mismo).
// Si ahi vive otro, sobra: el cambio no llego a hacerse
static bool farmRecoverTmp() {
  if (!tmp) return true;
  PetRec t, v;
  int st = missing(FARM_TMP) ? 0 : readRec(FARM_TMP, t);
  if (st < 0 && ++tries < TRIES) return false;
  if (st == 1) {
    char path[32];
    farmPath(path, sizeof(path), t.speciesId);
    int hay = readRec(path, v);
    if (hay < 0 && ++tries < TRIES) return false;
    if (hay != 1 || (sameMon(t, v) && memcmp(&t, &v, sizeof(t)))) {
      if (!writeFile(path, t)) {
        SD_MMC.remove(path);  // no caben las dos
        if (!SD_MMC.rename(FARM_TMP, path)) return false;
      }
      Serial.println("granja: recuperada una ficha a medio guardar");
    }
  }
  if (!removed(FARM_TMP)) return false;  // que mas tarde no reviva a uno que ya se saco
  tmp = false;
  tries = 0;
  return true;
}

// hay, v: lo que habia en path (readRec)
static bool writeRec(const char *path, const PetRec &r, int hay, const PetRec &v) {
  if (!farmRecoverTmp()) return false;  // antes de reutilizar /farm.tmp: podria ser la unica copia de alguien
  tmp = true;
  bool ok = writeFile(FARM_TMP, r);
  if (ok && !writeFile(path, r)) {
    ok = false;
    if (hay ? hay < 0 || !writeFile(path, v) : !removed(path)) return false;  // la entera es /farm.tmp
  }
  if (removed(FARM_TMP)) tmp = false;
  return ok;
}

static FarmEntry entryOf(const PetRec &r) {
  FarmEntry e;
  e.speciesId = r.speciesId;
  e.shiny = r.shiny;
  e.ageMinutes = r.ageMinutes;
  e.farmEpoch = r.farmEpoch;
  e.evoCount = r.ver >= 4 ? r.evoCount : 0;  // como importRec
  e.bornEpoch = r.ver >= 2 ? r.bornEpoch : 0;
  memcpy(e.nick, r.nick, sizeof(e.nick));
  e.nick[sizeof(e.nick) - 1] = 0;
  return e;
}

// inserta manteniendo el orden por especie (reemplaza si ya estaba)
static void indexPut(const FarmEntry &e) {
  if (!entries) return;
  int i = 0;
  while (i < count && entries[i].speciesId < e.speciesId) i++;
  if (i < count && entries[i].speciesId == e.speciesId) {
    entries[i] = e;
    return;
  }
  if (count >= PET_DEX_MAX) return;
  memmove(&entries[i + 1], &entries[i], (count - i) * sizeof(FarmEntry));
  entries[i] = e;
  count++;
}

static void indexDel(int16_t dex) {
  for (int i = 0; i < count; i++) {
    if (entries[i].speciesId != dex) continue;
    memmove(&entries[i], &entries[i + 1], (count - i - 1) * sizeof(FarmEntry));
    count--;
    return;
  }
}

// lo que quedo a medias. /farm.old: si no llego a ser el compañero, vuelve a su sitio (falta, o esta ahi el compañero). Y
// si en su sitio ya esta el de antes y hay hueco, el corte fue al ponerlo de compañero: se pone
static bool farmSettle(Pet &p) {
  if (!farmRecoverTmp()) return false;
  if (!old) return true;
  PetRec o, v, c;
  int st = missing(FARM_OLD) ? 0 : readRec(FARM_OLD, o);
  if (st < 0 && ++tries < TRIES) return false;
  // no se sabe quien es el compañero, o aun no esta guardado
  if (st == 1 && (p.frozen || !p.guardado() || p.sinCompa())) return false;
  p.exportRec(c);
  const bool con = !p.isEgg() && !p.vacant;
  if (st == 1 && !(con && sameMon(o, c))) {
    char path[32];
    farmPath(path, sizeof(path), o.speciesId);
    int hay = readRec(path, v);
    if (hay < 0 && ++tries < TRIES) return false;
    if (hay != 1 || (con && sameMon(v, c))) {
      if (!writeFile(path, o)) return false;
      indexPut(entryOf(o));
      setBit(p, o.speciesId, true);
    } else if (p.vacant && !sameMon(v, o)) {
      const uint32_t t = p.lastSeenEpoch;  // al encender aun no hay hora: crece hasta la ultima guardada
      if (!t) p.lastSeenEpoch = p.savedEpoch();
      p.importRec(o);
      p.lastSeenEpoch = t;
      if (!p.guardado()) return false;
    }
  }
  if (!removed(FARM_OLD)) return false;
  old = false;
  tries = 0;
  return true;
}

// antes de poner otro compañero (si no, el de /farm.old se perdia) y despues (si se va, pareceria un cambio a medias)
bool farmSettled(Pet &p) { return sdReady && (p.frozen || farmSettle(p)); }

bool farmReady() { return sdReady; }

bool farmLoad(Pet &p) {
  count = 0;
  memset(p.farmReg, 0, sizeof(p.farmReg));
  if (!sdReady) return false;
  if (!entries) entries = (FarmEntry *)ps_malloc(PET_DEX_MAX * sizeof(FarmEntry));
  if (!entries) return false;
  SD_MMC.mkdir("/farm");
  tmp = old = true;
  tries = 0;
  farmSettle(p);  // antes de leer /farm: una ficha que se quedo a medio cambiar
  File dir = SD_MMC.open("/farm");
  for (int i = 0; i < 2 && !dir; i++) dir = SD_MMC.open("/farm");
  if (!dir) return false;
  static uint8_t shiny[PET_DEX_BYTES];  // las shiny de la granja, para la Pokedex (farmLoaded)
  memset(shiny, 0, sizeof(shiny));
  for (int nada = 0; nada < 3;) {  // tambien es "nada" uno que no se deja abrir: detras hay mas
    File f = dir.openNextFile();
    if (!f) {
      nada++;
      continue;
    }
    nada = 0;
    char path[32];
    snprintf(path, sizeof(path), "/farm/%s", f.name());
    f.close();
    PetRec r;
    if (readRec(path, r) != 1) continue;
    if (r.ver < PET_REC_VER) {  // ficha vieja: se pasa a la version actual
      const PetRec v = r;
      if (r.ver < 3) r.farmEpoch = p.savedEpoch();  // de antes de crecer en la granja: crece desde ahora
      r.ver = PET_REC_VER;
      writeRec(path, r, 1, v);
    }
    indexPut(entryOf(r));
    setBit(p, r.speciesId, true);
    if (r.shiny) shiny[(r.speciesId - 1) >> 3] |= (uint8_t)(1 << ((r.speciesId - 1) & 7));
  }
  dir.close();
  Serial.printf("granja: %d\n", count);
  p.farmLoaded(shiny);  // una copia restaurada mas vieja que la granja (issue #20)
  return true;
}

int farmCount() { return count; }

const FarmEntry &farmAt(int i) { return entries[i]; }

bool farmPut(Pet &p, const PetRec &r) {
  if (!sdReady || r.speciesId < 1 || r.speciesId > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), r.speciesId);
  if (!p.frozen) {
    if (!farmSettle(p)) return false;
    static int bad = 0;
    PetRec v;
    int hay = readRec(path, v);
    if (hay < 0 && ++bad < TRIES) return false;
    if (hay == 1 && !sameMon(v, r)) {
      if (!p.inFarm(r.speciesId)) {  // al encender no se dejo leer: vive ahi, que no se pise
        indexPut(entryOf(v));
        setBit(p, r.speciesId, true);
        return false;
      }
      old = true;
      if (!writeFile(FARM_OLD, v)) return false;
    }
    if (!writeRec(path, r, hay, v)) return false;  // el que hubiera de esta especie sigue como estaba
    bad = 0;
  }
  indexPut(entryOf(r));
  setBit(p, r.speciesId, true);
  return true;
}

bool farmPeek(int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  return readRec(path, out) == 1;
}

bool farmTake(Pet &p, int16_t dex, PetRec &out) {
  if (!sdReady || dex < 1 || dex > PET_DEX_MAX) return false;
  char path[32];
  farmPath(path, sizeof(path), dex);
  if (!p.frozen && !farmSettle(p)) return false;  // que lo pendiente no lo reviva luego
  if (readRec(path, out) != 1) return false;
  if (!p.frozen && !removed(path)) return false;  // sigue en la granja
  indexDel(dex);
  setBit(p, dex, false);
  return true;
}
