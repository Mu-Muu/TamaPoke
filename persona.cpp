#include "persona.h"
#include "i18n.h"
#include "persona_data.h"

static int lang() { return gLang == LANG_ZH; }

const Persona &personaOf(int16_t dex) { return PERSONAS[dex >= 1 && dex <= PERSONA_N ? dex : 0]; }

const char *personaSay(int16_t dex, uint8_t s) {
  return s >= PS_COUNT ? nullptr : PERSONA_SAY[lang()][s][personaOf(dex).temper];
}

const char *personaLike(int16_t dex, uint8_t t) {
  if (t >= PK_COUNT) return nullptr;
  const Persona &p = personaOf(dex);
  const uint8_t v[PK_COUNT] = { p.spot, p.tone, p.habit, p.play, p.wx, p.wxNo, p.hour, p.touch, p.noTouch, p.candy, p.flavor };
  return PERSONA_LIKE[lang()][t][v[t]];
}

const char *personaOwn(int16_t dex, uint8_t i) {
  if (i > 1) return nullptr;
  for (const PersonaOwn &o : PERSONA_OWN)
    if (o.dex == dex) return o.say[lang()][i];
  return nullptr;
}

uint8_t personaHour(int h) { return h >= 5 && h < 10 ? TM_MORNING : h >= 10 && h < 17 ? TM_NOON : h >= 17 && h < 20 ? TM_DUSK : TM_NIGHT; }
