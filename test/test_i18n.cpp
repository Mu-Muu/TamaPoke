// Consistencia de las traducciones (i18n.cpp).
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../i18n.h"
#include "../pet.h"  // MED_COUNT
#include "../weather.h"  // WX_*, PH_*
#include <algorithm>
#include <ctype.h>
#include <set>
#include <string.h>
#include <vector>

static const char *LANG_NAME[LANG_COUNT] = { "EN", "ZH", "ES", "FR", "DE", "IT", "PT", "JA", "KO", "RU", "NL" };

// extrae la firma de los especificadores de printf de una cadena: "%lud" -> "lu"
static std::vector<std::string> specs(const char *s) {
  std::vector<std::string> out;
  const char *p = s;
  while (*p) {
    if (*p != '%') { p++; continue; }
    p++;
    if (*p == '%') { p++; continue; }   // %% es un literal
    std::string sig;
    while (*p && strchr("-+ #0", *p)) p++;             // banderas
    while (*p && isdigit((unsigned char)*p)) p++;      // ancho
    if (*p == '.') { p++; while (*p && isdigit((unsigned char)*p)) p++; }
    while (*p && strchr("lhzjt", *p)) { sig += *p; p++; }  // modificador
    if (!*p) { out.push_back(sig + "<incompleto>"); break; }
    sig += *p++;
    out.push_back(sig);
  }
  return out;
}

static std::string joinSpecs(const std::vector<std::string> &v) {
  std::string s;
  for (size_t i = 0; i < v.size(); i++) { if (i) s += ","; s += "%" + v[i]; }
  return s.empty() ? "(sin formato)" : s;
}

// letras (puntos de codigo) de una cadena UTF-8: los bytes de continuacion no cuentan
static size_t letrasUtf8(const char *s) {
  size_t n = 0;
  for (const char *c = s; *c; c++)
    if (((unsigned char)*c & 0xC0) != 0x80) n++;
  return n;
}

