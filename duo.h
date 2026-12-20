// Las escenas de dos: el compañero y uno de la granja juegan, riñen y hacen las paces.
// Aqui solo las tablas y que se ve en el instante t: ni pinta ni sabe nada de la pantalla (test/test_duo.cpp).
// Los dibujos de las cosas los genera tools/make_duo_props.py en duo_props.h.
#pragma once
#include <stdint.h>

#define DUO_CX 224      // el centro del escenario...
#define DUO_GROUND 296  // ...la linea donde pisan...
#define DUO_REACH 102   // ...y lo mas lejos que llega el centro de cada uno
#define DUO_MAX_PROPS 24

enum : uint8_t { DS_CHASE, DS_GARDEN, DS_BERRY, DS_EGG, DS_BABY, DS_FIRST, DS_SULK, DS_QUARREL, DS_BUTT, DS_SORRY, DS_SOOTHE, DS_OVERNIGHT,
                 DS_BALL, DS_NAP, DS_SKY, DS_SNOWMAN, DS_LEAF, DS_PUDDLE, DS_HUDDLE, DS_STROLL,  // las de cada dia, segun el tiempo
                 DS_COUNT, DS_NONE = 0xFF };

// las cosas, en el mismo orden que tools/make_duo_props.py
enum : uint8_t { DP_BED, DP_SEED, DP_SPROUT, DP_VEG, DP_CAN, DP_WATER, DP_BERRY, DP_HALF, DP_CRUMB, DP_EGG, DP_FLOWER, DP_YARNA, DP_YARNB,
                 DP_TANGLE, DP_BURST, DP_STRAND, DP_TALK, DP_ANGRY, DP_HUFF, DP_CLOUD, DP_TICKS, DP_ASK, DP_THINK, DP_HUM, DP_HEART,
                 DP_HALVES, DP_HOLLOW, DP_SPARK, DP_DUST, DP_POOF, DP_CLOD, DP_WOOL, DP_ZED, DP_PUFF, DP_MOON, DP_METEOR, DP_FLAKE, DP_SNOWBALL,
                 DP_SNOWMAN, DP_HAT, DP_TWIG, DP_FROND, DP_DROP, DP_SPLASH, DP_PUDDLE, DP_PEBBLE, DP_RAINBOW, DP_BOLT, DP_GLOW, DP_STEP,
                 DP_NOTE, DP_COUNT, DP_NONE = 0xFF };

#define DUO_COLORS 31
#define DUO_CLEAR 0xFF
extern const uint8_t DUO_PAL[DUO_COLORS][3];  // todos estan en YARD_PAL
struct DuoSprite { uint8_t w, h; const uint8_t *px; };  // un pixel son 2x2 de la pantalla
const DuoSprite &duoSprite(uint8_t id, uint8_t frame);

// como es cada uno, en pixeles de pantalla
struct DuoBody {
  int16_t w = 64, h = 75;  // de perfil (duoBody); dos que se tocan estan a (w + w) / 2 - 6
  int16_t hand = 28;       // lo que asoma por delante a la altura de la boca
  int16_t tail = 0;        // lo que le sobresale por detras, mas alla de w / 2
  int16_t nap[2] = { 0, 0 };  // y dormido, por la izquierda y por la derecha (ese dibujo no tiene espejo)
  uint16_t acts = 1;       // bit PMD_*: las acciones que tiene
};
// lo mide en el primer fotograma de PMD_IDLE, el de PMD_WALKR y el de PMD_SLEEP (nullptr si no los tiene); 0xFF es transparente
DuoBody duoBody(const uint8_t *idle, int iw, int ih, const uint8_t *walk, int ww, int wh, int scale, uint16_t acts,
                const uint8_t *nap = nullptr, int nw = 0, int nh = 0);

// A es el que empieza (duoLeads; en las riñas y las paces, el que la lio; con el bebe, el que se va) y sale por la izquierda
struct DuoCast {
  DuoBody a, b;
  uint8_t level = 1;   // 0 desconocidos .. 3 inseparables
  int8_t match = 0;    // lo que congenian, -3 a 6
  // DS_GARDEN: 0 sembrar, 1 regar, 2 brota, 3 cosechar. DS_BABY: 0 entera, 1 solo asomarse. DS_SNOWMAN: lo que ya hay hecho (duoSnowman).
  // DS_SKY: 0 nubes, 1 estrellas, 2 un copo. DS_PUDDLE: 1 si uno es de fuego (no se moja). DS_HUDDLE: 1 si hay tormenta,
  // 2 si ninguno tiene frio (uno de hielo con otro de hielo o de fuego)
  uint8_t step = 0;
  uint16_t late = 0;   // lo que tarda de mas B en darse cuenta (duoLate)
  bool mirror = false;  // A por la derecha
  int16_t tapX = DUO_CX, tapY = 400;  // DS_SOOTHE: de donde sale el corazon
  bool trait = false;  // el toque de cada escena, por caracter o por tipo (duoSet)
};

