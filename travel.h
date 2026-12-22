// El viaje: cada mañana a las 7 un sitio nuevo, la vuelta a casa, el tiempo que hace alli, las cosas que se ven,
// los sellos y que nace de un huevo segun donde se puso. Solo cuentas: ni pantalla, ni flash, ni red.
#pragma once
#include <stddef.h>
#include <stdint.h>

// ---- los sitios (places_data.h, generado; o los de la tarjeta, tripdata.h) ----
#define TRAVEL_MAX 1104  // sitios que caben en el libro (como se guarda: tripsave.h)
#define TRAVEL_HOME -1   // en casa: no es ningun sitio
enum : uint8_t { PLK_TOWN, PLK_NATURE, PLK_LANDMARK };
enum : uint8_t { GR_MEADOW, GR_TOWN, GR_SHORE, GR_MOUNTAIN, GR_CAVE, GR_FOREST, GR_CITY, GR_RUINS, GR_INDOOR, GR_SEA, GR_SNOW, GR_FARM,
                 GR_VOLCANO, GR_DESERT, GR_SWAMP, GR_SKY };
enum : uint8_t { CLI_MILD, CLI_FOGGY, CLI_TROPIC, CLI_INDOOR, CLI_DRY, CLI_COLD, CLI_SNOWY, CLI_HOT, CLI_RAINY, CLI_STORMY, CLI_COUNT };
enum : uint8_t { WA_NONE, WA_SEA, WA_LAKE, WA_RIVER, WA_FALLS, WA_POND, WA_SPA, WA_CAVE, WA_FOUNTAIN };
struct TravelPlace {
  const char *id, *zh, *en;  // id: el nombre de sus ficheros
  uint8_t zone, region;      // zona del mapa (1-10) y region de la Pokedex que la abre (0-8)
  uint8_t kind, ground, climate, water, fountain;
  uint8_t types[3];  // tipos que viven alli (TY_*; 0xFF: no hay mas)
};
int travelPlaces();                          // cuantos hay
const TravelPlace *travelPlace(int16_t i);   // nullptr si no existe
const TravelPlace *travelBoard(int &n);      // los de la placa, haya o no otra tabla
void travelUse(const TravelPlace *t, int n);  // otra tabla (tripdata.h), que sigue siendo de quien llama; nullptr: la de la placa

// ---- lo guardado: el estado, tal cual (los campos nuevos, siempre detras), y el libro (tripsave.h) ----
#define TRAVEL_VER 1
enum : uint8_t { TRIP_HOME, TRIP_AWAY, TRIP_BACK };  // en casa; de viaje; de viaje, y a las 7 en casa
struct TravelState {
  uint8_t ver = TRAVEL_VER;
  uint8_t mode = TRIP_HOME;
  int16_t place = TRAVEL_HOME;  // donde esta; en casa, el ultimo sitio (para no repetirlo al salir)
  uint16_t day = 0;   // dia por el que va: el siguiente que empiece, se mueve
  uint16_t last = 0;  // dia en que se movio: si el reloj va y vuelve, ese dia no se mueve otra vez
  uint8_t card = 0;   // 1: la tarjeta de llegada, sin cerrar (lo baja la pantalla, y guarda)
  uint8_t seen[2] = { 0xFF, 0xFF };  // las cosas de hoy (SCN_*) ya vistas
  uint8_t inked = 0;  // 1: hoy ya toco lo que distingue al sitio (la animacion del sello, una al dia)
};
static_assert(sizeof(TravelState) == 12, "TravelState va tal cual a la NVS");
struct TravelBook {
  uint8_t ver = TRAVEL_VER;
  uint8_t been[(TRAVEL_MAX + 7) / 8] = {};   // sitios donde ha estado
  uint8_t stamp[(TRAVEL_MAX + 7) / 8] = {};  // los que tienen sello
  uint8_t lap[(TRAVEL_MAX + 7) / 8] = {};    // y los de esta vuelta: no se repite hasta pasar por todos
};
// rs y rb: lo leido (nullptr o 0 bytes si no hay). Lo que no vale empieza de cero: en casa y sin sellos.
// Al guardar, el estado antes que el libro: si se corta en medio, aqui se arregla.
// top: el primer numero de sitio que ya no vale. Al arrancar, TRAVEL_MAX: la tabla puede estar corta (sin leer)
// true: el toque de hoy (inked) estaba guardado y su sello no: ya esta puesto en b, y hay que guardarlo
bool travelLoad(TravelState &s, TravelBook &b, const void *rs, size_t ns, const void *rb, size_t nb, int top);
// false: su sitio no esta en la tabla (sin leer). No se mueve solo, y su libro no se guarda (tripStore)
static inline bool travelKnown(const TravelState &s) { return s.place < travelPlaces(); }
static inline bool travelBit(const uint8_t *bits, int i) { return bits[i >> 3] >> (i & 7) & 1; }

