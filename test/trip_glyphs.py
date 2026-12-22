#!/usr/bin/env python3
"""Que letras tienen las dos fuentes de un trips.bin, segun decode_font (lo usa test_tripdata.cpp).
  trip_glyphs.py trips.bin salida.txt   -> lineas "fuente codigo tiene": una de cada 7, y las de todos los nombres"""
import os
import struct
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'tools'))
from make_zh_font import decode_font  # noqa: E402

with open(sys.argv[1], 'rb') as fh:
    b = fh.read()
sec = {}
for i in range(struct.unpack_from('<H', b, 6)[0]):
    tag, off, n = struct.unpack_from('<4sII', b, 32 + 12 * i)
    sec[tag] = b[off:off + n]
codes = set(range(1, 65536, 7))
name, count = sec[b'NAME'], struct.unpack_from('<H', b, 16)[0]
for lang in range(name[0]):
    off, n, enc, _font = struct.unpack_from('<IIBB', name, 4 + 12 * lang)
    if off and enc:
        codes |= {ord(c) for c in name[off + 2 * count:off + n].decode('utf-8') if c != '\0'}
with open(sys.argv[2], 'w') as out:
    for s in range(2):
        off, n = struct.unpack_from('<II', sec[b'GLYF'], 4 + 12 * s)
        font = sec[b'GLYF'][off:off + n]
        for c in sorted(codes):
            out.write(f'{s} {c:x} {int(decode_font(font, c) is not None)}\n')