struct DuoActor {
  int16_t x, y;    // donde pisa
  uint8_t act;     // PMD_*
  uint32_t ms;     // y su instante (en bucle); siempre 0 es el fotograma 0 quieto
  int8_t face;     // -1 izquierda, 0 hacia el niño, 1 derecha
  uint8_t lift;    // cuanto se levanta del suelo
  int8_t lean;     // inclinado: pixeles del dibujo que se corre la fila de arriba (+ derecha), los pies quietos
  uint8_t sink;    // encogido: filas del dibujo que se quitan de la mitad de abajo
  uint8_t emote;   // DP_* que lleva sobre la cabeza (ya va en p), o DP_NONE
};
struct DuoProp {
  uint8_t id, frame;
  int16_t x, y;      // el centro de su borde de abajo, en pixeles pares
  bool flip, front;  // en espejo; por delante de los dos (si no, por detras)
};
struct DuoFrame {
  DuoActor a[2];
  DuoProp p[DUO_MAX_PROPS];  // en orden de pintar
  uint8_t n;
};

void duoAt(const DuoCast &c, uint8_t scene, uint32_t t, DuoFrame &f);  // con t = 0, donde tienen que ponerse antes
uint32_t duoMs(uint8_t scene, uint8_t step);
bool duoDone(uint8_t scene, uint8_t step, uint32_t t);  // aunque la corten, con el 60 % ya cuenta
void duoStop(DuoFrame &f);                              // cortada: cada uno de pie donde esta y sin cosas
inline bool duoSkips(uint8_t scene) { return scene == DS_BABY; }  // un toque la da por vista
// lo que va justo detras: la riña lleva al enfado y el enfado a las paces (helped: el niño ha ayudado)
uint8_t duoAfter(uint8_t scene, uint8_t level, bool helped);

uint8_t duoGardenNext(uint8_t step, uint32_t t);  // el paso que toca despues, la siembre quien la siembre
// el bancal entre escena y escena: lo pone en p (2 como mucho) y dice cuantas. grown: ya ha pasado una noche desde el ultimo paso.
// Queda por delante de los dos: se pinta por orden de y, tambien durante las demas escenas
int duoGardenBed(uint8_t step, bool grown, DuoProp *p);

// el muñeco de nieve que se queda en el patio, hasta las 7 o hasta que se vaya la nieve: 0 nada, 1 el cuerpo, 2 con cabeza, 3 entero.
// Como queda si cortan la escena en t (acabada, 3), y lo que hay que pintar (0 o 1 cosa, por detras de los dos)
uint8_t duoSnowmanNext(uint8_t step, uint32_t t);
int duoSnowman(uint8_t step, DuoProp *p);

bool duoLeads(uint8_t temperA, int16_t dexA, uint8_t temperB, int16_t dexB);  // si A es quien empieza (TP_*)
uint16_t duoLate(uint8_t temperB, uint8_t level);                              // para DuoCast.late

// ---------- cual toca ----------
enum : uint8_t { DK_OK, DK_NOW, DK_BEFORE };  // sin enfados; enfadados ahora mismo; desde la otra vez
struct DuoLog { uint8_t id[4] = { DS_NONE, DS_NONE, DS_NONE, DS_NONE }; };  // las 4 ultimas, la mas reciente primero
struct DuoNow {
  uint8_t level = 1;
  int8_t match = 0;
  uint8_t temperA = 0, temperB = 0;  // TP_*
  uint8_t wx = 0, hour = 12;         // WX_*, 0-23
  uint8_t phase = 0xFF;              // PH_*, la luz que hay en el patio (dayPhase). 0xFF, si no se sabe: de noche, de 20 a 6
  uint8_t season = 0;                // SEASON_*
  bool snow = false, wet = false;    // hay nieve en el suelo; ha llovido hace menos de una hora
  bool roof = false;                 // en una cueva: no se ve el cielo
  uint8_t sulk = DK_OK;
  bool met = true, helped = false;
  bool quarrelOk = false;  // hoy aun pueden reñir
  bool egg = false;        // hay un huevo esperando (y hoy lo han visto menos de 2 veces)
  bool fed = false;        // han comido hace menos de 10 minutos
  uint8_t typeA = 0, typeB = 0;  // TY_*
  uint8_t snowman = 0;           // como esta hoy el muñeco (duoSnowman)
  // las veces que ha salido hoy cada una entre estos dos. La de DS_GARDEN, las que ha dado su paso hoy el bancal, con quien sea: una al dia
  uint8_t today[DS_COUNT] = {};
  DuoLog log;
};
void duoPlayed(DuoLog &log, uint8_t scene);
// 0: no puede salir. Las 4 ultimas no se repiten, y siempre quedan al menos dos donde elegir (con tormenta, una).
// Al dia, 3 veces cada una como mucho mientras quede otra
uint16_t duoWeight(const DuoNow &n, uint8_t scene);
uint8_t duoPick(const DuoNow &n, uint32_t rnd);  // DS_NONE: nada por ahora
// como sale hoy: pone c.step y c.trait. true: en esta, el papel de A le va mejor a B (cambiarlos antes de empezar)
bool duoSet(const DuoNow &n, uint8_t scene, DuoCast &c);
