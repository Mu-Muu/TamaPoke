#include "sdmon.h"
#include "pin_config.h"
#include "voice.h"
#include "places.h"
#include "travel.h"
#include "tripdata.h"
#include "tripfile.h"
#include "sdbench.h"
#include <FS.h>
#include <SD_MMC.h>
#include <ff.h>
#if !FF_USE_LABEL
#include <diskio.h>
#endif

bool sdReady = false;
bool sdDirty = false;
void (*sdTripsIn)() = nullptr;
SdThumbs thumbs;
SdBg bg;

bool PmdMon::load(uint16_t dexNum, bool shiny, bool mega) {
  unload();
  if (!sdReady) return false;

  char path[28];
  const char *pre = mega ? "m" : "p";
  snprintf(path, sizeof(path), "/mons/%s%s%03u.bin", pre, shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // sin shiny PMD: usa el normal
    snprintf(path, sizeof(path), "/mons/%s%03u.bin", pre, dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) return false;

  uint32_t size = f.size();
  if (size < 7 || size > 3UL * 1024 * 1024) { f.close(); return false; }
  blob = (uint8_t *)ps_malloc(size);
  if (!blob || f.read(blob, size) != size || memcmp(blob, "TPK2", 4) != 0) {
    if (blob) { free(blob); blob = nullptr; }
    f.close();
    return false;
  }
  f.close();

  uint8_t nActs = blob[4];
  memcpy(&palCount, blob + 5, 2);
  if (palCount > 256 || (uint32_t)7 + palCount * 2 > size) { unload(); return false; }
  memcpy(pal, blob + 7, palCount * 2);

  const uint8_t *p = blob + 7 + palCount * 2;
  const uint8_t *end = blob + size;
  for (uint8_t i = 0; i < nActs && p + 4 <= end; i++) {
    uint8_t id = p[0], w = p[1], h = p[2], nf = p[3];
    p += 4;
    if (id >= PMD_NACTS || nf > 24) { unload(); return false; }
    // valida que ms[] y los datos del frame caben en el blob (archivo truncado)
    uint32_t bytes = (uint32_t)nf * 2 + (uint32_t)w * h * nf;
    if (w == 0 || h == 0 || nf == 0 || p + bytes > end) { unload(); return false; }
    PmdAct &a = acts[id];
    a.w = w;
    a.h = h;
    a.frames = nf;
    for (uint8_t k = 0; k < nf; k++) {
      a.ms[k] = p[0] | (p[1] << 8);
      if (a.ms[k] == 0) a.ms[k] = 100;  // nunca 0: pmdFrameAt() giraria sin avanzar
      p += 2;
    }
    a.data = p;
    p += (uint32_t)w * h * nf;
    // fila mas baja con contenido en cualquier frame: anclar por los pies
    uint8_t base = 1;
    for (uint8_t f = 0; f < nf; f++) {
      const uint8_t *fr = a.data + (uint32_t)f * w * h;
      for (int r = h - 1; r >= 0; r--) {
        bool any = false;
        for (int c = 0; c < w && !any; c++)
          if (fr[r * w + c] != 0xFF) any = true;
        if (any) { if (r + 1 > base) base = r + 1; break; }
      }
    }
    a.base = base;
  }
  // alto real del bicho quieto (primer frame de Idle), sin el margen del lienzo
  idleH = 0;
  const PmdAct &q = acts[PMD_IDLE];
  int r0 = -1, r1 = -1;
  for (int r = 0; q.frames && r < q.h; r++)
    for (int c = 0; c < q.w; c++)
      if (q.data[r * q.w + c] != 0xFF) { if (r0 < 0) r0 = r; r1 = r; break; }
  if (r0 >= 0) idleH = r1 - r0 + 1;
  loaded = true;
  Serial.printf("cargado %s (%u KB)\n", path, size / 1024);
  return true;
}

void PmdMon::unload() {
  if (blob) {
    free(blob);
    blob = nullptr;
  }
  for (auto &a : acts) {
    a.w = a.h = a.frames = a.base = 0;
    a.data = nullptr;
  }
  loaded = false;
}

void SdThumbs::unload() {
  if (data) { free(data); data = nullptr; }
  loaded = false;
  count = 0;
  size = 0;
}

bool SdThumbs::load() {
  unload();  // recargar sin fugar el blob anterior
  if (!sdReady) return false;
  File f = SD_MMC.open("/mons/thumbs.bin", FILE_READ);
  if (!f) {
    Serial.println("sin thumbs.bin (galeria sin miniaturas)");
    return false;
  }
  uint32_t sz = f.size();
  // acota el tamano: evita un ps_malloc absurdo con un archivo corrupto
  if (sz < 10 || sz > 2UL * 1024 * 1024) {
    Serial.println("thumbs.bin invalido (tamano)");
    f.close();
    return false;
  }
  data = (uint8_t *)ps_malloc(sz);
  if (!data || f.read(data, sz) != sz || memcmp(data, "TPTH", 4) != 0) {
    Serial.println("thumbs.bin invalido");
    if (data) { free(data); data = nullptr; }
    f.close();
    return false;
  }
  f.close();
  memcpy(&count, data + 4, 2);
  // la tabla de offsets (uno por especie) debe caber entera en lo leido
  if ((uint32_t)6 + 4UL * count > sz) {
    Serial.println("thumbs.bin invalido (tabla de offsets)");
    unload();
    return false;
  }
  size = sz;
  loaded = true;
  Serial.printf("miniaturas cargadas: %u (%u KB)\n", count, sz / 1024);
  return true;
}

const uint8_t *SdThumbs::get(int16_t dex) const {
  if (!loaded || dex < 1 || dex > count) return nullptr;
  uint32_t off;
  memcpy(&off, data + 6 + 4 * (dex - 1), 4);
  // 0 (o cualquier offset dentro de la cabecera) = especie sin miniatura
  if (off < 6 + 4UL * count) return nullptr;
  // el offset viene del fichero sin comprobar: sin esto, un thumbs.bin truncado
  // o corrupto hacia leer fuera de la reserva de PSRAM
  if (off > size - 3) return nullptr;  // la cabecera w,h,palCount debe caber (size >= 10 siempre)
  uint32_t need = 3 + (uint32_t)data[off + 2] * 2 + (uint32_t)data[off] * data[off + 1];
  if (need > size || off > size - need) return nullptr;  // y el blob entero tambien
  const uint8_t n = data[off + 2];  // y ningun pixel pide un color que no hay
  for (uint32_t i = off + 3 + n * 2; i < off + need; i++)
    if (data[i] >= n && data[i] != 0xFF) return nullptr;
  return data + off;
}

static bool sdMount() {
  SD_MMC.setPins(SDMMC_CLK, SDMMC_CMD, SDMMC_DATA);
  // nunca se formatea: un fallo pasajero al montar (un contacto) borraba la copia, la granja y el album.
  // Si no monta, se sigue sin tarjeta y se formatea a FAT32 en el ordenador
  return SD_MMC.begin("/sdcard", true /* modo 1-bit */, false /* no formatea si no monta */);
}

static uint8_t putBuf[2048];

// el numero de serie de la tarjeta montada (se lo da quien la formatea)
static bool sdSerial(uint32_t &id) {
#if FF_USE_LABEL
  DWORD v = 0;
  const bool ok = f_getlabel("0:", nullptr, &v) == FR_OK;
  id = v;
  return ok;
#else  // una FatFs compilada sin f_getlabel: se mira donde mira ella, en el primer sector
  FF_DIR d;
  if (f_opendir(&d, "0:/") != FR_OK) return false;
  const FATFS *fs = d.obj.fs;
  const bool ok = disk_read(fs->pdrv, putBuf, fs->volbase, 1) == RES_OK;
  memcpy(&id, putBuf + (fs->fs_type == FS_FAT32 ? 67 : 39), 4);
  f_closedir(&d);
  return ok;
#endif
}
static uint32_t sdId = 0;     // el de la tarjeta que habia al arrancar
static bool sdIdOk = false;   // y si se pudo leer

bool sdBegin() {
  sdReady = false;
  for (int i = 0; i < 3 && !sdReady; i++) {  // un contacto que falla un momento
    if (i) {
      SD_MMC.end();
      delay(300);
    }
    sdReady = sdMount();
  }
  sdIdOk = sdReady && sdSerial(sdId);
  if (sdReady) {
    Serial.printf("SD montada: %llu MB\n", SD_MMC.cardSize() / (1024ULL * 1024ULL));
    SD_MMC.mkdir("/mons");
  } else {
    Serial.println("SD no detectada (el juego usa los sprites de flash)");
  }
  return sdReady;
}

// no crea /mons, como sdBegin(): en la de otro no se escribe nada. Si no se sabe si es la misma, es otra
CardMount sdRemount() {
  uint32_t id;
  SD_MMC.end();
  if (!sdMount() || !sdSerial(id)) return CM_NO;
  if (sdIdOk && id == sdId) {
    sdReady = true;
    return CM_SAME;
  }
  SD_MMC.end();
  return CM_OTHER;
}

bool SdMon::load(uint16_t dexNum, bool shiny) {
  unload();
  if (!sdReady) return false;

  char path[24];
  snprintf(path, sizeof(path), "/mons/%s%03u.bin", shiny ? "s" : "", dexNum);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f && shiny) {  // sin variante shiny: usa la normal
    snprintf(path, sizeof(path), "/mons/%03u.bin", dexNum);
    f = SD_MMC.open(path, FILE_READ);
  }
  if (!f) {
    Serial.printf("no existe %s\n", path);
    return false;
  }

  char magic[4];
  uint16_t header[4];
  if (f.read((uint8_t *)magic, 4) != 4 || memcmp(magic, "TPK1", 4) != 0 ||
      f.read((uint8_t *)header, 8) != 8) {
    f.close();
    return false;
  }
  w = header[0];
  h = header[1];
  frames = header[2];
  frameMs = header[3];
  // acota dimensiones: evita size desbordado o absurdo con archivo corrupto
  if (f.read((uint8_t *)&palCount, 2) != 2 || palCount > 256 ||
      w == 0 || w > 256 || h == 0 || h > 256 || frames == 0 || frames > 64) {
    f.close();
    return false;
  }
  if (f.read((uint8_t *)pal, palCount * 2) != palCount * 2) {
    f.close();
    return false;
  }

  uint32_t size = (uint32_t)w * h * frames;
  data = (uint8_t *)ps_malloc(size);
  if (!data) {
    Serial.println("sin PSRAM para el sprite");
    f.close();
    return false;
  }
  uint32_t got = f.read(data, size);
  f.close();
  if (got != size) {
    Serial.printf("%s truncado (%u de %u)\n", path, got, size);
    unload();
    return false;
  }

  // zoom entero para que el bicho mida ~200 px de alto en pantalla
  scale = 200 / h;
  if (scale < 2) scale = 2;
  if (scale > 5) scale = 5;

  Serial.printf("cargado %s: %ux%u x%u frames @%ums, escala %u\n",
                path, w, h, frames, frameMs, scale);
  loaded = true;
  return true;
}

