#!/usr/bin/env python3
"""Mapa de viajes: genera mapbook_data.h a partir de places_data.h.

    python3 tools/make_mapbook.py

Para cada zona con sitios en places_data.h calcula un contorno de isla
determinista y la posicion de cada sitio dentro de ella: costa/mar hacia
el borde, montaña/volcan/nieve/cueva hacia el centro y el resto en medio,
dejando hueco para el titulo y el pie y al menos 14 px entre centros.
"""
import hashlib
import math
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PLACES_H = os.path.join(ROOT, 'places_data.h')
OUT_H = os.path.join(ROOT, 'mapbook_data.h')

SCREEN_CX = 233
SCREEN_CY = 233
SCREEN_R = 231
MAP_CX = 233
MAP_CY = 238
TITLE_Y_MAX = 92   # titulo + linea de sellos por encima
FOOTER_Y_MIN = 386  # pie por debajo
OUTLINE_R_MAX = 206
DOT_R_MAX = 198
DOT_Y_MIN = 96
DOT_Y_MAX = 380
MIN_DIST = 14
VERTS = 32

INNER_GROUNDS = {'GR_MOUNTAIN', 'GR_VOLCANO', 'GR_SNOW', 'GR_CAVE'}
OUTER_GROUNDS = {'GR_SHORE', 'GR_SEA'}


def band_of(ground):
    """0 = centro (montaña/volcan/nieve/cueva), 2 = borde (costa/mar), 1 = resto."""
    if ground in INNER_GROUNDS:
        return 0
    if ground in OUTER_GROUNDS:
        return 2
    return 1


def parse_places(path=PLACES_H):
    """Lee places_data.h y devuelve [(idx, id, zone, region, ground), ...]."""
    with open(path, encoding='utf-8') as fh:
        src = fh.read()
    m = re.search(r'#define\s+PLACES_N\s+(\d+)', src)
    assert m, 'no se encontro PLACES_N en places_data.h'
    expected = int(m.group(1))
    pat = re.compile(
        r'^\s*\{\s*"(\w+)",\s*"[^"]*",\s*"[^"]*",\s*(\d+),\s*(\d+),\s*PLK_\w+,\s*(GR_\w+),',
        re.M,
    )
    places = []
    for idx, match in enumerate(pat.finditer(src)):
        ident, zone, region, ground = match.groups()
        places.append((idx, ident, int(zone), int(region), ground))
    assert len(places) == expected, f'esperaba {expected} sitios, lei {len(places)}'
    return places


def _zone_floats(zone, count):
    """Numeros deterministas en [0, 1) a partir solo del numero de zona."""
    out = []
    block = 0
    while len(out) < count:
        h = hashlib.sha256(f'tamapoke-mapbook-zone-{zone}-{block}'.encode()).digest()
        for i in range(0, len(h), 4):
            if len(out) < count:
                v = int.from_bytes(h[i:i + 4], 'little')
                out.append(v / 4294967296.0)
        block += 1
    return out


def make_outline(zone):
    """Poligono cerrado de VERTS vertices, suave y determinista segun la zona."""
    rnd = _zone_floats(zone, 12)
    rx = 166.0 + (rnd[0] - 0.5) * 10.0
    ry = 128.0 + (rnd[1] - 0.5) * 8.0
    tilt = (rnd[2] - 0.5) * 0.36
    ct, st = math.cos(tilt), math.sin(tilt)
    amps = [0.065 + rnd[3] * 0.035, 0.045 + rnd[4] * 0.035, 0.030 + rnd[5] * 0.025, 0.015 + rnd[6] * 0.015]
    phases = [rnd[7 + k] * 2.0 * math.pi for k in range(4)]

    pts = []
    for i in range(VERTS):
        th = 2.0 * math.pi * i / VERTS
        mod = 1.0
        for k, (a, p) in enumerate(zip(amps, phases), start=2):
            mod += a * math.cos(k * th + p)
        lx = rx * mod * math.cos(th)
        ly = ry * mod * math.sin(th)
        dx = lx * ct - ly * st
        dy = lx * st + ly * ct
        x = MAP_CX + dx
        y = MAP_CY + dy
        # recorta suavemente sobre el rayo desde (MAP_CX, MAP_CY) para no salirse ni del circulo ni del titulo/pie
        scale = 1.0
        if y < TITLE_Y_MAX + 2:
            scale = min(scale, (MAP_CY - (TITLE_Y_MAX + 2)) / max(MAP_CY - y, 1e-6))
        if y > FOOTER_Y_MIN - 2:
            scale = min(scale, ((FOOTER_Y_MIN - 2) - MAP_CY) / max(y - MAP_CY, 1e-6))
        x = MAP_CX + dx * scale
        y = MAP_CY + dy * scale
        r_scr = math.hypot(x - SCREEN_CX, y - SCREEN_CY)
        if r_scr > OUTLINE_R_MAX:
            k_scr = OUTLINE_R_MAX / r_scr
            x = SCREEN_CX + (x - SCREEN_CX) * k_scr
            y = SCREEN_CY + (y - SCREEN_CY) * k_scr
        pts.append((int(round(x)), int(round(y))))
    return pts