// firma esperada de cada cadena con formato, sacada de las llamadas del sketch
struct ExpectedFmt { StrId id; const char *sig; };
static const ExpectedFmt EXPECTED[] = {
  { S_POKEDEX_FMT,     "%u" },
  { S_NAME_FMT,        "%s,%s,%u" },
  { S_RELEASE_FMT,     "%s" },
  { S_STREAK_DAYS_FMT, "%u" },
  { S_STREAK_FMT,      "%u,%u" },
  { S_INFO_FMT,        "%lu" },
  { S_MEDALS_FMT,      "%d,%d" },
  { S_LVL_FMT,         "%u" },
  { S_NEXT_LVL_FMT,    "%u,%u" },
  { S_NEXT_LVL_H_FMT,  "%u,%u,%u" },
  { S_EVO_IN_FMT,      "%u,%u" },
  { S_MISTAKES_FMT,    "%u" },
  { S_FAREWELL_BTN,    "%s" },
  { S_RUNAWAY_BTN,     "%s" },
  { S_FARM_FMT,        "%u" },
  { S_SHOP_FMT,        "%ld" },
  { S_REGION_DONE_FMT, "%s" },
  { S_REGION_REWARD_FMT, "%d" },
  { S_STEPS_FMT,       "%lu" },
  { S_ALBUM_FMT,       "%d" },
  { S_SAY_CHESS_WIN_FMT, "%u" },
  { S_VISIT_FMT,       "%s" },
  { S_HOL_BIRTHDAY,    "%s" },  // OWNER_NAME (config.h)
  { S_SAY_LOVE,        "%s" },  // OWNER_NAME (config.h)
  { S_HARVEST_PTS_FMT, "%u" },
  { S_FX_STA_FMT,      "%u" },
  { S_FX_VIT_FMT,      "%u" },
  { S_FX_RES_FMT,      "%u" },
  { S_DATE_FMT,        "%u,%u" },
  { S_REPORT_FMT,      "%u,%u" },
  { S_REPORT_PTS_FMT,  "%ld" },
  { S_MEGA_NAME_FMT,   "%s,%s" },  // nombre, " X" / " Y" / ""
  { S_SECS_FMT,        "%u,%u" },  // segundos y decimas
  { S_METERS_FMT,      "%u,%u" },   // metros y centimetros (%02u)
  { S_VS_FMT,          "%s,%s" },  // los dos rivales
  { S_BONUS_UP_FMT,    "%u" },
  { S_BONUS_DOWN_FMT,  "%u" },  { S_KG_FMT,          "%u" },
  { S_PTS_FMT,         "%u,%u" },
  { S_MINSEC_FMT,      "%u,%u" },
  { S_GYMS_TITLE_FMT,  "%s" },
  { S_BADGES_FMT,      "%u" },
  { S_ROUND_FMT,       "%s,%u" },
  { S_GOT_BADGE_FMT,   "%s" },
  { S_BADGES_TOTAL_FMT, "%u" },
  { S_HOURS_FMT,       "%u" },
  { S_BUY_FOR_FMT,     "%u" },
  { S_BOOK_FMT,        "%ld" },
  { S_BOOK_CHESS_FMT,  "%u,%u" },
  { S_BOOK_IN_FMT,     "%u,%u" },
  { S_BOOK_EXTRA_FMT,  "%u,%u" },
  { S_REWARD_FMT,      "%u,%u" },
  { S_HOCKEY_FMT,      "%u,%u" },
  { S_HOCKEY_MAX_FMT,  "%u" },
  { S_LINK_ASK_FMT,    "%s" },
  { S_LINK_DONE_FMT,   "%s" },
  { S_FR_PHOTO_SUB_FMT, "%u" },
  { S_FR_GIFT_IN_FMT,  "%s" },
  { S_FR_GIFT_IN2_FMT, "%s" },
  { S_FR_GIFT_GOT_FMT, "%s" },
  { S_FR_RACE_IN_FMT,  "%s" },
  { S_FR_GYM_IN_FMT,   "%s" },
  { S_FR_GO_Q_FMT,     "%s" },
  { S_FR_TRADE_IN_FMT, "%s" },
  { S_FR_TRADE_GOT_FMT, "%s" },
  { S_FR_TRADE_HAS_FMT, "%s" },
  { S_SHINY_NOW_FMT,   "%s" },
  { S_ML_ONWAY_FMT,    "%u" },
  { S_ML_CARRIES_FMT,  "%s" },
  { S_ML_VISIT_Q_FMT,  "%s" },
  { S_ML_FROM_CARD_FMT, "%s" },
  { S_VZ_FROM_FMT,      "%s" },
  { S_ME_FMT,           "%s" },
  { S_ML_FROM_GIFT_FMT, "%s" },
  { S_ML_VISITED_FMT,  "%s,%s" },
  { S_BOOK_OUT_FMT,    "%u,%u" },
  { S_BOOK_LAST_FMT,   "%u,%u" },
  { S_WEEK_SUM_FMT,    "%u,%u" },
  { S_SPEND_Q_FMT,     "%u" },
  { S_MINS_FMT,        "%u" },
  { S_FARM_SUB_FMT,    "%u" },
  { S_OWN_FMT,         "%u" },
  { S_NEST_DAYS_FMT,   "%u" },
  { S_HATCH_WHY_FMT,   "%s" },
  { S_GOOD_AT_FMT,     "%s,%s" },
  { S_BASE_FMT,        "%u,%u,%u,%u" },
  { S_TRAIN_FMT,       "%u,%u,%u" },
  { S_FUN_TITLE_FMT,   "%ld" },
  { S_FUN_WHO_FMT,     "%u" },
  { S_PTS_COST_FMT,    "%u" },
  { S_MIN_LEFT_FMT,    "%u" },
  { S_HOURS_LEFT_FMT,  "%u" },
  { S_RIPE_FMT,        "%u" },
  { S_ALSO_GOT_FMT,    "%s" },
  // estancias en casa de un amigo (mail_ui.ino, guest_ui.ino, guest_scene.ino)
  { S_G_WAIT_FMT,      "%s,%u" },
  { S_G_LATE_FMT,      "%s" },
  { S_G_STAYING_FMT,   "%s" },
  { S_G_DECLINED_FMT,  "%s" },
  { S_G_AGAIN_FMT,     "%u" },
  { S_G_TRAVEL_FMT,    "%s" },
  { S_G_AT_FMT,        "%s,%u" },
  { S_G_AWAY_FMT,      "%s,%s" },
  { S_G_TODAY_FMT,     "%u" },
  { S_G_TOMORROW_FMT,  "%u" },
  { S_G_LATER_FMT,     "%u" },
  { S_G_FROM_FMT,      "%u" },
  { S_G_ASK_FMT,       "%s" },
  { S_G_INVITED_FMT,   "%s" },
  { S_G_GO_FMT,        "%s,%s" },
  { S_GS_WELCOME,      "%s,%s" },
  { S_GS_GOALS,        "%u" },
  { S_GS_BRICKS,       "%u" },
  { S_COOP_GIFT_FMT,   "%s" },
  { S_STAMPS_TOTAL_FMT, "%u" },
  { S_MAP_STAMPS_FMT,  "%u,%u" },
  { S_TRIP_PACKS,      "%d,%d" },
  { S_TRIP_MISSING,    "%s" },
  { S_TRIP_UPDATE,     "%s" },
  { S_PT_BACK_M_FMT,   "%u" },
  { S_PT_BACK_HM_FMT,  "%u,%u" },
  { S_PT_BACK_H_FMT,   "%u" },
  { S_PT_HM_FMT,       "%u,%u" },
};
static const int NUM_EXPECTED = (int)(sizeof(EXPECTED) / sizeof(EXPECTED[0]));