void SdMon::unload() {
  if (data) {
    free(data);
    data = nullptr;
  }
  loaded = false;
}

// ---------------------------------------------------------------------------
// Protocolo de carga por USB (para llenar la SD sin sacarla de la placa):
//   PUT <ruta> <bytes>[:<crc>]\n + datos crudos -> "OK", "#" por bloque y "DONE", o "ERR" (en /mons/ o /voice/)
//       <crc>: CRC-32 del fichero, 8 cifras hex. Los de los viajes (tripfile.h) tienen que llevarlo.
//       Delante pueden salir lineas "! ...": por que fue mal, o "! crc <el de lo que quedo en la tarjeta>"
//   SDCRC <ruta>\n                         -> "<crc> <bytes>" y "DONE", o "ERR". Solo lee
//   LS\n                                   -> listado de /mons   (LS /voice/<amigo>: sus grabaciones)
// Usar con tools/send_sd.py
// ---------------------------------------------------------------------------
#define PUT_MAX (8UL * 1024 * 1024)
#define PUT_TMP "/mons/_put.tmp"  // el mismo para todos: a medias queda, como mucho, un fichero

// La ruta llega tal cual de la linea serie: solo /mons/ y /voice/ (las grabaciones de los amigos, voice.h).
// En /mons/, ademas, una sola forma de escribir cada nombre: para la FAT "TRIPS.BIN" o "trips.bin." son trips.bin
static bool putPathOk(const String &p) {
  bool mons = p.startsWith("/mons/");
  if (!(mons || p.startsWith("/voice/")) || p.indexOf("..") >= 0) return false;
  if (p.endsWith("/") || p.endsWith(".tmp") || p.endsWith(".new")) return false;
  for (unsigned i = 6; mons && i < p.length(); i++)
    if (!p[i] || !strchr("abcdefghijklmnopqrstuvwxyz0123456789_.-", p[i])) return false;
  return !(mons && p.endsWith("."));
}

