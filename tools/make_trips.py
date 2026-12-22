#!/usr/bin/env python3
"""Paquetes de los viajes para la SD: trips.bin (sitios, islas, nombres y letras) y un tripNN.bin por zona.

    python3 tools/make_trips.py                    empaqueta en build/trips/ (todo registrado y con mapa)
    python3 tools/make_trips.py --release N        lo mismo, para publicar la actualizacion N
    python3 tools/make_trips.py --lock             registra las filas nuevas de places.csv (mapbook_dots.csv, places.lock)
    python3 tools/make_trips.py --relock-content   acepta erratas corregidas en filas ya registradas (places.lock)
    python3 tools/make_trips.py --draft [--no-maps]  prueba en build/trips_draft/test_*.bin: no es para las placas
    (--maps CARPETA: otra carpeta de mapas; por defecto travel-plan/maps)

El numero de un sitio es su fila en places.csv y no cambia nunca: places.lock guarda las sumas de lo registrado.
Si algo esta mal lo dice y no escribe nada. Las BDF van en tools/downloads/wqy_bdf (ver make_zh_font.py).
"""
import argparse
import csv
import math
import os
import re
import struct
import subprocess
import sys
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, 'tools')
sys.path.insert(0, TOOLS)
import make_cyr_font as cyr
import make_mapbook as mb
import make_places as pl
import make_zh_font as zh

PLAN = os.path.join(os.path.dirname(ROOT), 'travel-plan')
PLACES = os.path.join(TOOLS, 'places.csv')
DOTS = os.path.join(TOOLS, 'mapbook_dots.csv')
LOCK = os.path.join(TOOLS, 'places.lock')
NAMES = os.path.join(TOOLS, 'place_names.csv')
BDF = os.path.join(TOOLS, 'downloads', 'wqy_bdf')
FUTURE = os.path.join(PLAN, '原创地图', '清单_1027.csv')  # todos los sitios previstos

FIRST_LOCK = '76 1ca1e10a 013c7fe5 c3f9d89d'  # los sitios que ya estan en las placas
RELEASES = {3: 201, 4: 365}                   # actualizacion -> sitios
MAX = 1104
ID_LEN = 18
PACK_MAX = 8 << 20
TRIPS_MAX = 1 << 20
Z_MAX = 1000000    # un mapa comprimido
NAME_MAX = 48      # bytes
WIDTH_MAX = 324    # px a tamaño 3: la tarjeta de llegada
EDGE = 7           # px de un punto al borde de su isla

COLS = '批次,大区,名字,编号,类型,一句话画面,地面,气候,标志物,住着的属性,会动的东西,有喷泉,水'.split(',')
LOCKED = '大区,名字,类型,地面,气候,住着的属性,有喷泉,水'.split(',')  # lo que suma la 4a columna de places.lock
# las tablas de make_places.py van en el orden de los enum de travel.h y sport.h
TABLES = {'类型': pl.KIND, '地面': pl.GROUND, '气候': pl.CLIMATE, '水': pl.WATER}
FOUNTAIN = {'否': 0, '是': 1}

# en el orden de enum Lang: (codificacion, fuente) de cada uno (0 CP437, 1 UTF-8; 0 la de la placa, 1 la de GLYF)
LANGS = {'en': (0, 0), 'zh': (1, 1), 'es': (0, 0), 'fr': (0, 0), 'de': (0, 0), 'it': (0, 0), 'pt': (0, 0),
         'ja': (1, 1), 'ko': (1, 1), 'ru': (1, 0), 'nl': (0, 0)}
CP437 = {*range(0x20, 0x7F), *range(0x80, 0xA6), 0xE1}


class Bad(Exception):
    pass


def need(ok, why):
    if not ok:
        raise Bad(why)


# ---------------------------------------------------------------- la lista
def parse_csv(lines, name):
    r = csv.DictReader(lines)
    rows = list(r)
    for k, row in enumerate(rows):
        need(None not in row and None not in row.values(), f'{name} 第 {k} 行（从 0 数）的格子数和表头不一样')
    return r.fieldnames or [], rows


def read_csv(path):
    with open(path, encoding='utf-8-sig', newline='') as fh:
        return parse_csv(fh, os.path.basename(path))


def zone_of(r):
    return int(r['大区'].split()[0])


