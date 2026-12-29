#pragma once
#include <Arduino.h>
#include <Preferences.h>
#include <stddef.h>  // offsetof

// 1 tick = 1 minuto de juego. Baja este valor para probar mas rapido
// (p. ej. 5000UL = las estadisticas caen 12x mas rapido).
#define PET_TICK_MS 60000UL
// Nivel (issue #8): va con la evolucion. En cada etapa sube hasta el nivel de evolucion de la
// especie (el de los juegos: Bulbasaur 16, Ivysaur 32) justo a la edad en que le toca
// evolucionar; si no evoluciona entonces, y en las formas finales, +1 cada LEVEL_SLOW_MIN.
// Ver levelOf.
#define LEVEL_SLOW_MIN 240
#define LEVEL_MAX 100
#define EAT_ANIM_MS 2500UL
#define HEART_MS 1500UL
#define EVOLVE_ANIM_MS 5200UL              // animacion de evolucion (mas larga = mas epica)
#define CEREMONY_MS 10000UL                // duracion de la despedida en pantalla
#define FAREWELL_AGE_MIN (7UL * 24 * 60)   // se despide a los 7 dias de juego (en forma final)
// evolucion por edad, igual para todos: la 1a a los 3 dias, la 2a a los 5 (una
// 3a, que no existe en ninguna linea, a los 7). Cada descuido la retrasa
// EVO_MISTAKE_MIN. Ademas hay que estar bien cuidado (todo >= 40).
#define EVO1_AGE_MIN (3UL * 24 * 60)
#define EVO2_AGE_MIN (5UL * 24 * 60)
#define EVO3_AGE_MIN (7UL * 24 * 60)
#define EVO_MISTAKE_MIN 120
#define RUNAWAY_TICKS 60                   // se escapa tras 1 h con TODO a cero
#define SICK_MISTAKE_MIN 120               // enfermo sin medicina: un descuido cada 2 h
#define MISTAKE_COOLDOWN_MIN 60            // el mismo descuido cuenta como mucho una vez por hora
#define SELF_MED_MIN 10                    // enfermo y despierto 10 min: se toma una de la mochila solo
// con corriente y sin que nadie lo atienda, se cuida solo, pero solo hasta la
// mitad: cuando algo baja de AUTO_CARE_FROM lo sube a AUTO_CARE_LEVEL. Una cosa
// por minuto (comer, lavarse, descansar, jugar)
#define AUTO_CARE_LEVEL 50
#define AUTO_CARE_FROM 40
// Tamano de la Pokedex. pet.h no incluye dex.h (son tablas estaticas grandes
// y se duplicarian en cada .cpp), asi que va aqui y pet.cpp comprueba que
// coincide con DEX_COUNT.
#define PET_DEX_MAX 1025
#define PET_DEX_BYTES ((PET_DEX_MAX + 7) / 8)

// milisegundos que faltan hasta `deadline` (0 si ya paso, o si deadline==0:
// "temporizador inactivo"). Todos los temporizadores del juego (dialogos,
// animaciones) se guardan como un instante absoluto "deadline = millis() +
// duracion" y se comparaban con millis() < deadline / millis() > deadline;
// eso se rompe cuando millis() da la vuelta a los ~49,7 dias de uptime. La
// resta sin signo, reinterpretada como con signo, es segura frente a esa
// vuelta mientras el intervalo real sea muy inferior a ~24,8 dias (aqui el
// temporizador mas largo son ~12 s), sin cambiar como se guarda el deadline.
static inline uint32_t timeLeft(uint32_t deadline) {
  if (!deadline) return 0;
  int32_t left = (int32_t)(deadline - millis());
  return left > 0 ? (uint32_t)left : 0;
}

// ceremonias de fin de ciclo (COLLECT: se va a la granja, final neutro)
enum : uint8_t { CER_NONE = 0, CER_FAREWELL, CER_RUNAWAY, CER_RELEASE, CER_COLLECT };
// por que no puede evolucionar ahora (Pet::evoBlock): huevo o en una ceremonia, forma final,
// aun no tiene la edad, alguna necesidad bajo 40, sus formas estan en la granja, dormido
enum : uint8_t { EVO_OK = 0, EVO_BUSY, EVO_FINAL, EVO_WAIT, EVO_NEEDS, EVO_FARM, EVO_ASLEEP };

// Tienda y mochila (del jugador: duran entre compañeros). Los puntos se ganan
// jugando al ajedrez (ver chess.h); la comida basica, el baño y dormir son gratis.
enum : uint8_t {
  ITEM_CANDY = 0, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
  ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND,
  ITEM_POTION_HATCH,  // pocion de incubar (en el hueco de la de evolucion): un dia menos a un huevo del nido
  ITEM_MEGA_STONE,  // piedra megaevolucion (tambien la da una prueba deportiva ganada al dia)
  // del ocio (fun.h): no se venden. Frutas: +FRUIT_GAIN a una capacidad (la dorada, a las tres)
  ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD,
  ITEM_FISH,        // comida que llena mucho
  ITEM_PEARL,       // le alegra del todo
  ITEM_MEGA_SHARD,  // SHARDS_PER_STONE hacen una piedra megaevolucion (solas)
  ITEM_EGG_WATER, ITEM_EGG_FOSSIL,
  ITEM_POTION_END,  // pocion de resistencia: no se vende (ocio y hierba); al final por la mochila guardada
  ITEM_MINT,        // menta (issue #19): otro caracter al azar. Se vende; al final por la mochila guardada
  ITEM_SHINY_CANDY, // caramelo shiny: el compañero sale shiny ya. Se vende; al final por la mochila guardada
  ITEM_COUNT
};
// lo que se vende, en el orden de la tienda y de la pagina de la mochila (6 filas de 2)
static const uint8_t SHOP_LIST[] = { ITEM_CANDY, ITEM_MEDICINE, ITEM_POTION_STR, ITEM_POTION_SPD, ITEM_SHINY_CHARM,
                                     ITEM_EGG_COMMON, ITEM_EGG_RARE, ITEM_EGG_LEGEND, ITEM_POTION_HATCH,
                                     ITEM_MEGA_STONE, ITEM_MINT, ITEM_SHINY_CANDY };
#define SHOP_COUNT ((int)(sizeof(SHOP_LIST) / sizeof(SHOP_LIST[0])))
#define FUN_ITEM0 ITEM_FRUIT_STA          // los del ocio: la pagina "cosecha" de la mochila
#define FUN_ITEMS (ITEM_POTION_END + 1 - FUN_ITEM0)  // la menta y el caramelo shiny no: van con lo de la tienda
// un precio por objeto (0: no se vende); los que no son 0, los de SHOP_LIST
static const uint16_t ITEM_PRICE[] = { 2, 3, 5, 5, 50, 10, 50, 300, 20, 150,  // los de la tienda
                                       0, 0, 0, 0, 0, 0, 0, 0, 0, 0,            // del ocio y la hierba
                                       50, 500 };                              // la menta y el caramelo shiny