def point_in_poly(x, y, poly):
    """True si (x, y) esta estrictamente dentro del poligono (ray casting)."""
    inside = False
    n = len(poly)
    for i in range(n):
        x1, y1 = poly[i]
        x2, y2 = poly[(i + 1) % n]
        if (y1 > y) != (y2 > y):
            x_int = x1 + (y - y1) * (x2 - x1) / (y2 - y1)
            if x < x_int:
                inside = not inside
    return inside


def _dist_seg(px, py, x1, y1, x2, y2):
    dx, dy = x2 - x1, y2 - y1
    l2 = dx * dx + dy * dy
    if l2 == 0:
        return math.hypot(px - x1, py - y1)
    t = max(0.0, min(1.0, ((px - x1) * dx + (py - y1) * dy) / l2))
    return math.hypot(px - (x1 + t * dx), py - (y1 + t * dy))


def dist_to_poly(x, y, poly):
    """Distancia minima de (x, y) a cualquier arista del poligono."""
    n = len(poly)
    return min(_dist_seg(x, y, poly[i][0], poly[i][1], poly[(i + 1) % n][0], poly[(i + 1) % n][1]) for i in range(n))


def ray_radius(theta, poly, cx=MAP_CX, cy=MAP_CY):
    """Distancia desde (cx, cy) hasta el borde de poly en la direccion theta."""
    rx, ry = math.cos(theta), math.sin(theta)
    n = len(poly)
    best = None
    for i in range(n):
        x1, y1 = poly[i][0] - cx, poly[i][1] - cy
        x2, y2 = poly[(i + 1) % n][0] - cx, poly[(i + 1) % n][1] - cy
        ex, ey = x2 - x1, y2 - y1
        det = rx * ey - ry * ex
        if abs(det) < 1e-9:
            continue
        t = (x1 * ey - y1 * ex) / det
        s = (x1 * ry - y1 * rx) / det
        if t > 0 and -1e-9 <= s <= 1.0 + 1e-9:
            if best is None or t < best:
                best = t
    return best if best is not None else 120.0


def layout_zone(zone, zone_places, poly=None):
    """Coloca los sitios de una zona dentro de su contorno.

    zone_places: [(place_idx, ground), ...]
    Devuelve [(place_idx, x, y), ...] en el mismo orden de place_idx.
    """
    if poly is None:
        poly = make_outline(zone)
    n_places = len(zone_places)
    if n_places == 0:
        return []

    xs = [p[0] for p in poly]
    ys = [p[1] for p in poly]
    step = 3 if n_places > 50 else 4
    edge_margin = 7.0 if n_places > 70 else 9.0

    # puntos candidatos en cuadricula interior con su radio normalizado u en [0, 1)
    cands = []
    for y in range(max(min(ys), DOT_Y_MIN), min(max(ys), DOT_Y_MAX) + 1, step):
        for x in range(min(xs), max(xs) + 1, step):
            if math.hypot(x - SCREEN_CX, y - SCREEN_CY) > DOT_R_MAX:
                continue
            if not point_in_poly(x, y, poly):
                continue
            if dist_to_poly(x, y, poly) < edge_margin:
                continue
            dx, dy = x - MAP_CX, y - MAP_CY
            th = math.atan2(dy, dx)
            r_max = ray_radius(th, poly)
            u = min(1.0, math.hypot(dx, dy) / max(r_max, 1.0))
            cands.append((x, y, u, th))

    # orden de colocacion: primero costa/mar (borde), luego centro (montaña/nieve...), luego el resto
    by_band = {0: [], 1: [], 2: []}
    for p_idx, ground in zone_places:
        by_band[band_of(ground)].append((p_idx, ground))

    order = []
    u_targets = {0: 0.24, 1: 0.56, 2: 0.80}
    golden = 2.399963229728653  # angulo aureo para repartir bien si hay muchos
    for b in (2, 0, 1):
        items = by_band[b]
        cnt = len(items)
        for k, (p_idx, _g) in enumerate(items):
            if cnt <= 20:
                th_pref = (zone * 0.73 + b * 1.15 + 2.0 * math.pi * k / max(cnt, 1)) % (2.0 * math.pi)
            else:
                th_pref = (zone * 0.73 + b * 1.15 + k * golden) % (2.0 * math.pi)
            if th_pref > math.pi:
                th_pref -= 2.0 * math.pi
            order.append((p_idx, b, u_targets[b], th_pref))

    placed = []  # [(x, y), ...]
    result = {}
    base_sep = max(14.5, min(38.0, 210.0 / math.sqrt(n_places)))
    ang_w = 0.16 if n_places <= 40 else 0.015
    spread_w = 0.0025 if n_places <= 32 else 0.0

    for p_idx, _b, u_tgt, th_pref in order:
        best = None
        best_score = None
        # si no cabe con la separacion holgada, baja poco a poco hasta MIN_DIST
        sep = base_sep
        while sep >= MIN_DIST:
            sep2 = sep * sep
            for x, y, u, th in cands:
                ok = True
                nearest2 = 1e9
                for px, py in placed:
                    d2 = (x - px) * (x - px) + (y - py) * (y - py)
                    if d2 < sep2:
                        ok = False
                        break
                    if d2 < nearest2:
                        nearest2 = d2
                if not ok:
                    continue
                du = u - u_tgt
                da = abs((th - th_pref + math.pi) % (2.0 * math.pi) - math.pi)
                score = 4.5 * du * du + ang_w * da * da
                if spread_w and placed:
                    score -= spread_w * min(math.sqrt(nearest2), 64.0)
                if best_score is None or score < best_score - 1e-12 or (
                        abs(score - best_score) <= 1e-12 and (y, x) < (best[1], best[0])):
                    best_score = score
                    best = (x, y)
            if best is not None:
                break
            if sep <= MIN_DIST + 1e-6:
                break
            sep = max(float(MIN_DIST), sep * 0.84)
        assert best is not None, f'zona {zone}: no cupo el sitio {p_idx} ({n_places} sitios)'
        placed.append(best)
        result[p_idx] = best

    return [(p_idx, result[p_idx][0], result[p_idx][1]) for p_idx, _g in zone_places]


