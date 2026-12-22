#include "tripsave.h"
#include <Arduino.h>
#include <Preferences.h>
#include <nvs.h>
#include <string.h>
#include "blobsafe.h"

static uint8_t sinLeer = 0;  // NO_*: bloques que estan y no se han podido leer: escribir encima los borraria

// solo quedaba la copia de un corte (blobsafe.h), ya leida: ponerla en su clave. La segunda vez comprueba lo escrito
static bool repon(const char *key, const char *copia, const void *d, size_t n) {
  Preferences p;
  if (!p.begin("tamapoke", false)) return false;
  bool ok = blobPut(p, key, d, n) == n && blobPut(p, key, d, n) == n;
  if (ok) p.remove(copia);
  p.end();
  return ok;
}

// un bloque de sinLeer. Deja de estarlo si se lee, o si no hay: ni la clave ni su copia, y sin otro error (getBytesLength
// da 0 con cualquiera). Si no mide n, tampoco se toca. Al arrancar no se escribe: si solo hay copia, queda sin leer
static bool leeBloque(nvs_handle_t h, const char *key, void *d, size_t n, uint8_t bit, bool arranca) {
  if (!(sinLeer & bit)) return false;
  char copia[16];
  snprintf(copia, sizeof(copia), "~%s", key);
  size_t hay = 0;
  esp_err_t e = nvs_get_blob(h, key, nullptr, &hay);
  const bool solo = e == ESP_ERR_NVS_NOT_FOUND;
  if (solo) e = nvs_get_blob(h, copia, nullptr, &hay);
  bool si = e == ESP_OK && hay == n && !(solo && arranca) && nvs_get_blob(h, solo ? copia : key, d, &hay) == ESP_OK;
  if (si && solo) si = repon(key, copia, d, n);
  if (si || e == ESP_ERR_NVS_NOT_FOUND) sinLeer &= ~bit;
  return si;
}

// un trozo del libro: N sitios desde FROM, tal cual a la NVS
template <int FROM, int N> struct Trozo {
  uint8_t ver = TRAVEL_VER;
  uint8_t been[N / 8] = {}, stamp[N / 8] = {}, lap[N / 8] = {};
  Trozo() {}
  explicit Trozo(const TravelBook &b) {
    memcpy(been, b.been + FROM / 8, sizeof(been));
    memcpy(stamp, b.stamp + FROM / 8, sizeof(stamp));
    memcpy(lap, b.lap + FROM / 8, sizeof(lap));
  }
  void lee(nvs_handle_t h, const char *key, TravelBook &b, uint8_t bit, bool arranca) {
    if (!leeBloque(h, key, this, sizeof(*this), bit, arranca) || !ver) return;
    memcpy(b.been + FROM / 8, been, sizeof(been));
    memcpy(b.stamp + FROM / 8, stamp, sizeof(stamp));
    memcpy(b.lap + FROM / 8, lap, sizeof(lap));
  }
};
typedef Trozo<0, 256> Libro1;
typedef Trozo<256, TRAVEL_MAX - 256> Libro2;
static_assert(sizeof(Libro1) == 97 && sizeof(Libro2) == 319, "van tal cual a la NVS");

bool tripStore(const TravelState &s, const TravelBook &b, bool book) {
  Preferences p;
  if (!p.begin("tamapoke", false)) return sinLeer == NO_NADA;
  bool ok = true;
  auto pon = [&](const char *key, const void *d, size_t n, uint8_t bit) { if (!(sinLeer & bit)) ok &= blobPut(p, key, d, n) == n; };
  pon("trip", &s, sizeof(s), NO_TRIP);
  if (book && travelKnown(s)) {
    const Libro1 uno(b);
    const Libro2 dos(b);
    pon("tripbook", &uno, sizeof(uno), NO_UNO);
    bool hay = false;  // con mirar been basta: sin visita no hay sello ni vuelta
    for (uint8_t x : dos.been) hay |= x != 0;
    if (hay) pon("tripbook2", &dos, sizeof(dos), NO_DOS);
  }
  p.end();
  return ok;
}

static bool carga(TravelState &s, TravelBook &b, bool arranca) {  // los de sinLeer; los demas, como si no estuvieran
  uint8_t rs[sizeof(s)];
  size_t ns = 0;
  TravelBook rb;
  nvs_handle_t h;
  // siempre despues de pet.begin(), que lo abre para escribir: en una placa nueva lo crea, y sin crear no se abre para leer
  if (nvs_open("tamapoke", NVS_READONLY, &h) == ESP_OK) {
    if (leeBloque(h, "trip", rs, sizeof(rs), NO_TRIP, arranca)) ns = sizeof(rs);
    Libro1().lee(h, "tripbook", rb, NO_UNO, arranca);
    Libro2().lee(h, "tripbook2", rb, NO_DOS, arranca);
    nvs_close(h);
  }
  return travelLoad(s, b, rs, ns, &rb, sizeof(rb), TRAVEL_MAX);
}

bool tripFetch(TravelState &s, TravelBook &b) {
  sinLeer = NO_NADA;
  const bool falta = carga(s, b, true);
  if (sinLeer) Serial.printf("viaje: %u sin leer (1 trip, 2 tripbook, 4 tripbook2): no se guarda hasta que se lea\n", sinLeer);
  return falta;
}

uint8_t tripReread(TravelState &s, TravelBook &b) {
  if (!sinLeer) return 0;
  const uint8_t antes = sinLeer;
  TravelState s2;
  TravelBook b2;
  carga(s2, b2, false);
  if (antes & ~sinLeer & NO_TRIP) s = s2;  // sin leerlo no se sale de casa (tripDepart): en s no habia nada
  for (size_t i = 0; i < sizeof(b.been); i++) b.been[i] |= b2.been[i], b.stamp[i] |= b2.stamp[i], b.lap[i] |= b2.lap[i];
  return sinLeer;
}