static String putPath(const String &p) { return p.startsWith("/") ? p : String("/" + p); }

// lee el fichero entero. false: no esta o no se pudo leer (crc, de lo que se leyo)
static bool sdCrc(const String &path, uint32_t &size, uint32_t &crc) {
  size = crc = 0;
  File f = SD_MMC.open(path, FILE_READ);
  if (!f || f.isDirectory()) return false;
  size = f.size();
  uint32_t got = 0;
  while (size_t n = f.read(putBuf, sizeof(putBuf))) {
    crc = tripCrc(crc, putBuf, n);
    got += n;
  }
  f.close();
  return got == size;
}

// si vale: los de los viajes, por lo que llevan dentro; los demas, con que se lean enteros. Si falla la lectura, otra vez
static TripCheck putCheck(const String &path, TripKind kind) {
  TripCheck t = TRIPF_READ;
  for (int i = 0; i < 2 && t == TRIPF_READ; i++) {
    uint32_t size, crc;
    if (kind == TRIPK_NONE) {
      if (sdCrc(path, size, crc)) t = size ? TRIPF_OK : TRIPF_BAD;
      continue;
    }
    File f = SD_MMC.open(path, FILE_READ);
    if (f) t = tripFileCheck(kind, f);
    f.close();
  }
  return t;
}