def check_rows(rows):
    bad, ids, names = [], {}, {}
    for k, r in enumerate(rows):
        ident, name, types = r['编号'], r['名字'], r['住着的属性'].split('、')
        why = []
        if not re.fullmatch('[a-z][a-z_]+', ident):
            why.append('编号只能用小写字母和下划线')
        if len(ident) > ID_LEN:
            why.append(f'编号有 {len(ident)} 个字符，最多 {ID_LEN}')
        if ident in ids:
            why.append(f'编号和第 {ids[ident]} 行一样')
        if name in names:
            why.append(f'名字 {name} 和第 {names[name]} 行一样')
        if (r['大区'].split() or [''])[0] not in map(str, pl.REGION):
            why.append(f'大区 {r["大区"]} 不是 1–10')
        why += [f'{c} {r[c]} 不在表里' for c, t in {**TABLES, '有喷泉': FOUNTAIN}.items() if r[c] not in t]
        if not (set(types) <= set(pl.TYPE) and 1 <= len(set(types)) == len(types) <= 3):
            why.append(f'属性 {r["住着的属性"]} 不对（1–3 个，不重复，都在表里）')
        ids.setdefault(ident, k)
        names.setdefault(name, k)
        bad += [f'places.csv 第 {k} 行 {ident}：{w}' for w in why]
    need(not bad, '\n'.join(bad))


def read_dots():
    """Las lineas de mapbook_dots.csv, tal cual (con su salto)."""
    with open(DOTS, encoding='ascii', newline='') as fh:
        lines = re.findall('[^\n]*\n|[^\n]+$', fh.read())
    for k, s in enumerate(lines):
        need(re.fullmatch(r'[a-z_]+,\d+,\d+,\d+\n', s), f'mapbook_dots.csv 第 {k} 行（从 0 数）写法不对：{s!r}')
    return lines


def sums(rows, dots, n):
    """Las tres sumas de places.lock para las n primeras filas."""
    text = (''.join(r['编号'] + '\n' for r in rows[:n]), ''.join(dots[:n]),
            ''.join(','.join(r[c] for c in LOCKED) + '\n' for r in rows[:n]))
    return [f'{zlib.crc32(t.encode()):08x}' for t in text]


def read_lock():
    """[(n, [suma de numeros, de puntos, de contenido]), ...]"""
    need(os.path.exists(LOCK), '缺 tools/places.lock')
    with open(LOCK, encoding='ascii', newline='') as fh:
        text = fh.read()
    need(text.split('\n')[0] == FIRST_LOCK, f'places.lock 第一行必须是 {FIRST_LOCK}：用 git 还原')
    need(re.fullmatch(r'(\d+( [0-9a-f]{8}){3}\n)+', text), 'places.lock 写法不对：每行要「行数 编号校验 点校验 内容校验」')
    lock = [(int(n), s) for n, *s in map(str.split, text.splitlines())]
    need(all(a[0] < b[0] for a, b in zip(lock, lock[1:])), 'places.lock 的行数要一行比一行大')
    return lock


def check_lists(more=False, relock=False):
    """Todo lo de las listas. more: puede haber filas sin registrar; relock: el contenido puede haber cambiado."""
    lock = read_lock()
    last = lock[-1][0]
    cols, rows = read_csv(PLACES)
    need(cols == COLS, f'places.csv 的列要是 {",".join(COLS)}')
    need(len(rows) <= MAX, f'places.csv 有 {len(rows)} 行，最多 {MAX}')
    need(len(rows) >= last, f'places.csv 只有 {len(rows)} 行，已经锁住了 {last} 行')
    need(more or len(rows) == last, f'places.csv 有 {len(rows)} 行，只锁住了 {last} 行：先运行 --lock')
    check_rows(rows)
    dots = read_dots()
    need(len(dots) == last, f'mapbook_dots.csv 有 {len(dots)} 行，places.lock 最后一行是 {last}：用 git 还原再来')
    for k, (r, s) in enumerate(zip(rows, dots)):
        ident, zone = s.split(',')[:2]
        need((ident, int(zone)) == (r['编号'], zone_of(r)), f'第 {k} 行锁住的是 {ident}（大区 {zone}），'
             f'places.csv 现在是 {r["编号"]}（大区 {zone_of(r)}）：已有的行不能改编号、大区，也不能换位置')
    for i, (n, want) in enumerate(lock):
        for what, a, b in zip(('编号', '点', '内容'), want, sums(rows, dots, n)):
            if not (relock and i and what == '内容'):
                need(a == b, f'前 {n} 行的{what}和 places.lock 对不上（锁住的是 {a}，现在是 {b}）：已有的行不能改')
    with open(os.path.join(ROOT, 'places_data.h'), encoding='utf-8') as fh:
        need(pl.generate(rows[:pl.BOARD]) == fh.read(), f'places_data.h 和 places.csv 前 {pl.BOARD} 行生成的不一样')
    return rows, dots, lock, read_names(rows)


