// La personalidad de cada especie (persona.h): todas distintas, con todo dentro de su sitio.
#include "framework.h"
#include "../dex.h"
#include "../i18n.h"
#include "../persona.h"
#include "../persona_data.h"
#include "../yard.h"
#include <cstring>
#include <string>

static int distintas(const Persona &a, const Persona &b) {
  return (a.temper != b.temper) + (a.spot != b.spot) + (a.habit != b.habit) + (a.tone != b.tone) + (a.candy != b.candy) + (a.play != b.play) +
         (a.pace != b.pace) + (a.touch != b.touch) + (a.wx != b.wx) + (a.wxNo != b.wxNo) + (a.noTouch != b.noTouch) + (a.hour != b.hour) +
         (a.flavor != b.flavor);
}

TEST(persona, no_hay_dos_iguales) {
  int minimo = 99;
  for (int i = 1; i <= PERSONA_N; i++)
    for (int k = i + 1; k <= PERSONA_N; k++) minimo = std::min(minimo, distintas(PERSONAS[i], PERSONAS[k]));
  CHECK(minimo >= 4);
}

TEST(persona, las_fichas_son_validas) {
  for (int d = 0; d <= PERSONA_N; d++) {
    const Persona &p = personaOf(d);
    CHECK(p.temper < TP_COUNT && p.spot < SP_COUNT && p.habit < HB_COUNT && p.play < PL_COUNT && p.pace < 5);
    CHECK(p.wx < 6 && p.wxNo < 6 && p.wx != p.wxNo && p.touch != p.noTouch && p.flavor < 6);
    if (!d) continue;
    // no le lleva la contraria a Pet::weatherFeel (playa: lluvia; bosque: sol; volcan: odia la lluvia; nieve)
    int b = DEX_TBL[d].biome;
    if (b == 1) CHECK(p.wx == 3);
    if (b == 2) CHECK(p.wxNo != 0);
    if (b == 3) CHECK(p.wx != 3 && p.wxNo == 3 && p.habit != HB_SOAK);
    if (b == 5) CHECK(p.wx == 4);
  }
  CHECK(&personaOf(-1) == &personaOf(0) && &personaOf(PERSONA_N + 1) == &personaOf(0));  // fuera de la tabla, la de repuesto
}

TEST(persona, todas_tienen_que_decir_en_todos_los_idiomas) {
  Lang antes = gLang;
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    for (int d = 1; d <= PERSONA_N; d++) {
      for (int s = 0; s < PS_COUNT; s++) {
        const char *t = personaSay(d, s);
        CHECK(t && *t);
        CHECK((s == PS_LOVE) == (strstr(t, "%s") != nullptr) && (s == PS_LOVE || !strchr(t, '%')));  // PS_LOVE va a snprintf
      }
      for (int k = 0; k < PK_COUNT; k++) CHECK(personaLike(d, k) && *personaLike(d, k));
      CHECK(!personaOwn(d, 2));
    }
    CHECK(personaOwn(37, 0) && personaOwn(37, 1) && !personaOwn(1025, 0));
  }
  gLang = LANG_ZH;
  std::string zh = personaSay(37, PS_HELLO);
  gLang = LANG_DE;
  std::string de = personaSay(37, PS_HELLO);
  gLang = LANG_EN;
  CHECK(zh != de && de == personaSay(37, PS_HELLO));  // sin traducir: en ingles
  gLang = antes;
}

TEST(persona, cada_hora_tiene_su_parte_del_dia) {
  CHECK(personaHour(5) == TM_MORNING && personaHour(9) == TM_MORNING && personaHour(10) == TM_NOON && personaHour(16) == TM_NOON);
  CHECK(personaHour(17) == TM_DUSK && personaHour(19) == TM_DUSK && personaHour(20) == TM_NIGHT && personaHour(4) == TM_NIGHT && personaHour(0) == TM_NIGHT);
}

TEST(persona, los_sitios_favoritos_estan_en_el_patio_y_separados) {
  float x[SP_COUNT], y[SP_COUNT];
  for (int i = 0; i < SP_COUNT; i++) {
    yardPlace(i, x[i], y[i]);
    float dx = (x[i] - YARD_CX) / YARD_RX, dy = (y[i] - YARD_CY) / YARD_RY;
    CHECK(dx * dx + dy * dy <= 1.002f);
    for (int k = 0; k < i; k++) CHECK(hypotf(x[i] - x[k], y[i] - y[k]) > 25);
  }
}