static const char *expectedSig(int id) {
  for (int i = 0; i < NUM_EXPECTED; i++)
    if ((int)EXPECTED[i].id == id) return EXPECTED[i].sig;
  return "(sin formato)";
}

// LANG_NAME con menos entradas que LANG_COUNT deja nulos (ya paso, CHANGELOG)
TEST(i18n, cada_idioma_tiene_su_nombre_en_los_tests) {
  for (int lang = 0; lang < LANG_COUNT; lang++) CHECK_MSG(LANG_NAME[lang] != NULL, std::to_string(lang));
  CHECK_EQ((int)LANG_COUNT, 11);
}

// lo guardado en "lang2" (0 ingles, 1 chino) sigue valiendo con los idiomas nuevos
TEST(i18n, ingles_y_chino_no_cambian_de_numero) {
  CHECK_EQ((int)LANG_EN, 0);
  CHECK_EQ((int)LANG_ZH, 1);
  int cjk = 0;
  for (int lang = 0; lang < LANG_COUNT; lang++) cjk += LANG_IS_CJK(lang) ? 1 : 0;
  CHECK_EQ(cjk, 3);
  CHECK(LANG_IS_CJK(LANG_ZH) && LANG_IS_CJK(LANG_JA) && LANG_IS_CJK(LANG_KO));
  // los que habia antes del ruso conservan su numero (la NVS guarda el indice)
  CHECK_EQ((int)LANG_KO, 8);
  CHECK_EQ((int)LANG_RU, 9);
  CHECK_EQ((int)LANG_NL, 10);
  CHECK(!LANG_IS_UTF8(LANG_NL));
  CHECK(LANG_IS_CYR(LANG_RU) && !LANG_IS_CJK(LANG_RU) && LANG_IS_UTF8(LANG_RU));
  CHECK(!LANG_IS_UTF8(LANG_EN) && !LANG_IS_UTF8(LANG_DE));
}

TEST(i18n, ningun_idioma_tiene_huecos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      char where[64];
      snprintf(where, sizeof(where), "[%s][id %d]", LANG_NAME[lang], id);
      CHECK_MSG(s != NULL, where);
      if (s) CHECK_MSG(s[0] != 0, std::string("cadena vacia ") + where);
    }
  }
  gLang = LANG_DEFAULT;
}

