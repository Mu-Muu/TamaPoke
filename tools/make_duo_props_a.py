#!/usr/bin/env python3
"""Dibujos de las escenas de duo_set_a.h -> duo_props_a.h. Como tools/make_duo_props.py: las mismas letras y colores.

    python3 tools/make_duo_props_a.py
"""
import os

from make_duo_props import CLEAR, PAL, rows

OUT = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'duo_props_a.h')
# el orden es el de DP_LETTER..DP_THAW en duo.h
ART = [
    ('letter', 'la carta, cerrada', [
'''
KKKKKKKKKKKKK
KcKwwwwwwwKcK
KwcKwwwwwKcwK
KwwcKwwwKcwwK
KwwwcKKKcwwwK
KwwwwKRKwwwwK
KwwwwwKwwwwwK
KwwwwwwwwwwwK
KKKKKKKKKKKKK
''']),
    ('sheet', 'abierta: los dos, dibujados', [
'''
KKKKKKKKKKKKKKK
KwwwwwRwRwwwwwK
KwwwwwRRRwwwwwK
KwwwwwwRwwwwwwK
KwtwtwwwwwBwBwK
KwtttwwwwwBBBwK
KwtKtwwwwwBKBwK
KwtttwwwwwBBBwK
KwwwwwwwwwwwwwK
KKKKKKKKKKKKKKK
''']),
    ('petal', 'petalo, de frente y de lado', [
'''
.KKKK.
KPPHHK
KPHHHK
.KHHK.
..KK..
''',
'''
..KK.
.KPHK
KPHHK
KHHK.
.KK..
''']),
    ('tune', 'una nota muy bajita', [
'''
..KKK
..KYK
..KYK
KKKYK
KYYYK
KYYYK
.KKK.
''']),
    ('thaw', 'la nube de enfado, a medio volverse corazon', [
'''
..KKK...KKK..
.KGGGK.KGGGK.
KGGGGGKGGGGGK
KGhGGGGGGGhGK
KhGGGGGGGGGhK
.KhGHHHHHGhK.
..KHHHHHHHK..
...KHHHHHK...
....KHHHK....
.....KHK.....
......K......
''']),
]


def main():
    keys = sorted(PAL)
    s = ['// Dibujos de las escenas de duo_set_a.h. Generado por tools/make_duo_props_a.py: no editar a mano.\n#pragma once\n#include "duo.h"\n\n']
    table, first, size = [], [], 0
    for i, (name, what, frames) in enumerate(ART):
        s.append('static_assert(DP_%s == DP_LETTER + %d, "");  // %s\n' % (name.upper(), i, what))
        first.append(str(len(table)))
        for f, art in enumerate(frames):
            r = rows(art)
            px = [CLEAR if c == '.' else keys.index(c) for c in ''.join(r)]
            cid = 'DUO_PX_%s_%d' % (name.upper(), f)
            s.append('static const uint8_t %s[%d] = {\n%s\n};\n' % (
                cid, len(px), ',\n'.join(','.join(map(str, px[k:k + 40])) for k in range(0, len(px), 40))))
            table.append('{%d,%d,%s}' % (len(r[0]), len(r), cid))
            size += len(px)
    first.append(str(len(table)))
    s.append('static const DuoSprite DUO_SPRITES_A[%d] = {\n%s\n};\n' % (len(table), ',\n'.join(table)))
    s.append('static const uint8_t DUO_FIRST_A[%d] = {%s};  // el primer fotograma de cada cosa\n' % (len(first), ','.join(first)))
    with open(OUT, 'w') as fh:
        fh.write(''.join(s))
    print('duo_props_a.h: %d cosas, %d fotogramas, %d bytes' % (len(ART), len(table), size))


if __name__ == '__main__':
    main()