static_assert(sizeof(ITEM_PRICE) / sizeof(ITEM_PRICE[0]) == ITEM_COUNT, "falta el precio de algun objeto");
// premios escondidos en la hierba de la principal: uno al dia (poco), uno a la semana (de lunes
// a domingo, algo mejor) y uno al mes (bueno). Sale el de mas valor que quede; no dan puntos
enum : uint8_t { GRASS_NONE = 0, GRASS_DAY, GRASS_WEEK, GRASS_MONTH };
struct GrassPrize {
  uint8_t item, qty;
  uint8_t item2;  // un segundo objeto (0xFF = no hay)
};
// regalos por ganar un gimnasio o la liga con un amigo
enum : uint8_t { COOP_NEW = 0, COOP_HAD, COOP_NOT_YET };
#define COOP_GIFTS_PER_DAY 3  // si es la primera victoria de los dos, no cuenta
struct CoopPrize {
  uint8_t item[2] = { 0xFF, 0xFF };
  uint8_t n = 0;
  bool capped = false;
};
// megaevolucion (mega.h): una piedra la da durante un dia y luego vuelve a su forma
#define MEGA_SECONDS (24UL * 3600)
enum : uint8_t { MEGA_OK = 0, MEGA_NO_FORM, MEGA_ALREADY, MEGA_NO_STONE, MEGA_BUSY };
// tipos de huevo (ITEM_EGG_COMMON + tipo) y su probabilidad (%) de salir raro y
// legendario; el resto es comun. Solo el comun mejora con el cuidado y la despedida (eggTier).
// Los del ocio: de agua (pesca: sale uno de tipo agua) y fosil (mina: un fosil).
enum : uint8_t { EGG_COMMON = 0, EGG_RARE, EGG_LEGEND, EGG_WATER, EGG_FOSSIL, EGG_KINDS };
#define EGG_BASIC 3  // los de la tienda (salen siempre en la pantalla de elegir huevo)
#define EGG_REGION EGG_KINDS  // el del premio de region: solo en el nido (en la mochila es regionEggs)
static const uint8_t EGG_RARE_PCT[EGG_KINDS] = { 14, 95, 0, 95, 0 };
static const uint8_t EGG_LEG_PCT[EGG_KINDS] = { 1, 5, 100, 5, 0 };
static const uint8_t EGG_DAYS[EGG_KINDS + 1] = { 1, 3, 7, 3, 3, 7 };  // dias en el nido
static inline uint8_t eggItem(uint8_t kind) {
  return kind == EGG_WATER ? ITEM_EGG_WATER : kind == EGG_FOSSIL ? ITEM_EGG_FOSSIL : ITEM_EGG_COMMON + kind;
}
// nido: los huevos puestos en el suelo, que se abren pasados sus dias (EGG_DAYS). El dia del juego
// empieza a las 7:00 (la hora guardada ya es la local): lo puesto de madrugada cuenta como de la vispera
#define NEST_MAX 3
static inline uint16_t travelDay(uint32_t epoch) { return epoch < 25200 ? 0 : (uint16_t)((epoch - 25200) / 86400); }
struct EggAt {  // donde se pone (travel.h: TRAVEL_HOME en casa), con que tiempo (WX_*) y a que hora (TM_*)
  int16_t place = -1;
  uint8_t wx = 0, hour = 0xFF;  // asi, sin saberlo: no cuenta
};
struct NestEgg {
  uint8_t kind, tier, shiny, region;   // EGG_*; rareza (R_*) y shiny, sorteados al ponerlo; region del premio
  uint16_t laid, ready, potion, seed;  // dias (travelDay): puesto, listo (0 = hueco libre), ultima pocion;
                                       // y un azar fijo para que la pantalla le busque sitio
  EggAt at;                            // lo nuevo, siempre detras: los nidos de antes acababan arriba (12 bytes)
};
static_assert(sizeof(NestEgg) == 16, "el nido guardado cambia de tamaño");
enum : uint8_t {
  NEST_OK = 0,
  NEST_TAPS,      // sin compañero ni granja: ha salido el huevo de siempre, el de tres toques
  NEST_FULL,      // ya hay NEST_MAX
  NEST_NO_ITEM,   // no queda en la mochila, o ese hueco del nido esta vacio
  NEST_LOCKED,    // nadie nuevo puede salir de el hasta abrir otra region: se queda donde esta
  NEST_NO_CLOCK,  // sin hora no se sabe que dia es
  NEST_WAIT,      // aun le faltan dias
  NEST_READY,     // ya esta listo: la pocion no se gasta
  NEST_TODAY,     // ya tomo la de hoy
  NEST_BUSY,      // ceremonia, expedicion u otro huevo en pantalla: el del nido espera
};
#define HATCH_PER_EVO 5  // pociones de incubar por cada una de evolucion (al actualizar y en la hierba)
#define UPDATE_EGGS 3    // huevos comunes de regalo el dia de la actualizacion
enum : uint8_t { DAY_FOUND = 1, DAY_UPDATE = 2 };  // lo que trajo openDay (bits)
// ocio (fun.h): el huerto, la expedicion, frutas al dia y la suerte del ajedrez
#define GARDEN_PLOTS 3
#define FRUITS_PER_DAY 3   // frutas que suben capacidades al dia (por pokemon); las demas solo llenan
#define FRUIT_GAIN 3
#define SHARDS_PER_STONE 10
enum : uint8_t { LUCK_NONE = 0, LUCK_PLAYED, LUCK_WON };
enum : uint8_t { FRUIT_UP = 0, FRUIT_FULL, FRUIT_MAXED, FRUIT_NO };  // lo que hizo comerse una fruta
// libro de puntos: de donde vienen (ajedrez, pasos, hockey, lo demas: region, granja) y en
// que se gastan (tienda y complementos, ocio), por semanas de lunes a domingo
enum : uint8_t { PT_CHESS = 0, PT_STEPS, PT_HOCKEY, PT_REWARD, PT_OTHER, PT_SHOP, PT_FUN, PT_KINDS };
// practica de hockey (SuperDeker): un Atajo del movil manda los minutos (phonesteps.h).
// Un punto cada HOCKEY_MIN_PER_PT minutos del dia, como mucho HOCKEY_PTS_MAX al dia
#define HOCKEY_MIN_PER_PT 5
#define HOCKEY_PTS_MAX 6
// premio de casa: un Atajo del movil de un padre manda puntos (de 0 a REWARD_PTS_REQ cada vez, 0 no
// da nada; phonesteps.h); sin tope al dia ni por vez pequeño (issue #13: lo decide el padre)
#define REWARD_PTS_REQ 100
struct PtsWeek {
  uint16_t week;                   // (dia + 3) / 7: semanas que empiezan en lunes
  uint16_t dayIn[7], dayOut[7];    // por dia (0 = lunes): ganados y gastados
  uint16_t cat[PT_KINDS];          // por origen / destino
  uint16_t wins;                   // partidas de ajedrez ganadas
};
static inline uint16_t ptWeekOf(uint32_t day) { return (uint16_t)((day + 3) / 7); }
static inline uint8_t ptWeekday(uint32_t day) { return (uint8_t)((day + 3) % 7); }  // 0 = lunes
#define POTION_GAIN 5      // cada pocion de fuerza/velocidad
// Capacidades (no hay combates): cada una de 0 a 100, cuida algo y en las pruebas (sport.h)
// ayuda con los stats de la especie que le tocan.
//   fuerza (trAtk, pocion de fuerza): la energia baja hasta un 50% mas despacio; ataque
//   velocidad (trSpe, pocion de velocidad): el animo baja hasta un 50% mas despacio; velocidad
//   resistencia (trDef, cuidandolo bien y su pocion, que no se vende): hasta un 60% menos de
//   enfermar; PS y defensa
// Las rebajas son de verdad en minutos: con 50, uno de cada cuatro no baja.
#define RES_GROW_MIN 180   // resistencia: +1 por cada 3 h seguidas bien cuidado (despierto, o de
                           // dia con la pantalla apagada)