// La fuente del firmware (glcdfont.h de Arduino_GFX) es una tabla CP437 de 256
// glifos, asi que SI admite acentos, pero cada uno tiene que ocupar UN byte: la
// UI centra con strlen(t)*6, y un caracter UTF-8 de dos bytes descuadraria la
// etiqueta. Este test no prohibe los bytes altos, prohibe el UTF-8.
TEST(i18n, los_acentos_van_en_un_solo_byte_no_en_utf8) {
  // secuencias de arranque de UTF-8 multibyte: 0xC2-0xDF, 0xE0-0xEF, 0xF0-0xF4
  auto arranqueUtf8 = [](unsigned char c) {
    return (c >= 0xC2 && c <= 0xDF) || (c >= 0xE0 && c <= 0xEF) || (c >= 0xF0 && c <= 0xF4);
  };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_UTF8(lang)) continue;  // CJK y ruso van en UTF-8 a proposito, con fuente U8g2
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      const char *s = T((StrId)id);
      if (!s) continue;
      for (const char *c = s; *c; c++) {
        unsigned char u = (unsigned char)*c;
        if (u < 128) continue;                 // ASCII: siempre vale
        if (!arranqueUtf8(u)) continue;        // byte alto suelto: es CP437, vale
        // un arranque UTF-8 solo es sospechoso si le sigue un byte de
        // continuacion (0x80-0xBF): entonces son dos glifos donde deberia ir uno
        unsigned char sig = (unsigned char)*(c + 1);
        char msg[200];
        snprintf(msg, sizeof(msg),
                 "parece UTF-8 (0x%02X 0x%02X) en [%s][id %d]: los acentos van en octal, "
                 "un byte por caracter, o se descuadra el centrado", u, sig, LANG_NAME[lang], id);
        CHECK_MSG(!(sig >= 0x80 && sig <= 0xBF), msg);
      }
    }
  }
  gLang = LANG_DEFAULT;
}

// un %u de mas o de menos en una traduccion es una lectura de basura de la pila
TEST(i18n, los_formatos_coinciden_en_todos_los_idiomas) {
  for (int id = 0; id < STR_COUNT; id++) {
    gLang = LANG_EN;
    std::vector<std::string> ref = specs(T((StrId)id));
    for (int lang = 0; lang < LANG_COUNT; lang++) {
      gLang = (Lang)lang;
      std::vector<std::string> got = specs(T((StrId)id));
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s en vez de %s (EN)", LANG_NAME[lang], id,
               T((StrId)id), joinSpecs(got).c_str(), joinSpecs(ref).c_str());
      CHECK_MSG(got == ref, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

// ...y ademas tienen que cuadrar con lo que pasa el sketch en cada llamada
TEST(i18n, los_formatos_cuadran_con_las_llamadas_del_sketch) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    for (int id = 0; id < STR_COUNT; id++) {
      std::string got = joinSpecs(specs(T((StrId)id)));
      const char *want = expectedSig(id);
      char msg[256];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %s, se esperaba %s", LANG_NAME[lang], id,
               T((StrId)id), got.c_str(), want);
      CHECK_MSG(got == want, msg);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_estan_en_todos_los_idiomas) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    gLang = (Lang)lang;
    // los topes de longitud van en BYTES, que solo equivalen a caracteres con la
    // fuente CP437. En CJK cada kana ocupa 3 bytes y el limite real es de anchura
    // en pantalla, que aqui no se puede medir: eso se comprueba en la placa.
    const bool cjk = LANG_IS_CJK(lang);
    // el ruso si se puede medir: letras de 5 px contra los topes latinos de 6 px
    const bool ru = LANG_IS_CYR(lang);
    auto cabe = [&](const char *t, int tope) {
      return ru ? (int)letrasUtf8(t) * 5 <= tope * 6 : (int)strlen(t) <= tope;
    };
    for (int m = 0; m < MED_COUNT; m++) {
      const char *n = medalName(m), *d = medalDesc(m);
      char where[64];
      snprintf(where, sizeof(where), "[%s][medalla %d]", LANG_NAME[lang], m);
      CHECK_MSG(n && n[0], std::string("medalName vacio ") + where);
      CHECK_MSG(d && d[0], std::string("medalDesc vacio ") + where);
      if (!cjk && n) CHECK_MSG(cabe(n, 12), std::string("nombre demasiado largo ") + where + ": " + n);
      // la descripcion va en el boton de la ficha (renderCardMedals): 196 px con el
      // texto desde x+44 dejan 12 letras de 12 px
      if (!cjk && d) CHECK_MSG(cabe(d, 12), std::string("descripcion demasiado larga ") + where + ": " + d);
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, las_medallas_no_llevan_acentos) {
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_UTF8(lang)) continue;  // CJK y ruso van en UTF-8 con fuente U8g2
    gLang = (Lang)lang;
    for (int m = 0; m < MED_COUNT; m++) {
      for (const char *t : { medalName(m), medalDesc(m) })
        for (const char *c = t; c && *c; c++) CHECK_MSG((unsigned char)*c < 128, std::string("no ASCII: ") + t);
    }
  }
  gLang = LANG_DEFAULT;
}

