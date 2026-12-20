// Cada especie, a su manera: caracter, gustos, costumbres y forma de hablar.
// La ficha de cada una y los textos (chino e ingles) los genera tools/make_persona.py en persona_data.h;
// lo que hace en pantalla esta en habit.ino. No cambia numeros del juego: ni puntos ni barras.
#pragma once
#include <stdint.h>

// en el mismo orden que tools/persona_text.py
enum : uint8_t { TP_LIVELY, TP_CALM, TP_SHY, TP_BRAVE, TP_FOODIE, TP_LAZY, TP_CURIOUS, TP_PROUD, TP_GENTLE, TP_NAUGHTY,
                 TP_EARNEST, TP_DREAMY, TP_COUNT };
enum : uint8_t { SP_POND, SP_FLOWERS, SP_TREE_L, SP_TREE_R, SP_HOUSE, SP_MAIL, SP_PINE, SP_GRASS, SP_MIDDLE, SP_FRONT, SP_COUNT };
enum : uint8_t { HB_PATROL, HB_SOAK, HB_SNIFF, HB_NAP, HB_CHASE, HB_PRACTICE, HB_DANCE, HB_HIDE, HB_GAZE, HB_DIG, HB_LAPS,
                 HB_SNEAK, HB_GREET, HB_BALL, HB_LETTER, HB_STILL, HB_COUNT };
enum : uint8_t { PL_HOP, PL_SPIN, PL_BALL, PL_POSE, PL_LAUGH, PL_COUNT };  // el orden de playStyle
enum : uint8_t { TC_HEAD, TC_BELLY, TC_STROKE, TC_SPIN, TC_COUNT };
enum : uint8_t { TM_MORNING, TM_NOON, TM_DUSK, TM_NIGHT, TM_COUNT };

struct Persona {
  uint8_t temper : 4, spot : 4;
  uint8_t habit : 4, tone : 3, candy : 1;   // candy: prefiere los caramelos a las bayas
  uint8_t play : 3, pace : 3, touch : 2;    // pace 0-4: despacio .. deprisa
  uint8_t wx : 3, wxNo : 3, noTouch : 2;    // tiempo que le gusta y que no: WX_* - 1 (weather.h)
  uint8_t hour : 2, flavor : 3;
};

// lo que puede decir segun lo que pasa
enum : uint8_t { PS_CHAT1, PS_CHAT2, PS_CHAT3, PS_HELLO, PS_MORNING, PS_NIGHT, PS_HUNGRY, PS_DIRTY, PS_TIRED, PS_BORED, PS_LOVE,
                 PS_HEAD, PS_BELLY, PS_TICKLE, PS_ANNOY, PS_STROKE, PS_SPIN, PS_YUM, PS_FUN, PS_STRETCH, PS_HOLIDAY, PS_COUNT };
// lo que cuenta de si mismo
enum : uint8_t { PK_SPOT, PK_TONE, PK_HABIT, PK_PLAY, PK_WX, PK_WXNO, PK_TIME, PK_TOUCH, PK_NOTOUCH, PK_FOOD, PK_FLAVOR, PK_COUNT };

const Persona &personaOf(int16_t dex);
// en chino; en los demas idiomas, de momento en ingles. PS_LOVE lleva %s: el nombre del dueño
const char *personaSay(int16_t dex, uint8_t situation);
const char *personaLike(int16_t dex, uint8_t topic);
const char *personaOwn(int16_t dex, uint8_t i);  // frase propia 0/1; nullptr si esa especie no tiene
uint8_t personaHour(int hour);                   // hora 0-23 -> TM_*
