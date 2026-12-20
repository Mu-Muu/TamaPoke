#!/usr/bin/env python3
"""La ficha de cada especie (caracter, gustos, costumbres) y sus textos -> persona_data.h.

    python3 tools/make_persona.py

Sale del tipo, los stats y la familia de dex.h: una misma familia comparte sitio, tiempo, sabor y forma de
hablar; al evolucionar cambian el caracter y las costumbres. Siempre da lo mismo (nada al azar) y entre dos
especies cualesquiera cambian al menos MIN_DIFF cosas. Los textos, en tools/persona_text.py.
"""
import collections
import os
import re
import zlib

import persona_text as T

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
MIN_DIFF = 4
FIELDS = ['temper', 'spot', 'habit', 'tone', 'candy', 'play', 'pace', 'touch', 'wx', 'wxNo', 'noTouch', 'hour', 'flavor']
LIVELY, CALM, SHY, BRAVE, FOODIE, LAZY, CURIOUS, PROUD, GENTLE, NAUGHTY, EARNEST, DREAMY = range(12)
POND, FLOWERS, TREE_L, TREE_R, HOUSE, MAIL, PINE, GRASS, MIDDLE, FRONT = range(10)
(PATROL, SOAK, SNIFF, NAP, CHASE, PRACTICE, DANCE, HIDE, GAZE, DIG, LAPS, SNEAK, GREET, BALL, LETTER, STILL) = range(16)
CLEAR, CLOUDY, FOG, RAIN, SNOW, STORM = range(6)
MORNING, NOON, DUSK, NIGHT = range(4)