// la caja de antes de cada prueba (sports.ino, 400 px) cabe 32 letras de 12 px
TEST(i18n, los_textos_de_las_pruebas_caben_en_su_caja) {
  const StrId ids[] = { S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
                        S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL,
                        S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP, S_BONUS_HIGHJUMP,
                        S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE, S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL };
  for (int lang = 0; lang < LANG_COUNT; lang++) {
    if (LANG_IS_CJK(lang)) continue;  // en CJK el ancho no es por bytes: se mira en la placa
    gLang = (Lang)lang;
    for (StrId id : ids) {
      // en ruso, letras de 5 px: 32 * 12 px = 384 px dan para 38 de 10 px
      size_t n = LANG_IS_CYR(lang) ? letrasUtf8(T(id)) * 5 / 6 : strlen(T(id));
      CHECK_MSG(n <= 32, std::string("no cabe en la caja [") + LANG_NAME[lang] + "]: " + T(id));
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(i18n, el_idioma_se_guarda_y_se_recupera) {
  mockNvsReset();
  setLang(LANG_EN);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_ZH;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang(LANG_NL);  // el ultimo de la tabla
  gLang = LANG_EN;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_NL);
  gLang = LANG_DEFAULT;
}

// el idioma que no es el de por defecto: los tests de "vuelve al defecto" parten de el
static const Lang OTRO_IDIOMA = LANG_DEFAULT == LANG_EN ? LANG_ZH : LANG_EN;

TEST(i18n, sin_ajuste_guardado_arranca_en_el_idioma_por_defecto) {
  mockNvsReset();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  CHECK_EQ((int)LANG_DEFAULT, (int)LANG_EN);  // el instalador web arranca en ingles
  gLang = LANG_DEFAULT;
}

// la clave vieja "lang" guardaba un indice de la tabla de 9 idiomas (8 = chino):
// no se lee, asi que una placa que venia de esa version arranca en el defecto
TEST(i18n, la_clave_vieja_de_9_idiomas_se_ignora) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang", 1);  // era el ingles; hoy el 1 seria el chino
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, un_idioma_invalido_en_la_nvs_no_rompe_nada) {
  mockNvsReset();
  Preferences p;
  p.begin("tamapoke", false);
  p.putUChar("lang2", 200);  // valor corrupto
  p.end();
  gLang = OTRO_IDIOMA;
  loadLang();
  CHECK_EQ((int)gLang, (int)LANG_DEFAULT);
  gLang = LANG_DEFAULT;
}

TEST(i18n, setLang_rechaza_valores_fuera_de_rango) {
  mockNvsReset();
  setLang(LANG_EN);
  setLang((Lang)LANG_COUNT);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  setLang((Lang)250);
  CHECK_EQ((int)gLang, (int)LANG_EN);
  gLang = LANG_DEFAULT;
}

// ---------------------------------------------------------------- ruso
// La fuente cirilica (cyrfont.h) solo trae ASCII imprimible y el
// cirilico basico: sin comillas angulares, rayas largas ni el signo de numero.
// Un caracter fuera de eso no se pinta. Se decodifica el UTF-8 a mano y se exige
// que sea valido.
static bool rusoPintable(const char *s, std::string &malo) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    uint32_t cp;
    int extra;
    if (*p < 0x80) { cp = *p; extra = 0; }
    else if ((*p & 0xE0) == 0xC0) { cp = *p & 0x1F; extra = 1; }
    else if ((*p & 0xF0) == 0xE0) { cp = *p & 0x0F; extra = 2; }
    else { malo = "byte de arranque invalido"; return false; }
    const unsigned char *ini = p++;
    for (int k = 0; k < extra; k++, p++) {
      if ((*p & 0xC0) != 0x80) { malo = "UTF-8 cortado"; return false; }
      cp = (cp << 6) | (*p & 0x3F);
    }
    bool ok = (cp >= 0x20 && cp <= 0x7E) || cp == 0x401 || cp == 0x451 || (cp >= 0x410 && cp <= 0x44F);
    if (!ok) { malo = std::string((const char *)ini, p - ini); return false; }
  }
  return true;
}