// ---- el viaje ----
// el dia empieza a las 7:00 (hora local)
static inline uint16_t travelDayOf(uint32_t local) { return local < 25200 ? 0 : (uint16_t)((local - 25200) / 86400); }
struct TravelEnv {
  uint32_t local = 0;  // hora local; 0 = no se sabe, y entonces no se mueve nadie
  uint32_t seed = 0;   // de la placa (la MAC): cada una va a un sitio
  uint8_t open = 1;    // regiones abiertas (1-9)
  bool (*art)(int16_t place) = nullptr;  // hay dibujo de ese sitio? nullptr: no hay dibujos (o no valen)
  uint8_t bdayM = 0, bdayD = 0;
};
enum : uint8_t { TV_NONE, TV_SAVE, TV_PLACE, TV_HOME };  // nada; guardar; llego a un sitio; llego a casa (guardar)
uint8_t travelTick(TravelState &s, TravelBook &b, const TravelEnv &e);  // a menudo: se mueve si toca
// los botones; true: guardar. Salir es en el acto, y no se puede sin hora o sin ningun sitio con dibujo
bool travelDepart(TravelState &s, TravelBook &b, const TravelEnv &e);
bool travelGoHome(TravelState &s, uint32_t local);  // llega a las 7:00 siguientes
bool travelKeepGoing(TravelState &s);               // se arrepiente antes de llegar
// el sitio que hay que enseñar, o TRAVEL_HOME: en casa, o si falta su dibujo
int16_t travelAt(const TravelState &s, const TravelEnv &e);
bool travelStamp(const TravelState &s, TravelBook &b, const TravelEnv &e);  // true: sello nuevo (guardar el libro)

// ---- el tiempo de alli (WX_*): sale del clima y la estacion, igual en todas las placas ----
uint8_t travelWeather(int16_t place, uint32_t local);  // cambia como mucho a las 12, 17, 20 y 7 h. En casa: WX_UNKNOWN

// ---- cosas que se ven: una o dos al dia en cada sitio, cuando se cumple lo suyo ----
enum : uint8_t { SCN_RAINBOW, SCN_SNOW, SCN_AURORA, SCN_METEOR, SCN_MOON, SCN_FIREFLIES, SCN_PETALS, SCN_LEAVES, SCN_FISH, SCN_BIRDS,
                 SCN_ECHO, SCN_LANDMARK, SCN_COUNT, SCN_NONE = 0xFF };
uint8_t travelSceneSecs(uint8_t sc);  // lo que dura
uint8_t travelScenes(int16_t place, uint16_t day, uint8_t out[2]);  // las de ese dia: 1 o 2
uint8_t travelScene(const TravelState &s, const TravelEnv &e, uint8_t phase);  // la que puede salir ya (phase: PH_*), o SCN_NONE;
                                                                               // con preguntar una vez por segundo sobra
void travelSceneDone(TravelState &s, uint8_t sc);  // vista: no vuelve a salir hoy (guardar)

// ---- que nace de un huevo ----
// La mitad, de los tipos que viven alli; 30 %, de la region del sitio; 20 %, cualquiera de las abiertas (un grupo
// vacio pasa su parte al siguiente). Cada cosa que le va -tipo, tiempo, hora- dobla sus papeletas. En casa, un
// solo grupo. Cuenta donde, con que tiempo y a que hora se PUSO el huevo.
struct EggAsk {
  uint8_t tier;   // R_COMUN..R_LEGENDARIO; 0: de cualquiera de las tres (fosil)
  int16_t place;  // o TRAVEL_HOME
  uint8_t wx;     // WX_*; en casa, el de verdad
  uint8_t hour;   // TM_* (personaHour)
  uint8_t open;   // regiones abiertas
  bool (*can)(int16_t dex, void *ctx);  // puede salir esa? (sin registrar, no repetida...); nullptr: todas
  void *ctx;
};
struct EggRings { uint8_t pct[3]; uint32_t sum[3]; };  // lo que le toca a cada grupo y sus papeletas
EggRings travelEggRings(const EggAsk &q);
float travelEggOdds(const EggAsk &q, const EggRings &r, int16_t dex);  // 0..1
int16_t travelEggPick(const EggAsk &q, uint32_t rnd);                  // rnd: 32 bits al azar; 0 si no puede ninguna
int travelEggPreview(const EggAsk &q, uint32_t salt, int16_t out[3]);  // las 3 mas faciles (los empates, segun salt); cuantas hay
