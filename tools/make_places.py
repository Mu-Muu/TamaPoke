#!/usr/bin/env python3
"""Los sitios del viaje: de la lista en CSV a places_data.h.

    python3 tools/make_places.py [lista.csv]

A la placa solo van los primeros BOARD, y esa tabla ya no cambia; los demas viajan en la SD (make_trips.py).
El numero de un sitio es su fila, y es lo que guardan los sellos y los huevos: no puede cambiar. Los sitios
nuevos van al final de la lista; si alguno de los de antes cambia de numero, falla y no escribe nada (para
empezar de cero, mientras no haya placas con ella: borrar places_data.h).
"""
import csv
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CSV = os.path.join(ROOT, 'tools', 'places.csv')
OUT = os.path.join(ROOT, 'places_data.h')
with open(os.path.join(ROOT, 'travel.h'), encoding='utf-8') as fh:
    MAX = int(re.search(r'^#define TRAVEL_MAX (\d+)', fh.read(), re.M).group(1))  # los que caben en el libro
FIRST = 'sail_village'   # la primera parada
BOARD = 76               # los que lleva la placa

# zona -> region de la Pokedex que la abre (desde 0): la 5 va con la 4
REGION = {1: 0, 2: 1, 3: 2, 4: 3, 5: 3, 6: 4, 7: 5, 8: 6, 9: 7, 10: 8}
KIND = {'城镇': 'PLK_TOWN', '自然': 'PLK_NATURE', '标志建筑': 'PLK_LANDMARK'}
GROUND = {'草原': 'GR_MEADOW', '小镇': 'GR_TOWN', '海边': 'GR_SHORE', '山': 'GR_MOUNTAIN', '山洞': 'GR_CAVE', '森林': 'GR_FOREST',
          '城市': 'GR_CITY', '遗迹': 'GR_RUINS', '室内': 'GR_INDOOR', '海': 'GR_SEA', '雪地': 'GR_SNOW', '农场': 'GR_FARM',
          '火山': 'GR_VOLCANO', '沙漠': 'GR_DESERT', '湿地': 'GR_SWAMP', '天空': 'GR_SKY'}
CLIMATE = {'温和': 'CLI_MILD', '多雾': 'CLI_FOGGY', '热带': 'CLI_TROPIC', '室内': 'CLI_INDOOR', '干燥': 'CLI_DRY', '寒冷': 'CLI_COLD',
           '常年雪': 'CLI_SNOWY', '炎热': 'CLI_HOT', '多雨': 'CLI_RAINY', '多雷': 'CLI_STORMY'}
WATER = {'无': 'WA_NONE', '海': 'WA_SEA', '湖': 'WA_LAKE', '河': 'WA_RIVER', '瀑布': 'WA_FALLS', '池塘': 'WA_POND', '温泉': 'WA_SPA',
         '地下水': 'WA_CAVE', '喷泉': 'WA_FOUNTAIN'}
TYPE = {'一般': 'TY_NORMAL', '火': 'TY_FIRE', '水': 'TY_WATER', '草': 'TY_GRASS', '电': 'TY_ELECTRIC', '冰': 'TY_ICE', '格斗': 'TY_FIGHTING',
        '毒': 'TY_POISON', '地面': 'TY_GROUND', '飞行': 'TY_FLYING', '超能力': 'TY_PSYCHIC', '虫': 'TY_BUG', '岩石': 'TY_ROCK',
        '幽灵': 'TY_GHOST', '龙': 'TY_DRAGON', '恶': 'TY_DARK', '钢': 'TY_STEEL', '妖精': 'TY_FAIRY'}


def row(n, r):
    ident, zh, zone = r['编号'], r['名字'], int(r['大区'].split()[0])
    types = [TYPE[t] for t in r['住着的属性'].split('、')]
    assert re.fullmatch('[a-z][a-z_]+', ident) and zh and '"' not in zh and 1 <= len(set(types)) == len(types) <= 3, r
    types += ['0xFF'] * (3 - len(types))
    return '  { "%s", "%s", "%s", %d, %d, %s, %s, %s, %s, %d, { %s } },  // %d\n' % (
        ident, zh, ident.replace('_', ' ').title(), zone, REGION[zone], KIND[r['类型']], GROUND[r['地面']], CLIMATE[r['气候']],
        WATER[r['水']], {'是': 1, '否': 0}[r['有喷泉']], ', '.join(types), n)


def generate(rows):
    """El texto de places_data.h."""
    return ''.join(['// Generado por tools/make_places.py: no editar a mano.\n#pragma once\n#include "sport.h"  // TY_*\n#include "travel.h"\n\n',
                    '#define PLACES_N %d\n#define PLACE_FIRST %d  // la primera parada\n' % (len(rows), [r['编号'] for r in rows].index(FIRST)),
                    'static const TravelPlace PLACES[PLACES_N] = {\n'] + [row(n, r) for n, r in enumerate(rows)] + ['};\n'])


def main():
    with open(sys.argv[1] if len(sys.argv) > 1 else CSV, encoding='utf-8-sig', newline='') as fh:
        rows = list(csv.DictReader(fh))[:BOARD]
    ids = [r['编号'] for r in rows]
    assert len(set(ids)) == len(ids) <= MAX, 'numeros repetidos o demasiados sitios'
    if os.path.exists(OUT):
        with open(OUT, encoding='utf-8') as fh:
            old = re.findall(r'^  \{ "(\w+)"', fh.read(), re.M)
        for n, ident in enumerate(old):
            if ids[n:n + 1] != [ident]:
                sys.exit('%s era el sitio %d y ya no lo es: los nuevos van al final' % (ident, n))
    text = generate(rows)
    with open(OUT, 'w', encoding='utf-8') as fh:
        fh.write(text)
    print('%d sitios' % len(rows))


if __name__ == '__main__':
    main()
