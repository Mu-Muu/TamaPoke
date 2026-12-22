#include "blobsafe.h"
#include <Arduino.h>
#include <nvs.h>
#include <memory>

// una sola copia a la vez: la partida se guarda en el bucle y el correo en la tarea de red, y dos copias no caben. Es el
// ultimo que se coge (el del correo va antes) y dentro solo se toca la NVS
static SemaphoreHandle_t mx = nullptr;
static char mias[32][16];  // claves cuya copia es de este arranque (finish no pudo ponerlas): caben todas las que hay
#define TRIES 5  // un fallo al leer puede ser de una vez

static bool same(Preferences &p, const char *key, const void *d, size_t n) {
  void *was = malloc(n);
  bool si = was && p.getBytes(key, was, n) == n && !memcmp(was, d, n);
  free(was);
  return si;
}

// escribir y leer lo escrito: tras un corte a medias la NVS puede escribir encima de restos y decir que bien
static bool put(Preferences &p, const char *key, const void *d, size_t n) {
  if (p.putBytes(key, d, n) != n) return false;
  if (same(p, key, d, n)) return true;
  p.remove(key);  // mal escrita no vale: al arrancar pasaria por buena y se quitaria la copia
  return false;
}
static bool put3(Preferences &p, const char *key, const void *d, size_t n) {
  for (int i = 0; i < 3; i++)
    if (put(p, key, d, n)) return true;
  return false;
}

static bool room(size_t n) {  // cabe otro bloque de n? (si no se sabe, si). 3: el indice y, partido en dos paginas, dos cabeceras
  nvs_stats_t s = {};
  return nvs_get_stats(nullptr, &s) != ESP_OK || s.available_entries >= 3 + (n + 31) / 32;
}

// la copia ("~clave") ya esta entera y la clave no: ponerla y quitar la copia. 0: no se pudo, y sigue la copia
static size_t finish(Preferences &p, const char *copy, const void *d, size_t n) {
  if (!put3(p, copy + 1, d, n)) {
    if (room(n)) return 0;  // no es por sitio: la copia no se toca
    p.remove(copy);         // las dos no caben
    if (!put3(p, copy + 1, d, n)) {
      put3(p, copy, d, n);
      return 0;
    }
  }
  p.remove(copy);
  return n;
}

struct Copia { char ns[16], key[16]; };
// las copias que hay, o solo la que se llame asi; cuantas (cap como mucho), o -1 si no se ha podido mirar
static int busca(Copia *f, int cap, const char *cual = nullptr) {
  for (int k = 0; k < TRIES; k++) {
    int n = 0;
    nvs_iterator_t it = nullptr;
    esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, nullptr, NVS_TYPE_BLOB, &it);
    for (; e == ESP_OK && n < cap; e = nvs_entry_next(&it)) {
      nvs_entry_info_t i;
      nvs_entry_info(it, &i);
      if (i.key[0] != '~' || (cual && strcmp(i.key, cual))) continue;
      strcpy(f[n].ns, i.namespace_name);
      strcpy(f[n++].key, i.key);
    }
    nvs_release_iterator(it);
    if (e == ESP_OK || e == ESP_ERR_NVS_NOT_FOUND) return n;
  }
  return -1;
}

static bool mia(const char *key) {
  for (auto &k : mias)
    if (!strcmp(k, key)) return true;
  return false;
}

static size_t putSafe(Preferences &p, const char *key, const void *d, size_t n) {
  char copy[16];
  snprintf(copy, sizeof(copy), "~%s", key);
  size_t was = p.getBytesLength(key);
  if (!was) {
    Copia c;
    if (busca(&c, 1, copy)) {  // solo la copia (o no se sabe; getBytesLength da 0 tambien si falla)
      // si no es de este arranque, es lo de verdad y quien guarda no lo ha leido: estrenar la clave seria perderlo
      if (!mia(key) && !same(p, copy, d, n)) return 0;
      return finish(p, copy, d, n);  // no se escribe encima, se pone la clave
    }
  }
  if (was < n) return p.putBytes(key, d, n);  // nuevo, o mas largo que el de antes de una actualizacion: directo
  if (was == n && same(p, key, d, n)) return n;  // sin cambios no se toca la flash (putBytes hace lo mismo)
  if (!put(p, copy, d, n)) return 0;
  for (auto &k : mias)  // aunque salga bien: si no se pudiera quitar la copia, que no parezca de otro arranque
    if (!k[0] || !strcmp(k, key)) {
      strcpy(k, key);
      break;
    }
  p.remove(key);
  return finish(p, copy, d, n);
}

size_t blobPut(Preferences &p, const char *key, const void *d, size_t n) {
  if (mx) xSemaphoreTake(mx, portMAX_DELAY);
  n = putSafe(p, key, d, n);
  if (mx) xSemaphoreGive(mx);
  return n;
}

static bool lee(Preferences &p, const char *key, std::unique_ptr<uint8_t[]> &d, size_t &len) {  // entero
  for (int i = 0; i < TRIES; i++) {
    len = p.getBytesLength(key);
    d.reset(len ? new (std::nothrow) uint8_t[len] : nullptr);
    if (d && p.getBytes(key, d.get(), len) == len) return true;
  }
  return false;
}

void blobRepair() {
  if (!mx) mx = xSemaphoreCreateMutex();  // al empezar setup(): aun no hay otra tarea
  memset(mias, 0, sizeof(mias));
  Copia found[8];  // una por tarea que escribe, o sea 2. Las que no se vean aqui no se pisan (putSafe)
  int n = busca(found, 8);
  while (n-- > 0) {
    const char *copy = found[n].key;
    Preferences p;
    bool ok = false;
    for (int i = 0; i < TRIES && !ok; i++) ok = p.begin(found[n].ns, false);
    if (!ok) continue;
    size_t len = 0;
    std::unique_ptr<uint8_t[]> d;  // se libera aunque un corte de prueba salga por excepcion
    if (lee(p, copy + 1, d, len)) p.remove(copy);  // el corte fue antes de quitar la vieja, o ya al final: vale la que hay
    else {
      ok = lee(p, copy, d, len);
      if (ok) p.remove(copy + 1);  // si esta, no se deja leer: que no quite sitio
      ok = ok && finish(p, copy, d.get(), len);
      Serial.printf(ok ? "nvs: \"%s\" se quedo a medias en un corte, recuperado\n"
                       : "nvs: \"%s\" se quedo a medias en un corte y no se pudo poner: sigue la copia\n", copy + 1);
    }
    p.end();
  }
}