# tipo -> (caracteres, sitios, costumbres, tiempos que le pegan, hora)
TYPES = {
    'agua': ((CALM, LIVELY, GENTLE, NAUGHTY), (POND, FRONT, GRASS), (SOAK, GREET, LAPS, DANCE), (RAIN, CLOUDY), MORNING),
    'normal': ((LIVELY, FOODIE, GENTLE, CURIOUS), (HOUSE, MIDDLE, FRONT, MAIL), (BALL, GREET, LETTER, CHASE), (CLEAR, CLOUDY), NOON),
    'planta': ((GENTLE, CALM, DREAMY, LAZY), (FLOWERS, GRASS, TREE_L), (SNIFF, NAP, GAZE, STILL), (CLEAR, RAIN), MORNING),
    'bicho': ((CURIOUS, SHY, EARNEST, NAUGHTY), (TREE_L, FLOWERS, GRASS), (SNIFF, CHASE, HIDE, PATROL), (CLEAR, CLOUDY), MORNING),
    'fuego': ((BRAVE, LIVELY, PROUD, NAUGHTY), (MIDDLE, HOUSE, FRONT), (PRACTICE, LAPS, DANCE, BALL), (CLEAR, CLOUDY), NOON),
    'psiquico': ((DREAMY, CALM, PROUD, CURIOUS), (MAIL, MIDDLE, PINE), (STILL, GAZE, LETTER, SNEAK), (FOG, CLOUDY), DUSK),
    'electrico': ((LIVELY, NAUGHTY, CURIOUS, BRAVE), (TREE_R, MAIL, MIDDLE), (LAPS, CHASE, DANCE, BALL), (STORM, CLEAR), NOON),
    'roca': ((LAZY, EARNEST, BRAVE, CALM), (PINE, MIDDLE, TREE_R), (DIG, STILL, NAP, PATROL), (CLEAR, CLOUDY), NOON),
    'siniestro': ((NAUGHTY, PROUD, SHY, BRAVE), (PINE, TREE_R, HOUSE), (SNEAK, HIDE, PATROL, PRACTICE), (FOG, CLOUDY), NIGHT),
    'veneno': ((NAUGHTY, SHY, LAZY, CURIOUS), (GRASS, TREE_L, PINE), (HIDE, SNEAK, SNIFF, NAP), (FOG, RAIN), DUSK),
    'tierra': ((EARNEST, FOODIE, BRAVE, LAZY), (PINE, GRASS, TREE_R), (DIG, LAPS, NAP, PATROL), (CLEAR, CLOUDY), NOON),
    'lucha': ((BRAVE, EARNEST, PROUD, LIVELY), (MIDDLE, FRONT, TREE_R), (PRACTICE, LAPS, PATROL, GREET), (CLEAR, STORM), MORNING),
    'dragon': ((PROUD, BRAVE, DREAMY, CALM), (TREE_R, PINE, POND), (PRACTICE, GAZE, PATROL, STILL), (STORM, RAIN), DUSK),
    'fantasma': ((NAUGHTY, SHY, DREAMY, CURIOUS), (HOUSE, PINE, MAIL), (HIDE, SNEAK, LETTER, GAZE), (FOG, STORM), NIGHT),
    'acero': ((EARNEST, CALM, PROUD, BRAVE), (MAIL, HOUSE, MIDDLE), (PATROL, STILL, PRACTICE, LETTER), (CLOUDY, STORM), NOON),
    'hielo': ((CALM, DREAMY, SHY, GENTLE), (POND, PINE, FRONT), (GAZE, DANCE, STILL, SOAK), (SNOW, SNOW), NIGHT),
    'hada': ((GENTLE, DREAMY, LIVELY, SHY), (FLOWERS, FRONT, TREE_L), (DANCE, SNIFF, GREET, CHASE), (CLEAR, FOG), DUSK),
    'volador': ((CURIOUS, LIVELY, PROUD, DREAMY), (TREE_R, TREE_L, MAIL), (CHASE, GAZE, LAPS, LETTER), (CLEAR, CLOUDY), MORNING),
}
# las que tienen frases propias, con el caracter y la costumbre que cuentan
FIXED = {37: (GENTLE, GREET), 54: (DREAMY, STILL), 79: (LAZY, SOAK), 143: (LAZY, NAP), 56: (BRAVE, PRACTICE), 163: (EARNEST, GAZE),
         60: (SHY, SOAK), 63: (LAZY, NAP), 92: (NAUGHTY, HIDE), 150: (PROUD, STILL), 209: (SHY, BALL), 349: (SHY, SOAK), 53: (PROUD, SNEAK),
         84: (NAUGHTY, LAPS), 128: (BRAVE, LAPS), 355: (NAUGHTY, SNEAK), 4: (BRAVE, PRACTICE), 52: (NAUGHTY, LETTER), 102: (LIVELY, GREET)}


def pick(dex, salt, n):  # "azar" fijo
    return zlib.crc32(b'%d/%s' % (dex, salt.encode())) % n


def read_dex():
    src = open(os.path.join(ROOT, 'dex.h'), encoding='utf-8').read()
    rows = re.findall(r'\{ "[^"]+", (\d+), \d+, (\w+), 0x\w+, (\d+), (\d+), (\d+), (\d+), (\d+) \},\s*// (\d+) (\w+)', src)
    return {int(r[7]): dict(evo=int(r[0]), rar=r[1], hp=int(r[2]), atk=int(r[3]), df=int(r[4]), spe=int(r[5]), biome=int(r[6]), type=r[8])
            for r in rows}


def root_of(dex, prev):
    while dex in prev:
        dex = prev[dex]
    return dex


def depth(dex, prev):
    n = 0
    while dex in prev:
        dex, n = prev[dex], n + 1
    return n