// si un PUT se corto al cambiar el viejo por el nuevo, puede quedar solo <ruta>.new, o los dos y el del nombre mal:
// si .new es el bueno, se le pone su nombre. false: hacia falta y no se pudo
static bool putRescue(const String &path, TripKind kind) {
  String nw = path + ".new";
  if (!SD_MMC.exists(path)) return !SD_MMC.exists(nw) || SD_MMC.rename(nw, path);
  if (!SD_MMC.exists(nw)) return true;
  TripCheck t = putCheck(path, kind);
  if (t == TRIPF_OK || t == TRIPF_MEM || putCheck(nw, kind) != TRIPF_OK) return true;
  return SD_MMC.remove(path) && SD_MMC.rename(nw, path);
}

File sdOpenTrip(const char *path) {
  String p = path;
  putRescue(p, tripKind(path));  // diga lo que diga, se mira lo que hay
  File f = SD_MMC.open(p, FILE_READ);
  return f ? f : SD_MMC.open(p + ".new", FILE_READ);
}

static bool putSame(const String &a, const String &b) {
  File x = SD_MMC.open(a, FILE_READ), y = SD_MMC.open(b, FILE_READ);
  bool same = x && y && x.size() == y.size();  // casi siempre basta, y leer enteros los grandes tarda segundos
  x.close();
  y.close();
  if (!same) return false;
  uint32_t na, nb, ca, cb;
  return sdCrc(a, na, ca) && sdCrc(b, nb, cb) && na == nb && ca == cb;
}

