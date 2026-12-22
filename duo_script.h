// Con que se escribe una escena de dos (duo.cpp): lo que hace cada uno (Beat) y las cosas (Clip).
// Solo lo incluyen duo.cpp y test/test_duo_script.cpp, que reproduce guiones de prueba con duoPlay.
#pragma once
#include "duo.h"

// ---------- el guion: lo que hace cada uno ----------
// Cada gesto dura hasta el siguiente del mismo. Las distancias son huecos: pixeles entre el y el centro
// (0: se tocan), asi que valen para cualquier tamaño; nadie sale del escenario ni se monta en el otro (salvo con PASS).
enum : uint8_t {
  AT,      // ahi estaba
  LOOK,    // de pie: 1 mira al otro, -1 le da la espalda, 0 mira al niño
  WALK, RUN,       // hasta ese hueco
  FOLLOW, CATCH,   // andando o corriendo, hasta quedarse a v de la cola del otro, que esta en su orilla (SIDE)
  STEP, PUSH,      // despacio y sin volverse; PUSH, empujando
  HOP, CHEER, STOMP,  // v saltitos; CHEER, de alegria (PMD_POSE); STOMP, pisoton
  BOW, NOD,        // se agacha a mirar; v cabezadas (PMD_NOD)
  LEAN, SHAKE,     // echado v hacia delante (o hacia atras); y ademas temblando
  SHRINK, GASP,    // encogido; se lleva un susto
  DIG, SIT, HUG,   // v veces con las patas en la tierra; sentado, como LOOK; arrimado
  EAT, SWAY,       // come; v balanceos, para decir adios
  DOZE, BESIDE,    // dormido; como AT, donde lo dejaria FOLLOW
  SPIN,    // v vueltas de SPIN_MS * 3: de espaldas al otro, al niño, hacia el otro; acaba mirandolo. Sin dibujo de andar, se balancea
  STRIKE,  // v ataques (PMD_ATTACK), siempre hacia el niño y nunca hacia el otro: jugando, no en las riñas. Cada uno dura DuoBody.atk
           // (840 ms el normal). Sin ese dibujo: un saltito y el destello de su tipo (DuoActor.flash)
  LANE,    // no es un gesto (el que este haciendo sigue): pisa v pixeles por delante de la linea, o por detras si es menos de 0.
           // { 1000, A, LANE, 8 }, { 1000, B, LANE, -8 }: A por delante. Dura hasta otro LANE (con 0 vuelve) y va a 26 pixeles por
           // segundo; en t = 0 ya esta ahi. El de delante se pinta encima. De -LANE_MAX a LANE_MAX; en las orillas no cabe
           // nadie por delante, y entonces los dos se corren hacia atras lo mismo
};
#define SPIN_MS 400
#define LANE_MAX 14
// LATE: con c.late. WARM, COLD: solo si se llevan bien, o mal. TRAIT, PLAIN: solo con c.trait, o sin el
// PASS: mientras dure ese gesto pueden taparse (DuoFrame.pass). Y con AT, WALK, RUN o STEP, ademas cambia de lado: v es el hueco
// al otro lado del centro, y sigue siendo ese su lado hasta que cruce otra vez. Para cambiarse el sitio, con LANE distinto:
//   { 900, A, LANE, 8 }, { 900, B, LANE, -8 }, { 1300, A | PASS, RUN, NEAR }, { 1300, B | PASS, RUN, NEAR }, { 4200, AB, LOOK, 1 }
// Hay que darles tiempo: los mas grandes cruzan 204 pixeles, 2,8 s corriendo o 4,7 andando. "Hacia el otro" (LOOK, HUG...)
// es donde esta cuando empieza el gesto: despues de cruzarse, otro LOOK
enum : uint8_t { A = 1, B = 2, AB = 3, LATE = 4, WARM = 8, COLD = 16, TRAIT = 32, PLAIN = 64, PASS = 128 };
struct Beat { uint16_t t; uint8_t who, op; int8_t v; };

enum : int8_t { TOUCH = 0, HEADS = 9, SHOVE = 10, NEAR = 14, CHAT = 18, EGGS = 18, BEDS = 22, BACK = 26, POLITE = 30, APART = 44, POUR = 48, SIDE = 71,  // HEADS: se tocan al echarse hacia delante
                 BOND = 80, LIE = BOND + 3,  // BOND + n: n, mas lo que se apartan segun el nivel; LIE, para tumbarse
                 BACKS = -100 };  // BACKS + n (0 a APART): n, de espaldas al otro: si la cola es mas larga, lo que mida

// ---------- el guion: las cosas ----------
// en el centro; en la boca, delante, a los pies y sobre la cabeza de cada uno; entre las dos cabezas; el dedo; en lo alto;
// donde el bancal, por delante de los dos (en medio estorbaria a las demas escenas); la hoja que los tapa a los dos
enum : uint8_t { MID, HA, HB, FA, FB, UA, UB, TA, TB, PAIR, TAP, SKY, SOIL, ROOF };
// CHAIN: viene de donde estaba la de la linea de antes; ARC: dando un salto; UP: sube poco a poco; ONCE: los fotogramas, una sola vez; FIXED: no sigue a la cabeza si se inclina o se agacha
enum : uint16_t { CHAIN = 1, ARC = 2, UP = 4, ONCE = 8, BEHIND = 16, FLIP = 32, CLATE = 64, CWARM = 128, CCOLD = 256, FIXED = 512, CTRAIT = 1024, CPLAIN = 2048 };
enum : uint8_t { FX_SPARKS = 0x80, FX_CLODS, FX_CRUMBS, FX_STRANDS, FX_BRAWL, FX_ZEDS, FX_STARS, FX_SPLASH, FX_DRIPS, FX_GLOW };
// f, n, per: n fotogramas desde f, per ms cada uno. dx: hacia el otro (en MID, SOIL y TAP, a la derecha; en PAIR, hacia B)
struct Clip { uint16_t t, end; uint8_t id, at, f = 0, n = 0; uint16_t per = 0; int8_t dx = 0, dy = 0; uint16_t how = 0, tw = 400; };

struct Script { uint8_t scene, step; const Beat *b; const Clip *c; uint8_t nb, nc; uint16_t ms; };

// como duoAt, con un guion cualquiera
void duoPlay(const DuoCast &c, const Script &s, uint32_t t, DuoFrame &f);