TEST(i18n, el_ruso_solo_usa_letras_de_su_fuente) {
  gLang = LANG_RU;
  for (int id = 0; id < STR_COUNT; id++) {
    std::string malo;
    const char *s = T((StrId)id);
    CHECK_MSG(rusoPintable(s, malo), std::string("[RU][id ") + std::to_string(id) + "] \"" + s + "\": " + malo);
  }
  for (int m = 0; m < MED_COUNT; m++) {
    const char *tab[2] = { medalName(m), medalDesc(m) };
    for (const char *t : tab) {
      std::string malo;
      CHECK_MSG(rusoPintable(t, malo), std::string("[RU][medalla ") + std::to_string(m) + "] " + t + ": " + malo);
    }
  }
  gLang = LANG_DEFAULT;
}

// No hay sitio para medir cada caja de la pantalla, pero los seis idiomas latinos
// ya caben en ellas: el ruso y el neerlandes, que llegaron despues, no pueden ser
// mas anchos que el mas ancho de ellos.
// Latino y neerlandes: bytes x 6 px (CP437, un byte por letra); ruso: letras x 5 px.
// Dos excepciones, donde la pantalla mide en vez de suponer:
//  - S_VIN: statBarX() (screens.ino) mide las etiquetas y aparta la barra.
//  - S_VOL_*: los tres niveles van en el mismo hueco, el del mas ancho (MEDIUM).
TEST(i18n, ruso_y_neerlandes_no_son_mas_anchos_que_el_latino_mas_ancho) {
  const Lang latinos[] = { LANG_EN, LANG_ES, LANG_FR, LANG_DE, LANG_IT, LANG_PT };
  auto latinoMasAncho = [&](int id) {
    size_t t = 0;
    for (Lang l : latinos) {
      gLang = l;
      t = std::max(t, strlen(T((StrId)id)) * 6);
    }
    return t;
  };
  for (int id = 0; id < STR_COUNT; id++) {
    if (id == S_VIN || id == S_RAR_RARE || id == S_RAR_LEGEND) continue;  // la rareza, al nacer, va sola en su linea
    if (id == S_TRIP_MISSING) continue;  // va detras de S_TRIP_PACKS: se mide la linea entera, abajo
    size_t tope = latinoMasAncho(id);
    if (id == S_VOL_HIGH || id == S_VOL_MED || id == S_VOL_LOW)
      tope = std::max({ latinoMasAncho(S_VOL_HIGH), latinoMasAncho(S_VOL_MED), latinoMasAncho(S_VOL_LOW) });
    for (Lang l : { LANG_RU, LANG_NL }) {
      gLang = l;
      const char *t = T((StrId)id);
      size_t ancho = LANG_IS_CYR(l) ? letrasUtf8(t) * 5 : strlen(t) * 6;
      char msg[400];
      snprintf(msg, sizeof(msg), "[%s][id %d] \"%s\": %u px, el latino mas ancho %u px", LANG_NAME[l], id, t,
               (unsigned)ancho, (unsigned)tope);
      CHECK_MSG(ancho <= tope, msg);
    }
  }
  size_t tope = 0;
  auto linea = [](Lang l) {
    gLang = l;
    return (letrasUtf8(T(S_TRIP_PACKS)) + letrasUtf8(T(S_TRIP_MISSING))) * (LANG_IS_CYR(l) ? 5 : 6);
  };
  for (Lang l : { LANG_EN, LANG_ES, LANG_FR, LANG_DE, LANG_IT, LANG_PT }) {
    gLang = l;
    tope = std::max(tope, (strlen(T(S_TRIP_PACKS)) + strlen(T(S_TRIP_MISSING))) * 6);
  }
  CHECK(linea(LANG_RU) <= tope && linea(LANG_NL) <= tope);
  gLang = LANG_DEFAULT;
}