def build():
    dx = read_dex()
    prev = {}
    for d in sorted(dx):
        if dx[d]['evo']:
            prev.setdefault(dx[d]['evo'], d)
    speeds = sorted(e['spe'] for e in dx.values())
    use = collections.Counter()
    out = {}
    for d in sorted(dx, key=lambda d: (depth(d, prev), d)):  # primero las que no vienen de otra (hay crias con numero mas alto)
        e, r = dx[d], root_of(d, prev)
        tempers, spots, habits, likes, hour = TYPES[e['type']]
        _, spots, _, likes, _ = TYPES[dx[r]['type']] if dx[r]['biome'] == e['biome'] else TYPES[e['type']]
        p = {}
        # la familia: sitio, forma de hablar, tiempo, sabor, caramelos
        p['spot'] = spots[pick(r, 'spot', len(spots))] if pick(r, 'raro', 5) else pick(r, 'spot2', 10)
        p['tone'], p['flavor'], p['candy'] = pick(r, 'tone', 8), pick(r, 'flavor', 6), pick(r, 'candy', 2)
        p['wx'] = likes[pick(r, 'wx', 2)]
        # lo que ya siente el juego (Pet::weatherFeel): no llevarle la contraria
        if e['biome'] == 5: p['wx'] = SNOW
        elif e['biome'] == 1: p['wx'] = RAIN
        elif e['biome'] == 2 and p['wx'] != CLEAR and pick(r, 'sol', 2): p['wx'] = CLEAR
        elif e['biome'] == 3 and p['wx'] == RAIN: p['wx'] = CLEAR
        no = [w for w in range(6) if w != p['wx']]
        if e['biome'] == 1: no = [w for w in no if w != RAIN]
        if e['biome'] == 2: no = [w for w in no if w != CLEAR]
        if e['biome'] == 5: no = [w for w in no if w != SNOW]
        p['wxNo'] = RAIN if e['biome'] == 3 else no[pick(r, 'wxno', len(no))]
        # cada uno
        rank = sum(s < e['spe'] for s in speeds) * 5 // len(speeds)
        p['pace'] = rank
        p['hour'] = hour if pick(d, 'hour', 3) else pick(d, 'hour2', 4)
        p['touch'] = pick(d, 'touch', 4)
        p['noTouch'] = (p['touch'] + 1 + pick(d, 'notouch', 3)) % 4
        want = collections.Counter({t: 8 - 2 * i for i, t in enumerate(tempers)})
        if rank >= 4: want[LIVELY] += 2; want[NAUGHTY] += 2; want[CURIOUS] += 1
        if rank == 0: want[LAZY] += 3; want[FOODIE] += 2; want[CALM] += 1
        if e['df'] >= 100: want[EARNEST] += 2; want[CALM] += 2
        if e['atk'] >= 110: want[BRAVE] += 3; want[PROUD] += 1
        if e['hp'] >= 100: want[FOODIE] += 4; want[GENTLE] += 1
        if e['rar'] == 'R_LEGENDARIO': want[PROUD] += 4; want[DREAMY] += 3; want[SHY] -= 4
        if d == r and e['evo']: want[SHY] += 2; want[CURIOUS] += 2
        if d in prev: want[out[prev[d]]['temper']] -= 4  # al evolucionar, cambia
        best = None
        for t in range(12):
            for h in range(16):
                if e['biome'] == 3 and h == SOAK: continue
                if d in prev and h == out[prev[d]]['habit']: continue
                s = want[t] + (8 - 2 * habits.index(h) if h in habits else 0)
                s += 2 * ((t, h) in ((LAZY, NAP), (SHY, HIDE), (BRAVE, PRACTICE), (CURIOUS, CHASE), (LIVELY, LAPS), (PROUD, DANCE), (GENTLE, SNIFF),
                                     (NAUGHTY, SNEAK), (EARNEST, PATROL), (DREAMY, GAZE), (CALM, STILL), (FOODIE, DIG)))
                s -= use['t', t] / 14 + use['h', h] / 12 + 5 * use['th', t, h, e['type']] + pick(d, 'th%d/%d' % (t, h), 100) / 60
                if best is None or s > best[0]: best = (s, t, h)
        p['temper'], p['habit'] = FIXED.get(d, best[1:])
        use['t', p['temper']] += 1; use['h', p['habit']] += 1; use['th', p['temper'], p['habit'], e['type']] += 1
        # el juego favorito, y si se parece demasiado a otra, se le cambia algo pequeño
        for k in range(400):
            p['play'] = pick(d, 'play%d' % (k % 5), 5)
            if k >= 5: p['flavor'] = pick(r, 'flavor%d' % (k // 5), 6)
            if k >= 30: p['touch'] = pick(d, 'touch%d' % k, 4); p['noTouch'] = (p['touch'] + 1 + pick(d, 'nt%d' % k, 3)) % 4
            if k >= 90: p['tone'] = pick(d, 'tone%d' % k, 8)
            if k >= 200: p['hour'] = pick(d, 'h%d' % k, 4)
            if all(sum(p[f] != q[f] for f in FIELDS) >= MIN_DIFF for q in out.values()): break
        else:
            raise SystemExit('%d se parece demasiado a otra' % d)
        out[d] = p
    return dx, out


def width_ok(zh, s, name=0):  # renglon del bocadillo: 362 px (16 por caracter chino, 12 por letra; las letras con fuente china, 8)
    s = s.replace('%s', 'x' * name)
    return sum(16 if ord(c) > 126 else 8 for c in s) <= 362 if zh else len(s) * 12 <= 362


def c_str(s, zh):
    assert '"' not in s and '\\' not in s and (zh or s.isascii()), s
    return '"%s"' % s


def main():
    dx, out = build()
    n = max(out)
    L = ['// Generado por tools/make_persona.py: no editar a mano.\n#pragma once\n#include "persona.h"\n\n#define PERSONA_N %d\n' % n,
         'static const Persona PERSONAS[PERSONA_N + 1] = {  // { %s }\n' % ', '.join(FIELDS)]
    order = ['temper', 'spot', 'habit', 'tone', 'candy', 'play', 'pace', 'touch', 'wx', 'wxNo', 'noTouch', 'hour', 'flavor']
    for d in range(n + 1):
        p = out.get(d) or out[min(out)]
        L.append('  { %s },%s\n' % (', '.join(str(p[f]) for f in order), '' if d % 10 else '  // %d' % d))
    L.append('};\n')
    for kind, tabs, size in (('SAY', (T.SAY_EN, T.SAY_ZH), 12), ('LIKE', (T.LIKE_EN, T.LIKE_ZH), 16)):
        L.append('static const char *const PERSONA_%s[2][%s][%d] = {\n' % (kind, 'PS_COUNT' if kind == 'SAY' else 'PK_COUNT', size))
        assert list(tabs[0]) == list(tabs[1])
        for zh, tab in enumerate(tabs):
            L.append(' {\n')
            for key, lines in tab.items():
                assert len(lines) == len(tabs[1][key]) and (kind == 'LIKE' or len(lines) == 12), key
                for s in lines:
                    assert width_ok(zh, s, 6), (key, s)
                L.append('  { %s },  // %s\n' % (', '.join(c_str(s, zh) for s in lines), key))
            L.append(' },\n')
        L.append('};\n')
    L.append('struct PersonaOwn { int16_t dex; const char *say[2][2]; };  // [en, zh][frase]\nstatic const PersonaOwn PERSONA_OWN[] = {\n')
    for d, (z1, z2, e1, e2) in sorted(T.OWN.items()):
        assert d in out and all(width_ok(1, s) for s in (z1, z2)) and all(width_ok(0, s) for s in (e1, e2)), (d, z1, z2, e1, e2)
        L.append('  { %d, { { %s, %s }, { %s, %s } } },\n' % (d, c_str(e1, 0), c_str(e2, 0), c_str(z1, 1), c_str(z2, 1)))
    L.append('};\n')
    with open(os.path.join(ROOT, 'persona_data.h'), 'w', encoding='utf-8') as fh:
        fh.write(''.join(L))
    for f, m in (('temper', 12), ('habit', 16), ('spot', 10), ('play', 5), ('pace', 5), ('wx', 6), ('wxNo', 6), ('hour', 4)):
        c = collections.Counter(p[f] for p in out.values())
        print('%-7s' % f, [c[i] for i in range(m)])
    print('%d especies, %d con frases propias' % (len(out), len(T.OWN)))


if __name__ == '__main__':
    main()
