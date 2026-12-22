#!/usr/bin/env python3
"""Tests de tools/make_trips.py (los paquetes de los viajes para la SD).

  python3 test/test_trips.py [TestReales] [TestLista] [TestSuelto] [TestCongelado]

TestReales usa los 76 mapas de verdad (travel-plan/) y TestLista la lista de los 1027 sitios: no estan en el
repo, ni tampoco las BDF; si faltan se dice "没查：缺 ...", y antes de publicar no puede faltar nada. TestSuelto
hace lo mismo que TestLista con sitios, mapas y letras inventados. Lo empaquetado se lee con el lector de aqui,
escrito aparte a partir del documento del formato: no usa nada de make_trips.py.
"""
import csv
import hashlib
import importlib.util
import io
import json
import math
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

sys.dont_write_bytecode = True  # travel-plan/ solo se lee
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, 'tools')
OLD_PACK = os.path.join(ROOT, 'web', 'firmware', 'places.bin')
OLD_SHA = '4fa55a9b22fcf18747fec38ede29090b285785a4301bc2d56cc032269751a7b7'
BDFS = {16: 'wenquanyi_12pt.bdf', 12: 'wenquanyi_9pt.bdf'}
LANGS = 'en zh es fr de it pt ja ko ru nl'.split()

KIND = '城镇 自然 标志建筑'.split()
GROUND = '草原 小镇 海边 山 山洞 森林 城市 遗迹 室内 海 雪地 农场 火山 沙漠 湿地 天空'.split()
CLIMATE = '温和 多雾 热带 室内 干燥 寒冷 常年雪 炎热 多雨 多雷'.split()
WATER = '无 海 湖 河 瀑布 池塘 温泉 地下水 喷泉'.split()
TYPES = '一般 火 水 草 电 冰 格斗 毒 地面 飞行 超能力 虫 岩石 幽灵 龙 恶 钢 妖精'.split()
REGION = [None, 0, 1, 2, 3, 3, 4, 5, 6, 7, 8]


def arriba(*partes):
    """El fichero en alguna de las carpetas de encima del repo (que puede ser un worktree); None si no esta."""
    d = ROOT
    while d != os.path.dirname(d):
        d = os.path.dirname(d)
        if os.path.exists(os.path.join(d, *partes)):
            return os.path.join(d, *partes)


MAPKIT = arriba('travel-plan', 'mapkit')
LISTA = arriba('docs', '清单_1027.csv') or arriba('travel-plan', '原创地图', '清单_1027.csv')
BDF_DIR = os.path.join(TOOLS, 'downloads', 'wqy_bdf')
SIN_BDF = [f for f in BDFS.values() if not os.path.exists(os.path.join(BDF_DIR, f))]
SIN_NUMPY = [m for m in ('numpy', 'PIL') if not importlib.util.find_spec(m)]


def no_visto(*que):
    return '没查：缺 ' + '、'.join(que)


# ---------------------------------------------------------------- el lector
def ok(cond, que):
    if not cond:
        raise AssertionError(que)


def u(fmt, b, at):
    v = struct.unpack_from('<' + fmt, b, at)
    return v if len(v) > 1 else v[0]


def leer_paquete(b):
    """tripNN.bin o places.bin -> {id: (crc, bytes comprimidos, bytes)}"""
    magic, ver, count, size, crc = u('4sHHII', b, 0)
    first = 16 + 36 * count
    ok((magic, ver, size) == (b'TPMP', 1, len(b)) and 1 <= count <= 1104 and first <= size, 'cabecera del paquete')
    ok(crc == zlib.crc32(b[:12] + b[16:first]), 'crc del paquete')
    out, at = {}, first
    for i in range(count):
        name, off, zsize, raw, zcrc = u('20s4I', b, 16 + 36 * i)
        ok(name[0] and not name[19] and name == name.split(b'\0')[0].ljust(20, b'\0'), 'id del paquete')
        ok(off == at and 1 <= zsize <= min(1000000, size - off) and 166468 <= raw <= 1000000, 'entrada del paquete')
        z = b[off:off + zsize]
        ok(zlib.crc32(z) == zcrc, 'crc del mapa')
        data = zlib.decompress(z)
        ok(len(data) == raw, 'mapa descomprimido')
        out[name.rstrip(b'\0').decode()] = (zcrc, z, data)
        at += zsize
    ok(at == size and list(out) == sorted(out) and len(out) == count, 'orden del paquete')
    return out