def read_names(rows):
    """{codigo de idioma: [nombre o '' de cada sitio]} de place_names.csv, si lo hay."""
    if not os.path.exists(NAMES):
        return {}
    cols, table = read_csv(NAMES)
    langs = [c for c in cols if c != '编号']
    need('编号' in cols and len(set(cols)) == len(cols) and set(langs) <= set(LANGS) - {'en', 'zh'},
         f'place_names.csv 第 1 行（表头）只能有「编号」和 {",".join(list(LANGS)[2:])}：现在是 {",".join(cols)}')
    at, seen = {r['编号']: n for n, r in enumerate(rows)}, set()
    out = {lang: [''] * len(rows) for lang in langs}
    for k, r in enumerate(table, 2):  # como los cuenta un editor: la 1 es la cabecera
        need(r['编号'] in at, f'place_names.csv 第 {k} 行：places.csv 里没有 {r["编号"]}')
        need(r['编号'] not in seen, f'place_names.csv 第 {k} 行：{r["编号"]} 重复了')
        seen.add(r['编号'])
        for lang in langs:
            out[lang][at[r['编号']]] = r[lang]
    return out


# ---------------------------------------------------------------- los puntos del libro de mapas
def fits(x, y, poly):
    return (mb.DOT_Y_MIN <= y <= mb.DOT_Y_MAX and math.hypot(x - mb.SCREEN_CX, y - mb.SCREEN_CY) <= mb.DOT_R_MAX and
            mb.point_in_poly(x, y, poly) and mb.dist_to_poly(x, y, poly) >= EDGE)


def new_dots(rows, dots):
    """Las lineas de los sitios sin registrar: cada uno, en orden, en un hueco entre los de su zona."""
    out, zones = [], {}
    for k in range(len(dots), len(rows)):
        zone = zone_of(rows[k])
        if zone not in zones:
            poly = mb.make_outline(zone)
            old = [tuple(map(int, s.split(',')[2:])) for s in dots if s.split(',')[1] == str(zone)]
            zones[zone] = cands = []  # [y, x, u, distancia al cuadrado al punto mas cercano]
            for y in range(mb.DOT_Y_MIN, mb.DOT_Y_MAX + 1, 2):
                for x in range(0, 2 * mb.SCREEN_CX, 2):
                    if fits(x, y, poly):
                        dx, dy = x - mb.MAP_CX, y - mb.MAP_CY
                        u = min(1.0, math.hypot(dx, dy) / mb.ray_radius(math.atan2(dy, dx), poly))
                        cands.append([y, x, u, min(((x - a) ** 2 + (y - b) ** 2 for a, b in old), default=1 << 30)])
        cands = zones[zone]
        want = (0.24, 0.56, 0.80)[mb.band_of(pl.GROUND[rows[k]['地面']])]
        sep, best = 38.0, None
        while best is None:
            best = min(((abs(u - want), y, x) for y, x, u, d in cands if d >= sep * sep), default=None)
            need(best or sep > mb.MIN_DIST, f'大区 {zone} 的地图本放不下 {rows[k]["编号"]} 了')
            sep = max(mb.MIN_DIST, sep * 0.84)
        _, y, x = best
        for c in cands:
            c[3] = min(c[3], (c[1] - x) ** 2 + (c[0] - y) ** 2)
        out.append(f'{rows[k]["编号"]},{zone},{x},{y}\n')
    return out


