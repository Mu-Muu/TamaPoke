#include "blobsafe.h"
#include <Arduino.h>
#include <nvs.h>
#include <memory>

static bool same(Preferences &p, const char *key, const void *d, size_t n) {
  void *was = malloc(n);
  bool si = was && p.getBytes(key, was, n) == n && !memcmp(was, d, n);
  free(was);
  return si;
}

// escribir y leer lo escrito: tras un corte a medias la NVS puede escribir encima de restos y decir que bien
static bool put(Preferences &p, const char *key, const void *d, size_t n) {
  return p.putBytes(key, d, n) == n && same(p, key, d, n);
}

// la copia ("~clave") ya esta entera y la clave no: ponerla y quitar la copia
static size_t finish(Preferences &p, const char *copy, const void *d, size_t n) {
  for (int i = 0; i < 3; i++)
    if (put(p, copy + 1, d, n)) {
      p.remove(copy);
      return n;
    }
  p.remove(copy);  // cabia la vieja, que ya no esta: no deberia llegar aqui
  return p.putBytes(copy + 1, d, n);
}

size_t blobPut(Preferences &p, const char *key, const void *d, size_t n) {
  size_t was = p.getBytesLength(key);
  if (was < n) return p.putBytes(key, d, n);  // nuevo, o mas largo que el de antes de una actualizacion: directo
  if (was == n && same(p, key, d, n)) return n;  // sin cambios no se toca la flash (putBytes hace lo mismo)
  char copy[16];
  snprintf(copy, sizeof(copy), "~%s", key);
  if (!put(p, copy, d, n)) return 0;
  p.remove(key);
  return finish(p, copy, d, n);
}

void blobRepair() {
  struct { char ns[16], key[16]; } found[8];  // una por tarea que escribe, o sea 2
  int n = 0;
  nvs_iterator_t it = nullptr;
  for (esp_err_t e = nvs_entry_find(NVS_DEFAULT_PART_NAME, nullptr, NVS_TYPE_BLOB, &it); e == ESP_OK && n < 8; e = nvs_entry_next(&it)) {
    nvs_entry_info_t i;
    nvs_entry_info(it, &i);
    if (i.key[0] != '~') continue;
    strcpy(found[n].ns, i.namespace_name);
    strcpy(found[n++].key, i.key);
  }
  nvs_release_iterator(it);
  while (n--) {
    const char *copy = found[n].key;
    Preferences p;
    if (!p.begin(found[n].ns, false)) continue;
    if (p.getBytesLength(copy + 1)) p.remove(copy);  // el corte fue antes de quitar la vieja, o ya al final: vale la que hay
    else {
      size_t len = p.getBytesLength(copy);
      std::unique_ptr<uint8_t[]> d(new (std::nothrow) uint8_t[len]);  // se libera aunque un corte de prueba salga por excepcion
      if (d && p.getBytes(copy, d.get(), len) == len) {
        finish(p, copy, d.get(), len);
        Serial.printf("nvs: \"%s\" se quedo a medias en un corte, recuperado\n", copy + 1);
      }
    }
    p.end();
  }
}
