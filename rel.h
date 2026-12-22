// Cariño entre los de casa (el compañero y los de la granja): como se llevan, quien viene hoy y las riñas.
// Solo cuentas: ni pantalla ni SD. Los invitados de un amigo no entran en la tabla.
#pragma once
#include <stddef.h>
#include <stdint.h>

#define REL_MAX 2000  // fichas en la tabla, por orden de llegada: de ese orden sale lo que hereda cada bebe
#define REL_VER 1

// el dia cambia a las 7 de la mañana (hora local), como el de los huevos
static inline uint16_t relDay(uint32_t local) { return local < 25200 ? 0 : (uint16_t)((local - 25200) / 86400); }

struct RelPet {
  int16_t dex = 0;     // menor que 1: nadie (un huevo)
  uint32_t born = 0;   // bornEpoch: distingue a dos de la misma especie (0 = no se sabe)
  uint32_t home = 0;   // farmEpoch: cuando entro en la granja
  bool guest = false;  // de un amigo
};

// ---- como se llevan: -3 .. 6 ----
int relChem(int16_t a, int16_t b, int luck);      // luck: -1, 0, 1
int relLuck(const RelPet &a, const RelPet &b);    // sale de cuando nacieron: 25 / 50 / 25 %
int relFit(const RelPet &a, const RelPet &b);     // relChem con su suerte
uint8_t relStart(const RelPet &a, const RelPet &b);  // puntos el dia que se conocen

// ---- niveles ----
enum : uint8_t { RL_STRANGER, RL_KNOWN, RL_FRIEND, RL_CLOSE, RL_COUNT };  // desde 0, 25, 50 y 80 puntos
uint8_t relLevel(uint8_t pts);

// ---- la tabla ----
enum : uint8_t {
  RF_PENDING = 1, RF_B_BEGAN = 2, RF_TODAY = 4,  // sin hacer las paces; empezo b; riñeron en `day`
  RF_BABY = 8, RF_B_BABY = 16,                   // un nacimiento: el otro es su vieja; el bebe es b
  RF_EVO = 32,                                   // no es una pareja: el de ese tag paso de una especie a la otra
  RF_OLD_EVO = 64,                               // los dos bits de arriba: lo que ha evolucionado la vieja desde que nacio
};
struct RelRec {  // tal cual en el fichero
  uint16_t a, b;        // especies, la menor primero
  uint16_t tagA, tagB;  // de sus nacimientos
  uint16_t day, days;   // ultimo dia juntos y cuantos van (0 = aun no se han visto)
  uint8_t pts, gain;    // 0-100; lo que ha subido en `day`
  uint8_t spells, flags;  // ratos de 10 min ya contados en `day`; RF_*
};
static_assert(sizeof(RelRec) == 16, "RelRec va tal cual al fichero");

struct RelHead {
  uint32_t magic, crc;  // el crc cubre todo lo que va detras. magic, crc y ver no se mueven nunca: asi se
  uint16_t ver, n;      // distingue un fichero de un firmware mas nuevo de uno roto
  uint16_t day;         // dia de lo que sigue
  int16_t trio[3];      // los que vienen hoy (0 = sitio libre)
  uint16_t scenes, quarrels;
};
static_assert(sizeof(RelHead) == 24, "RelHead va tal cual al fichero");
#define REL_FILE_MAX (sizeof(RelHead) + REL_MAX * sizeof(RelRec))

struct RelTable {
  RelRec *rec = nullptr;  // sitio para REL_MAX (PSRAM): lo pone quien llama
  RelHead h = {};
  bool dirty = false;     // hay cambios: lo baja quien llama cuando ya estan en la SD
  bool locked = false;    // el fichero es de un firmware mas nuevo, o no hay memoria: relSave no deja pisarlo
  uint32_t quarrelMs = 0;  // la ultima riña de esta sesion
  uint16_t quarrelA = 0, quarrelB = 0;
};