// Un corte a mitad de renombrar deja dos nombres con los mismos datos: al borrar uno el otro se estropea, y lo
// siguiente que se escriba puede caer en ese hueco. Si queda un temporal, puede ser uno de los dos: se arregla antes
// de crear otro. Si no queda, no se suelta nada: <ruta> y .new siguen como estan hasta tener el nuevo (putSwap)
// El temporal se quita, no se vacia con "w": la FAT escribiria el nuevo en ese mismo hueco, que quiza sea aun de otro .new
// Limite: si el corte fue con otro fichero, su .new no se mira (habria que recorrer la tarjeta), y con la tarjeta
// casi llena el nuevo puede caer en ese hueco: tras un corte, primero el que se corto
static bool putClean(const String &path, TripKind kind) {
  String nw = path + ".new";
  if (!SD_MMC.exists(PUT_TMP)) return true;
  if (!putRescue(path, kind)) return false;
  // el temporal puede ser <ruta>: que pase a ser su .new, y nadie suelta los datos
  if (!SD_MMC.exists(nw)) return putSame(path, PUT_TMP) ? SD_MMC.rename(PUT_TMP, nw) : SD_MMC.remove(PUT_TMP);
  if (!putSame(path, nw)) {
    // si putRescue no pudo y .new puede ser lo unico bueno, no se toca nada: que lo repitan
    if (putCheck(path, kind) != TRIPF_OK) {
      TripCheck t = putCheck(nw, kind);
      if (t == TRIPF_OK || t == TRIPF_MEM) return false;
    }
    return SD_MMC.remove(nw) && SD_MMC.remove(PUT_TMP);
  }
  // <ruta> y .new pueden ser el mismo: .new solo sobra si era el del temporal
  return SD_MMC.remove(PUT_TMP) && (putSame(path, nw) || SD_MMC.remove(nw));
}

// el recibido, a su sitio. En todo momento queda entero el viejo o el nuevo, con su nombre o en .new
// (la FAT no renombra encima de otro)
static bool putSwap(const String &path, TripKind kind) {
  String nw = path + ".new";
  if (!putRescue(path, kind)) return false;  // .new es lo unico que hay: ni tocarlo
  bool old = SD_MMC.exists(path);
  if (old && SD_MMC.exists(nw) && !SD_MMC.remove(nw)) return false;
  if (!SD_MMC.rename(PUT_TMP, nw)) return false;
  if (old && !SD_MMC.remove(path)) return false;
  for (int i = 0; i < 3; i++) {  // solo falta el nombre: se insiste
    if (i) delay(100);
    if (SD_MMC.rename(nw, path)) return true;
  }
  return false;
}

static bool putFail(const char *why) {
  if (SD_MMC.exists(PUT_TMP)) SD_MMC.remove(PUT_TMP);
  Serial.println(why);
  return false;
}

// recibe, comprueba y cambia; DONE o ERR lo dice quien llama. want: nullptr si la orden no traia CRC
static bool putReceive(const String &path, uint32_t size, const uint32_t *want, TripKind kind) {
  // las carpetas de /voice/ se crean al subir la primera grabacion
  for (int i = path.indexOf('/', 1); path.startsWith("/voice/") && i > 0; i = path.indexOf('/', i + 1)) SD_MMC.mkdir(path.substring(0, i));
  // primero a un temporal: si se corta o llega mal, el que habia sigue como estaba
  if (!putClean(path, kind)) {
    Serial.println("! rename");  // sin borrar el temporal
    return false;
  }
  File f = SD_MMC.open(PUT_TMP, FILE_WRITE);
  if (!f) return putFail("! open");
  Serial.println("OK");
  const char *why = nullptr;
  uint32_t remaining = size;
  Serial.setTimeout(5000);
  while (remaining > 0 && !why) {
    size_t n = Serial.readBytes(putBuf, remaining > sizeof(putBuf) ? sizeof(putBuf) : remaining);
    if (n == 0) why = "! timeout";
    else if (f.write(putBuf, n) != n) why = "! write";  // tarjeta llena o que falla
    else {
      remaining -= n;
      Serial.println("#");  // ack: listo para el siguiente bloque
    }
  }
  f.close();
  Serial.setTimeout(1000);
  if (why) return putFail(why);

  // lo que cuenta es lo que quedo en la tarjeta: se vuelve a leer
  uint32_t got, crc;
  bool ok = sdCrc(PUT_TMP, got, crc) && got == size && (!want || crc == *want);
  TripCheck t = ok && kind != TRIPK_NONE ? putCheck(PUT_TMP, kind) : TRIPF_OK;
  char msg[20];
  snprintf(msg, sizeof(msg), "! verify %08x", (unsigned)crc);
  if (!ok || t == TRIPF_READ) return putFail(msg);
  if (t != TRIPF_OK) return putFail(t == TRIPF_MEM ? "! nomem" : "! invalid");
  Serial.printf("! crc %08x\n", (unsigned)crc);
  if (putSwap(path, kind)) return true;
  Serial.println("! rename");  // el temporal se queda: puede compartir los datos con .new, y lo arregla el siguiente PUT
  return false;
}

