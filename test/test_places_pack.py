#!/usr/bin/env python3
"""Tests de tools/make_places_pack.py, con mapas inventados.

  python3 test/test_places_pack.py            los tests
  python3 test/test_places_pack.py CARPETA    deja ahi places.bin y expected.txt, para test_places.cpp
"""
import contextlib
import io
import json
import os
import re
import struct
import sys
import tempfile
import unittest
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
try:
    import numpy as np
    from PIL import Image
    import make_places_pack as mp
    from make_places_pack import look
except ModuleNotFoundError as e:  # sin travel-plan al lado (o sin numpy) no hay mapas que empaquetar
    if __name__ != '__main__':
        raise unittest.SkipTest(str(e))
    print(f'omitido: {e}')
    sys.exit(3 if len(sys.argv) > 1 else 0)  # 3: test_places.cpp se salta la comparacion

N, F = 233, 16
# sin map.json, los sitios del patio de casa (文件约定.md)
INFO = {'name': '', 'area': '', 'climate': '', 'winter': 'snow', 'stage': [61, 138, 163, 158], 'lane': 114,
        'slots': [[48, 112], [166, 112]], 'landmark': [85, 60, 147, 106], 'moves_day': '', 'moves_night': ''}
Y, X = np.mgrid[:N, :N]
GREEN, GREEN2, WALL, INK, GLASS = (132, 196, 97), (113, 175, 82), (238, 214, 174), (43, 29, 32), (196, 230, 244)
WATER, FOAM = (84, 166, 222), (240, 250, 255)
POND = (X - 190) ** 2 + (2 * (Y - 160)) ** 2 < 30 ** 2
HUT = (abs(X - 116) < 28) & (Y >= 62) & (Y < 100)


def paint(*layers):
    a = np.zeros((N, N, 3), np.uint8)
    for mask, color in layers:
        a[mask] = color
    return a


def save_base(folder, rgb, name='base.png'):
    im = Image.fromarray(rgb)
    im.quantize(len(im.getcolors(N * N)), dither=Image.Dither.NONE).save(os.path.join(folder, name))


def save_anim(folder, name, frames):
    """frames: una lista de (mascara, color) por fotograma."""
    a = np.zeros((F, N, N, 4), np.uint8)
    for n, layers in enumerate(frames):
        for mask, color in layers:
            a[n][mask] = (*color, 255)
    Image.fromarray(a.reshape(F * N, N, 4)).save(os.path.join(folder, name))