def generate(places_path=PLACES_H):
    """Genera el texto completo de mapbook_data.h."""
    places = parse_places(places_path)
    zones = {}
    for idx, ident, zone, region, ground in places:
        zones.setdefault(zone, []).append((idx, ident, region, ground))

    zone_ids = sorted(zones)
    zone_rows = []
    dot_rows = []
    offset = 0
    for z in zone_ids:
        items = zones[z]
        region = items[0][2]
        assert all(it[2] == region for it in items), f'zona {z} con regiones mezcladas'
        poly = make_outline(z)
        dots = layout_zone(z, [(it[0], it[3]) for it in items], poly)
        zone_rows.append((z, region, offset, len(dots), poly))
        for p_idx, x, y in dots:
            dot_rows.append((p_idx, x, y))
        offset += len(dots)

    lines = [
        '// GENERADO - no editar (tools/make_mapbook.py)',
        '#pragma once',
        '#include <stdint.h>',
        '',
        f'#define MAPBOOK_ZONES {len(zone_rows)}',
        f'#define MAPBOOK_VERTS {VERTS}',
        f'#define MAPBOOK_PLACES {len(dot_rows)}',
        f'#define MAPBOOK_CX {MAP_CX}',
        f'#define MAPBOOK_CY {MAP_CY}',
        '',
        'struct MapPoint {',
        '  uint16_t x, y;',
        '};',
        '',
        'struct MapZone {',
        '  uint8_t zone;    // zona del mapa (1-10)',
        '  uint8_t region;  // region de la Pokedex que la abre (0-8)',
        '  uint16_t first;  // primer punto en MAPBOOK_DOTS',
        '  uint16_t count;  // cuantos sitios hay en esta zona',
        '  MapPoint poly[MAPBOOK_VERTS];',
        '};',
        '',
        'struct MapDot {',
        '  int16_t place;   // indice en PLACES[]',
        '  uint16_t x, y;   // centro del punto en pantalla (466x466)',
        '};',
        '',
        'static const MapZone MAPBOOK_ZONE[MAPBOOK_ZONES] = {',
    ]
    for z, region, first, count, poly in zone_rows:
        lines.append(f'  {{ {z}, {region}, {first}, {count}, {{')
        for i in range(0, len(poly), 8):
            chunk = ', '.join(f'{{ {x}, {y} }}' for x, y in poly[i:i + 8])
            lines.append(f'    {chunk},')
        lines.append('  } },')
    lines.append('};')
    lines.append('')
    lines.append('static const MapDot MAPBOOK_DOTS[MAPBOOK_PLACES] = {')
    for i in range(0, len(dot_rows), 4):
        chunk = ', '.join(f'{{ {p}, {x}, {y} }}' for p, x, y in dot_rows[i:i + 4])
        lines.append(f'  {chunk},')
    lines.append('};')
    lines.append('')
    return '\n'.join(lines)


def main():
    places_path = sys.argv[1] if len(sys.argv) > 1 else PLACES_H
    out_path = sys.argv[2] if len(sys.argv) > 2 else OUT_H
    text = generate(places_path)
    with open(out_path, 'w', encoding='utf-8') as fh:
        fh.write(text)
    print(f'{out_path}: {text.count("{ ")} entradas')


if __name__ == '__main__':
    main()
