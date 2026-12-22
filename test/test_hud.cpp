// Las pildoras de los ajustes, el aviso de paisaje / patio y la bateria encima del patio (hud.h).
#include "framework.h"
#include "../hud.h"

// ¿el rectangulo entero dentro del circulo de radio r?
static bool enCirculo(int x0, int y0, int x1, int y1, int r) {
  for (int x : { x0, x1 })
    for (int y : { y0, y1 })
      if ((x - 233) * (x - 233) + (y - 233) * (y - 233) > r * r) return false;
  return true;
}

// ancho a tamano 2, como textW(): CP437 12 px por letra; ruso 10; CJK 16 las suyas y 8 el ASCII, y 1 de la pseudo-negrita
static int ancho2(int lang, const char *t) {
  int n = 0, cjk = 0;
  for (const char *c = t; *c; c++) {
    if (LANG_IS_UTF8(lang) && (*c & 0xC0) == 0x80) continue;
    n++;
    cjk += *c & 0x80 ? 16 : 8;
  }
  return LANG_IS_CJK(lang) ? cjk + 1 : LANG_IS_CYR(lang) ? n * 10 : n * 12;
}

TEST(hud, las_pildoras_caben_en_el_circulo_y_no_se_pisan) {
  for (int i = 0; i < PILL_N; i++) {
    const Pill &p = PILLS[i];
    // con lo que se puede tocar (4 px arriba y abajo), a 8 px del borde (radio 233)
    CHECK_MSG(enCirculo(p.x, TEMP_PILL_Y - 4, p.x + p.w, TEMP_PILL_Y + TEMP_PILL_H + 4, 225), std::to_string(i));
    if (i) CHECK_MSG(p.x - (PILLS[i - 1].x + PILLS[i - 1].w) >= 8, std::to_string(i));
  }
  CHECK_EQ(PILLS[0].x + PILLS[PILL_N - 1].x + PILLS[PILL_N - 1].w, 466);  // centradas
  CHECK(TEMP_PILL_Y + TEMP_PILL_H + 4 <= 190);  // sin llegar a los botones de debajo (SET_BTN_Y0)
}

TEST(hud, cada_pildora_se_toca_en_su_sitio) {
  int n[PILL_N + 1] = { 0 };
  for (int y = 0; y < 466; y++)
    for (int x = 0; x < 466; x++) {
      int dentro = 0, cual = PILL_N;
      for (int i = 0; i < PILL_N; i++)
        if (x >= PILLS[i].x && x < PILLS[i].x + PILLS[i].w && y >= 151 && y < 187) { dentro++; cual = i; }
      if (dentro > 1 || pillAt(x, y) != cual) CHECK_MSG(false, std::to_string(x) + "," + std::to_string(y));
      n[pillAt(x, y)]++;
    }
  for (int i = 0; i < PILL_N; i++) CHECK_EQ(n[i], PILLS[i].w * 36);
}

TEST(hud, el_aviso_al_elegir_el_paisaje) {
  CHECK_EQ((int)viewHint(false, true, false), (int)S_VIEW_EGGS);
  CHECK_EQ((int)viewHint(false, true, true), (int)S_VIEW_EGGS);  // los huevos, antes que el viaje
  CHECK_EQ((int)viewHint(false, false, true), (int)S_VIEW_TRIP);
  CHECK_EQ((int)viewHint(false, false, false), (int)STR_COUNT);
  for (int k = 0; k < 4; k++) CHECK_EQ((int)viewHint(true, k & 1, k & 2), (int)STR_COUNT);  // al patio, nada
}

// drawToast (farm_ui.ino): de y = 92 a 132, el texto a tamano 2 y 32 px mas
TEST(hud, los_avisos_caben_en_su_cartel) {
  for (int l = 0; l < LANG_COUNT; l++) {
    gLang = (Lang)l;
    for (StrId id : { S_VIEW_EGGS, S_VIEW_TRIP }) {
      int w = ancho2(l, T(id)) + 32;
      CHECK_MSG(enCirculo(233 - w / 2, 92, 233 - w / 2 + w, 132, 233), std::string(T(id)) + ": " + std::to_string(w) + " px");
    }
  }
  gLang = LANG_DEFAULT;
}

TEST(hud, el_color_del_porcentaje) {
  CHECK_EQ(batPcColor(100, false), UI_WHITE);
  CHECK_EQ(batPcColor(20, false), UI_WHITE);
  CHECK_EQ(batPcColor(19, false), UI_BAR_WARN);
  CHECK_EQ(batPcColor(15, false), UI_BAR_WARN);
  CHECK_EQ(batPcColor(14, false), UI_BAR_BAD);
  CHECK_EQ(batPcColor(0, false), UI_BAR_BAD);
  for (int pc : { 0, 14, 19, 100 }) CHECK_EQ(batPcColor(pc, true), BAT_PC_CHARGE);
}

TEST(hud, con_el_ajuste_apagado_todo_sigue_igual) {
  for (int pc = -1; pc <= 100; pc++)
    for (bool carga : { false, true })
      for (int wp = 26; wp <= 90; wp++) {  // la cuenta de antes, tal cual
        bool bat = pc >= 0 && (carga || pc < 20);
        int wb = hudBatW(false, pc, carga, 48);
        if (wb != (bat ? 38 : 0) || hudRowX(wb, wp) != 233 - (wp + (bat ? 38 : 0)) / 2) CHECK_MSG(false, std::to_string(pc));
      }
  CHECK_EQ(hudBatW(true, -1, false, 48), 0);  // sin bateria no hay numero
  CHECK_EQ(hudBatW(true, 85, false, 36), 48);
}

TEST(hud, la_bateria_y_seis_cifras_de_monedas_no_se_salen) {
  for (int l = 0; l < LANG_COUNT; l++) {
    int wt = ancho2(l, "100%"), wb = hudBatW(true, 100, false, wt), wp = 18 + ancho2(l, "999999"), x = hudRowX(wb, wp);
    CHECK(enCirculo(x - 2, 64, x + wb + wp + 2, 66 + 16 + 2, 225));  // py = 66, con el borde de las letras
    CHECK(abs((x + x + wb + wp) - 466) <= 1);  // centrado
    CHECK(x + wb - 12 >= x + wt);  // lo que abre la tienda (gPtsX0 - 12) no llega al numero de la bateria
  }
}