static void putCommand(const String &line) {
  int sp = line.lastIndexOf(' ');
  String path = putPath(line.substring(4, sp)), num = line.substring(sp + 1);
  uint32_t size = num.toInt(), want = 0;  // toInt para en los dos puntos
  int colon = num.indexOf(':');
  const char *hex = num.c_str() + colon + 1;
  if (colon >= 0) want = strtoul(hex, nullptr, 16);
  TripKind kind = tripKind(path.c_str());
  const char *why = colon >= 0 && (strlen(hex) != 8 || strspn(hex, "0123456789abcdefABCDEF") != 8) ? "! crcfmt"
                    : !sdReady                        ? "! nocard"
                    : size == 0 || size > PUT_MAX     ? "! size"
                    : !putPathOk(path)                ? "! path"
                    : kind != TRIPK_NONE && colon < 0 ? "! needcrc"
                                                      : nullptr;
  if (why) {
    Serial.println(why);
    Serial.println("ERR");
    return;
  }
  if (kind != TRIPK_NONE) tripClose();  // puede ser el que esta abierto
  bool ok = putReceive(path, size, colon < 0 ? nullptr : &want, kind);
  if (ok) sdDirty = true;
  if (kind != TRIPK_NONE) {  // haya ido bien o mal
    if (ok) gCard.forget();
    if (sdTripsIn) sdTripsIn();
  }
  Serial.println(ok ? "DONE" : "ERR");
}

bool sdSerialCommand(const String &line) {
  if (line.startsWith("PUT ")) {
    putCommand(line);
    return true;
  } else if (line.startsWith("SDCRC ")) {
    String path = putPath(line.substring(6));
    uint32_t size, crc;
    bool ok = sdReady && putPathOk(path) && sdCrc(path, size, crc);
    if (ok) Serial.printf("%08x %u\n", (unsigned)crc, (unsigned)size);
    Serial.println(ok ? "DONE" : "ERR");
    return true;
  } else if (line == "SDINFO") {  // diagnostico remoto de "no me reconoce la SD"
    Serial.printf("total=%llu used=%llu\n", sdReady ? SD_MMC.totalBytes() : 0ULL, sdReady ? SD_MMC.usedBytes() : 0ULL);
    Serial.println("DONE");
    return true;
  } else if (line == "LS" || (line.startsWith("LS /voice") && line.indexOf("..") < 0)) {
    String d = line == "LS" ? String("/mons") : line.substring(3);
    File dir;
    if (sdReady) dir = SD_MMC.open(d);
    if (dir) {
      File e;
      while ((e = dir.openNextFile())) {
        Serial.printf("%s %u\n", e.name(), (uint32_t)e.size());
        e.close();
      }
      dir.close();
    }
    Serial.println("DONE");
    return true;
  }
  return false;
}

// ---------------------------------------------------------------------------
// SDBENCH [n]: lo que tarda la tarjeta en abrir y leer el paquete de mapas (el places.bin de la
// particion, subido antes a /mons con tools/send_sd.py). Solo lee, y solo cuando se pide
// ---------------------------------------------------------------------------
#define BENCH_PACK "/mons/places.bin"
struct Bench {  // todo en PSRAM: en la pila de loop() (8 KB) no cabe
  uint32_t us[4][BENCH_MAX];  // abrir, leer 24 KB, leer 48 KB, cargar un mapa
  uint8_t buf[48 * 1024];
};
static File benchF;  // placeLoad lee por una funcion suelta
static bool benchRead(uint32_t off, void *dst, uint32_t n) { return benchF.seek(off) && benchF.read((uint8_t *)dst, n) == n; }