#define START_POINTS 10    // puntos al empezar
// completar la pokedex de una region (todas sus especies criadas alguna vez):
// puntos, corona en la pokedex y un huevo legendario shiny de esa region
#define REGION_REWARD_PTS 200
#define EASY_REGION_REG 10  // regiones faciles: con 10 registradas de una se abre la siguiente
// pasos (steps.h, con el acelerometro; tambien con la pantalla apagada, pero no con
// la placa apagada del todo): un punto por cada
// STEP_PTS_EVERY, como mucho STEP_PTS_MAX al dia; al llegar a STEP_JOY_AT, el
// compañero se alegra (paseo)
#define STEP_PTS_EVERY 1000
#define STEP_PTS_MAX 5
#define STEP_JOY_AT 3000
#define STEP_BONUS_AT 10000  // y al llegar a 10000 en el dia, STEP_BONUS_PTS mas (una vez)
#define STEP_BONUS_PTS 10
// el tiempo de fuera que siente el compañero (lo pone el sketch con el real)
enum : uint8_t { PW_NONE = 0, PW_RAIN, PW_SNOW, PW_SUN };
// caracter del individuo (se sortea al nacer; una menta lo cambia): una necesidad le baja un poco
// mas rapido y su cuidado favorito rinde mas. NAT_EASY no tiene manias.
enum : uint8_t { NAT_EASY = 0, NAT_GLUTTON, NAT_PLAYFUL, NAT_TIDY, NAT_LAZY, NAT_COUNT };
// complementos (del jugador: se compran una vez y se los pone el compañero que haya)
enum : uint8_t { ACC_BOW = 0, ACC_FLOWER, ACC_CAP, ACC_WITCH, ACC_TOPHAT, ACC_CROWN, ACC_COUNT };
static const uint16_t ACC_PRICE[ACC_COUNT] = { 15, 15, 25, 30, 40, 80 };
// cosecha de la granja: cada mañana (desde HARVEST_FROM_MIN) un punto por cada
// HARVEST_PER compañeros guardados, como mucho HARVEST_MAX; y a veces una chuche
// o una medicina. Poco a proposito: los puntos se ganan sobre todo con el ajedrez.
#define HARVEST_PER 5
#define HARVEST_MAX 3
#define HARVEST_FROM_MIN (7 * 60)
// de noche se duerme solo si nadie le apaga la luz (y se despierta por la mañana)
#define NIGHT_SLEEP_MIN (23 * 60)
#define NIGHT_WAKE_MIN (7 * 60)

// Un individuo congelado en la granja: todo lo que es SUYO (especie, genes,
// estado, edad...). Lo del jugador (racha, pokedex, records) no va aqui.
// Se escribe tal cual en la SD (/farm/fNNNN.bin); PET_REC_VER cambia si cambia
// la estructura.
#define PET_REC_VER 5  // 2: + bornEpoch, 3: + farmEpoch, 4: + evoluciones, 5: + megaUntil
struct PetRec {
  uint8_t ver;
  uint8_t shiny, fullness, joy, energy, hygiene, poops, weight;
  int16_t speciesId;
  uint8_t geneAtk, geneDef, geneSpe, trAtk, trDef, trSpe;
  uint8_t nature, careMistakes, bond, sick;  // nature: v2 (en v1 era la baya favorita)
  uint16_t sickMinutes, medals, evoDeclinedLv;
  uint32_t ageMinutes, farDeclinedAge;
  char nick[12];
  uint32_t bornEpoch;  // v2
  uint32_t farmEpoch;  // v3: hora local a la que entro en la granja (0 = no se sabe)
  uint8_t evoCount, evoBoost;  // v4: veces que ha evolucionado; pocion tomada
  uint8_t fruitCnt, fruitDay8;  // frutas de hoy en la granja (dia % 256); antes relleno a 0
  uint32_t megaUntil;  // v5: hora local en que termina la forma mega
};
#define PET_REC_V1_SIZE offsetof(PetRec, bornEpoch)
#define PET_REC_V2_SIZE offsetof(PetRec, farmEpoch)
#define PET_REC_V3_SIZE offsetof(PetRec, evoCount)
#define PET_REC_V4_SIZE offsetof(PetRec, megaUntil)

bool recIsMega(const PetRec &r, uint32_t now);
// ¿el mismo individuo? (el de la granja puede ser la copia que dejo un corte: ver hatchNest)
static inline bool sameMon(const PetRec &a, const PetRec &b) {
  return a.speciesId == b.speciesId && a.bornEpoch == b.bornEpoch && a.geneAtk == b.geneAtk &&
         a.geneDef == b.geneDef && a.geneSpe == b.geneSpe;
}

// En la granja tambien crece, sano, pero mas despacio que criado por el jugador (y sin
// evolucionar: eso lo ve el jugador al sacarlo): FARM_YOUNG_DIV veces mientras no tiene la edad
// de su siguiente evolucion, y FARM_GROWTH_DIV despues y en las formas finales
#define FARM_GROWTH_DIV 10
#define FARM_YOUNG_DIV 3
// hora local de la actualizacion que trajo el nido (la pone openDay): hasta entonces todos crecian a
// 1/FARM_GROWTH_DIV, y asi se sigue contando. 0: partida de antes, aun sin pasar; 1: nueva, aun sin hora
extern uint32_t gUpdateAt;
// edad (minutos) de uno de la granja a la hora local `now`
uint32_t farmAge(int16_t dex, uint8_t evoCount, uint32_t ageMinutes, uint32_t farmEpoch, uint32_t now);
// nivel de un individuo (especie, veces que ha evolucionado y edad en minutos de juego): el
// del compañero y el de la granja. La etapa es la del individuo, no la de la especie: un
// Pikachu o un Snorlax que salen del huevo empiezan en el 1 aunque tengan forma anterior
uint16_t levelOf(int16_t dex, uint8_t evoCount, uint32_t ageMinutes);
// primera edad con ese nivel (UINT32_MAX si no llega en 60 dias)
uint32_t ageForLevel(int16_t dex, uint8_t evoCount, uint16_t level);

// una pagina del album de recuerdos: como acabo cada compañero (SD /memoir.bin)
#define MEM_REC_VER 1
struct MemRec {
  uint8_t ver, endType, shiny, bond;  // endType: CER_FAREWELL / RUNAWAY / RELEASE / COLLECT
  int16_t speciesId;
  uint16_t level, medals;
  uint32_t bornEpoch, endEpoch;        // hora local; 0 = no se sabe
  char nick[12];
};

enum PetMood : uint8_t { MOOD_HAPPY, MOOD_SAD, MOOD_EATING, MOOD_SLEEPING };
enum : uint8_t { FOOD_BERRY = 0, FOOD_CANDY, FOOD_PILL };

