#!/usr/bin/env python3
"""Dibujos del patio (la principal vista desde arriba) -> yard_art.h.

    python3 tools/make_yard.py

Lee tools/assets/yard/*.png: ground.png (233x233, el suelo vacio) y un PNG por objeto, con transparencia
de todo o nada. Un pixel del dibujo son 2x2 de la pantalla. Todos comparten una paleta de menos de 64
colores; en los objetos a la intemperie el bit 0x40 marca el borde de arriba, que en invierno es nieve.
"""
import os

from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.join(HERE, 'assets', 'yard')
OUT = os.path.join(os.path.dirname(HERE), 'yard_art.h')
# el orden es el de YP_* en el .h
PROPS = ['tree', 'pine', 'rock', 'bush', 'fence', 'mail', 'house', 'lantern', 'flowers', 'pond', 'tallgrass',
         'snowman', 'pumpkin', 'ball'] + ['h_' + n for n in (  # y los de cada fiesta
             'fireworks partyhat crackers redlantern starlamp tangyuan hearts roses eggs egg carnations zongzi boat '
             'tiegift toolbox leafflag mooncakes harvest ghost cauldron gifts canes cake balloons').split()]
SNOWY = {'tree', 'pine', 'rock', 'bush', 'fence', 'mail', 'house', 'lantern'}
SNOW, CLEAR = 0x40, 0xFF
WATER = (60, 142, 201)  # el agua del estanque, de un solo color: yard.ino la mueve


def load(name):
    im = Image.open(os.path.join(ART, name + '.png')).convert('RGBA')
    raw = im.tobytes()
    return im.width, im.height, [tuple(raw[i:i + 4]) for i in range(0, len(raw), 4)]


def indices(name, pal):
    w, h, px = load(name)
    out = [CLEAR if p[3] == 0 else pal[p[:3]] for p in px]
    if name in SNOWY:  # en cada columna, lo de debajo del contorno de arriba: mas nieve cuanto mas alto, y desigual
        for x in range(w):
            y = next((r for r in range(h) if out[r * w + x] != CLEAR), h)
            for r in range(y + 1, y + 2 + h // 10 + (x // 2 % 3 == 0)):
                if r < h and out[r * w + x] != CLEAR:
                    out[r * w + x] |= SNOW
    return w, h, out


def c_array(name, vals):
    rows = [','.join(map(str, vals[i:i + 40])) for i in range(0, len(vals), 40)]
    return 'static const uint8_t %s[%d] = {\n%s\n};\n' % (name, len(vals), ',\n'.join(rows))


def main():
    names = ['ground'] + PROPS
    colors = sorted({p[:3] for n in names for p in load(n)[2] if p[3]})
    assert len(colors) < SNOW, len(colors)
    pal = {c: i for i, c in enumerate(colors)}
    gw, gh, ground = indices('ground', pal)
    assert gw == gh and CLEAR not in ground
    s = ['// Dibujos del patio. Generado por tools/make_yard.py: no editar a mano.\n#pragma once\n#include <stdint.h>\n\n',
         '#define YARD_N %d       // lado del dibujo (cada pixel, 2x2 en pantalla)\n' % gw,
         '#define YARD_COLORS %d\n' % len(colors),
         '#define YARD_SNOW 0x40   // este pixel es nieve en invierno\n',
         '#define YARD_CLEAR 0xFF  // transparente\n',
         '#define YARD_WATER %d     // el agua del estanque\n' % pal[WATER],
         '#define YARD_POND (%d * %d)  // pixeles del dibujo del estanque\n\n' % load('pond')[:2],
         'static const uint8_t YARD_PAL[YARD_COLORS][3] = {\n%s\n};\n' % ',\n'.join('{%d,%d,%d}' % c for c in colors),
         c_array('YARD_GROUND', ground),
         'enum : uint8_t { %s, YP_COUNT };\n' % ', '.join('YP_' + n.upper() for n in PROPS),
         'struct YardSprite { uint8_t w, h; const uint8_t *px; };\n']
    table = []
    for n in PROPS:
        w, h, px = indices(n, pal)
        s.append(c_array('YARD_PX_' + n.upper(), px))
        table.append('{%d,%d,YARD_PX_%s}' % (w, h, n.upper()))
    s.append('static const YardSprite YARD_SPRITES[YP_COUNT] = {\n%s\n};\n' % ',\n'.join(table))
    with open(OUT, 'w') as fh:
        fh.write(''.join(s))
    print('yard_art.h: %d colores, %d objetos' % (len(colors), len(PROPS)))


if __name__ == '__main__':
    main()