// la suerte del ajedrez va bajo el titulo de ocio (funHeader, y=66, tamano 2): a esa altura el cristal mide 319 px
TEST(i18n, la_suerte_del_ajedrez_cabe_en_el_cristal) {
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    for (StrId id : { S_LUCK_NONE, S_LUCK_PLAYED, S_LUCK_WON }) {
      const char *t = T(id);
      size_t px = 0;  // en CJK, 16 px las suyas (3 bytes) y 8 el ASCII
      if (LANG_IS_CJK(l)) for (const char *c = t; *c; c++) px += (*c & 0xC0) == 0x80 ? 0 : *c & 0x80 ? 16 : 8;
      else px = LANG_IS_CYR(l) ? letrasUtf8(t) * 10 : strlen(t) * 12;
      CHECK_MSG(px && px <= 319, std::string("[") + LANG_NAME[l] + "] " + t + ": " + std::to_string(px) + " px");
    }
  }
  gLang = LANG_DEFAULT;
}

// los textos del viaje, a tamano 2: las preguntas y avisos en un cartel de 338 px (drawAskBox) y los botones
// de "volver a casa" y "salir" en dos de 144
TEST(i18n, los_textos_del_viaje_caben_en_su_cartel) {
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    for (int id = S_TRIP_HOME_Q; id <= S_STAMP_HAD; id++) {
      const char *t = T((StrId)id);
      size_t px = 0;  // en CJK, 16 px las suyas (3 bytes) y 8 el ASCII
      if (LANG_IS_CJK(l)) for (const char *c = t; *c; c++) px += (*c & 0xC0) == 0x80 ? 0 : *c & 0x80 ? 16 : 8;
      else px = LANG_IS_CYR(l) ? letrasUtf8(t) * 10 : strlen(t) * 12;
      size_t tope = id == S_TRIP_HOME || id == S_TRIP_STAY || id == S_TRIP_KEEP ? 132 : 322;
      CHECK_MSG(px && px <= tope, std::string("[") + LANG_NAME[l] + "] " + t + ": " + std::to_string(px) + " px");
    }
  }
  // los avisos de la tarjeta (drawToast): 32 px mas, y a esa altura el circulo mide 364
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    for (StrId id : { S_TRIP_CHECK_SD, S_TRIP_RESTART, S_TRIP_OLD_MAPS }) {
      const char *t = T(id);
      size_t px = 0;
      if (LANG_IS_CJK(l)) for (const char *c = t; *c; c++) px += (*c & 0xC0) == 0x80 ? 0 : *c & 0x80 ? 16 : 8;
      else px = LANG_IS_CYR(l) ? letrasUtf8(t) * 10 : strlen(t) * 12;
      CHECK_MSG(px && px + 32 <= 364, std::string("[") + LANG_NAME[l] + "] " + t + ": " + std::to_string(px) + " px");
    }
  }
  gLang = LANG_DEFAULT;
  // se cogen por posicion: el tiempo desde WX_CLEAR y la luz desde PH_DAY
  CHECK(S_SKY_STORM - S_SKY_CLEAR == WX_STORM - WX_CLEAR && S_SKY_NIGHT - S_SKY_DAY == PH_NIGHT - PH_DAY);
}

