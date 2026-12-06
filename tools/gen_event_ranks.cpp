// Escribe website/lib/eventRanks.ts: los 5 mejores de cada prueba del torneo para la guia, con
// las reglas del firmware (athleteRating de sport.h: stats de la especie, etapa de evolucion y
// primer tipo; genes normales, sin entrenar y sin mega). Por region (las especies hasta esa
// region, en el orden de la pokedex) y sin o con legendarios.
//   c++ -std=c++17 -ffp-contract=off -I test/shim -o /tmp/gen_event_ranks tools/gen_event_ranks.cpp
//   /tmp/gen_event_ranks > website/lib/eventRanks.ts
// -ffp-contract=off: las mismas cuentas en cualquier maquina. test/test_tools.py comprueba que el
// archivo es el que sale de aqui.
#include <stdio.h>
#include <ctype.h>
#include <set>
#include <string>
#include <vector>
#include <algorithm>
#include "../sport.h"
#include "../regions.h"

static const int TOP = 5;

// nombre ingles como en los juegos (DEX_TBL lo guarda en mayusculas ASCII)
static std::string nameEn(int d) {
  switch (d) {
    case 29: return "Nidoran♀";
    case 32: return "Nidoran♂";
    case 83: return "Farfetch'd";
    case 250: return "Ho-Oh";
    case 669: return "Flabébé";
    case 782: return "Jangmo-o";
    case 783: return "Hakamo-o";
    case 784: return "Kommo-o";
  }
  std::string s = DEX_TBL[d].name;
  bool up = true;  // mayuscula al empezar y despues de espacio, guion o punto
  for (char &c : s) {
    if (isalpha((unsigned char)c)) {
      if (!up) c = (char)tolower((unsigned char)c);
      up = false;
    } else {
      up = c == ' ' || c == '-' || c == '.';
    }
  }
  return s;
}

static std::vector<int> best(int region, bool legend, uint8_t ev) {
  std::vector<std::pair<float, int>> all;
  for (int d = 1; d <= REGIONS[region].last; d++)
    if (legend || DEX_TBL[d].rarity != R_LEGENDARIO) all.push_back({ -athleteRating(athleteOf(d), ev), d });
  std::sort(all.begin(), all.end());  // la mejor primero; empatadas, por numero
  std::vector<int> out;
  for (int i = 0; i < TOP && i < (int)all.size(); i++) out.push_back(all[i].second);
  return out;
}

int main() {
  std::vector<int> lists[REGION_COUNT][2][EV_COUNT];
  std::set<int> used;
  for (int r = 0; r < REGION_COUNT; r++)
    for (int l = 0; l < 2; l++)
      for (int e = 0; e < EV_COUNT; e++) {
        lists[r][l][e] = best(r, l, e);
        used.insert(lists[r][l][e].begin(), lists[r][l][e].end());
      }
  printf("// GENERADO por tools/gen_event_ranks.cpp desde sport.h, dex.h y regions.h - no editar a mano.\n");
  printf("// Los %d mejores de cada prueba del torneo con las reglas del firmware (athleteRating: stats de\n", TOP);
  printf("// la especie, etapa de evolucion y primer tipo; genes normales, sin entrenar y sin mega).\n");
  printf("export type RankMon = { en: string; zh: string };\n");
  printf("export const RANK_MONS: Record<number, RankMon> = {\n");
  for (int d : used) {
    const char *zh = DEX_NAME_ZH[d] ? DEX_NAME_ZH[d] : DEX_TBL[d].name;
    printf("  %d: { en: \"%s\", zh: \"%s\" },\n", d, nameEn(d).c_str(), zh);
  }
  printf("};\n");
  printf("// EVENT_RANKS[region][0 sin legendarios, 1 con ellos][prueba, en el orden de sport.h]:\n");
  printf("// numeros de la pokedex, el mejor primero\n");
  printf("export const EVENT_RANKS: number[][][][] = [\n");
  for (int r = 0; r < REGION_COUNT; r++) {
    printf("  [\n");
    for (int l = 0; l < 2; l++) {
      printf("    [\n");
      for (int e = 0; e < EV_COUNT; e++) {
        printf("      [");
        for (size_t i = 0; i < lists[r][l][e].size(); i++) printf("%s%d", i ? ", " : "", lists[r][l][e][i]);
        printf("],\n");
      }
      printf("    ],\n");
    }
    printf("  ],\n");
  }
  printf("];\n");
  return 0;
}