def check_dots(dots):
    """Todos, viejos y nuevos -> [(x, y), ...]"""
    zones, out = {}, []
    for s in dots:
        ident, zone, x, y = s.split(',')
        x, y = int(x), int(y)
        poly, near = zones.setdefault(zone, (mb.make_outline(int(zone)), []))
        need(fits(x, y, poly), f'{ident} 的点 ({x}, {y}) 不在大区 {zone} 的岛里面，或者离边太近')
        need(all(math.hypot(x - a, y - b) >= mb.MIN_DIST for a, b in near), f'{ident} 的点 ({x}, {y}) 离别的点太近')
        near.append((x, y))
        out.append((x, y))
    return out


# ---------------------------------------------------------------- los mapas
def drink_spot(m):
    """Donde bebe el compañero (sx, sy, wx, wy) en un mapa de look.build; None si no hay sitio."""
    import numpy as np
    water = m['kind'] & 15 == 2
    clear = (m['flag'] & 1 > 0) & (m['occ'] == 0) & ~water
    h, w = clear.shape
    window = np.lib.stride_tricks.sliding_window_view
    # stand[y, x]: caben los pies, 11x3 celdas con (x, y) en medio de la fila de abajo
    stand = np.zeros((h, w), bool)
    stand[2:, 5:w - 5] = window(clear, (3, 11)).all((2, 3))

    def path(x, y):
        """El tramo recto (dx, dy) hasta (x, y) desde el corro de paseo (yard.h); (0, 0) si ya esta dentro."""
        dx, dy = x - 112, y - 138
        r = math.hypot(dx / 56, dy / 24)
        k = 0 if r <= 1 else 1 - 0.98 / r
        return dx * k, dy * k

    def walks(x, y):
        dx, dy = path(x, y)
        n = math.floor(max(abs(dx), abs(dy))) + 1
        at = ((math.floor(x - dx * i / n + 0.5), math.floor(y - dy * i / n + 0.5)) for i in range(n + 1))
        return all(0 <= px < w and 0 <= py < h and stand[py, px] for px, py in at)

    def near_water(x, y):
        x0, y0 = max(0, x - 12), max(0, y - 6)
        return [(int(b) + x0, int(a) + y0) for a, b in np.argwhere(water[y0:y + 7, x0:x + 13])]

    want = m['info'].get('drink')
    if want is False:
        return None
    if want is not None:
        need(isinstance(want, list) and len(want) == 4 and all(type(v) is int and 0 <= v < w for v in want),
             f'drink 要写成 [sx, sy, wx, wy] 或 false：{want}')
        x, y = want[:2]
        need(stand[y, x], f'drink 的站点 ({x}, {y}) 站不下（11×3 格都要能走、没被挡、不是水）')
        need(tuple(want[2:]) in near_water(x, y), f'drink 的 ({want[2]}, {want[3]}) 不是水，或者离站点太远')
        need(walks(x, y), f'drink 的站点 ({x}, {y}) 从走动圈走不过去')
        return tuple(want)
    shore = stand & window(np.pad(water, ((6, 6), (12, 12))), (13, 25)).any((2, 3))
    spots = sorted((math.hypot(*path(x, y)), y, x) for y, x in np.argwhere(shore).tolist())  # el camino mas corto
    best = next(((x, y) for _, y, x in spots if walks(x, y)), None)
    if not best:
        return None
    x, y = best
    wy, wx = min((((a - x) ** 2 + (2 * (b - y)) ** 2, b, a) for a, b in near_water(x, y)))[1:]
    return x, y, wx, wy


def load_maps(rows, src):
    """-> {id: bytes de PlaceMap}, {id: donde bebe}"""
    try:
        import make_places_pack as mp
    except ModuleNotFoundError as e:
        raise Bad(f'打包地图要 numpy、Pillow 和 travel-plan/mapkit/look.py，现在缺 {e.name}')
    maps, drinks, bad, dry = {}, {}, [], []
    for r in rows:
        name = r['编号']
        folder = os.path.join(src, name)
        try:
            need(os.path.isdir(folder), '没有图')
            m = mp.build(folder)
            maps[name], drinks[name] = mp.encode(m), drink_spot(m)
            if not drinks[name] and m['info'].get('drink') is None and (m['kind'] & 15 == 2).any():
                dry.append(name)
        except Exception as e:  # lo que sea, diciendo que mapa es
            bad.append(f'{name}：{e if isinstance(e, (Bad, mp.look.Bad)) else repr(e)}')
    need(not bad, '\n'.join(['这些地图有问题，没有打包：'] + bad))
    if dry:
        print(f'提醒：{len(dry)} 张图有水但找不到喝水点：{" ".join(dry)}')
    return maps, drinks