// Dos cajas de la ficha medidas en la placa, a tamano 2 (10 px por letra rusa),
// donde "no mas ancho que el latino" no bastaba porque los latinos tampoco cabian
// (ahora si: los_latinos_caben_en_las_cajas_de_la_ficha):
//  - medallas (renderCardMedals): boton de 196 px, texto desde x+44 -> 14 letras
//    dejan aire hasta el borde
//  - efecto de cada capacidad (drawAbility): empieza en statBarX() y a esa altura
//    el circulo acaba en x=440
TEST(i18n, el_ruso_cabe_en_las_cajas_de_la_ficha) {
  gLang = LANG_RU;
  for (int m = 0; m < MED_COUNT; m++)
    CHECK_MSG(letrasUtf8(medalDesc(m)) <= 14, std::string("[RU] descripcion de medalla: ") + medalDesc(m));
  size_t etiqueta = 0;
  for (StrId id : { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_VIN })
    etiqueta = std::max(etiqueta, letrasUtf8(T(id)) * 10);
  const size_t barX = std::max<size_t>(150, 96 + etiqueta + 12);
  for (StrId id : { S_FX_STA_FMT, S_FX_VIT_FMT, S_FX_RES_FMT }) {
    size_t fin = barX + letrasUtf8(T(id)) * 10;  // "%u%%" y "100%" son 4 letras
    CHECK_MSG(fin <= 440, std::string("[RU] efecto de capacidad: ") + T(id));
  }
  gLang = LANG_DEFAULT;
}

// Las mismas cajas en los idiomas latinos y el neerlandes (CP437: 12 px por letra a tamano 2).
// La descripcion de medalla ya la vigila las_medallas_estan_en_todos_los_idiomas
// (12 letras); aqui va el efecto de cada capacidad, que en frances se salia de
// la pantalla y volvia a entrar por la izquierda.
TEST(i18n, los_latinos_caben_en_las_cajas_de_la_ficha) {
  for (Lang lang : { LANG_EN, LANG_ES, LANG_FR, LANG_DE, LANG_IT, LANG_PT, LANG_NL }) {
    gLang = lang;
    size_t etiqueta = 0;
    for (StrId id : { S_STAT_ATK, S_STAT_DEF, S_STAT_SPE, S_STAT_WGT, S_VIN })
      etiqueta = std::max(etiqueta, strlen(T(id)) * 12);
    const size_t barX = std::max<size_t>(150, 96 + etiqueta + 12);
    for (StrId id : { S_FX_STA_FMT, S_FX_VIT_FMT, S_FX_RES_FMT }) {
      size_t fin = barX + strlen(T(id)) * 12;  // "%u%%" y "100%" son 4 letras
      CHECK_MSG(fin <= 440, std::string("[") + LANG_NAME[lang] + "] efecto de capacidad: " + T(id));
    }
  }
  gLang = LANG_DEFAULT;
}

// el ruso y el neerlandes estan traducidos enteros: si un texto coincide con el
// ingles es que se quedo sin traducir (salvo los que son iguales en todos:
// numeros, "Lv.", OK...)
TEST(i18n, ruso_y_neerlandes_no_se_quedan_en_ingles) {
  // en neerlandes se dicen igual que en ingles (los juegos dicen Gym y Badge;
  // ENE abrevia Energie, que se entiende en Flandes y en Holanda),
  // y los nombres de Pokemon, regiones y Mega siguen en ingles
  const std::set<std::string> igualNl = {
    "Water", "GYM", "GYMS", "%s GYMS", "Badges", "Badges %u/8", "%u badges",
    "LEAGUE", "Elite Four", "START", "High five!", "POKEDEX %u/1025", "UNOVA",
    "MEGA %s%s", "ENE",
  };
  for (Lang l : { LANG_RU, LANG_NL }) {
    for (int id = 0; id < STR_COUNT; id++) {
      gLang = LANG_EN;
      std::string en = T((StrId)id);
      gLang = l;
      std::string tr = T((StrId)id);
      if (tr != en) continue;
      if (l == LANG_NL && igualNl.count(en)) continue;
      bool letras = false;  // solo cuenta si el ingles tiene alguna palabra
      for (char c : en) letras |= (isalpha((unsigned char)c) != 0);
      // los que el aleman o el espanol tambien dejan igual son siglas o nombres
      gLang = LANG_DE;
      bool igualDe = en == T((StrId)id);
      gLang = LANG_ES;
      bool igualEs = en == T((StrId)id);
      CHECK_MSG(!letras || igualDe || igualEs,
                std::string("[") + LANG_NAME[l] + "][id " + std::to_string(id) + "] sin traducir: " + en);
    }
  }
  gLang = LANG_DEFAULT;
}