// medallas del individuo (bitmask). El bit 3 era la de la baya favorita, que
// ya no existe: no se reutiliza, para que una ficha guardada antes (NVS o
// granja) no aparezca con una medalla nueva que no gano; se borra al cargar.
enum : uint16_t {
  MED_LV10 = 1 << 0, MED_LV20 = 1 << 1, MED_LV30 = 1 << 2,  // 20 y 30: antes 25 y 50 (nivel a 1/h)
  MED_RETIRED = 1 << 3, MED_STREAK7 = 1 << 4, MED_BOND = 1 << 5,
  MED_FINAL = 1 << 6, MED_FIT = 1 << 7,
  MED_CURED = 1 << 8,      // curado con medicina
  MED_SHINY = 1 << 9,      // compañero shiny
  MED_LEGEND = 1 << 10,    // compañero legendario
  MED_STRONG = 1 << 11,    // entrenamiento de fuerza (pociones) >= MED_TRAIN_MIN
  MED_SWIFT = 1 << 12,     // entrenamiento de velocidad (pociones) >= MED_TRAIN_MIN
  MED_STREAK30 = 1 << 13,  // racha de 30 dias
  MED_CHESS = 1 << 14,     // victoria de ajedrez sincronizada con el de compañero
  MED_RECORD = 1 << 15,    // record de ajedrez (rating, tacticas o rush) con el de compañero
};
#define MED_COUNT 15       // en la ficha (sin la retirada)
#define MED_TRAIN_MIN 50
// medalla i de la ficha (0..MED_COUNT-1) -> su bit (se salta el retirado)
static inline uint16_t medalBit(int i) { return (uint16_t)(1u << (i < 3 ? i : i + 1)); }

// La NVS de la partida. La libreria da el valor por defecto igual si no hay clave que si no la pudo leer, y al guardar se
// pisaba lo que habia. Aqui se reintenta y, si no hay manera, esa clave no se escribe hasta otro arranque (como en
// tripsave.cpp). Si no esta, o es de otro tipo o tamaño, vale el valor por defecto, como siempre
class PetPrefs : public Preferences {
public:
  bool begin(const char *n, bool ro) { return abierta = Preferences::begin(n, ro); }
  bool getBool(const char *k, bool def);
  uint8_t getUChar(const char *k, uint8_t def);
  int8_t getChar(const char *k, int8_t def);
  int16_t getShort(const char *k, int16_t def);
  uint16_t getUShort(const char *k, uint16_t def);
  int32_t getInt(const char *k, int32_t def);
  uint32_t getUInt(const char *k, uint32_t def);
  size_t getBytes(const char *k, void *d, size_t n);
  size_t getString(const char *k, char *d, size_t n);
  size_t putBool(const char *k, bool v) { return deja(k) && cuenta(k, Preferences::putBool(k, v)); }
  size_t putUChar(const char *k, uint8_t v) { return deja(k) && cuenta(k, Preferences::putUChar(k, v)); }
  size_t putShort(const char *k, int16_t v) { return deja(k) && cuenta(k, Preferences::putShort(k, v)); }
  size_t putUShort(const char *k, uint16_t v) { return deja(k) && cuenta(k, Preferences::putUShort(k, v)); }
  size_t putInt(const char *k, int32_t v) { return deja(k) && cuenta(k, Preferences::putInt(k, v)); }
  size_t putUInt(const char *k, uint32_t v) { return deja(k) && cuenta(k, Preferences::putUInt(k, v)); }
  size_t putString(const char *k, const char *v) { return deja(k) && cuenta(k, Preferences::putString(k, v) || !*v); }  // vacio da 0
  bool putBlob(const char *k, const void *d, size_t n);

  bool sinLeer(const char *k) const;             // esta y no se ha podido leer: no se escribe
  bool cosasSinLeer() const { return cosas; }    // algo de COSAS (pet.cpp), que se guarda junto: nada de ello se escribe
  bool compaSinLeer() const;                     // algo del compañero
  void olvidaCompa();                            // ya es otro: lo que no se leyo era del de antes
  void empieza() { fallo = falloCompa = false; }              // un guardado nuevo
  bool compaEntero() const { return !falloCompa; }  // en el ultimo guardado
  bool abierta = false;

private:
  const char *mal[16];
  uint8_t nMal = 0;
  bool cosas = false;
  bool falloCompa = false;
  bool fallo = false;  // algo no se ha podido escribir en este guardado: COSAS ya no se toca, como si se fuera la luz ahi
  template <class F> bool lee(const char *k, F f);
  bool deja(const char *k) const;
  size_t cuenta(const char *k, size_t n);
};