def check_extra(rows, src, release):
    """Las carpetas de mapas que no estan en la lista: se dicen, y al publicar no puede haber desconocidas."""
    extra = {f for f in os.listdir(src) if os.path.isdir(os.path.join(src, f))} - {r['编号'] for r in rows}
    later = {r['编号'] for r in read_csv(FUTURE)[1][len(rows):]} if os.path.exists(FUTURE) else set()
    for f in sorted(extra):
        print(f'没打包 {f}：{"以后的图" if f in later else "可能是改名留下的"}')
    lost = sorted(extra - later)
    need(not (release and lost), f'地图文件夹里有哪里都查不到的图（查的是 {FUTURE}）：{" ".join(lost)}')


def zone_packs(rows, maps):
    """-> {zona: tripNN.bin}, {id: crc del mapa en su paquete}"""
    import make_places_pack as mp
    packs, crcs = {}, {}
    for zone in sorted({zone_of(r) for r in rows}):
        b = packs[zone] = mp.pack({r['编号']: maps[r['编号']] for r in rows if zone_of(r) == zone})
        need(len(b) <= PACK_MAX, f'大区 {zone} 的包有 {len(b)} 字节，超过 {PACK_MAX}')
        for i in range(struct.unpack_from('<H', b, 6)[0]):
            name, _off, zsize, _size, crc = struct.unpack_from('<20s4I', b, 16 + mp.ENTRY * i)
            name = name.rstrip(b'\0').decode()
            need(zsize <= Z_MAX, f'{name} 压缩后 {zsize} 字节，超过 {Z_MAX}')
            crcs[name] = crc
    return packs, crcs


# ---------------------------------------------------------------- nombres y letras
def load_bdfs():
    """[(px, idiomas, glifos), ...]: primero la de 16 px y luego la de 12."""
    out = []
    for (_name, bdf, langs), px in zip(zh.FONTS, (16, 12)):
        path = os.path.join(BDF, bdf)
        need(os.path.exists(path), f'缺点阵字库 {path}')
        out.append((px, [x.lower() for x in langs], zh.parse_bdf(path)))
    return out


def encode_name(lang, name, bdfs):
    """El nombre en bytes; Bad si la placa no lo puede pintar."""
    need(name.strip(), '名字是空的')
    enc, font = LANGS[lang]
    for c in name:
        n, ok = ord(c), True
        if n < 128:
            ok = 32 <= n <= 126
        elif font:
            ok = all(n in glyphs for _, langs, glyphs in bdfs if lang in langs)
        elif enc:
            ok = n in cyr.CODES
        else:
            b = c.encode('cp437', 'ignore')
            ok = len(b) == 1 and b[0] in CP437
        need(ok, f'没有「{c}」（U+{n:04X}）这个字')
    b = name.encode('utf-8' if enc else 'cp437')
    need(len(b) <= NAME_MAX, f'有 {len(b)} 字节，最多 {NAME_MAX}')
    return b


def width(lang, name, sets):
    """Lo que ocupa a tamaño 3 (7 x 3 px de alto), como setSize() y textW() en text.ino."""
    enc, font = LANGS[lang]
    if not font:
        return len(name) * 3 * (cyr.AVANCE if enc else 6)
    _, k, _, g = min((abs(px * k - 21), k, -px, g) for px, g in sets if all(ord(c) in g for c in name) for k in range(1, 5))
    return k * sum(g[ord(c)][4] for c in name)


def pad(b):
    return b + b'\0' * (-len(b) % 4)


def chunks(head, entries):
    """Cabecera, directorio y datos: entries = [(bytes, final de su entrada)]; sin bytes, la entrada a 0."""
    index, data, first = b'', b'', len(head) + 12 * len(entries)
    for b, tail in entries:
        data = pad(data)
        index += struct.pack('<2I', first + len(data), len(b)) + tail if b else bytes(12)
        data += b
    return head + index + data