const RelRec *relFind(const RelTable &t, const RelPet &a, const RelPet &b);  // nullptr: aun no se han visto
// los de ahora: si no se han visto, los que hereda de su vieja; si tampoco, con los que empezarian
uint8_t relPoints(const RelTable &t, const RelPet &a, const RelPet &b);
// los dias que llevan sin verse: 1, si se vieron ayer; 0, hoy o nunca. Hay que mirarlo antes de relMeet, que apunta el de hoy
uint16_t relApart(const RelTable &t, const RelPet &a, const RelPet &b, uint16_t day);
// hoy estan juntos. nullptr si no hay pareja que apuntar: misma especie, un invitado o la tabla llena de amigos.
// El puntero vale hasta el siguiente cambio de la tabla
RelRec *relMeet(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day);
void relTogether(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day);  // por cada 10 min juntos: +1, 3 al dia
void relScene(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, uint8_t pts = 2);  // una escena que no es riña ni paces
// nace un bebe: hereda los amigos de `old` (que se queda con los suyos) y los dos empiezan en 60. No se copia nada: se
// apunta quien es su vieja, y sale una ficha por bebe en vez de cien. Si ya habian venido los tres de hoy, siguen
void relBaby(RelTable &t, const RelPet &old, const RelPet &baby, const RelPet *farm, int n, uint16_t day);
void relEvolve(RelTable &t, const RelPet &p, int16_t to);  // p evoluciona: lo suyo pasa al numero nuevo

// ---- riñas ----
#define REL_PEACE_MS 40000  // las paces tocan a los 40 s: aun contando la riña, empiezan antes de 60
// minute: minuto del dia local. Solo riñen los que ya se han visto (relMeet)
bool relCanQuarrel(const RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, int minute);
bool relQuarrel(RelTable &t, const RelPet &first, const RelPet &other, uint16_t day, int minute, uint32_t ms);  // false: hoy no toca
bool relPeaceDue(const RelTable &t, const RelPet &a, const RelPet &b, uint32_t ms);  // lo siguiente que hacen es hacer las paces
void relPeace(RelTable &t, const RelPet &a, const RelPet &b, uint16_t day, bool helped);
static inline int16_t relBegan(const RelRec &r) { return (int16_t)(r.flags & RF_B_BEGAN ? r.b : r.a); }  // quien empezo

// ---- los tres de hoy ----
// out: indices de `farm`: un amigo (por turnos), uno recien vuelto o conocido y una cara nueva. Devuelve cuantos.
// Los mismos todo el dia; si uno se va (de visita, o sale de compañero) solo cambia ese. away puede ser nullptr.
// Mejor llamarlo despues de tocar los huevos que ya estan: si nace luego, el amigo puede no llevarse bien con el bebe
// (en 500 partidas, mirando al lado hay un amigo el 76 % de las veces en vez del 78 %)
int relTrio(RelTable &t, uint16_t day, const RelPet *farm, int n, const RelPet &comp, bool (*away)(int16_t), int out[3]);
int relSeat(int n, uint32_t rnd);  // a cual de los n le toca salir: 5:3:2 (-1 si no hay nadie). Antes, el que tenga relPeaceDue

// ---- el fichero ----
// Al arrancar, segun lo que diga relLoad (los cortes estan probados en test_rel.cpp):
//  t.locked   no se toca ningun fichero
//  RELF_TMP   se borra /rel.bin si lo hay y /rel.tmp pasa a ser /rel.bin: es la copia buena
//  RELF_BAK   se borra /rel.bin si lo hay: esta roto y no debe pasar a /rel.bak
// Guardar: relSave, escribir /rel.tmp; si hay /rel.bin, borrar /rel.bak y /rel.bin -> /rel.bak; /rel.tmp -> /rel.bin.
// Un fichero que esta pero no se pudo leer entero no es "no hay": ni cargar ni guardar.
enum RelFile : uint8_t { RELF_NONE, RELF_MAIN, RELF_TMP, RELF_BAK };
size_t relSave(const RelTable &t, uint8_t *buf, size_t cap);  // bytes escritos; 0 si no cabe, sin memoria o t.locked
RelFile relLoad(RelTable &t, const uint8_t *bin, size_t nBin, const uint8_t *bak, size_t nBak, const uint8_t *tmp, size_t nTmp);