class Pet {
public:
  // Estadisticas 0..100
  uint8_t fullness = 80;  // comida
  uint8_t joy = 80;       // felicidad
  uint8_t energy = 80;    // energia
  uint8_t hygiene = 100;  // limpieza
  uint8_t poops = 0;      // cacas en pantalla (max 3)
  uint8_t weight = 0;     // 0-100: las chuches engordan, con el tiempo se quema
  // genes (90-110%, se tiran al eclosionar) y entrenamiento (0-100)
  uint8_t geneAtk = 100, geneDef = 100, geneSpe = 100;
  uint8_t trAtk = 0, trDef = 0, trSpe = 0;
  bool shiny = false;       // variante de color rara (se sortea en el huevo)
  uint32_t ageMinutes = 0;
  int16_t speciesId = -1;      // numero de Pokedex (1-PET_DEX_MAX), -1 = huevo
  int16_t prevSpeciesId = -1;  // para la animacion de evolucion
  uint8_t careMistakes = 0;   // descuidos: cada uno retrasa la evolucion 1 nivel
  bool sleeping = false;
  // enfermedad: sale con mal cuidado (cacas, sobrepeso, alguna necesidad
  // muy baja) y se cura con una medicina. Sin curar, cada SICK_MISTAKE_MIN
  // despierto cuenta como un descuido.
  bool sick = false;
  uint16_t sickMinutes = 0;
  // granja: especies guardadas en ella (las rellena el sketch al leer la SD).
  // Ni salen de un huevo ni son destino de evolucion mientras esten ahi.
  uint8_t farmReg[PET_DEX_BYTES] = { 0 };
  // favoritos (issue #17, el corazon de la ficha de la granja): por especie y del jugador, asi
  // siguen aunque entre y salga de la granja. Salen primero al elegir (gimnasios, ocio)
  uint8_t favReg[PET_DEX_BYTES] = { 0 };
  bool fromFarm = false;  // el compañero actual es uno de la granja (sacado)
  // sin compañero: tras un final no sale huevo solo; hay que abrir uno de la
  // mochila (o sacar uno de la granja). speciesId sigue en -1, asi que isEgg()
  // es true y todas las acciones quedan bloqueadas como con el huevo.
  bool vacant = false;
  int32_t points = START_POINTS;
  uint16_t bag[ITEM_COUNT] = { 0 };
  uint16_t regionDone = 0;    // regiones con la pokedex completa (bit r, orden de regions.h)
  bool easyRegions = false;   // regiones faciles (casilla del portal Wi-Fi): setEasyRegions
  uint16_t regionEggs = 0;    // huevos legendarios shiny de region sin abrir (bit r)
  uint8_t regionJustDone = 0; // region recien completada + 1 (para celebrarlo)
  uint32_t bornEpoch = 0;     // hora local a la que salio del huevo (0 = no se sabe)
  // pasos de hoy (del jugador) y lo que ya se dio por ellos
  uint32_t stepsToday = 0, stepsDay = 0;
  uint8_t stepPts = 0;
  bool stepJoy = false;
  uint8_t nature = NAT_EASY;  // del individuo
  uint8_t evoCount = 0;       // veces que ha evolucionado este individuo
  bool evoBoost = false;      // tomo la pocion de evolucion (ya no hay): puede evolucionar ya
  uint8_t accOwned = 0;       // complementos comprados (bit ACC_*)
  uint8_t accWorn = 0;        // el que lleva puesto + 1 (0 = ninguno)
  bool autoSlept = false;     // se durmio solo de noche (se despierta solo por la mañana)
  uint32_t harvestDay = 0;    // ultimo dia de cosecha de la granja
  // de por vida (del jugador), para la pagina de estadisticas
  uint16_t raisedCount = 0;   // compañeros nacidos
  uint32_t stepsTotal = 0;    // pasos de siempre
  uint32_t chessPtsTotal = 0; // puntos ganados con el ajedrez
  // ocio (fun.ino): huerto (hora a la que se planto cada parcela, 0 = vacia; regada: bit p),
  // expedicion (hora de vuelta y quien fue), frutas de hoy del compañero y el ajedrez de hoy
  uint32_t plotAt[GARDEN_PLOTS] = {};
  uint8_t plotWet = 0;
  uint32_t questEnd = 0;
  int16_t questDex = 0;
  uint16_t fruitDay = 0;
  uint8_t fruitCnt = 0;
  uint16_t chessDay = 0, chessWinDay = 0;  // dia (today()) en que se jugo / se gano al ajedrez
  uint32_t chessSeen = 0;                  // chessPtsTotal ya visto (si sube, se jugo)
  uint32_t funFinds = 0;                   // cosas sacadas del ocio, de siempre (estadisticas)
  PtsWeek ptNow = {}, ptLast = {};         // libro de puntos: esta semana y la anterior
  uint16_t hockeyDay = 0, hockeyMin = 0;   // hockey: dia y minutos de hoy
  uint8_t hockeyPts = 0;                   // y los puntos ya dados hoy por ellos
  uint16_t rewardDay = 0;                  // premio de casa: dia
  uint8_t rewardPts = 0;                   // y los puntos ya dados ese dia (se queda en 255)
  bool ptReport = false;                   // hay resumen de la semana pasada por enseñar
  // para la animacion: que comio la ultima vez (FOOD_*) y cuantas veces ha jugado
  uint8_t lastFood = 0;
  uint16_t playSeq = 0;
  uint32_t lastSeenEpoch = 0;   // ultima hora RTC vista (para progresion offline)
  uint8_t ceremony = CER_NONE;  // despedida/escapada/liberacion en curso
  uint8_t lastEnd = CER_NONE;   // como acabo la anterior (afecta al huevo)
  // Pokedex en bits. Crece sin migracion: getBytes() de un blob guardado mas
  // corto (los 19 bytes de cuando habia 151) lo copia y deja el resto a 0.
  uint8_t dexReg[PET_DEX_BYTES] = { 0 };       // pokedex de criados
  uint8_t dexShinyReg[PET_DEX_BYTES] = { 0 };  // criados en version shiny
  // criados por un amigo ("见面", friend_play.ino): solo una marca en la pokedex. No cuentan como
  // criados: ni abren regiones ni dan el premio de region
  uint8_t dexFriend[PET_DEX_BYTES] = { 0 };
  // racha de cuidado diario (del jugador: persiste entre crianzas)
  uint16_t streak = 0, bestStreak = 0;
  uint32_t lastCareDay = 0;
  // vinculo (del bicho: sube lento con cuidado, se resetea al nacer otro)
  uint8_t bond = 0;
  char nick[12] = "";    // apodo (vacio = nombre de especie)
  // medallas: del individuo + contador acumulado entre todas las crianzas
  uint16_t medals = 0, totalMedals = 0;
  uint16_t newMedal = 0;   // recien conseguida(s), para celebrar
  uint16_t lastMilestone = 0;  // hito de racha ya celebrado

  void begin();                 // carga estado de NVS (o crea el primer huevo)
  void update(uint32_t nowMs);  // llamar en cada loop()

  // Acciones (botones tactiles)
  void feed();              // baya (la unica comida gratis)
  void feedCandy();
  void giveMedicine();  // cura la enfermedad con una de la mochila (sana: no gasta)
  bool buy(uint8_t item);      // paga y lo mete en la mochila
  bool usePotion(uint8_t item);  // ITEM_POTION_STR / _SPD / _END: +POTION_GAIN
  bool useMint();                // otro caracter al azar, nunca el mismo (dormido tambien vale)
  bool useShinyCandy();          // sale shiny ya (y en la pokedex shiny); no si ya lo es
  // el huevo de siempre, el de tres toques: solo sin compañero y con la granja vacia (o sin SD)
  bool eggAtOnce() const;
  bool hatchEgg(uint8_t kind);   // abre uno de la mochila
  bool hatchRegionEgg();         // abre uno de region (el de la region mas baja)