def name_and_glyf(rows, extra):
    """Las secciones NAME y GLYF."""
    names = {'en': [r['编号'].replace('_', ' ').title() for r in rows], 'zh': [r['名字'] for r in rows], **extra}
    bdfs, bad, blocks = load_bdfs(), [], []
    encoded = {lang: [b''] * len(rows) for lang in names}
    for lang, table in names.items():
        for k, name in enumerate(table):
            if name or lang in ('en', 'zh'):
                try:
                    encoded[lang][k] = encode_name(lang, name, bdfs)
                except Bad as e:
                    bad.append(f'{rows[k]["编号"]} 的 {lang} 名字「{name}」：{e}')
    need(not bad, '\n'.join(bad))

    sets, fonts = [], []
    for px, langs, glyphs in bdfs:
        codes = {*range(32, 127), *(ord(c) for lang in langs for name in names.get(lang, ()) for c in name)}
        need(codes <= set(glyphs), f'{px} 像素的字库缺 ASCII')
        sel = {c: zh.trim(glyphs[c]) for c in sorted(codes)}
        font = zh.build_font(sel)
        for c in sel:  # cada glifo se lee tal cual se escribio
            need(zh.decode_font(font, c) == sel[c], f'{px} 像素的「{chr(c)}」写进去再读出来不一样')
        sets.append((px, sel))
        fonts.append((font, struct.pack('<B3x', px)))
    for lang, table in names.items():
        for k, name in enumerate(table):
            if name and width(lang, name, sets) > WIDTH_MAX:
                bad.append(f'{rows[k]["编号"]} 的 {lang} 名字「{name}」宽 {width(lang, name, sets)} 像素，最多 {WIDTH_MAX}')
    need(not bad, '\n'.join(bad))

    for lang, (enc, font) in LANGS.items():
        block = b''
        if any(encoded.get(lang, ())):
            offs, text = [], b''
            for b in encoded[lang]:
                offs.append(2 * len(rows) + len(text) if b else 0)
                text += b + b'\0' if b else b''
            need(2 * len(rows) + len(text) <= 65535, f'{lang} 的名字一共超过 65535 字节')
            block = struct.pack(f'<{len(rows)}H', *offs) + text
        blocks.append((block, struct.pack('<2B2x', enc, font)))
    return chunks(struct.pack('<B3x', len(LANGS)), blocks), chunks(struct.pack('<B3x', len(fonts)), fonts)


# ---------------------------------------------------------------- trips.bin
def trips_bin(rows, xy, extra, drinks, crcs, release):
    zones = sorted({zone_of(r) for r in rows})
    plac = struct.pack('<2H', 44, len(rows))
    for r, (x, y) in zip(rows, xy):
        zone, ident = zone_of(r), r['编号']
        types = [list(pl.TYPE).index(t) for t in r['住着的属性'].split('、')]
        plac += struct.pack('<20s2H14B2xI', ident.encode(), x, y, zone, pl.REGION[zone],
                            *(list(t).index(r[c]) for c, t in TABLES.items()), FOUNTAIN[r['有喷泉']],
                            *(types + [255] * 3)[:3], *(drinks.get(ident) or (0, 0, 0, 0)), crcs.get(ident, 0))
    zone_sec = struct.pack('<2H', 132, len(zones))
    for z in zones:
        zone_sec += struct.pack('<2BH64H', z, pl.REGION[z], sum(zone_of(r) == z for r in rows),
                                *(v for p in mb.make_outline(z) for v in p))
    name, glyf = name_and_glyf(rows, extra)
    index, data, first = b'', b'', 32 + 12 * 4
    for tag, b in ((b'PLAC', plac), (b'ZONE', zone_sec), (b'NAME', name), (b'GLYF', glyf)):
        index += struct.pack('<4s2I', tag, first + len(data), len(b))
        data += pad(b)
    size = first + len(data)
    need(size <= TRIPS_MAX, f'trips.bin 有 {size} 字节，超过 {TRIPS_MAX}')
    head = struct.pack('<4s2HI', b'TPTR', 1, 4, size)
    rest = struct.pack('<H2BI8x', len(rows), len(zones), len(LANGS), release) + index + data
    return head + struct.pack('<I', zlib.crc32(head + rest)) + rest


# ---------------------------------------------------------------- ordenes
def write_lock(lock):
    with open(LOCK + '.tmp', 'w', encoding='ascii', newline='') as fh:
        fh.write(''.join(f'{n} {" ".join(s)}\n' for n, s in lock))
    os.replace(LOCK + '.tmp', LOCK)  # o la de antes o la nueva, nunca a medias


