#!/usr/bin/env python3
"""Fuente cirilica del firmware (formato de fuente U8g2), para el ruso.

Sale de la u8g2_font_5x8_t_cyrillic de U8g2 (la X11 misc-fixed 5x8, de dominio
publico): el mismo estilo que la 5x7 latina de Arduino_GFX, con 5 px por letra,
y con la breve de la Й y las colas de Ц, Щ y д bien dibujadas (la 5x7 cirilica
las aplasta: su Й parece una И). Se copian el ASCII imprimible y el cirilico
basico (U+0410-044F, Ё y ё) y se cambia un glifo: el punto de la 5x8 es una
crucecita de 3x3 que en pantalla parece un "+" ("Ур+12", "Грустит+++"), asi que
va el de la 5x7, un cuadrado de 2x2 sobre la linea base.

    python3 tools/make_cyr_font.py <u8g2_fonts.c de la libreria U8g2>

(en la libreria de Arduino: U8g2/src/clib/u8g2_fonts.c). Escribe cyrfont.h.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import make_zh_font as zh  # noqa: E402  (codificador y decodificador U8g2)

BASE = 'u8g2_font_5x8_t_cyrillic'
PUNTO = 'u8g2_font_5x7_t_cyrillic'  # de esta sale el punto
CODES = list(range(32, 127)) + [0x401] + list(range(0x410, 0x450)) + [0x451]
AVANCE = 5  # CYR_ADV en TamaPoke.ino: textW() cuenta letras x 5 px
ESCAPES = {'n': 10, 't': 9, 'r': 13, '\\': 92, '"': 34, "'": 39, '?': 63}


def font_bytes(src, name):
    """Los bytes de la fuente `name` tal como los guarda u8g2_fonts.c (cadenas C)."""
    i = src.index(f'const uint8_t {name}[')
    size = int(re.match(r'const uint8_t \w+\[(\d+)\]', src[i:]).group(1))
    k = src.index('=', i) + 1
    lit = re.compile(r'\s*"((?:[^"\\]|\\.)*)"')
    data = bytearray()
    while True:
        m = lit.match(src, k)
        if not m:
            break
        k = m.end()
        body, j = m.group(1), 0
        while j < len(body):
            if body[j] != '\\':
                data.append(ord(body[j]))
                j += 1
                continue
            octal = re.match(r'[0-7]{1,3}', body[j + 1:])
            if octal:
                data.append(int(octal.group(0), 8))
                j += 1 + len(octal.group(0))
            else:
                data.append(ESCAPES[body[j + 1]])
                j += 2
    data.append(0)  # el NUL de la cadena C es parte de la fuente: cierra la tabla unicode
    assert len(data) == size, (name, len(data), size)
    return bytes(data)


def generate(path):
    """El texto de cyrfont.h a partir del u8g2_fonts.c de `path`."""
    with open(path, encoding='latin-1') as fh:
        src = fh.read()
    base, punto = font_bytes(src, BASE), font_bytes(src, PUNTO)
    sel = {}
    for c in CODES:
        g = zh.decode_font(base, c)
        if g is None:
            sys.exit(f'{BASE}: no tiene {chr(c)}')
        sel[c] = g
    sel[ord('.')] = zh.decode_font(punto, ord('.'))
    raros = [chr(c) for c, g in sel.items() if g[4] != AVANCE]
    if raros:
        sys.exit(f'avance distinto de {AVANCE} px: {"".join(raros)}')
    font = zh.build_font(sel)
    for c in CODES:  # cada glifo se lee tal cual se escribio
        assert zh.decode_font(font, c) == sel[c], chr(c)
    salida = ['#pragma once', '#include <stdint.h>', '',
              f'// GENERADO por tools/make_cyr_font.py desde {BASE} de U8g2 - no editar.',
              '// X11 misc-fixed 5x8 (dominio publico): ASCII 32-126 y cirilico basico',
              '// (U+0410-044F, U+0401, U+0451), con el punto de la 5x7 (el de la 5x8 parece un "+").',
              f'// Avance fijo de {AVANCE} px (CYR_ADV). {len(font)} bytes.',
              f'static const uint8_t u8g2_font_tp_cyr[{len(font)}] = {{']
    for i in range(0, len(font), 24):
        salida.append('  ' + ', '.join(f'0x{b:02x}' for b in font[i:i + 24]) + ',')
    salida += ['};', '']
    return '\n'.join(salida)


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    texto = generate(sys.argv[1])
    with open(os.path.join(ROOT, 'cyrfont.h'), 'w', encoding='utf-8') as fh:
        fh.write(texto)
    print(f'cyrfont.h: {texto.count("0x")} bytes')


if __name__ == '__main__':
    main()