class Letras:
    """Una fuente U8g2 de GLYF: la recorre entera al abrirla, como tiene que hacer la placa."""

    def __init__(self, b):
        self.b = b
        ok(len(b) >= 31 and 2 <= b[2] <= 8 and 2 <= b[3] <= 8, 'cabecera de la fuente')
        self.A, self.a, self.uni = 23 + self.w(17), 23 + self.w(19), 23 + self.w(21)
        ok(self.uni <= len(b) - 4, 'tabla fuera de la fuente')
        self.glifos, starts, p = {}, set(), 23
        while True:
            starts.add(p)
            code, n = b[p], b[p + 1]
            if n == 0:
                break
            ok(n >= 3 and p + n + 2 <= self.uni, 'entrada corta')
            self.lee(code, p + 2, n - 2)
            p += n
        ok(code == 0 and p + 2 == self.uni and {self.A, self.a} <= starts, 'glifos < 256')
        grupos, t, p, last = [], self.uni, self.uni, 0
        while last != 0xFFFF:
            ok(t + 4 <= len(b), 'tabla sin fin')
            p, last = p + self.w(t), self.w(t + 2)
            grupos.append((p, last))
            t += 4
        p, starts, prev = t, set(), 255
        while True:
            starts.add(p)
            code = self.w(p)
            if code == 0:
                break
            n = b[p + 2]
            ok(code > prev and n >= 4 and p + n + 2 <= len(b), 'glifo unicode')
            self.lee(code, p + 3, n - 3)
            p, prev = p + n, code
        ok(p + 2 == len(b) and {g for g, _ in grupos[:-1]} <= starts, 'final de la fuente')

    def w(self, p):
        return self.b[p] << 8 | self.b[p + 1]

    def lee(self, code, at, n):
        """Los pixeles encendidos, desde el origen de la letra, y el avance."""
        num, bit = int.from_bytes(self.b[at:at + n], 'little'), 0

        def get(k):
            nonlocal bit
            ok(bit + k <= 8 * n, f'glifo {code:04X} mas largo que su entrada')
            bit += k
            return num >> (bit - k) & (1 << k) - 1
        m0, m1, bw, bh, bx, by, bd = self.b[2:9]
        w, h = get(bw), get(bh)
        x, y, dx = (get(k) - (1 << k - 1) for k in (bx, by, bd))
        on, i = set(), 0
        while w and i < w * h:
            zeros, ones, again = get(m0), get(m1), 1
            while again:
                i += zeros
                on |= {(x + j % w, y + h - 1 - j // w) for j in range(i, i + ones)}
                i += ones
                again = get(1)
        ok(i == w * h, f'glifo {code:04X} mal cerrado')
        self.glifos[code] = (on, dx)

    def has(self, code):
        """tripGlyphHas(): busca sin recorrerlo todo, tal como lo cuenta el documento."""
        b = self.b
        if code < 256:
            p = self.a if code >= 97 else self.A if code >= 65 else 23
            while b[p + 1]:
                if b[p] == code:
                    return True
                p += b[p + 1]
            return False
        p = t = self.uni
        while True:
            p += self.w(t)
            t += 4
            if self.w(t - 2) >= code:
                break
        while self.w(p):
            if self.w(p) == code:
                return True
            p += b[p + 2]
        return False


def leer_trips(b):
    """trips.bin entero, con todas las comprobaciones de la placa."""
    ok(len(b) >= 32 and u('4sH', b, 0) == (b'TPTR', 1) and u('I', b, 8) == len(b) <= 1 << 20 and len(b) % 4 == 0, 'cabecera')
    ok(u('I', b, 12) == zlib.crc32(b[:12] + b[16:]), 'crc')
    nsec, (count, zones, langs, release) = u('H', b, 6), u('HBBI', b, 16)
    ok(nsec == 4 and 76 <= count <= 1104 and langs == 11 and not any(b[24:32]), 'cabecera')
    sec, end = {}, 32 + 12 * nsec
    for i in range(nsec):
        tag, off, n = u('4sII', b, 32 + 12 * i)
        ok(off == end and n >= 4 and n <= len(b) - off and tag not in sec, 'seccion')
        end = off + n + -n % 4
        ok(not any(b[off + n:end]), 'relleno')
        sec[tag] = b[off:off + n]
    ok(end == len(b) and list(sec) == [b'PLAC', b'ZONE', b'NAME', b'GLYF'], 'secciones')

    s, zonas = sec[b'ZONE'], {}
    ok(u('HH', s, 0) == (132, zones) and len(s) == 4 + 132 * zones and 1 <= zones <= 10, 'ZONE')
    for i in range(zones):
        z, reg, n = u('BBH', s, 4 + 132 * i)
        v = u('64H', s, 8 + 132 * i)
        ok(z > max(zonas, default=0) and reg == REGION[z] and max(v) <= 465, 'zona')
        zonas[z] = (n, list(zip(v[::2], v[1::2])))

    s, sitios = sec[b'PLAC'], []
    ok(u('HH', s, 0) == (44, count) and len(s) == 4 + 44 * count, 'PLAC')
    for i in range(count):
        at = 4 + 44 * i
        name, x, y = u('20sHH', s, at)
        zone, reg, kind, ground, clim, water, fount, *types = u('10B', s, at + 24)
        drink, spare, crc = u('4B', s, at + 34), u('H', s, at + 38), u('I', s, at + 40)
        ok(name[0] and not any(name[18:]) and max(x, y) <= 465 and zone in zonas and reg == REGION[zone], 'sitio')
        ok(kind < 3 and ground < 16 and clim < 10 and water < 9 and fount < 2 and max(drink) < 233 and spare == 0, 'sitio')
        types = [t for t in types if t != 255] + [255] * types.count(255)
        ok(list(u('3B', s, at + 31)) == types and types[0] < 18 and all(t < 18 or t == 255 for t in types), 'tipos')
        sitios.append(dict(id=name.rstrip(b'\0').decode(), dot=(x, y), zone=zone, kind=kind, ground=ground, climate=clim,
                           water=water, fountain=fount, types=[t for t in types if t != 255], drink=drink, crc=crc))
    ok({z: n for z, (n, _) in zonas.items()} == {z: sum(p['zone'] == z for p in sitios) for z in zonas}, 'sitios por zona')

    s, nombres, end = sec[b'NAME'], {}, 4 + 12 * 11
    ok(u('B3s', s, 0) == (11, bytes(3)), 'NAME')
    for i, lang in enumerate(LANGS):
        off, n, enc, font, spare = u('IIBBH', s, 4 + 12 * i)
        if not off:
            ok(not any(s[4 + 12 * i:16 + 12 * i]), 'idioma vacio')
            continue
        ok((enc, font, spare) == ((1, 1, 0) if lang in ('zh', 'ja', 'ko') else (1, 0, 0) if lang == 'ru' else (0, 0, 0)), 'idioma')
        ok(off == end and off % 4 == 0 and 2 * count + 1 <= n <= min(65535, len(s) - off), 'bloque de nombres')
        block, end = s[off:off + n], off + n + -n % 4
        ok(block[-1] == 0, 'bloque sin cerrar')
        nombres[lang] = []
        for at in u(f'{count}H', block, 0):
            ok(at == 0 or 2 * count <= at < n, 'nombre fuera')
            t = block[at:block.index(b'\0', at)] if at else b''
            ok(at == 0 or 1 <= len(t) <= 48, 'largo del nombre')
            nombres[lang].append(t.decode('utf-8' if enc else 'cp437'))
    ok(end - len(s) in range(4) and all(nombres['en']), 'NAME')

    s, letras, end = sec[b'GLYF'], {}, 4 + 12 * 2
    ok(u('B3s', s, 0) == (2, bytes(3)), 'GLYF')
    for i, px in enumerate((16, 12)):
        off, n, h, spare = u('IIB3s', s, 4 + 12 * i)
        ok(off == end and off % 4 == 0 and n <= len(s) - off and (h, spare) == (px, bytes(3)), 'fuente')
        letras[px], end = Letras(s[off:off + n]), off + n + -n % 4
    ok(end - len(s) in range(4), 'GLYF')
    return dict(release=release, zonas=zonas, sitios=sitios, nombres=nombres, letras=letras)


def leer_bdf(path):
    """{codigo: (pixeles encendidos desde el origen, avance)}"""
    out = {}
    with open(path, encoding='latin-1') as fh:
        for g in fh.read().split('STARTCHAR')[1:]:
            code, dx = int(re.search(r'\nENCODING (-?\d+)', g)[1]), int(re.search(r'\nDWIDTH (-?\d+)', g)[1])
            w, h, x, y = map(int, re.search(r'\nBBX (-?\d+) (-?\d+) (-?\d+) (-?\d+)', g).groups())
            filas = g[g.index('\nBITMAP') + 7:g.index('ENDCHAR')].split()
            out[code] = ({(x + c, y + h - 1 - r) for r, f in enumerate(filas) for c in range(w)
                          if int(f, 16) >> (4 * len(f) - 1 - c) & 1}, dx)
    return out


# ---------------------------------------------------------------- las reglas, tambien aparte
def punto_mal(x, y, poly, otros):
    """Por que un punto del libro de mapas no vale; None si vale."""
    lados = list(zip(poly, poly[1:] + poly[:1]))
    giros = 0
    for (ax, ay), (bx, by) in lados:  # numero de vueltas alrededor del punto
        lado = (bx - ax) * (y - ay) - (x - ax) * (by - ay)
        giros += (ay <= y < by and lado > 0) - (by <= y < ay and lado < 0)

    def lejos(a, b):
        v = complex(b[0] - a[0], b[1] - a[1])
        q = complex(x - a[0], y - a[1]) / v
        return abs(q - min(1, max(0, q.real))) * abs(v)
    if giros == 0:
        return 'fuera de la isla'
    if min(lejos(a, b) for a, b in lados) < 7 - 1e-9:
        return 'pegado al borde de la isla'
    if math.dist((x, y), (233, 233)) > 198 or not 96 <= y <= 380:
        return 'fuera de la pantalla'
    if any(math.dist((x, y), o) < 14 for o in otros):
        return 'pegado a otro punto'


def bebida_mal(meta, sitio):
    """Por que ahi no puede beber; None si puede. meta: los pixeles (r, g, b) de meta.png, por filas."""
    sx, sy, wx, wy = sitio

    def pies(cx, cy):
        for y in range(cy - 2, cy + 1):
            for x in range(cx - 5, cx + 6):
                if not (0 <= x < 233 and 0 <= y < 233):
                    return False
                r, g, b = meta[y * 233 + x]
                if r & 15 == 2 or g or not b & 1:
                    return False
        return True
    if not pies(sx, sy):
        return 'no cabe de pie'
    if meta[wy * 233 + wx][0] & 15 != 2 or abs(wx - sx) > 12 or abs(wy - sy) > 6:
        return 'sin agua al lado'
    k = math.hypot((sx - 112) / 56, (sy - 138) / 24)
    x0, y0 = (sx, sy) if k <= 1 else (112 + (sx - 112) * .98 / k, 138 + (sy - 138) * .98 / k)
    n = int(max(abs(sx - x0), abs(sy - y0))) + 1
    if not all(pies(math.floor(x0 + (sx - x0) * i / n + .5), math.floor(y0 + (sy - y0) * i / n + .5)) for i in range(n + 1)):
        return 'no llega andando'


# ---------------------------------------------------------------- lo que ya habia en la placa
def cabeceras():
    """places_data.h y mapbook_data.h, con los numeros de los enum."""
    num, text = {'0xFF': 255}, ''
    for f in ('travel.h', 'sport.h', 'places_data.h', 'mapbook_data.h'):
        with open(os.path.join(ROOT, f), encoding='utf-8') as fh:
            text += fh.read()
    for m in re.finditer(r'enum[^{;]*\{([^}]*)\}', re.sub('//.*', '', text)):
        for i, k in enumerate(m[1].replace('= 0', '').split(',')):
            num[k.strip()] = i
    sitios = []
    for g in re.findall(r'^  \{ "(\w+)", "([^"]+)", "([^"]+)", (\d+), (\d+), (\w+), (\w+), (\w+), (\w+), (\d), \{ (.*?) \}', text, re.M):
        sitios.append(dict(id=g[0], zh=g[1], en=g[2], zone=int(g[3]), region=int(g[4]), kind=num[g[5]], ground=num[g[6]],
                           climate=num[g[7]], water=num[g[8]], fountain=int(g[9]), types=[num[t] for t in g[10].split(', ')]))
    zonas = {int(z): [(int(x), int(y)) for x, y in re.findall(r'\{ (\d+), (\d+) \}', p)]
             for z, p in re.findall(r'^  \{ (\d+), \d+, \d+, \d+, \{(.*?)\n  \} \},', text, re.M | re.S)}
    puntos = {int(p): (int(x), int(y)) for p, x, y in re.findall(r'\{ (\d+), (\d+), (\d+) \}', text)}
    assert len(sitios) == len(puntos) == 76 and len(zonas) == 6
    return sitios, zonas, puntos


# ---------------------------------------------------------------- un repo de mentira
def orden(repo, *args, script='make_trips.py', **env):
    limpio = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
    return subprocess.run([sys.executable, '-B', os.path.join(repo, 'tools', script), *args], capture_output=True,
                          text=True, encoding='utf-8', env=dict(limpio, PYTHONIOENCODING='utf-8', **env))


def monta(base, bdf):
    """base/repo, con lo justo de este y la lista como cuando solo tenia los 76 de la placa."""
    tools = os.path.join(base, 'repo', 'tools')
    os.makedirs(os.path.join(tools, 'downloads'))
    for f in ('make_trips.py', 'make_places.py', 'make_places_pack.py', 'make_mapbook.py', 'make_zh_font.py', 'make_cyr_font.py'):
        shutil.copy(os.path.join(TOOLS, f), tools)
    for f, b in zip(TRES, los_76()):
        escribe(b, tools, f)
    for f in ('places_data.h', 'travel.h'):
        shutil.copy(os.path.join(ROOT, f), os.path.dirname(tools))
    os.symlink(bdf, os.path.join(tools, 'downloads', 'wqy_bdf'))
    return os.path.dirname(tools)


def lee(repo, *partes):
    with open(os.path.join(repo, *partes), 'rb') as fh:
        return fh.read()


def escribe(b, repo, *partes):
    with open(os.path.join(repo, *partes), 'wb') as fh:
        fh.write(b)


TRES = ('places.csv', 'mapbook_dots.csv', 'places.lock')


def los_76():
    """Los tres ficheros de la lista, solo con los sitios de la placa (y la cabecera de places.csv)."""
    return [b''.join(lee(TOOLS, f).splitlines(True)[:n]) for f, n in zip(TRES, (77, 76, 1))]


def tres(repo):
    return [lee(repo, 'tools', f) for f in TRES]


def como_csv(filas):
    s = io.StringIO()
    csv.writer(s, lineterminator='\n').writerows(filas)
    return s.getvalue().encode()


# look.py de mentira: el mapa sale de meta.png y del id, sin dibujo
LOOK = '''import json, zlib
import numpy as np
from PIL import Image
N, BEATS, KEEP, STATES = 233, 16, 255, tuple('abcdefg')
class Bad(Exception): pass
def build(folder):
    with open(folder + '/map.json') as fh:
        info = json.load(fh)
    r, g, b = np.array(Image.open(folder + '/meta.png')).transpose(2, 0, 1)
    idx = np.zeros((N, N), np.uint8)
    idx[0, :4] = list(zlib.crc32(info['id'].encode()).to_bytes(4, 'big'))
    return dict(info=info, kind=r.astype(int), occ=g, flag=b, idx=idx, day=None, night=None, lut=np.zeros((7, 1, 3), np.uint8))
'''
MAPA = dict(stage=[61, 138, 163, 158], slots=[[48, 112], [166, 112]], landmark=[0, 0, 1, 1], lane=114)


def metas():
    """Tres meta.png: sin agua; con un lago abajo, que da (112, 164) -> (112, 170); y con uno arriba, tapado."""
    from PIL import Image
    out = []
    for agua, tapado in ((range(0), range(0)), (range(170, 233), range(0)), (range(20), range(20, 60))):
        im = Image.new('RGB', (233, 233), (0, 0, 1))
        for y in agua:
            im.paste((2, 0, 16), (0, y, 233, y + 1))
        for y in tapado:
            im.paste((1, 99, 2), (0, y, 233, y + 1))
        fh = io.BytesIO()
        im.save(fh, 'PNG')
        out.append(fh.getvalue())
    return out


PRUEBA = {'ja': 'ほたてむら', 'ko': '돛마을', 'ru': 'Парусная деревня', 'de': 'Weiße Straße'}


class Comun:
    """Las pruebas de la lista (201 sitios registrados, y hasta 365) y de trips.bin. Cada clase pone sus filas."""

    @classmethod
    def setUpClass(cls):
        cls.tmp = tempfile.TemporaryDirectory(prefix='tamapoke-trips-')
        cls.addClassCleanup(cls.tmp.cleanup)
        cls.base = cls.tmp.name
        cls.prepara()  # cls.filas (365, de 13 columnas) y cls.bdf
        cls.repo = monta(cls.base, cls.bdf)
        cls.pon(cls.repo, cls.filas[76:201])
        r = orden(cls.repo, '--lock')
        assert r.returncode == 0, r.stderr
        plan = os.path.join(cls.base, 'travel-plan')
        os.makedirs(os.path.join(plan, 'mapkit'))
        os.mkdir(os.path.join(plan, '原创地图'))
        with open(os.path.join(plan, '原创地图', '清单_1027.csv'), 'wb') as fh:
            fh.write(cls.lista)
        escribe(LOOK.encode(), plan, 'mapkit', 'look.py')
        os.mkdir(os.path.join(plan, 'maps'))
        if not SIN_NUMPY:
            dibujos = metas()
            for k, f in enumerate(cls.filas[:202]):  # el 202 es de los de despues
                d = os.path.join(plan, 'maps', f[3])
                os.mkdir(d)
                escribe(dibujos[k % 3], d, 'meta.png')
                escribe(json.dumps(dict(MAPA, id=f[3])).encode(), d, 'map.json')

    @staticmethod
    def pon(repo, filas):
        with open(os.path.join(repo, 'tools', 'places.csv'), 'ab') as fh:
            fh.write(como_csv(filas))

    def copia(self):
        tmp = tempfile.TemporaryDirectory(prefix='tamapoke-trips-')
        self.addCleanup(tmp.cleanup)
        os.symlink(os.path.join(self.base, 'travel-plan'), os.path.join(tmp.name, 'travel-plan'))
        return shutil.copytree(self.repo, os.path.join(tmp.name, 'repo'), symlinks=True, ignore=shutil.ignore_patterns('build'))

    def no_pasa(self, repo, pista, *args):
        antes = [lee(repo, 'tools', f) if os.path.exists(os.path.join(repo, 'tools', f)) else None for f in TRES]
        r = orden(repo, *args)
        self.assertNotEqual(r.returncode, 0, r.stdout)
        self.assertNotIn('Traceback', r.stderr)
        for p in [pista] if isinstance(pista, str) else pista:
            self.assertIn(p, r.stderr)
        self.assertFalse(os.path.exists(os.path.join(repo, 'build')), 'escribio algo')
        self.assertEqual(antes, [lee(repo, 'tools', f) if os.path.exists(os.path.join(repo, 'tools', f)) else None for f in TRES])

    def pasa(self, repo, *args, **kw):
        r = orden(repo, *args, **kw)
        self.assertEqual(r.returncode, 0, r.stderr)
        return r.stdout

    def cuadra(self, t, filas):
        """Cada campo es el de la lista, los 76 primeros son los de la placa y las letras son las de la BDF."""
        self.assertEqual(len(t['sitios']), len(filas))
        for p, f in zip(t['sitios'], filas):
            self.assertEqual((p['id'], p['zone'], p['kind'], p['ground'], p['climate'], p['water'], p['fountain'], p['types']),
                             (f[3], int(f[1].split()[0]), KIND.index(f[4]), GROUND.index(f[6]), CLIMATE.index(f[7]), WATER.index(f[12]),
                              '否是'.index(f[11]), [TYPES.index(x) for x in f[9].split('、')]))
        self.assertEqual(t['nombres']['zh'], [f[2] for f in filas])
        self.assertEqual(t['nombres']['en'], [' '.join(w[:1].upper() + w[1:] for w in f[3].split('_')) for f in filas])
        placa, zonas, puntos = cabeceras()
        for n, (p, q) in enumerate(zip(t['sitios'], placa)):
            self.assertEqual({k: p[k] for k in ('id', 'zone', 'kind', 'ground', 'climate', 'water', 'fountain')},
                             {k: q[k] for k in ('id', 'zone', 'kind', 'ground', 'climate', 'water', 'fountain')})
            self.assertEqual(p['types'] + [255] * (3 - len(p['types'])), q['types'])
            self.assertEqual(REGION[p['zone']], q['region'])
            self.assertEqual((t['nombres']['zh'][n], t['nombres']['en'][n], p['dot']), (q['zh'], q['en'], puntos[n]))
        self.assertEqual(sorted(t['zonas']), sorted({int(f[1].split()[0]) for f in filas}))
        for z, poly in zonas.items():
            self.assertEqual(t['zonas'][z][1], poly)
        for px, langs in ((16, ('zh', 'ja', 'ko')), (12, ('zh', 'ja'))):
            usadas = {*range(32, 127), *(ord(c) for x in langs for s in t['nombres'].get(x, ()) for c in s)}
            self.assertEqual(set(t['letras'][px].glifos), usadas)
            bdf = leer_bdf(os.path.join(self.bdf, BDFS[px]))
            for c in usadas:
                self.assertEqual(t['letras'][px].glifos[c], bdf[c], f'{px} px, {chr(c)}')

    def puntos_bien(self, t):
        for z, (_, poly) in t['zonas'].items():
            otros = []
            for p in t['sitios']:
                if p['zone'] == z:
                    self.assertIsNone(punto_mal(*p['dot'], poly, otros), p['id'])
                    otros.append(p['dot'])

    # ------------------------------------------------ la lista solo crece
    def test_registrar_solo_anade(self):
        lista, puntos, lock = tres(self.repo)
        lista76, puntos76, lock76 = los_76()
        self.assertEqual(lock76, b'76 1ca1e10a 013c7fe5 c3f9d89d\n')
        self.assertTrue(puntos.startswith(puntos76) and lock.startswith(lock76))
        self.assertTrue(lista.startswith(lista76))
        self.assertEqual((puntos.count(b'\n'), lock.count(b'\n')), (201, 2))
        filas = self.filas[:201]
        self.assertEqual([x.split(',')[:2] for x in puntos.decode().split()], [[f[3], f[1].split()[0]] for f in filas])
        sumas = [''.join(f[3] + '\n' for f in filas).encode(), puntos,
                 ''.join(','.join(f[k] for k in (1, 2, 4, 6, 7, 9, 11, 12)) + '\n' for f in filas).encode()]
        self.assertEqual(lock.decode().split('\n')[1], ' '.join(['201'] + [f'{zlib.crc32(s):08x}' for s in sumas]))
        self.assertIn('已经锁住', self.pasa(self.repo, '--lock'))
        self.assertEqual(tres(self.repo), [lista, puntos, lock])
        self.pasa(self.repo, script='make_places.py')  # la tabla de la placa no crece con la lista
        self.assertEqual(lee(self.repo, 'places_data.h'), lee(ROOT, 'places_data.h'))

    def test_las_diez_maneras_de_romper_la_lista(self):
        def cambia(f):  # f: lista de filas (sin la cabecera) -> la misma cambiada
            def romper(repo):
                b = lee(repo, 'tools', 'places.csv')
                filas = list(csv.reader(io.StringIO(b.decode('utf-8-sig'), newline='')))
                datos = filas[1:]
                f(datos)
                escribe(b'\xef\xbb\xbf' + como_csv(filas[:1] + datos), repo, 'tools', 'places.csv')
            return romper

        def swap(a, b, c=slice(None)):
            def f(d):
                d[a][c], d[b][c] = d[b][c], d[a][c]
            return cambia(f)

        def letra(d):
            d[5][3] = d[5][3][:-1] + ('x' if d[5][3][-1] != 'x' else 'y')

        def punto(repo):
            s = lee(repo, 'tools', 'mapbook_dots.csv').decode().split('\n')
            a = s[20].split(',')
            s[20] = ','.join(a[:2] + [str(int(a[2]) + 1), a[3]])
            escribe('\n'.join(s).encode(), repo, 'tools', 'mapbook_dots.csv')

        def lock(f):
            return lambda repo: escribe(f(lee(repo, 'tools', 'places.lock')), repo, 'tools', 'places.lock')

        casos = [(swap(10, 11), '第 10 行'), (swap(101, 102), '第 101 行'), (cambia(letra), '第 5 行'), (cambia(lambda d: d.pop(3)), '只有 200 行'),
                 (swap(8, 9, 2), '内容'), (punto, '点和 places.lock'), (lambda repo: os.remove(os.path.join(repo, 'tools', 'places.lock')), '缺 tools/places.lock'),
                 (lock(lambda b: b''), '第一行'), (lock(lambda b: b[:b.index(b'\n') + 1]), '只锁住了 76 行'),
                 (lambda repo: self.pon(repo, self.filas[201:202]), '只锁住了 201 行')]
        self.assertEqual(len(casos), 10)
        for i, (romper, pista) in enumerate(casos):
            with self.subTest(caso=i, pista=pista):
                repo = self.copia()
                romper(repo)
                self.no_pasa(repo, pista)
        # la ultima, de prueba, si sale; y no toca la lista
        antes = tres(repo)
        self.pasa(repo, '--draft', '--no-maps')
        self.assertEqual(os.listdir(os.path.join(repo, 'build')), ['trips_draft'])
        self.assertEqual(os.listdir(os.path.join(repo, 'build', 'trips_draft')), ['test_trips.bin'])
        self.assertEqual(tres(repo), antes)
        t = leer_trips(lee(repo, 'build', 'trips_draft', 'test_trips.bin'))
        self.cuadra(t, self.filas[:202])
        self.assertTrue(all(p['crc'] == 0 and not any(p['drink']) for p in t['sitios']))

    def test_otras_cosas_que_no_pasan(self):
        fila = self.filas[201]

        def nueva(**kw):  # una fila 201 sin registrar, con algo mal
            f = list(fila)
            for k, v in kw.items():
                f[int(k[1:])] = v
            return lambda repo: self.pon(repo, [f])

        def cortado(repo):  # --lock que se quedo a medias
            with open(os.path.join(repo, 'tools', 'mapbook_dots.csv'), 'ab') as fh:
                fh.write(b'algo_nuevo,1,233,238\n')

        def doble(repo):
            b = lee(repo, 'tools', 'places.lock')
            escribe(b + b.split(b'\n')[1] + b'\n', repo, 'tools', 'places.lock')

        def intermedia(repo):  # registrado de 76 en 201 y luego 202: la 4a columna de una fila vieja, mal
            b = lee(repo, 'tools', 'places.lock')
            escribe(b[:-2] + (b'0' if b[-2:-1] != b'0' else b'1') + b'\n', repo, 'tools', 'places.lock')

        def placa(repo):
            escribe(lee(repo, 'places_data.h') + b'\n', repo, 'places_data.h')

        def salto(repo):  # falta lo registrado para una actualizacion anterior
            b = lee(repo, 'tools', 'make_trips.py')
            escribe(b.replace(b'{3: 201, 4: 365}', b'{2: 150, 3: 201}'), repo, 'tools', 'make_trips.py')

        def sin_letras(repo):
            os.remove(os.path.join(repo, 'tools', 'downloads', 'wqy_bdf'))
        for romper, pista, *args in (
                (nueva(_3='a' * 19), '最多 18', '--lock'), (nueva(_3='con9numeros'), '小写字母', '--lock'),
                (nueva(_3=self.filas[0][3]), '和第 0 行一样', '--lock'), (nueva(_2=self.filas[0][2]), '和第 0 行一样', '--lock'),
                (nueva(_1='11 别处'), '1–10', '--lock'), (nueva(_6='草地'), '不在表里', '--lock'), (nueva(_9='火、火'), '属性', '--lock'),
                (nueva(_9='火、水、草、电'), '属性', '--lock'), (nueva(_12='无,多了'), '不在表里', '--lock'),
                (cortado, '用 git 还原'), (cortado, '用 git 还原', '--lock'), (doble, '一行比一行大'), (intermedia, '内容'), (placa, 'places_data.h'),
                (lambda repo: None, '--draft', '--no-maps'), (lambda repo: None, '第 4 次更新要 365 行', '--release', '4'), (lambda repo: None, '第 9 次', '--release', '9'),
                (salto, '第 2 次更新的 150 行', '--release', '3'), (sin_letras, 'wenquanyi_12pt.bdf', '--draft', '--no-maps'),
                (self.perdida, 'nombre_viejo', '--release', '3')):
            with self.subTest(pista=pista, args=args):
                repo = self.copia()
                romper(repo)
                self.no_pasa(repo, pista, *args)

    def perdida(self, repo):  # la carpeta de un sitio renombrado
        plan = os.path.join(os.path.dirname(repo), 'travel-plan')
        os.remove(plan)
        os.makedirs(os.path.join(plan, 'maps', 'nombre_viejo'))
        for d in ('原创地图', 'mapkit'):
            os.symlink(os.path.join(self.base, 'travel-plan', d), os.path.join(plan, d))

    @unittest.skipIf(SIN_NUMPY, no_visto(*SIN_NUMPY))
    def test_sin_el_mapa_no_sale(self):
        for pista, *args in ((f'{self.filas[200][3]}：没有图',), (f'{self.filas[0][3]}：没有图', '--draft')):
            with self.subTest(pista=pista):
                repo = self.copia()
                self.perdida(repo)
                self.no_pasa(repo, pista, *args)

    def test_corregir_una_errata(self):
        repo = self.copia()

        def nombre(k, nuevo):
            b = lee(repo, 'tools', 'places.csv').decode()
            escribe(b.replace(f',{self.filas[k][2]},', f',{nuevo},').encode(), repo, 'tools', 'places.csv')
        viejo, otro = self.filas[150][2], self.filas[150][2][::-1] + self.filas[0][2][0]
        nombre(150, otro)
        self.no_pasa(repo, '内容')
        self.no_pasa(repo, 'git', '--relock-content')  # sin la de antes no se sabe que ha cambiado
        nombre_nuevo = lee(repo, 'tools', 'places.csv')
        escribe(lee(self.repo, 'tools', 'places.csv'), repo, 'tools', 'places.csv')
        limpio = {k: v for k, v in os.environ.items() if not k.startswith('GIT_')}
        for c in (['init', '-q'], ['add', 'tools/places.csv']):
            subprocess.run(['git', '-C', repo, *c], check=True, capture_output=True, env=limpio)
        escribe(nombre_nuevo, repo, 'tools', 'places.csv')
        lista, puntos, lock = tres(repo)
        dicho = self.pasa(repo, '--relock-content')
        self.assertIn(f'第 150 行 {self.filas[150][3]} 的「名字」：{viejo} → {otro}', dicho)
        self.assertEqual(dicho.count('→'), 1)
        a, b = lock.decode().split(), tres(repo)[2].decode().split()
        self.assertEqual([i for i, (x, y) in enumerate(zip(a, b)) if x != y], [7])  # solo la 4a de la ultima linea
        self.assertEqual(tres(repo)[:2], [lista, puntos])
        self.assertIn('没有变', self.pasa(repo, '--relock-content'))
        nombre(5, otro + otro)  # los de la placa no se corrigen
        self.no_pasa(repo, '前 76 行的内容', '--relock-content')

    # ------------------------------------------------ trips.bin y los paquetes
    @unittest.skipIf(SIN_NUMPY, no_visto(*SIN_NUMPY))
    def test_201_sitios_se_leen_como_en_la_lista(self):
        dicho = self.pasa(self.repo, '--release', '3')
        self.assertIn(f'没打包 {self.filas[201][3]}：以后的图', dicho)
        out = os.path.join(self.repo, 'build', 'trips')
        self.assertEqual(sorted(os.listdir(out)), [f'trip{z:02d}.bin' for z in range(1, 7)] + ['trips.bin'])
        b = lee(out, 'trips.bin')
        t = leer_trips(b)
        self.assertEqual(t['release'], 3)
        self.cuadra(t, self.filas[:201])
        self.puntos_bien(t)
        self.assertEqual([p['dot'] for p in t['sitios']],
                         [tuple(map(int, s.split(',')[2:])) for s in tres(self.repo)[1].decode().split()])
        packs = {z: leer_paquete(lee(out, f'trip{z:02d}.bin')) for z in t['zonas']}
        for z, p in packs.items():
            self.assertEqual(sorted(p), sorted(f[3] for f in self.filas[:201] if f[1].split()[0] == str(z)))
        self.assertEqual([p['crc'] for p in t['sitios']], [packs[p['zone']][p['id']][0] for p in t['sitios']])
        self.assertEqual([p['drink'] for p in t['sitios']], [(112, 164, 112, 170) if k % 3 == 1 else (0, 0, 0, 0) for k in range(201)])
        # de prueba sale lo mismo, con otro nombre y sin el numero de la actualizacion
        self.pasa(self.repo, '--draft')
        out2 = os.path.join(self.repo, 'build', 'trips_draft')
        self.assertEqual(sorted(os.listdir(out2)), ['test_' + f for f in sorted(os.listdir(out))])
        b2 = lee(out2, 'test_trips.bin')
        self.assertEqual((b2[:12], b2[16:20], b2[20:24], b2[24:]), (b[:12], b[16:20], bytes(4), b[24:]))
        for z in packs:
            self.assertEqual(lee(out2, f'test_trip{z:02d}.bin'), lee(out, f'trip{z:02d}.bin'))

    def test_365_sitios_de_prueba(self):
        repo = self.copia()
        self.pon(repo, self.filas[201:365])
        antes = tres(repo)
        self.pasa(repo, '--draft', '--no-maps')
        self.assertEqual(tres(repo), antes)
        t = leer_trips(lee(repo, 'build', 'trips_draft', 'test_trips.bin'))
        self.cuadra(t, self.filas[:365])
        self.assertEqual([','.join([p['id'], str(p['zone']), *map(str, p['dot'])]) for p in t['sitios'][:201]], antes[1].decode().split())
        self.puntos_bien(t)

    # ------------------------------------------------ nombres y letras
    def test_nombres_que_no_se_pueden_pintar(self):
        ids = [f[3] for f in self.filas]
        rara = list(self.filas[201])
        rara[2] = '𰻝村'
        for filas, cab, datos, pistas in (
                ([rara], '', [], (rara[3], '𰻝')),
                ([], 'de', [[ids[3], 'Őstadt']], (ids[3], 'Ő')),
                ([], 'ru', [[ids[4], 'їжак']], (ids[4], 'ї')),
                ([], 'de', [[ids[3], 'Dorf'], ['no_existe', 'Dorf']], ('第 3 行', 'no_existe')),
                ([], 'de', [[ids[3], 'Dorf'], [ids[3], 'Stadt']], ('第 3 行', '重复')),
                ([], 'en', [[ids[3], 'Town']], ('第 1 行', '表头')),
                ([], 'de', [[ids[3], 'x' * 19]], (ids[3], '342 像素')),
                ([], 'ja', [[ids[3], 'ほ' * 17]], (ids[3], '51 字节'))):
            with self.subTest(pistas=pistas):
                repo = self.copia()
                self.pon(repo, filas)
                if cab:
                    escribe(como_csv([['编号', cab], *datos]), repo, 'tools', 'place_names.csv')
                self.no_pasa(repo, pistas, '--draft', '--no-maps')

    def test_otros_idiomas_y_tripGlyphHas(self):
        sys.path.insert(0, TOOLS)
        from make_zh_font import decode_font
        repo = self.copia()
        orden_ = list(PRUEBA)
        filas = [[self.filas[k][3], *(PRUEBA[x] if k != 9 or x == 'ko' else '' for x in orden_)] for k in (0, 9, 120)]
        escribe(como_csv([['编号', *orden_], *filas]), repo, 'tools', 'place_names.csv')
        self.pasa(repo, '--draft', '--no-maps')
        t = leer_trips(lee(repo, 'build', 'trips_draft', 'test_trips.bin'))
        self.cuadra(t, self.filas[:201])
        self.assertEqual(set(t['nombres']), {'en', 'zh', *PRUEBA})
        for lang, nombre in PRUEBA.items():
            con = {0, 120} | ({9} if lang == 'ko' else set())
            self.assertEqual(t['nombres'][lang], [nombre if k in con else '' for k in range(201)])
        usadas = {ord(c) for x in ('zh', 'ja', 'ko') for n in t['nombres'][x] for c in n}
        self.assertFalse(t['letras'][12].has(ord('돛')))
        for px, f in t['letras'].items():
            for c in sorted(usadas | set(range(1, 256)) | set(range(256, 65535, 7))):
                self.assertEqual(f.has(c), decode_font(f.b, c) is not None, f'{px} px, U+{c:04X}')
                self.assertEqual(f.has(c), c in f.glifos, f'{px} px, U+{c:04X}')


@unittest.skipIf(not LISTA or SIN_BDF, no_visto(*([] if LISTA else ['清单_1027.csv']), *SIN_BDF))
class TestLista(Comun, unittest.TestCase):
    """Con los sitios previstos de verdad y las BDF de verdad."""

    @classmethod
    def prepara(cls):
        with open(LISTA, 'rb') as fh:
            todo = fh.read()
        filas = list(csv.reader(io.StringIO(todo.decode('utf-8-sig'), newline='')))
        cls.filas = [f[:13] for f in filas[1:366]]
        cls.lista = b'\xef\xbb\xbf' + como_csv(f[:13] for f in filas)
        cls.bdf = BDF_DIR


class TestSuelto(Comun, unittest.TestCase):
    """Lo mismo solo con lo que hay en el repo: 289 sitios, unas letras y unos mapas inventados."""

    @classmethod
    def prepara(cls):
        filas = list(csv.reader(io.StringIO(los_76()[0].decode('utf-8-sig'), newline='')))
        cab, cls.filas = filas[0], filas[1:]
        assert len(cls.filas) == 76
        for k in range(76, 365):
            zona = k % 6 + 1 if k < 201 else k % 10 + 1
            tipos = [TYPES[(k + i * 5) % 18] for i in range(k % 3 + 1)]
            cls.filas.append(['x', f'{zona} x', chr(0x5000 + k) + '村', f'inventado_{chr(97 + k // 26)}{chr(97 + k % 26)}', KIND[k % 3], 'x',
                              GROUND[k % 16], CLIMATE[k % 10], 'x', '、'.join(tipos), 'x', '否是'[k % 2], WATER[k % 9]])
        cls.lista = b'\xef\xbb\xbf' + como_csv([cab] + cls.filas)
        cls.bdf = os.path.join(cls.base, 'bdf')
        os.mkdir(cls.bdf)
        letras = {*range(33, 127), *(ord(c) for f in cls.filas for c in f[2]), *(ord(c) for x in ('ja', 'ko') for c in PRUEBA[x])}
        for px, f in BDFS.items():
            with open(os.path.join(cls.bdf, f), 'w') as fh:
                fh.write(f'STARTFONT 2.1\nSTARTCHAR x\nENCODING 32\nDWIDTH {px // 2} 0\nBBX 1 1 0 0\nBITMAP\n00\nENDCHAR\n')
                for c in sorted(letras):
                    if px == 12 and c >= 0xAC00:  # como la de verdad: sin hangul
                        continue
                    w = px - 1 if c > 126 else px // 2 - 1
                    azar = hashlib.sha256(f'{px} {c}'.encode()).digest()
                    fh.write(f'STARTCHAR x\nENCODING {c}\nDWIDTH {w + 1} 0\nBBX {w} {px - 2} 0 -2\nBITMAP\n')
                    for i in range(px - 2):
                        v = int.from_bytes(azar[2 * i:2 * i + 2], 'big') & 0xFFFF << 16 - w
                        fh.write(f'{v:04X}\n' if w > 8 else f'{v >> 8:02X}\n')
                    fh.write('ENDCHAR\n')
                fh.write('ENDFONT\n')


FALTAN = [x for x, falta in (('travel-plan/mapkit', not MAPKIT), ('travel-plan/maps', not MAPKIT or not os.path.isdir(
    os.path.join(os.path.dirname(MAPKIT), 'maps')))) if falta] + SIN_BDF + SIN_NUMPY


@unittest.skipIf(FALTAN, no_visto(*FALTAN))
class TestReales(unittest.TestCase):
    """Los 76 mapas de la placa, en paquetes por zona, byte a byte."""
    # zona: (mapas, bytes, crc de la cabecera)
    TABLA = {1: (12, 409335, 0x0C45BD14), 2: (12, 309973, 0xC00AD5AF), 3: (12, 305300, 0x18161AD6),
             4: (12, 248070, 0x80529222), 5: (12, 249158, 0x8FB9C5A4), 6: (16, 284492, 0x68BD7247)}
    SECOS = set('sail_village wheel_town teapot_town water_organ warmfoot_town palette_spring iceflower_town pomegranate_town '
                'carpet_town comb_dunes stair_well'.split())

    @classmethod
    def setUpClass(cls):
        assert hashlib.sha256(lee(OLD_PACK)).hexdigest() == OLD_SHA, 'web/firmware/places.bin ha cambiado'
        tmp = tempfile.TemporaryDirectory(prefix='tamapoke-trips-')
        cls.addClassCleanup(tmp.cleanup)
        repo = monta(tmp.name, BDF_DIR)
        cls.mapas = os.path.join(os.path.dirname(MAPKIT), 'maps')
        r = orden(repo, '--maps', cls.mapas, PYTHONPATH=MAPKIT)
        assert r.returncode == 0, r.stderr
        out = os.path.join(repo, 'build', 'trips')
        cls.packs = {z: lee(out, f'trip{z:02d}.bin') for z in cls.TABLA}
        cls.trips = leer_trips(lee(out, 'trips.bin'))
        cls.leidos = {z: leer_paquete(b) for z, b in cls.packs.items()}
        sys.path[:0] = [TOOLS, MAPKIT]

    def meta(self, name):
        from PIL import Image
        path = os.path.join(self.mapas, name, 'meta.png')
        if not os.path.exists(path):
            return [(0, 0, y >= 100) for y in range(233) for _ in range(233)]
        with Image.open(path) as im:
            b = im.tobytes()
        return list(zip(b[::3], b[1::3], b[2::3]))

    def test_los_76_son_los_del_paquete_viejo(self):
        viejo = leer_paquete(lee(OLD_PACK))
        self.assertEqual(len(viejo), 76)
        placa = cabeceras()[0]
        self.assertEqual(sorted(viejo), sorted(p['id'] for p in placa))
        for p in placa:
            self.assertEqual(self.leidos[p['zone']][p['id']], viejo[p['id']], p['id'])  # crc, comprimido y descomprimido

    def test_los_seis_paquetes_son_los_de_la_tabla(self):
        self.assertEqual({z: (len(self.leidos[z]), len(b), u('I', b, 12)) for z, b in self.packs.items()}, self.TABLA)

    def test_un_paquete_demasiado_grande_no_pasa(self):
        import make_trips as mt
        fila = {'编号': 'sail_village', '大区': '1 x'}
        azar = b''.join(hashlib.sha256(bytes([i & 255, i >> 8])).digest() for i in range(31300))  # no se comprime
        with self.assertRaisesRegex(mt.Bad, 'sail_village 压缩后'):
            mt.zone_packs([fila], {'sail_village': azar})
        filas = [dict(fila, 编号=f'mapa_{chr(97 + i)}') for i in range(9)]
        with self.assertRaisesRegex(mt.Bad, '大区 1 的包'):
            mt.zone_packs(filas, {f['编号']: azar[:-3200] for f in filas})

    def test_donde_se_bebe(self):
        con, sin, secos = set(), set(), set()
        for p in self.trips['sitios']:
            self.assertEqual(p['crc'], self.leidos[p['zone']][p['id']][0])
            meta = self.meta(p['id'])
            if any(p['drink']):
                con.add(p['id'])
                self.assertIsNone(bebida_mal(meta, p['drink']), p['id'])
            elif any(r & 15 == 2 for r, _, _ in meta):
                sin.add(p['id'])
            else:
                secos.add(p['id'])
        self.assertEqual((len(con), sin, len(secos)), (28, self.SECOS, 37))

    def test_drink_en_map_json_no_cambia_el_mapa(self):
        import make_places_pack as mp
        import make_trips as mt
        nombre = 'fish_market'
        bebe = next(p['drink'] for p in self.trips['sitios'] if p['id'] == nombre)
        zona = next(p['zone'] for p in self.trips['sitios'] if p['id'] == nombre)
        crc, _z, raw = self.leidos[zona][nombre]
        meta = self.meta(nombre)
        seco = next(i for i, (r, _, _) in enumerate(meta) if r & 15 != 2)
        with tempfile.TemporaryDirectory() as tmp:
            folder = shutil.copytree(os.path.join(self.mapas, nombre), os.path.join(tmp, nombre))
            with open(os.path.join(folder, 'map.json'), encoding='utf-8') as fh:
                info = json.load(fh)
            self.assertNotIn('drink', info)
            sx, sy, wx, wy = bebe
            for drink, sale in ((list(bebe), bebe), (False, None), ([112, 138, wx, wy], '不是水'), ([2, sy, wx, wy], '站不下'),
                                ([sx, sy, seco % 233, seco // 233], '不是水'), ([sx, sy, 233, wy], 'drink'), ([sx, sy], 'drink'), (True, 'drink')):
                with self.subTest(drink=drink):
                    with open(os.path.join(folder, 'map.json'), 'w', encoding='utf-8') as fh:
                        json.dump(dict(info, drink=drink), fh)
                    m = mp.build(folder)
                    b = mp.pack({nombre: mp.encode(m)})
                    self.assertEqual((leer_paquete(b)[nombre][0], leer_paquete(b)[nombre][2]), (crc, raw))
                    if isinstance(sale, str):
                        with self.assertRaisesRegex(mt.Bad, sale):
                            mt.drink_spot(m)
                    else:
                        self.assertEqual(mt.drink_spot(m), sale)


class TestCongelado(unittest.TestCase):
    """Lo que no puede cambiar en el repo: la lista registrada y el paquete de la placa."""

    def test_la_lista_del_repo_esta_registrada(self):
        sys.path.insert(0, TOOLS)
        import make_trips as mt
        rows, dots, lock, _ = mt.check_lists()
        self.assertEqual(len(mt.check_dots(dots)), len(rows))
        self.assertEqual(lock[0], (76, ['1ca1e10a', '013c7fe5', 'c3f9d89d']))

    def test_build_web_solo_lo_comprueba(self):
        self.assertEqual(hashlib.sha256(lee(OLD_PACK)).hexdigest(), OLD_SHA)
        sh = lee(TOOLS, 'build_web.sh').decode()
        self.assertNotIn('make_places_pack', sh)
        trozo = sh[sh.index('PLACES_SHA='):sh.index('echo "Empaquetando')]
        self.assertEqual(sh.count('places.bin'), trozo.count('places.bin'))
        with tempfile.TemporaryDirectory() as tmp:
            os.makedirs(os.path.join(tmp, 'web', 'firmware'))
            bueno = lee(OLD_PACK)
            for b, sigue in ((None, False), (bueno, True), (bueno[:-1] + bytes([bueno[-1] ^ 1]), False), (bueno + b'\0', False)):
                if b is not None:
                    escribe(b, tmp, 'web', 'firmware', 'places.bin')
                r = subprocess.run(['bash', '-c', 'set -eo pipefail\n' + trozo + 'echo SIGUE'], cwd=tmp, capture_output=True, text=True)
                self.assertEqual((r.returncode == 0, 'SIGUE' in r.stdout, 'ERROR' in r.stdout), (sigue, sigue, not sigue))
                if b is not None:
                    self.assertEqual(lee(tmp, 'web', 'firmware', 'places.bin'), b)


if __name__ == '__main__':
    unittest.main(verbosity=2, warnings='ignore')