  // Nido. layEgg / layRegionEgg ponen uno de la mochila (con eggAtOnce sale el de tres toques: NEST_TAPS)
  NestEgg nest[NEST_MAX] = {};
  uint8_t layEgg(uint8_t kind, const EggAt &at = EggAt());
  uint8_t layRegionEgg();
  // para preguntar antes de ponerlo (EGG_REGION tambien): hasta 3 que pueden salir, las mas faciles de su rareza
  // mas normal. Devuelve cuantas. Recorre la pokedex: una vez al abrir la pregunta, no en cada fotograma
  int eggPreview(uint8_t kind, const EggAt &at, int16_t out[3]) const;
  bool eggLocked(uint8_t kind) const;    // nadie nuevo que pueda salir: ni se vende (raro y legendario) ni se pone
  uint8_t eggDaysLeft(int slot) const;   // 0 = listo (o hueco vacio)
  uint16_t (*seedFn)(const Pet &) = nullptr;  // quien elige el azar del sitio (eggs.ino); sin nadie, cualquiera
  bool eggReady(int slot) const { return slot >= 0 && slot < NEST_MAX && nest[slot].ready && !eggDaysLeft(slot); }
  uint8_t useHatchPotion(int slot);      // un dia menos; una al dia por huevo
  // Abrir uno listo. hatchNest solo sortea y rellena las fichas del bebe y del compañero (speciesId < 1:
  // no hay); no cambia nada. La granja se escribe ANTES que la partida: con un corte en medio el huevo
  // sigue en el nido y, como mucho, sale alguien de mas. El orden de la pantalla:
  //   PetRec bebe, antes, f;
  //   if (guestCompanionAbroad()) -> S_AWAY y salir; pet.sleeping -> preguntar si se le despierta
  //   if (pet.hatchNest(i, bebe, antes) != NEST_OK) -> decir por que y salir
  //   bool cambia = true;                  // el bebe pasa a ser el compañero
  //   if (antes.speciesId >= 1) {
  //     if (!farmReady()) -> S_NEED_SD y salir
  //     // ya hay otro de la especie del compañero (no el mismo, de un corte): a la granja va el bebe
  //     if (pet.inFarm(antes.speciesId)) cambia = farmPeek(antes.speciesId, f) && sameMon(f, antes);
  //     if (!farmPut(pet, cambia ? antes : bebe)) -> S_NEED_SD y salir
  //   }
  //   pet.commitHatch(i, bebe, cambia);    // ya esta guardado: ahora la animacion, con las dos fichas
  uint8_t hatchNest(int slot, PetRec &baby, PetRec &old);
  void commitHatch(int slot, const PetRec &baby, bool partner);
  // Cada vez que el jugador la enciende (clockOk = !clockUnsure): el huevo comun de hoy, una vez al dia,
  // y los de regalo el dia de la actualizacion. Devuelve DAY_* para enseñarlo
  uint8_t openDay(bool clockOk);
  bool giftNew = false;  // los huevos de la actualizacion, aun sin contar: su tarjeta sale hasta que alguien la toque
  void giftSeen() { if (giftNew) { giftNew = false; if (!frozen) prefs.remove("giftc"); } }
  bool dayDue(bool clockOk) const { return clockOk && lastSeenEpoch && !starterPick && travelDay(lastSeenEpoch) > eggDay; }  // openDay aun traeria algo
  // los avisos que saltan al nacer (region, medalla), para cuando acabe la escena que los taparia
  void delayBanners(uint32_t ms) {
    for (uint32_t *u : { &regionUntil, &medalUntil, &milestoneUntil })
      if (timeLeft(*u)) *u += ms;
  }
  uint32_t evoAgeNeeded() const;  // edad (min) para la siguiente evolucion, con los descuidos
  bool showRegionDone() const { return timeLeft(regionUntil) > 0; }
  void dbgRegionBanner(int r) { regionJustDone = r + 1; regionUntil = millis() + 6000; }  // consola REGTEST
  void checkRegionOf(int16_t dex);  // ¿completa su region? (al registrar; la consola REGTEST)
  // Las regiones se abren en orden: la siguiente cuando estan registradas todas
  // las que pueden salir de un huevo (comunes y raras) de la anterior, o, con las
  // regiones faciles, EASY_REGION_REG especies cualesquiera de ella (issue #13). Los
  // huevos solo traen especies de las regiones abiertas.
  bool regionHatchDone(int r) const;
  uint8_t unlockedRegions() const;  // 1..REGION_COUNT (la 0 siempre esta abierta)
  void setEasyRegions(bool on);     // al quitarlas, lo que ya estaba abierto sigue abierto
  void setWeather(uint8_t pw) { weather = pw; }
  int8_t weatherFeel() const;  // +1 le gusta el tiempo, -1 no (o tiene frio), 0 le da igual
  bool feelsCold() const { return weather == PW_SNOW && weatherFeel() < 0; }
  void addSteps(uint32_t n);   // pasos nuevos (0: solo cambia de dia si toca)
  // pasos de hoy segun el movil: cuentan solo los que pasen de los de la placa
  void phoneSteps(uint32_t n);
  bool takeStepBonus();        // acaba de llegar a los diez mil: true una vez, para enseñarlo
  // megaevolucion: gasta una piedra (MEGA_OK) o dice por que no (MEGA_*, sin gastarla)
  uint8_t useMegaStone();
  bool canMega() const;  // el compañero tiene megaevolucion (si no, la piedra sale apagada)
  bool isMega() const { return megaUntil && lastSeenEpoch < megaUntil; }
  bool takeMegaChange(bool &on);  // empezo (on) o acabo la megaevolucion: una vez, para enseñarlo
  bool grantSportsStone();        // premio de una prueba ganada: una piedra, como mucho una al dia
  uint8_t grassReady() const;      // el premio de la hierba que hay ahora (GRASS_*), el de mas valor
  // gimnasios (gym.h): 8 por region, en orden, solo en regiones abiertas, un intento al dia
  // cada uno; la liga de la region con las 8 medallas
  bool hasBadge(uint8_t region, uint8_t gym) const { return region < 9 && gym < 8 && (badges[region] >> gym) & 1; }
  uint8_t badgeCount(uint8_t region) const { return region < 9 ? __builtin_popcount(badges[region]) : 0; }
  uint16_t totalBadges() const;
  uint8_t leagueTitles() const;  // ligas ganadas (estadisticas)
  bool gymOpen(uint8_t region, uint8_t gym) const;
  bool startGym(uint8_t region, uint8_t gym);          // gasta el intento de hoy (false: no se puede)
  uint8_t nextBadgeGift(uint8_t region) const;         // regalo de la siguiente medalla, o 0xFF
  bool winGym(uint8_t region, uint8_t gym, uint8_t &item);  // medalla nueva (y regalo en item, o 0xFF)
  bool gymTriedToday(uint8_t r, uint8_t k) const { return r < 9 && k < 8 && gymTry[r * 8 + k] == (uint16_t)today(); }
  bool leagueTriedToday(uint8_t r) const { return r < 9 && leagueTry[r] == (uint16_t)today(); }
  bool leagueOpen(uint8_t region) const { return region < unlockedRegions() && badgeCount(region) == 8; }
  bool leagueChampion(uint8_t region) const { return region < 9 && (leagueWon >> region) & 1; }
  bool startLeague(uint8_t region);
  void unstartGym(uint8_t region, uint8_t gym);        // devuelve el intento de hoy (8: el de la liga)
  bool winLeague(uint8_t region);  // campeon por primera vez: huevo legendario y amuleto shiny
  bool coopNew(uint8_t region, uint8_t gym) const;  // nunca ganado, aunque siga cerrado (8: liga)
  uint8_t coopBadgeState(uint8_t region, uint8_t gym) const;
  CoopPrize coopPrize(bool league, bool bothNew) const;
  CoopPrize takeCoopPrize(bool league, bool bothNew);
  uint8_t collectGrass(GrassPrize &g);  // lo coge: a la mochila; devuelve cual era (GRASS_NONE: nada)
  uint32_t megaUntil = 0;         // epoch en que vuelve a su forma (0 = no es mega)
  bool takeMemoir(MemRec &r);  // el ultimo final, una vez, para guardarlo en el album
  bool buyAccessory(uint8_t a);   // paga y lo guarda (ya comprado: false)
  void wearAccessory(uint8_t a);  // ponerselo; si ya lo llevaba, quitarselo
  // cada pocos segundos: minuto del dia local y si lleva rato sin que lo toquen
  void nightCheck(int minuteOfDay, bool idle);
  // cosecha de hoy (una vez al dia, desde las 7): pts y item (0xFF = ninguno);
  // true si trajeron algo
  bool farmHarvest(int farmCount, uint8_t &pts, uint8_t &item);
  static bool isNightMinute(int m) { return m >= NIGHT_SLEEP_MIN || m < NIGHT_WAKE_MIN; }
  void addPoints(int32_t n);              // puntos de otra cosa (consola...): al libro como PT_OTHER
  void earn(int32_t n, uint8_t src);      // gana puntos y lo apunta en el libro (PT_CHESS, PT_STEPS...)
  void ptRoll();                          // cambia de semana en el libro si toca
  uint8_t hockey(uint16_t min);           // minutos de practica de hockey: los puntos que da ahora
  uint8_t reward(uint8_t pts);            // premio de casa (Atajo de un padre): los puntos que da de verdad
  // sincronizacion de ajedrez: medallas para el compañero que estaba presente
  void chessMedals(uint16_t wins, bool record);
  // ocio (fun.ino / fun.h)
  uint8_t chessLuck() const;            // LUCK_*: hoy se jugo / se gano al ajedrez
  bool spend(uint16_t pts);             // paga (false: no llega)
  void unspend(uint16_t pts);           // lo devuelve: no se pudo acabar
  void give(uint8_t item, uint16_t n);  // a la mochila (los fragmentos se juntan en piedras)
  uint8_t eatFruit(uint8_t item);       // FRUIT_*: subio / solo lleno (tope del dia) / ya al maximo
  bool eatFish();
  bool usePearl();
  void funDone();                       // el compañero hizo algo del ocio: cansa un poco y alegra
  bool questAway() const {              // el compañero esta de expedicion
    return questEnd && questDex == speciesId && !vacant && lastSeenEpoch < questEnd;
  }
  uint16_t dayNow() const { return (uint16_t)today(); }