def lock_rows():
    rows, dots, lock, _ = check_lists(more=True)
    if len(rows) == len(dots):
        return print(f'{len(rows)} 行都已经锁住了')
    more = new_dots(rows, dots)
    check_dots(dots + more)
    # primero los puntos: si se corta aqui, la proxima vez no cuadran con places.lock y se dice
    with open(DOTS, 'a', encoding='ascii', newline='') as fh:
        fh.write(''.join(more))
    write_lock(lock + [(len(rows), sums(rows, dots + more, len(rows)))])
    print(f'锁住了第 {len(dots)}–{len(rows) - 1} 行（从 0 数），一共 {len(rows)} 行')


def old_rows(dots, lock):
    """places.csv tal como se registro: la del indice de git o la de algun commit; None si no esta."""
    def git(*args):
        r = subprocess.run(['git', '-C', ROOT, *args], capture_output=True)
        return r.stdout.decode('utf-8-sig') if r.returncode == 0 else ''
    for rev in ['', *git('log', '--format=%H', '--', 'tools/places.csv').split()]:
        cols, rows = parse_csv(git('show', f'{rev}:./tools/places.csv').splitlines(True), 'places.csv')
        if cols == COLS and all(sums(rows, dots, n) == s for n, s in lock):
            return rows


def relock_content():
    rows, dots, lock, _ = check_lists(relock=True)
    new = [(n, s[:2] + sums(rows, dots, n)[2:]) for n, s in lock]
    if new == lock:
        return print('内容没有变，不用重锁')
    old = old_rows(dots, lock)
    need(old, 'git 里找不到锁住时的 places.csv，说不出改了哪里，没有重锁：先把锁住时的那份 git add 或提交，再改')
    for k, (a, b) in enumerate(zip(old, rows)):
        for c in LOCKED:
            if a[c] != b[c]:
                print(f'第 {k} 行 {b["编号"]} 的「{c}」：{a[c]} → {b[c]}')
    write_lock(new)
    print('places.lock 的内容校验已经重写')


def make(args):
    rows, dots, lock, extra = check_lists(more=args.draft)
    n = args.release
    if n:
        need(n in RELEASES, f'工具里没有第 {n} 次更新的行数（RELEASES）')
        need(len(rows) == RELEASES[n], f'第 {n} 次更新要 {RELEASES[n]} 行，places.csv 有 {len(rows)} 行')
        for k in sorted(RELEASES):
            need(k > n or RELEASES[k] in dict(lock), f'places.lock 里没有第 {k} 次更新的 {RELEASES[k]} 行')
    xy = check_dots(dots + new_dots(rows, dots))
    packs, drinks, crcs = {}, {}, {}
    if not args.no_maps:
        need(os.path.isdir(args.maps), f'没有地图文件夹 {args.maps}')
        check_extra(rows, args.maps, n)
        maps, drinks = load_maps(rows, args.maps)
        packs, crcs = zone_packs(rows, maps)
    files = {f'trip{z:02d}.bin': b for z, b in packs.items()}
    files['trips.bin'] = trips_bin(rows, xy, extra, drinks, crcs, n or 0)
    out = os.path.join(ROOT, 'build', 'trips_draft' if args.draft else 'trips')
    os.makedirs(out, exist_ok=True)
    for name, b in files.items():
        path = os.path.join(out, 'test_' + name if args.draft else name)
        with open(path, 'wb') as fh:
            fh.write(b)
        print(f'{path}: {len(b)} bytes')
    print(f'{len(rows)} 个地点，{len(packs)} 个大区包，{sum(map(bool, drinks.values()))} 个喝水点')


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter, allow_abbrev=False)
    g = p.add_mutually_exclusive_group()
    g.add_argument('--release', type=int, metavar='N')
    g.add_argument('--lock', action='store_true')
    g.add_argument('--relock-content', action='store_true')
    g.add_argument('--draft', action='store_true')
    p.add_argument('--no-maps', action='store_true')
    p.add_argument('--maps', default=os.path.join(PLAN, 'maps'), metavar='CARPETA')
    args = p.parse_args()
    if args.no_maps and not args.draft:
        p.error('--no-maps 只能和 --draft 一起用')
    try:
        lock_rows() if args.lock else relock_content() if args.relock_content else make(args)
    except (Bad, OSError, UnicodeError, csv.Error) as e:
        sys.exit(str(e))


if __name__ == '__main__':
    main()
