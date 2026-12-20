#!/usr/bin/env python3
"""Paquete de los mapas de los viajes, para la particion "ffat" (places.h lo lee y explica el formato).

    python3 tools/make_places_pack.py [carpeta de mapas] [salida]

Una carpeta por mapa: base.png y, si hay, meta.png, anim_day.png, anim_night.png y map.json (todo en
travel-plan/mapkit/文件约定.md). Los colores de cada luz los calcula travel-plan/mapkit/look.py, el mismo que
hace las vistas previas. Si un mapa esta mal, lo dice y no escribe nada.
"""
import os
import struct
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLAN = os.path.join(os.path.dirname(ROOT), 'travel-plan')
sys.path.insert(0, os.path.join(PLAN, 'mapkit'))
import look
import numpy as np
from PIL import Image

VERSION = 1
N = look.N
LIMIT = 4 << 20  # el paquete
RAW_MAX = 1000000  # un mapa en la PSRAM (MAX_PLACE_SIZE en places.cpp)
ID_MAX = 19
ENTRY = 36
# por donde pasea el compañero en todos los mapas (la elipse de yard.h): todo suelo y nada delante
WALK = ((np.mgrid[:N, :N] - [[[138]], [[112]]]) ** 2 / [[[24 ** 2]], [[56 ** 2]]]).sum(0) <= 1


def build(folder):
    """look.build, y antes el CRC de los PNG: Pillow no mira el de los pixeles y entraria un dibujo roto."""
    for f in ('base.png', 'meta.png', 'anim_day.png', 'anim_night.png'):
        path = os.path.join(folder, f)
        if os.path.exists(path):
            try:
                with Image.open(path) as im:
                    im.verify()
            except Exception as e:
                raise look.Bad(f'{f} 坏了：{e}')
    return look.build(folder)


def encode(m):
    """Un mapa de look.build -> los bytes de PlaceMap (places.h)."""
    info = m['info']
    spots = [*info['stage'], *info['slots'][0], *info['slots'][1], *info['landmark'], info['lane']]
    if not all(0 <= v < N for v in spots):
        raise look.Bad(f'map.json 的 stage、slots、landmark、lane 有的不在图里：{spots}')
    if not (m['flag'][WALK] & 1).all() or m['occ'][WALK].any():
        raise look.Bad('走动圈里有不能走、或者被挡住的格子')
    pal = np.zeros((len(look.STATES), 256), '<u2')
    rgb = m['lut'].astype(int)
    pal[:, :rgb.shape[1]] = rgb[..., 0] >> 3 << 11 | rgb[..., 1] >> 2 << 5 | rgb[..., 2] >> 3
    # lo que se mueve: los tramos de celdas y, de cada celda, su color en cada fotograma
    still, nights = m['idx'].ravel(), m['night'] is not None
    day = np.full((look.BEATS, N, N), look.KEEP) if m['day'] is None else m['day']
    f = np.concatenate([day, m['night']] if nights else [day]).reshape(-1, N * N)
    f = np.where(f == look.KEEP, still, f).astype(np.uint8)
    at = np.flatnonzero((f != still).any(0))
    runs = [p for p in np.split(at, np.flatnonzero(np.diff(at) != 1) + 1) if len(p)]
    raw = (struct.pack('<14BH', *spots, nights, len(runs)) + pal.tobytes() +
           m['idx'].tobytes() + m['occ'].tobytes() + m['flag'].tobytes() + b'\0' +
           b''.join(struct.pack('<2H', p[0], len(p)) for p in runs) + f[:, at].T.tobytes())
    if len(raw) > RAW_MAX:
        raise look.Bad(f'会动的格子太多（{len(at)} 格）')
    return raw


def pack(maps):
    """{id: bytes de PlaceMap} -> el paquete entero."""
    first = 16 + ENTRY * len(maps)
    index, data = b'', b''
    for name, raw in sorted(maps.items()):
        z = zlib.compress(raw, 9)
        index += struct.pack('<20s4I', name.encode(), first + len(data), len(z), len(raw), zlib.crc32(z))
        data += z
    head = struct.pack('<4s2HI', b'TPMP', VERSION, len(maps), first + len(data))
    return head + struct.pack('<I', zlib.crc32(head + index)) + index + data


def main(src, out):
    maps, bad = {}, []
    for name in sorted(os.listdir(src)):
        folder = os.path.join(src, name)
        if not os.path.isdir(folder):
            continue
        try:
            if not name.isascii() or len(name) > ID_MAX:
                raise look.Bad(f'编号只能用英文字母，最多 {ID_MAX} 个')
            maps[name] = encode(build(folder))
        except Exception as e:  # lo que sea, diciendo que mapa es
            bad.append(f'{name}：{e if isinstance(e, look.Bad) else repr(e)}')
    if bad:
        sys.exit('\n'.join(['这些地图有问题，没有打包：'] + bad))
    if not maps:
        sys.exit(f'{src} 里没有地图')
    b = pack(maps)
    if len(b) > LIMIT:
        sys.exit(f'图包 {len(b)} 字节，超过 {LIMIT}')
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, 'wb') as fh:
        fh.write(b)
    big = max(len(r) for r in maps.values())
    print(f'{out}: {len(maps)} mapas, {len(b)} bytes ({len(b) // len(maps)} por mapa); '
          f'descomprimido, el mayor {big}')


if __name__ == '__main__':
    args = sys.argv[1:]
    main(args[0] if args else os.path.join(PLAN, 'maps'),
         args[1] if len(args) > 1 else os.path.join(ROOT, 'build', 'places.bin'))
