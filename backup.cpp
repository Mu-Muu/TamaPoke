#include "backup.h"
#include "blobsafe.h"
#include "sdmon.h"
#include "pet.h"
#include "mailbox.h"  // mailLock: la tarea de red escribe "mail" mientras se copia
#include <Arduino.h>
#include <FS.h>
#include <SD_MMC.h>
#include <nvs.h>
#include <nvs_flash.h>

// formato: "TPBK", u8 version, u32 hora, u16 n entradas; y por entrada:
// u8 espacio, u8 tipo (nvs_type_t), u8 largo de la clave, clave, u16 largo, datos
#define BK_PATH "/backup.bin"
#define BK_TMP "/backup.tmp"
#define BK_OLD "/backup.old"
#define BK_VER 1
// "link": numero de jugador y amigos de "见面" (al final: las copias viejas siguen valiendo)
static const char *const NS[] = { "tamapoke", "chess", "fest", "link", "mail" };  // mail: correo de lejos
#define NS_COUNT 5
#define TRIES 5  // un fallo al leer puede ser de una vez
// en la tarjeta, si no se ha ido ya mucho tiempo: suelta, cada intento puede tardar
#define RETRY(n) for (uint32_t t0 = millis(), i = 0; i < n && (!i || millis() - t0 < 300); i++)

alignas(8) static uint8_t buf[1024];  // un valor: el blob mas grande es la pokedex (129 bytes) y la mochila
static uint32_t suma;  // de lo que se escribe, para comprobarlo despues
static void sumar(const uint8_t *d, size_t n) {
  while (n--) suma = (suma ^ *d++) * 16777619u;
}
static bool put(File &f, const void *d, size_t n) {
  sumar((const uint8_t *)d, n);
  return f.write((const uint8_t *)d, n) == n;
}
static bool get(File &f, void *d, size_t n) { return f.read((uint8_t *)d, n) == (int)n; }