  // stats de combate: base real de gen 1 x genes + nivel + entrenamiento
  uint16_t atkStat() const;
  uint16_t defStat() const;
  uint16_t speStat() const;
  // efecto de cada capacidad, en %
  uint8_t staminaPct() const { return trAtk / 2; }
  uint8_t vitalityPct() const { return trSpe / 2; }
  uint8_t resistPct() const { return (uint8_t)(trDef * 6 / 10); }
  void play();
  void sportsDone(bool won);  // acabo una prueba deportiva: cansa un poco y alegra (mas si gana)
  void toggleLight();  // dormir / despertar
  // pantalla apagada con el boton PWR: se duerme; al encenderla despierta, pero
  // solo si se durmio por eso (si ya dormia, sigue dormido)
  void screenNap(bool screenOff);
  void clean();
  void caress();  // tocar al bicho
  void stroke();  // acariciarlo (pasar el dedo de un lado a otro): le gusta mas
  void pester();  // demasiadas cosquillas: se agobia un poco
  // lo que hace solo (vida propia): una siesta corta le da algo de energia y
  // jugar solo algo de animo
  void selfRest();
  void selfPlay();
  // se tomo una medicina de la mochila el solo: true una vez, para enseñarlo
  bool takeSelfMed();
  // el sketch: con USB y sin atenderlo un rato, se cuida solo (hasta la mitad)
  // rest: descanso de los padres. Nadie puede curarlo: si ya estaba malo, la enfermedad se para hasta que acabe
  void setGuardian(bool on, bool rest = false) { guardian = on; resting = rest; }
  void eggTap();  // tocar el huevo: 3 toques y eclosiona
  void newEgg(uint8_t kind = EGG_COMMON);  // huevo nuevo (el primero: eleccion de inicial)
  void release();  // soltar (pulsacion larga + confirmar)
  void syncClock(uint32_t nowEpoch);  // aplica el tiempo transcurrido apagado
  void setClock(uint32_t nowEpoch);   // fija la hora sin aplicar progresion
  void startFarewell();  // tambien usable desde la consola serie (BYE)
  void startRunaway();   // tambien usable desde la consola serie (RUN)
  void startCollect();   // se va a la granja (el sketch ya guardo su PetRec)
  void exportRec(PetRec &r) const;   // el individuo actual, para guardarlo
  void importRec(const PetRec &r, bool farm = true);   // sacar uno de la granja como compañero (o un bebe del nido)
  // registra una especie en la pokedex: uno que no es el compañero (intercambio), con su shiny
  void registerSpecies(int16_t dex, bool sh);
  // la granja recien leida de la SD (farmReg; farmShiny: las shiny, bit por especie): una copia
  // restaurada puede ser mas vieja que ella. Sus especies entran en la Pokedex y un huevo que
  // traia una de ellas cambia de especie. Una partida recien empezada no se toca
  void farmLoaded(const uint8_t *farmShiny);
  // issue #22: pasa a la granja antes de restaurar (born: nacimiento del de la copia; 0 = no se sabe)
  bool keepOnRestore(int16_t backupSpecies, uint32_t backupBorn = 0) const;
  bool inFarm(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (farmReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  // uno por especie (issue #20): ya tiene uno en la granja, de compañero o dentro del huevo (lo que saldra).
  // Lo que llega de fuera (un intercambio) mira esto: si no, el compañero o el huevo quedaban repetidos
  bool ownsSpecies(int16_t dex) const {
    if (inFarm(dex)) return true;
    if (vacant || starterPick || dex < 1) return false;
    return isEgg() ? eggTarget == dex : speciesId == dex;
  }
  bool isFav(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (favReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  void setFav(int16_t dex, bool on);  // pone o quita el corazon (se guarda cuando toque)

  bool isEgg() const { return speciesId < 0; }
  // ¿se puede sacar a uno de la granja? Con un huevo no; sin compañero (hueco, tras una
  // despedida) si: es una de las dos salidas del hueco
  bool canTakeFromFarm() const { return (vacant || !isEgg()) && !prefs.compaSinLeer(); }
  // algo del compañero o de las cosas del jugador no se pudo leer al arrancar: hasta otro arranque se juega igual, pero
  // no se gasta nada en el, ni evoluciona, ni se suelta, ni se abre un huevo del nido (se guardaria a medias)
  bool guardado() const { return prefs.compaEntero(); }  // el ultimo save() escribio al compañero entero
  bool sinCompa() const { return prefs.compaSinLeer(); }  // no se sabe del todo quien es el compañero
  bool sinBolsa() const { return prefs.cosasSinLeer(); }  // en este arranque la mochila no se guarda: que no llegue nada
  bool aMedias() const { return prefs.cosasSinLeer() || prefs.compaSinLeer(); }
  uint8_t eggCracks() const { return eggTaps; }
  bool eating() const { return timeLeft(eatUntil) > 0; }
  bool showHeart() const { return timeLeft(heartUntil) > 0; }
  bool evolving() const { return timeLeft(evolveUntil) > 0; }
  float evolveT() const {     // progreso de la animacion de evolucion 0..1
    return 1.0f - (float)timeLeft(evolveUntil) / (float)EVOLVE_ANIM_MS;
  }
  bool canEvolveNow() const;  // condiciones de evolucion cumplidas (lista)
  uint8_t evoBlock() const;   // EVO_OK o por que no puede evolucionar ahora (la ficha lo dice)
  void evolve();              // dispara la transformacion (la llama un toque del usuario)
  bool canFarewellNow() const;  // forma final + 7 dias: lista para despedirse (boton)
  bool canRunawayNow() const;   // abandono total 1h: lista para escaparse (boton triste)
  // el usuario decide en un dialogo; "mantener/quedaros" pospone y re-ofrece luego
  bool wantEvolveButton() const { return canEvolveNow() && level() > evoDeclinedLv; }
  bool wantFarewellButton() const { return canFarewellNow() && ageMinutes >= farDeclinedAge; }
  void declineEvolve() { evoDeclinedLv = level(); }              // re-ofrece al subir de nivel
  void declineFarewell() { farDeclinedAge = ageMinutes + 1440; } // re-ofrece dentro de 1 dia
  // primera partida: el jugador elige inicial (Bulbasaur/Charmander/Squirtle)
  bool awaitingStarter() const { return starterPick; }
  void chooseStarter(int16_t dex) { eggTarget = dex; starterPick = false; save(); }
  void factoryReset() { prefs.clear(); }  // borra la NVS (test: comando serie WIPE)
  void dbgRunawayReady() { fullness = joy = energy = hygiene = 0; neglectTicks = RUNAWAY_TICKS; }  // test
  void dbgHeal() {  // consola HEAL: todo al maximo
    fullness = joy = energy = hygiene = 100;
    poops = 0;
    sick = false;
    sickMinutes = 0;
    neglectTicks = 0;
    save();
  }
  void dbgSetMistakes(uint8_t n) { careMistakes = n; save(); }  // consola MISTAKES n
  void dbgSetBond(uint8_t n) { bond = n > 100 ? 100 : n; save(); }  // consola BOND n
  void dbgNeeds(int f, int j, int e, int h) {  // consola NEEDS
    fullness = clamp100(f); joy = clamp100(j); energy = clamp100(e); hygiene = clamp100(h);
    save();
  }
  // el de su especie y edad, pero nunca por debajo del que tenia al evolucionar (lvFloor:
  // evolucionar tarde a una etapa lenta, como Caterpie -> Metapod, lo bajaria)
  uint16_t level() const {
    uint16_t lv = levelOf(speciesId, evoCount, ageMinutes);
    return lv < lvFloor ? lvFloor : lv;
  }
  void levelSpan(uint32_t &into, uint32_t &span) const;  // minutos dentro del nivel y lo que dura
  bool isRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  bool isFriendSeen(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexFriend[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  void addFriendDex(const uint8_t *bits, size_t n);  // lo que ha criado un amigo (se suma)
  void friendPlay();  // jugo con un amigo (la primera vez del dia con el): animo y vinculo
  bool isShinyRegistered(int16_t dex) const {
    return dex >= 1 && dex <= PET_DEX_MAX && (dexShinyReg[(dex - 1) >> 3] & (1 << ((dex - 1) & 7)));
  }
  uint16_t registeredCount() const;
  bool lineHasUnregistered(int16_t base) const;
  uint8_t eggRarity() const;       // rareza del huevo actual (sin revelar especie)
  int16_t pickEggSpecies(uint8_t kind = EGG_COMMON);  // publica para simular tiradas (EGGS)
  uint8_t lowestStat() const { return min(min(fullness, joy), min(energy, hygiene)); }
  PetMood mood() const;
  // progreso de la ceremonia de despedida/escapada, 0..1 (para animarla)
  float ceremonyT() const {
    if (ceremony == CER_NONE) return 0.0f;
    return 1.0f - (float)timeLeft(ceremonyUntil) / (float)CEREMONY_MS;
  }

  // racha / vinculo / medallas / nombre
  void rename(const char *name);
  bool hasMedal(uint16_t m) const { return medals & m; }
  bool showMedal() const { return newMedal && timeLeft(medalUntil) > 0; }  // al cambiar de compañero, newMedal se borra
  bool showMilestone() const { return timeLeft(milestoneUntil) > 0; }
  int careBonus() const;  // mejora del huevo por racha + vinculo

  // guardado periodico diferido: tick() marca pendiente y el loop lo vuelca
  // cuando la pantalla esta atenuada/apagada (la escritura a flash congela
  // ~1s ambos cores: asi no se ve ni corta el tactil)
  bool savePending() const { return pendingSave; }
  void markDirty() { pendingSave = true; }  // cambiado desde fuera (ocio): guardar cuando toque
  // ultima hora real persistida; sirve para resembrar un RTC que perdio la hora
  uint32_t savedEpoch() { return prefs.getUInt("seen", 0); }
  void flushSave();
  bool frozen = false;  // consola NESTTEST: nada de lo que pase se guarda, ni aqui ni en la granja

private:
  PetPrefs prefs;
  uint32_t lastTick = 0;
  uint32_t eatUntil = 0;
  uint32_t heartUntil = 0;
  uint32_t evolveUntil = 0;
  int16_t eggTarget = 1;       // dex oculto que saldra del huevo
  bool eggShiny = false;       // sorpresa sorteada al crear el huevo
  uint8_t eggTaps = 0;
  uint8_t mistakeCooldown = 0;
  uint8_t ticksSinceSave = 0;
  bool pendingSave = false;     // guardado periodico pendiente de volcar
  bool napping = false;         // dormido por apagar la pantalla (screenNap)
  uint16_t evoDeclinedLv = 0;   // "mantener forma": no ofrecer evolucion hasta subir de nivel
  uint32_t farDeclinedAge = 0;  // "quedaros juntos": no ofrecer despedida hasta esta edad
  bool starterPick = false;     // primera partida: esperando que el jugador elija inicial
  uint8_t neglectTicks = 0;
  uint16_t goodTicks = 0;  // racha bien cuidado: forja la DEF (se guarda)
  uint16_t lvFloor = 0;    // nivel al evolucionar por ultima vez: el nivel no baja de ahi (se guarda)
  uint8_t regionsOpen = 1; // regiones abiertas al quitar las faciles: no se vuelven a cerrar (se guarda)
  void forgeEndurance();   // un minuto mas de racha (o se rompe si algo baja de 40)
  uint32_t ceremonyUntil = 0;
  uint8_t bondToday = 0;       // tope diario de subida de vinculo
  uint32_t medalUntil = 0;     // celebracion de medalla en pantalla
  uint32_t milestoneUntil = 0; // celebracion de hito de racha
  uint32_t regionUntil = 0;    // celebracion de region completada
  bool selfMed = false;        // se curo solo con una de la mochila
  bool stepBonus = false;      // premio de los diez mil pasos, sin enseñar aun
  uint8_t megaEvent = 0;       // 1 empezo la megaevolucion, 2 acabo (sin enseñar aun)
  uint32_t stoneDay = 0;       // dia (today()) de la ultima piedra ganada en las pruebas
  uint32_t grassDay = 0, grassWeek = 0, grassMonth = 0;  // ultimo premio de la hierba cogido de cada clase
  uint8_t badges[9] = {};       // medallas de gimnasio: un bit por gimnasio de cada region
  uint16_t leagueWon = 0;       // ligas ganadas: un bit por region
  uint16_t gymTry[72] = {};     // dia (today()) del ultimo intento en cada gimnasio
  uint16_t leagueTry[9] = {};
  uint16_t coopDay = 0;
  uint8_t coopCount = 0;        // regalos de equipo ordinarios cobrados ese dia
  bool guardian = false;       // se cuida solo (ver setGuardian); asi no enferma
  bool resting = false;        // descanso de los padres (ver setGuardian)
  void autoCare();
  uint8_t weather = PW_NONE;
  bool memoPending = false;
  MemRec memo;
  void noteEnding(uint8_t how);  // apunta el final para el album

  uint16_t eggDay = 0;         // travelDay del ultimo huevo encontrado
  uint16_t eggTop = 0;         // el mas alto que ya lo dio, si luego se atraso el reloj
  uint8_t eggTier(uint8_t kind) const;  // sortea la rareza
  bool eggShinyRoll(uint8_t kind);      // sortea el shiny, una vez por dia de espera
  uint8_t putNest(uint8_t kind, uint8_t region, const EggAt &at);
  bool saveNest();  // false: no se ha podido

  uint32_t today() const { return lastSeenEpoch ? lastSeenEpoch / 86400 : 0; }
  void registerCare();   // primer cuidado del dia: racha + vinculo
  void becomeVacant();   // tras un final: sin compañero hasta abrir un huevo
  void addBond(uint8_t amt);
  void checkMedals(uint16_t earned = 0);  // earned: medallas de un suceso (curar, ajedrez)
  void tick();
  void hatch();
  void registerSpecies(int16_t dex);
  void save();
  void load();
  static uint8_t clamp100(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
};

// listas de elegir (gimnasios, ocio): el candidato i es de la especie dex[i]. Deja en
// order[0..n-1] los indices de los candidatos, los favoritos primero y cada grupo en su
// orden; devuelve n
int favFirst(const Pet &p, const int16_t *dex, int n, int *order);