def make_map(root, name, winter='snow', day=True, night=True, plain=False, palette=None):
    """Una cabaña, un charco y hierba a cuadros; con plain, solo base.png."""
    folder = os.path.join(root, name)
    os.makedirs(folder)
    k = sum(name.encode())
    save_base(folder, paint((Y >= 0, GREEN), ((X // 5 + Y // 3 + k) % 4 == 0, GREEN2), (POND, WATER), (HUT, INK),
                            (HUT & (abs(X - 116) < 27) & (Y > 62), WALL),
                            ((abs(X - 116) < 5) & (abs(Y - 80) < 5), GLASS)))
    if plain:
        return folder
    meta = np.zeros((N, N, 3), np.uint8)
    glass = (abs(X - 116) < 5) & (abs(Y - 80) < 5)
    meta[..., 0] = np.select([glass, HUT & (Y < 68), HUT, POND], [3, 1 + 16, 1, 2])
    meta[..., 1] = np.where(HUT, 99, 0)
    meta[..., 2] = np.select([POND, HUT, (abs(X - 116) < 15) & (Y >= 100) & (Y < 110), Y >= 100], [2 + 16, 2, 1 + 8, 1])
    Image.fromarray(meta).save(os.path.join(folder, 'meta.png'))
    wave = [[(POND & ((X + 3 * n + Y * 5) % 48 < 6) & (Y % 4 == 0), FOAM)] for n in range(F)]
    if day:
        save_anim(folder, 'anim_day.png', wave)
    if night:
        save_anim(folder, 'anim_night.png', [w + [(glass & (Y < 76 + n % 8), WALL)] for n, w in enumerate(wave)])
    info = dict(INFO, id=name, name='x', winter=winter, lane=110 + k % 5)
    if palette:
        info['palette'] = palette
    with open(os.path.join(folder, 'map.json'), 'w') as fh:
        json.dump(info, fh)
    return folder


def make_all(root):
    make_map(root, 'all_parts', palette={'dusk': {'#84c461': '#ff8000'}})
    make_map(root, 'day_only', night=False, winter='frozen')
    make_map(root, 'night_only', day=False, winter='none')
    make_map(root, 'just_the_picture_ok', plain=True)


def run_main(src, out):
    """(salida, error) de la linea de ordenes."""
    with contextlib.redirect_stdout(io.StringIO()) as o:
        try:
            mp.main(src, out)
        except SystemExit as e:
            return o.getvalue(), str(e)
    return o.getvalue(), None


def expected(src, path):
    """Lo que tiene que sacar la placa: CRC32 de cada imagen, segun look.frame (las vistas previas)."""
    with open(path, 'w') as fh:
        for name in sorted(os.listdir(src)):
            m = mp.build(os.path.join(src, name))
            i = m['info']
            fh.write(f'{name} occ 0 0 {zlib.crc32(m["occ"].tobytes()):x}\n')
            fh.write(f'{name} flags 0 0 {zlib.crc32(m["flag"].tobytes()):x}\n')
            fh.write(f'{name} places 0 0 {zlib.crc32(bytes([*i["stage"], *i["slots"][0], *i["slots"][1], *i["landmark"], i["lane"]])):x}\n')
            still = dict(m, day=None, night=None)
            for li, st in enumerate(look.STATES):
                for f in range(F + 1):  # el 16: sin animacion
                    r, g, b = look.frame(still if f == F else m, st, f).astype(int).transpose(2, 0, 1)
                    px = (r >> 3 << 11 | g >> 2 << 5 | b >> 3).astype('<u2')
                    fh.write(f'{name} px {li} {f} {zlib.crc32(px.tobytes()):x}\n')


class TestPlacesPack(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.src, self.out = os.path.join(tmp.name, 'maps'), os.path.join(tmp.name, 'places.bin')
        os.mkdir(self.src)

    def test_el_paquete_cuadra(self):
        make_all(self.src)
        self.assertIsNone(run_main(self.src, self.out)[1])
        with open(self.out, 'rb') as fh:
            b = fh.read()
        magic, ver, count, size, crc = struct.unpack('<4s2H2I', b[:16])
        self.assertEqual((magic, ver, count, size), (b'TPMP', mp.VERSION, 4, len(b)))
        self.assertEqual(crc, zlib.crc32(b[:12] + b[16:16 + 4 * mp.ENTRY]))
        at = 16 + 4 * mp.ENTRY
        for i, name in enumerate(sorted(os.listdir(self.src))):
            id_, off, zn, n, c = struct.unpack('<20s4I', b[16 + i * mp.ENTRY:][:mp.ENTRY])
            self.assertEqual((id_.rstrip(b'\0').decode(), off), (name, at))
            self.assertEqual(c, zlib.crc32(b[off:off + zn]))
            self.assertEqual(len(zlib.decompress(b[off:off + zn])), n)
            at += zn
        self.assertEqual(at, len(b))

    def test_las_constantes_son_las_de_places_h(self):
        with open(os.path.join(ROOT, 'places.h'), encoding='utf-8') as fh:
            h = fh.read()
        for line in (f'#define PLACES_VERSION {mp.VERSION}\n', f'#define PLACE_N {mp.N} ',
                     f'#define PLACE_FRAMES {look.BEATS}\n', f'#define PLACE_FRAME_MS {look.BEAT_MS}\n',
                     'LOOK_' + ', LOOK_'.join(s.upper() for s in look.STATES) + ', LOOK_COUNT', 'char id[20];'):
            self.assertIn(line, h)

        with open(os.path.join(ROOT, 'yard.h'), encoding='utf-8') as fh:
            cx, cy, rx, ry = (int(re.search(rf'#define YARD_{k} (\d+)', h)[1]) / 2 for h in [fh.read()] for k in ('CX', 'CY', 'RX', 'RY'))
        self.assertTrue((mp.WALK == (((X - cx) / rx) ** 2 + ((Y - cy) / ry) ** 2 <= 1)).all())

    def test_con_solo_el_dibujo_basta(self):
        m = mp.build(make_map(self.src, 'solo', plain=True))
        self.assertTrue((m['flag'] == (Y >= 100)).all())
        self.assertFalse(m['occ'].any())
        self.assertIsNone(m['day'])
        for k in ('stage', 'lane', 'slots'):
            self.assertEqual(m['info'][k], INFO[k])
        x0, y0, x1, y1 = m['info']['stage']
        self.assertTrue(x1 - x0 >= 102 and y1 - y0 >= 20 and m['flag'][y0:y1, x0:x1].all())

    def test_un_mapa_malo_se_dice_y_no_se_escribe_nada(self):
        def no_base(d):
            os.remove(os.path.join(d, 'base.png'))

        def cut(d, name='base.png'):
            path = os.path.join(d, name)
            with open(path, 'rb') as fh:
                b = fh.read()
            with open(path, 'wb') as fh:
                fh.write(b[:len(b) * 2 // 3])

        def flip(d):
            path = os.path.join(d, 'base.png')
            with open(path, 'rb') as fh:
                b = bytearray(fh.read())
            b[len(b) // 2] ^= 0x55
            with open(path, 'wb') as fh:
                fh.write(b)

        def crc(d):  # Pillow solo no mira el CRC de los pixeles
            path = os.path.join(d, 'base.png')
            with open(path, 'rb') as fh:
                b = bytearray(fh.read())
            b[-13] ^= 1
            with open(path, 'wb') as fh:
                fh.write(b)

        def small(d):
            Image.new('P', (N, N - 1)).save(os.path.join(d, 'base.png'))

        def colors(d):
            save_base(d, paint(*((X == i, (i * 3, 40, 200 - i)) for i in range(63))))  # y el negro

        def short(d):
            Image.new('RGBA', (N, N * 15)).save(os.path.join(d, 'anim_day.png'))

        def meta(d):
            Image.new('RGB', (N, N), (9, 0, 0)).save(os.path.join(d, 'meta.png'))

        def busy(d):
            Image.new('RGB', (N, N), (0, 0, 3)).save(os.path.join(d, 'meta.png'))
            save_anim(d, 'anim_day.png', [[(Y >= 0, GLASS if n % 2 else INK)] for n in range(F)])

        def text(d):
            with open(os.path.join(d, 'map.json'), 'w') as fh:
                fh.write('{')

        def no_dict(d):
            with open(os.path.join(d, 'map.json'), 'w') as fh:
                fh.write('[]')

        def slot(d):
            with open(os.path.join(d, 'map.json'), 'w') as fh:
                json.dump(dict(INFO, id=os.path.basename(d), slots=[[48, 112], [300, 112]]), fh)

        def mark(d):
            with open(os.path.join(d, 'map.json'), 'w') as fh:
                json.dump(dict(INFO, id=os.path.basename(d), landmark=[85, 60, 147, 240]), fh)

        def walk(d):  # agua donde pasea el compañero
            path = os.path.join(d, 'meta.png')
            a = np.array(Image.open(path))
            a[138, 100, 2] = 2
            Image.fromarray(a).save(path)

        casos = {no_base: 'base.png', cut: 'base.png', flip: 'base.png', crc: 'base.png', small: '233x232', colors: '64', short: 'anim_day.png',
                 lambda d: cut(d, 'anim_day.png'): 'anim_day.png', meta: 'meta.png', busy: '会动的格子太多', text: 'map.json',
                 no_dict: '最外面', slot: '300', mark: '240', walk: '走动圈'}
        make_map(self.src, 'bueno')
        for i, (romper, pista) in enumerate(casos.items()):
            with self.subTest(caso=i, pista=pista):
                romper(make_map(self.src, f'malo_{i}'))
                err = run_main(self.src, self.out)[1]
                self.assertIsNotNone(err)
                linea = [x for x in err.split('\n') if x.startswith(f'malo_{i}：')]  # todos a la vez, uno por linea
                self.assertEqual(len(linea), 1, err)
                self.assertIn(pista, linea[0])
                self.assertNotIn('bueno', err)
                self.assertFalse(os.path.exists(self.out))

    def test_un_nombre_que_no_cabe_es_un_error(self):
        make_map(self.src, 'x' * (mp.ID_MAX + 1), plain=True)
        self.assertIn('编号', run_main(self.src, self.out)[1])


if __name__ == '__main__':
    if len(sys.argv) > 1 and not sys.argv[1].startswith('-'):
        dst = sys.argv[1]
        os.makedirs(dst, exist_ok=True)
        with tempfile.TemporaryDirectory() as maps:
            make_all(maps)
            if run_main(maps, os.path.join(dst, 'places.bin'))[1]:
                sys.exit(1)
            expected(maps, os.path.join(dst, 'expected.txt'))
    else:
        unittest.main(verbosity=2, warnings='ignore')