// lee el valor de una entrada a buf (hasta cap): largo, 0 si falla
static size_t readValue(nvs_handle_t h, const char *key, nvs_type_t t, uint8_t *buf, size_t cap) {
  size_t n = cap;
  switch (t) {
    case NVS_TYPE_U8: return nvs_get_u8(h, key, (uint8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_I8: return nvs_get_i8(h, key, (int8_t *)buf) == ESP_OK ? 1 : 0;
    case NVS_TYPE_U16: return nvs_get_u16(h, key, (uint16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_I16: return nvs_get_i16(h, key, (int16_t *)buf) == ESP_OK ? 2 : 0;
    case NVS_TYPE_U32: return nvs_get_u32(h, key, (uint32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_I32: return nvs_get_i32(h, key, (int32_t *)buf) == ESP_OK ? 4 : 0;
    case NVS_TYPE_U64: return nvs_get_u64(h, key, (uint64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_I64: return nvs_get_i64(h, key, (int64_t *)buf) == ESP_OK ? 8 : 0;
    case NVS_TYPE_STR: return nvs_get_str(h, key, (char *)buf, &n) == ESP_OK ? n : 0;  // con el 0 final
    case NVS_TYPE_BLOB: return nvs_get_blob(h, key, buf, &n) == ESP_OK ? n : 0;
    default: return 0;
  }
}

static size_t readTries(nvs_handle_t h, const char *key, nvs_type_t t) {  // a buf
  size_t n = 0;
  for (int i = 0; i < TRIES && !n; i++) n = readValue(h, key, t, buf, sizeof(buf));
  return n;
}

// lo leido de la copia cuadra con su tipo (cada numero, su tamaño; un texto, con su 0 final): si no,
// el fichero esta roto y no se restaura nada
static bool valueOk(uint8_t t, const uint8_t *b, size_t n) {
  switch (t) {
    case NVS_TYPE_U8: case NVS_TYPE_I8: return n == 1;
    case NVS_TYPE_U16: case NVS_TYPE_I16: return n == 2;
    case NVS_TYPE_U32: case NVS_TYPE_I32: return n == 4;
    case NVS_TYPE_U64: case NVS_TYPE_I64: return n == 8;
    case NVS_TYPE_STR: return n >= 1 && b[n - 1] == 0;
    case NVS_TYPE_BLOB: return true;
    default: return false;
  }
}

static esp_err_t writeValue(nvs_handle_t h, const char *key, nvs_type_t t, const uint8_t *b, size_t n) {
  uint64_t num = 0;  // un numero puede venir sin alinear
  if (t != NVS_TYPE_STR && t != NVS_TYPE_BLOB && n <= sizeof(num)) b = (const uint8_t *)memcpy(&num, b, n);
  switch (t) {
    case NVS_TYPE_U8: return nvs_set_u8(h, key, *(const uint8_t *)b);
    case NVS_TYPE_I8: return nvs_set_i8(h, key, *(const int8_t *)b);
    case NVS_TYPE_U16: return nvs_set_u16(h, key, *(const uint16_t *)b);
    case NVS_TYPE_I16: return nvs_set_i16(h, key, *(const int16_t *)b);
    case NVS_TYPE_U32: return nvs_set_u32(h, key, *(const uint32_t *)b);
    case NVS_TYPE_I32: return nvs_set_i32(h, key, *(const int32_t *)b);
    case NVS_TYPE_U64: return nvs_set_u64(h, key, *(const uint64_t *)b);
    case NVS_TYPE_I64: return nvs_set_i64(h, key, *(const int64_t *)b);
    case NVS_TYPE_STR: return nvs_set_str(h, key, (const char *)b);
    case NVS_TYPE_BLOB: return nvs_set_blob(h, key, b, n);
    default: return ESP_ERR_INVALID_ARG;
  }
}

static bool openHeader(const char *path, File &f, uint32_t &epoch, uint16_t &count) {
  if (!sdReady) return false;
  f = SD_MMC.open(path, FILE_READ);
  if (!f) return false;
  char mag[4];
  uint8_t ver;
  if (!get(f, mag, 4) || memcmp(mag, "TPBK", 4) || !get(f, &ver, 1) || ver != BK_VER || !get(f, &epoch, 4) ||
      !get(f, &count, 2)) {
    f.close();
    return false;
  }
  return true;
}

// una copia que se quedo a medio cambiar: se borro la vieja y la nueva no llego a renombrarse (un
// corte entre los dos pasos, o fallo el rename). La nueva ya estaba entera: el numero de entradas se
// escribe lo ultimo, asi que con count > 0 esta completa. Pasa a ser la copia; sin esto el menu no la
// veia y la siguiente copia automatica la borraba.
// false: puede ser la unica buena y ahora no se deja leer o renombrar: que no se borre. guardar: solo los intentos de
// guardar otra cuentan para darla por perdida (los menus la miran a cada rato)
static bool recuperarTmp(bool guardar = false) {
  static uint8_t veces = 0;
  if (!sdReady) return false;
  bool hay = false;
  RETRY(TRIES)  // exists tambien dice que no si la tarjeta falla
    if (SD_MMC.exists(BK_PATH)) return true;
  RETRY(TRIES) hay = hay || SD_MMC.exists(BK_TMP);
  if (!hay) return true;
  RETRY(TRIES) {
    File f = SD_MMC.open(BK_TMP, FILE_READ);
    const bool corta = f && f.size() < 11;
    f.close();
    uint32_t epoch;
    uint16_t count;
    if (corta) return true;
    if (!openHeader(BK_TMP, f, epoch, count)) continue;
    f.close();
    if (!count) return true;
    veces = 0;
    if (SD_MMC.rename(BK_TMP, BK_PATH)) {
      Serial.println("copia: recuperada la que quedo a medio guardar");
      return true;
    }
  }
  if (!guardar || ++veces < TRIES) return false;
  veces = 0;  // no se lee nunca: que no deje sin copias
  return true;
}

static bool openBackup(File &f, uint32_t &epoch, uint16_t &count) {
  recuperarTmp();
  return openHeader(BK_PATH, f, epoch, count);
}

// lo que tenia esa clave en la copia que hay, a buf: largo, 0 si no estaba
static size_t deAntes(uint8_t ns, uint8_t type, const char *key) {
  File f;
  uint32_t epoch;
  uint16_t count, len = 0;
  if (!openHeader(BK_PATH, f, epoch, count)) return 0;
  bool es = false;
  while (count-- && !es) {
    uint8_t c[3];
    char k[16] = "";
    if (!get(f, c, 3) || c[2] >= sizeof(k) || !get(f, k, c[2]) || !get(f, &len, 2) || len > sizeof(buf) || !get(f, buf, len)) break;
    es = c[0] == ns && c[1] == type && !strcmp(k, key) && valueOk(type, buf, len);
  }
  f.close();
  return es ? len : 0;
}

// lo escrito en BK_TMP se puede leer y es lo que era: al cerrar puede no guardarse, y no lo dice
static bool copiaBien(uint32_t wallEpoch, uint16_t n, uint32_t s) {
  RETRY(3) {
    File f;
    uint32_t epoch;
    uint16_t count;
    if (!openHeader(BK_TMP, f, epoch, count)) continue;
    suma = 0;
    for (size_t k; (k = f.read(buf, sizeof(buf))) > 0 && k <= sizeof(buf);) sumar(buf, k);
    f.close();
    if (epoch == wallEpoch && count == n && suma == s) return true;
  }
  return false;
}

// Una restauracion que se quedo a medias (un corte): cuantas veces mas se intenta al arrancar; 0, ninguna pendiente;
// PARADA, no se pudo y se sigue jugando: ya no se acaba sola (borraria lo jugado). Fuera de lo que se copia ("diag")
static const uint8_t PARADA = 0x80;
static uint8_t quedan = 0;
static bool siguiendo = false;
static void marca(uint8_t n) {
  Preferences p;
  p.begin("diag", false);
  if (n) p.putUChar("rst", n);
  else if (p.isKey("rst")) p.remove("rst");
  p.end();
  quedan = n;
}

bool backupSave(uint32_t wallEpoch) {
  if (!sdReady) return false;
  if (!recuperarTmp(true)) return false;  // antes de borrar backup.tmp: podria ser la unica copia buena
  SD_MMC.remove(BK_TMP);
  File f = SD_MMC.open(BK_TMP, FILE_WRITE);
  if (!f) return false;
  uint8_t ver = BK_VER;
  uint16_t count = 0;
  bool ok = put(f, "TPBK", 4) && put(f, &ver, 1) && put(f, &wallEpoch, 4) && put(f, &count, 2);
  suma = 0;
  for (uint8_t ns = 0; ns < NS_COUNT && ok; ns++) {
    // el correo lo escribe la tarea de red (in, inN y seen van juntos): con su cerrojo, una copia coherente
    bool correo = !strcmp(NS[ns], "mail");
    if (correo) mailLock();
    nvs_handle_t h;
    esp_err_t e = nvs_open(NS[ns], NVS_READONLY, &h);
    if (e != ESP_OK) {
      if (correo) mailUnlock();
      ok = e == ESP_ERR_NVS_NOT_FOUND;  // espacio aun sin crear; si es otra cosa, la copia saldria sin el
      continue;
    }
    nvs_iterator_t it = nullptr;
    e = nvs_entry_find(NVS_DEFAULT_PART_NAME, NS[ns], NVS_TYPE_ANY, &it);
    while (e == ESP_OK && ok) {
      nvs_entry_info_t info;
      nvs_entry_info(it, &info);
      size_t n = readTries(h, info.key, info.type);
      // no se deja leer: lo que tenia en la copia de antes. Si no, o no habria mas copias o se perderia al cambiarla
      if (!n) n = deAntes(ns, (uint8_t)info.type, info.key);
      if (n) {
        uint8_t t = (uint8_t)info.type, kl = (uint8_t)strlen(info.key);
        uint16_t len = (uint16_t)n;
        ok = put(f, &ns, 1) && put(f, &t, 1) && put(f, &kl, 1) && put(f, info.key, kl) && put(f, &len, 2) &&
             put(f, buf, n);
        count++;
      }
      e = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    nvs_close(h);
    if (correo) mailUnlock();
    if (e != ESP_OK && e != ESP_ERR_NVS_NOT_FOUND) ok = false;  // no se recorrio entero
  }
  const uint32_t escrito = suma;
  if (ok) ok = f.seek(9) && put(f, &count, 2);  // el numero de entradas, ya sabido
  f.close();
  if (!ok || count == 0 || !copiaBien(wallEpoch, count, escrito)) {
    SD_MMC.remove(BK_TMP);
    return false;
  }
  if (quedan && SD_MMC.exists(BK_PATH)) {  // con la partida a medio restaurar, la buena se aparta
    SD_MMC.remove(BK_OLD);
    if (!SD_MMC.rename(BK_PATH, BK_OLD)) {
      SD_MMC.remove(BK_TMP);
      return false;
    }
  }
  SD_MMC.remove(BK_PATH);  // solo una copia: la nueva sustituye a la anterior
  ok = SD_MMC.rename(BK_TMP, BK_PATH);
  Serial.printf("copia: %u entradas %s\n", count, ok ? "guardada" : "FALLO");
  if (ok && quedan) marca(0);  // a mano: vale lo de ahora
  return ok;
}

bool backupInfo(uint32_t &wallEpoch) {
  File f;
  uint16_t count;
  if (!openBackup(f, wallEpoch, count)) return false;
  f.close();
  return count > 0;
}

bool backupPetRec(PetRec &r, uint32_t now) {
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openBackup(f, epoch, count) || count == 0) return false;
  memset(&r, 0, sizeof(r));
  r.ver = PET_REC_VER;
  r.speciesId = -1;
  bool ok = true;
  for (uint16_t i = 0; i < count && ok; i++) {
    uint8_t ns, type, kl;
    char key[16];
    uint16_t len;
    ok = get(f, &ns, 1) && get(f, &type, 1) && get(f, &kl, 1) && kl < sizeof(key) && get(f, key, kl) &&
         get(f, &len, 2) && len <= sizeof(buf) && get(f, buf, len);
    if (!ok || ns != 0) continue;  // solo "tamapoke"
    key[kl] = 0;
    uint8_t u8 = buf[0];
    uint16_t u16 = len >= 2 ? (uint16_t)(buf[0] | buf[1] << 8) : 0;
    uint32_t u32 = len >= 4 ? (uint32_t)(buf[0] | buf[1] << 8 | buf[2] << 16 | (uint32_t)buf[3] << 24) : 0;
    struct { const char *k; uint8_t *p; } U8[] = {
      { "shy", &r.shiny }, { "full", &r.fullness }, { "joy", &r.joy }, { "ene", &r.energy }, { "hyg", &r.hygiene },
      { "poop", &r.poops }, { "wgt", &r.weight }, { "gatk", &r.geneAtk }, { "gdef", &r.geneDef },
      { "gspe", &r.geneSpe }, { "tatk", &r.trAtk }, { "tdef", &r.trDef }, { "tspe", &r.trSpe },
      { "mist", &r.careMistakes }, { "bond", &r.bond }, { "sick", &r.sick }, { "nat", &r.nature },
      { "evoc", &r.evoCount }, { "evob", &r.evoBoost } };
    for (auto &m : U8)
      if (!strcmp(key, m.k)) *m.p = u8;
    if (!strcmp(key, "dexn")) r.speciesId = (int16_t)u16;
    else if (!strcmp(key, "sickm")) r.sickMinutes = u16;
    else if (!strcmp(key, "medal")) r.medals = u16 & ~MED_RETIRED;
    else if (!strcmp(key, "age")) r.ageMinutes = u32;
    else if (!strcmp(key, "born")) r.bornEpoch = u32;
    else if (!strcmp(key, "mega")) r.megaUntil = u32;
    else if (!strcmp(key, "nick")) strncpy(r.nick, (const char *)buf, sizeof(r.nick) - 1);
  }
  f.close();
  r.farmEpoch = now;                       // desde ahora crece en la granja
  r.farDeclinedAge = r.ageMinutes + 1440;  // como si dijera "quedate": no vuelve a pedirlo en un dia
  return ok && r.speciesId >= 1;
}

// Volver a una copia de ESTA placa (el mismo buzon): lo que va y viene por la red se queda como esta
// ahora. Con el cursor, lo ya visto y las colas de antes, volvian cartas ya leidas y se reenviaban las ya
// entregadas (regalos repetidos); con las estancias de antes, el amigo y esta placa dejaban de cuadrar
// (un invitado que ya se fue, o el nuestro "de visita" sin que el amigo lo sepa). Y mi nombre, que los amigos ya saben
static const char *const MAIL_KEEP[] = { "cur", "seen", "in", "inN", "out", "gk", "gst" };

static bool mailKeepKey(uint8_t ns, const char *k) {
  if (*k == '~') k++;  // su copia a medio guardar (blobsafe.h): al arrancar pasaria a ser la clave
  if (!strcmp(NS[ns], "link")) return !strcmp(k, "name");
  if (strcmp(NS[ns], "mail")) return false;
  if (*k == 'c' && strlen(k) == 13) return true;  // lo que sabe recibir un amigo (capsPon): no lo repite
  for (const char *m : MAIL_KEEP)
    if (!strcmp(k, m)) return true;
  return false;
}

// claves con su valor (en data + off): las de la copia, o las que hay ahora. len 0: esta, y no se deja leer
struct Ent { uint8_t ns, type; char key[16]; uint16_t len; uint32_t off; };
struct Lote {  // en PSRAM y solo mientras se restaura (en la RAM interna hacen falta a TLS)
  static const uint16_t CAP = 512;
  static const uint32_t DATA_CAP = 16384;
  Ent *e = (Ent *)ps_malloc(CAP * sizeof(Ent));
  uint8_t *data = (uint8_t *)ps_malloc(DATA_CAP);
  uint16_t n = 0;
  uint32_t used = 0;
  ~Lote() { free(e), free(data); }
};

static const char *sinTilde(const char *k) { return k + (*k == '~'); }  // "~clave": ver blobsafe.h

static const Ent *busca(const Lote &l, uint8_t ns, const char *k) {  // k, o si no su copia "~k"
  const Ent *c = nullptr;
  for (uint16_t i = 0; i < l.n; i++) {
    if (l.e[i].ns != ns || strcmp(sinTilde(l.e[i].key), k)) continue;
    if (l.e[i].key[0] != '~') return &l.e[i];
    c = &l.e[i];
  }
  return c;
}

static bool leeTodo(Lote &l) {  // lo que hay ahora en la NVS
  l.n = l.used = 0;
  for (uint8_t ns = 0; ns < NS_COUNT; ns++) {
    nvs_handle_t h;
    esp_err_t e = nvs_open(NS[ns], NVS_READONLY, &h);
    if (e == ESP_ERR_NVS_NOT_FOUND) continue;
    if (e != ESP_OK) return false;
    nvs_iterator_t it = nullptr;
    e = nvs_entry_find(NVS_DEFAULT_PART_NAME, NS[ns], NVS_TYPE_ANY, &it);
    while (e == ESP_OK && l.n < Lote::CAP) {
      nvs_entry_info_t info;
      nvs_entry_info(it, &info);
      size_t n = readTries(h, info.key, info.type);
      if (l.used + n > Lote::DATA_CAP) break;
      Ent &x = l.e[l.n++];
      x.ns = ns;
      x.type = (uint8_t)info.type;
      strcpy(x.key, info.key);
      x.len = (uint16_t)n;
      x.off = l.used;
      memcpy(l.data + l.used, buf, n);
      l.used += n;
      e = nvs_entry_next(&it);
    }
    nvs_release_iterator(it);
    nvs_close(h);
    if (e != ESP_ERR_NVS_NOT_FOUND) return false;
  }
  return true;
}

// escribe una clave sin que un corte la deje sin nada, y comprueba que esta
static bool pon(Preferences &p, nvs_handle_t h, const Ent &e, const uint8_t *d) {
  const char *k = sinTilde(e.key);
  const nvs_type_t t = (nvs_type_t)e.type;
  char copia[16];
  snprintf(copia, sizeof(copia), "~%s", k);
  auto esta = [&](const char *c) { return readTries(h, c, t) == e.len && !memcmp(buf, d, e.len); };
  for (int i = 0; i < 3 && !esta(k); i++) {
    const size_t era = t == NVS_TYPE_BLOB ? p.getBytesLength(k) : 0;
    if (era && !i) {
      if (era < e.len) {  // blobPut los escribiria directos
        if (writeValue(h, copia, t, d, e.len) != ESP_OK || !esta(copia)) continue;
        p.remove(k);
      }
      blobPut(p, k, d, e.len);
      continue;
    }
    if (era) p.remove(k);  // las dos no caben
    writeValue(h, k, t, d, e.len);
  }
  if (!esta(k)) return false;
  if (p.isKey(copia)) p.remove(copia);
  return true;
}

// deja en la NVS lo de `de`, sabiendo que hay lo de `hay`: clave a clave, que un corte no deje ninguna vacia.
// correo: el de ahora (MAIL_KEEP) no se toca. vuelta: se deshace una restauracion (hay es la copia, no lo que habia)
static bool aplica(const Lote &de, const Lote &hay, bool correo, bool vuelta = false) {
  bool ok = true;
  for (uint8_t ns = 0; ok && ns < NS_COUNT; ns++) {
    Preferences p;
    nvs_handle_t h;
    if (!p.begin(NS[ns], false)) return false;
    if (nvs_open(NS[ns], NVS_READWRITE, &h) != ESP_OK) {
      p.end();
      return false;
    }
    for (uint16_t i = 0; i < hay.n; i++) {  // primero lo que sobra: hace sitio
      const Ent &x = hay.e[i];
      if (x.ns != ns) continue;
      const bool fijo = correo && mailKeepKey(ns, x.key);
      const Ent *q = busca(fijo ? hay : de, ns, sinTilde(x.key));
      const bool copia = x.key[0] == '~';
      if (fijo) {  // lo que un corte dejo solo en su copia vuelve con su nombre, como al arrancar
        if (vuelta || !copia || !x.len) continue;
        if (q == &x) pon(p, h, x, hay.data + x.off);
        else if (q->len) p.remove(x.key);
      } else if (!q || (!copia && q->type != x.type)) {
        if (!p.remove(x.key) && p.isKey(x.key)) ok = false;
      }
    }
    for (int box = 0; box < 2; box++)  // el buzon, lo ultimo: con un corte antes, se puede volver a restaurar entero
      for (uint16_t i = 0; ok && i < de.n; i++) {
        const Ent &x = de.e[i];
        if (x.ns != ns || !x.len || (correo && mailKeepKey(ns, x.key)) || busca(de, ns, sinTilde(x.key)) != &x) continue;
        if ((strcmp(x.key, "box") ? 0 : 1) == box) ok = pon(p, h, x, de.data + x.off);
      }
    if (nvs_commit(h) != ESP_OK) ok = false;
    nvs_close(h);
    p.end();
    if (!ok) Serial.printf("copia: no se pudo restaurar \"%s\"\n", NS[ns]);
  }
  return ok;
}

bool backupRestore() {
  File f;
  uint32_t epoch;
  uint16_t count;
  if (!openBackup(f, epoch, count) || count == 0) return false;
  // se lee entero antes de tocar nada: si el fichero esta roto, la partida actual sigue intacta
  Lote l, ahora;
  bool ok = l.e && l.data && ahora.e && ahora.data && count <= Lote::CAP;
  for (uint16_t i = 0; i < count && ok; i++) {
    Ent &e = l.e[i];
    uint8_t kl;
    ok = get(f, &e.ns, 1) && get(f, &e.type, 1) && get(f, &kl, 1) && kl < sizeof(e.key) && e.ns < NS_COUNT &&
         get(f, e.key, kl) && get(f, &e.len, 2) && e.len <= sizeof(buf) && l.used + e.len <= Lote::DATA_CAP &&
         get(f, l.data + l.used, e.len) && valueOk(e.type, l.data + l.used, e.len);
    if (!ok) break;  // kl puede no valer (sin leer, o >= 16): e.key[kl] escribiria fuera
    e.key[kl] = 0;
    e.off = l.used;
    l.used += e.len;
    l.n++;
  }
  f.close();
  if (!ok) return false;
  mailLock();  // la tarea de red escribe ahi: que no lo haga a medias
  ok = leeTodo(ahora) || leeTodo(ahora) || leeTodo(ahora);
  const uint8_t MAIL = NS_COUNT - 1;
  const Ent *a = busca(ahora, MAIL, "box"), *b = busca(l, MAIL, "box");
  if (a && !a->len) ok = false;  // no se sabe si es el mismo: podrian volver cartas ya abiertas
  // si la copia es de este mismo buzon, lo de ahora que se queda (MAIL_KEEP)
  const bool mismo = ok && a && b && a->type == NVS_TYPE_STR && b->type == NVS_TYPE_STR && a->len > 1 &&
                     !strcmp((const char *)ahora.data + a->off, (const char *)l.data + b->off);
  const uint8_t antes = siguiendo ? PARADA : quedan;
  if (ok && !siguiendo) marca(3);
  // cada paso se comprueba: si la NVS no deja escribir, vuelve lo de ahora y no se da por restaurada
  if (ok && !aplica(l, ahora, mismo)) {
    ok = false;
    marca(0);  // su hueco puede hacer falta
    for (int i = 0; i < 3 && !aplica(ahora, l, mismo, true); i++) {}
  }
  marca(ok ? 0 : antes);
  mailUnlock();
  if (mismo) Serial.println("copia: mismo buzon, el correo de ahora se queda");
  if (ok) Serial.printf("copia restaurada: %u entradas\n", count);
  return ok;
}

bool backupResume() {
  Preferences p;
  p.begin("diag", true);
  uint8_t n = p.getUChar("rst", 0);
  p.end();
  if (!n || n == PARADA) {
    quedan = n;
    return false;
  }
  marca(n > 1 ? n - 1 : PARADA);  // antes de probar: si algo la reinicia, no se repite sin fin
  siguiendo = true;
  bool ok = backupRestore();
  siguiendo = false;
  if (!ok) marca(PARADA);
  return ok;
}

bool backupPending() { return quedan; }