// un sitio con mapa en el paquete; mientras esten todos, distinto cada vez
static const char *benchPlace(int i) {
  int n = travelPlaces();
  for (int j = 0, k = n * benchSpread(i) / 64; j < n; j++, k = (k + 1) % n)
    if (placesHas(travelPlace(k)->id)) return travelPlace(k)->id;
  return nullptr;
}

static void benchSum(const char *name, uint32_t *us, int n, uint32_t bytes) {
  if (!n) return;
  uint32_t med = benchMedian(us, n);
  Serial.printf("%-4s n=%d med=%.1f max=%.1f ms", name, n, med / 1000.0f, us[n - 1] / 1000.0f);
  if (bytes) Serial.printf(" %u KB/s", (unsigned)benchKBps(bytes, med));
  Serial.println();
}

void sdBench(int reps) {
  const uint32_t LEN[2] = { 24 * 1024, 48 * 1024 };
  reps = benchReps(reps);
  File f;
  if (!sdReady || !(f = SD_MMC.open(BENCH_PACK, FILE_READ))) {
    Serial.println(sdReady ? "SDBENCH: en la tarjeta no esta " BENCH_PACK : "SDBENCH: no hay tarjeta");
    return;
  }
  uint32_t size = f.size();
  f.close();
  Bench *b = size < LEN[1] ? nullptr : (Bench *)ps_malloc(sizeof(Bench));
  if (!b) {
    Serial.println(size < LEN[1] ? "SDBENCH: " BENCH_PACK " no llega a 48 KB" : "SDBENCH: no hay memoria para el buffer");
    return;
  }
  // la carga entera va por placeLoad, que suelta el mapa que hubiera: solo sin mapa cargado (en casa).
  // Mientras, el indice es el de la tarjeta; al acabar vuelve el de la particion
  bool home = !placeMap, snowy = placeSnowy, maps = false;
  if (home) {
    benchF = SD_MMC.open(BENCH_PACK, FILE_READ);
    maps = benchF && placesOpen(benchRead, size);
    benchF.close();
  }
  Serial.printf("sdbench %s %u bytes, %d rep%s\n", BENCH_PACK, (unsigned)size, reps,
                maps ? "" : home ? " (el paquete no vale: sin map)" : " (hay un mapa cargado: sin map)");
  int n = 0, nm = 0;
  for (; n < reps; n++) {
    uint32_t t = micros();
    benchF = SD_MMC.open(BENCH_PACK, FILE_READ);
    b->us[0][n] = micros() - t;
    bool ok = benchF;
    for (int k = 0; k < 2 && ok; k++) {
      t = micros();
      ok = benchRead(benchOffset(n, size, LEN[k]), b->buf, LEN[k]);
      b->us[1 + k][n] = micros() - t;
    }
    if (!ok) {
      Serial.printf("SDBENCH: la repeticion %d no se pudo leer\n", n);
      benchF.close();
      break;
    }
    Serial.printf("%2d open=%.1f r24=%.1f r48=%.1f", n, b->us[0][n] / 1000.0f, b->us[1][n] / 1000.0f, b->us[2][n] / 1000.0f);
    if (maps) {
      const char *id = benchPlace(n);
      t = micros();
      ok = id && placeLoad(id);
      t = micros() - t;
      placeUnload();
      if (ok) Serial.printf(" map=%.1f", (b->us[3][nm++] = t) / 1000.0f);
      else Serial.print(" map=ERR");
      Serial.printf(" %s", id ? id : "-");
    }
    Serial.println();
    benchF.close();
    delay(1);  // que respiren las demas tareas (y el perro guardian)
  }
  benchF = File();  // que no quede agarrado el ultimo fichero
  if (home) {
    placeSnowy = snowy;
    if (!placesBegin()) placesOpen(benchRead, 0);  // sin paquete en la particion: que tampoco quede el de la tarjeta
  }
  benchSum("open", b->us[0], n, 0);
  benchSum("r24", b->us[1], n, LEN[0]);
  benchSum("r48", b->us[2], n, LEN[1]);
  benchSum("map", b->us[3], nm, 0);
  free(b);
  Serial.printf("mem heap=%u max=%u psram=%u max=%u\n", (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap(),
                (unsigned)ESP.getFreePsram(), (unsigned)ESP.getMaxAllocPsram());
}

int16_t *sdLoadVoice(uint64_t friendPid, int clip, uint32_t &samples) {
  samples = 0;
  if (!sdReady || clip < 0) return nullptr;
  char path[32];
  voicePath(path, sizeof(path), friendPid, clip);
  if (!SD_MMC.exists(path)) return nullptr;  // lo normal: ese amigo no grabo nada para esto
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return nullptr;
  uint8_t h[256];
  size_t hn = f.read(h, sizeof(h));
  uint32_t off, len;
  int16_t *pcm = nullptr;
  if (voiceWav(h, hn, (uint32_t)f.size(), off, len) && f.seek(off)) {
    pcm = (int16_t *)ps_malloc(len);
    if (pcm && f.read((uint8_t *)pcm, len) != len) {
      free(pcm);
      pcm = nullptr;
    }
  } else {
    Serial.printf("voz: %s no es WAV PCM 16 kHz mono 16 bits\n", path);
  }
  f.close();
  if (pcm) samples = len / 2;
  return pcm;
}

bool SdBg::load(int r, uint8_t luz) {
  if (px && region == r && tint == luz) return true;
  region = -1;
  if (!sdReady || r < 0) return false;
  char path[24];
  snprintf(path, sizeof(path), "/mons/bg%d.bin", r + 1);
  File f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  uint8_t head[8];
  uint16_t fw = 0, fh = 0;
  if (f.read(head, 8) == 8 && memcmp(head, "TPBG", 4) == 0) {
    memcpy(&fw, head + 4, 2);
    memcpy(&fh, head + 6, 2);
  }
  uint32_t n = (uint32_t)fw * fh;
  // la medida tiene que ser la del fichero y caber en la escena (466 de ancho)
  if (fw == 0 || fh == 0 || fw > 466 || fh > 466 || f.size() != 8 + n * 2) {
    f.close();
    return false;
  }
  // la reserva se compara con lo que cabe, no con w*h: si una lectura fallaba, w y h se quedaban
  // con la medida de antes y la reserva ya era la nueva, y el siguiente fondo de esa medida vieja
  // se leia en un bufer mas pequeño (fuera de la reserva)
  if (!px || cap != n) {
    if (px) free(px);
    px = (uint16_t *)ps_malloc(n * 2);
    cap = px ? n : 0;
    if (!px) { f.close(); w = h = 0; return false; }
  }
  w = h = 0;  // a medio leer no vale (bgIsSky mira w y h)
  bool ok = f.read((uint8_t *)px, n * 2) == n * 2;
  f.close();
  if (!ok) return false;
  w = fw;
  h = fh;
  if (luz == BG_NIGHT) {  // de noche: a ~40-60 % y con un toque azul
    for (uint32_t i = 0; i < n; i++) {
      uint16_t v = px[i];
      uint16_t rr = ((v >> 11) & 31) * 2 / 5, gg = ((v >> 5) & 63) * 9 / 20, bb = (v & 31) * 3 / 5;
      px[i] = (rr << 11) | (gg << 5) | bb;
    }
  } else if (luz == BG_TWILIGHT) {  // amanecer/atardecer: calido, un poco mas oscuro
    for (uint32_t i = 0; i < n; i++) {
      uint16_t v = px[i];
      uint16_t rr = ((v >> 11) & 31) * 19 / 20, gg = ((v >> 5) & 63) * 7 / 10, bb = (v & 31) * 1 / 2;
      px[i] = (rr << 11) | (gg << 5) | bb;
    }
  }
  region = r;
  tint = luz;
  return true;
}

bool pmdHasShiny(uint16_t dexNum) {
  if (!sdReady) return false;
  char path[24];
  snprintf(path, sizeof(path), "/mons/ps%03u.bin", dexNum);
  return SD_MMC.exists(path);
}
