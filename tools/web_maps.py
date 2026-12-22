#!/usr/bin/env python3
"""Los mapas de viaje del instalador web: la lista web/maps/maps.json y los dos zip de la Release.

  python3 tools/web_maps.py pack v2026.12.23      de build/trips/ y tools/sdcard/mons/ salen maps.json (con esa
                                                  etiqueta de Release), web/maps/*.bin (solo para probar la pagina
                                                  aqui), build/tamapoke-maps.zip y build/tamapoke-sd.zip
  python3 tools/web_maps.py check ZIP CARPETA     ZIP tiene que llevar justo lo que dice maps.json, y el programa de
                                                  web/firmware tiene que saber recibirlo: entonces lo deja en
                                                  CARPETA; si no, sale con error y no escribe nada
"""
import json
import os
import re
import sys
import zipfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read(*path):
    with open(os.path.join(*path), 'rb') as f:
        return f.read()


def load_list(root):
    """Los ficheros de maps.json. Error si no son los que puede llevar (lo mismo que mira web/sendmaps.js)."""
    files = json.loads(read(root, 'web', 'maps', 'maps.json'))['files']
    names = [f['name'] for f in files]
    if 'trips.bin' not in names or len(names) < 2 or len(set(names)) < len(names) or not all(
            re.fullmatch(r'(trip(0[1-9]|10)|trips)\.bin', f['name']) and type(f['size']) is int
            and 1 <= f['size'] <= 8 << 20 and re.fullmatch('[0-9a-f]{8}', f['crc']) for f in files):
        sys.exit('ERROR: maps.json tiene que llevar trips.bin y algun trip01.bin ... trip10.bin, sin repetir, cada uno '
                 'con su tamano (hasta 8 MB) y su crc (8 cifras hex en minuscula)')
    return files


def check(path, files, prefix='', others=()):
    """El contenido de cada fichero de la lista. Error si en el zip falta, sobra o no cuadra algo.
    others: los demas nombres que tiene que llevar."""
    out = {}
    with zipfile.ZipFile(path) as z:
        want, got = sorted([prefix + f['name'] for f in files] + list(others)), sorted(z.namelist())
        if want != got:
            sys.exit(f'ERROR: {path} lleva {len(got)} ficheros y tienen que ser {len(want)}; '
                     f'faltan o sobran: {sorted(set(want) ^ set(got))[:10]}')
        for f in files:
            data = z.read(prefix + f['name'])
            if (len(data), f'{zlib.crc32(data):08x}') != (f['size'], f['crc']):
                sys.exit(f"ERROR: {path}: {f['name']} no es el de maps.json")
            out[f['name']] = data
    print(f'OK -> {path}: {len(got)} ficheros')
    return out


def pack(tag, root=ROOT):
    if not re.fullmatch(r'v\d[\d.]*', tag):
        sys.exit(f'ERROR: la etiqueta {tag} no es v<version>')
    trips = os.path.join(root, 'build', 'trips')
    zones = read(trips, 'trips.bin')[18]  # cuantos tripNN.bin tocan lo dice su cabecera
    names = [f'trip{n:02d}.bin' for n in range(1, zones + 1)] + ['trips.bin']
    data = {n: read(trips, n) for n in names}
    files = [{'name': n, 'size': len(b), 'crc': f'{zlib.crc32(b):08x}'} for n, b in data.items()]

    maps = os.path.join(root, 'web', 'maps')
    os.makedirs(maps, exist_ok=True)
    for n, b in data.items():
        with open(os.path.join(maps, n), 'wb') as f:
            f.write(b)
    with open(os.path.join(maps, 'maps.json'), 'w', encoding='utf-8') as f:
        json.dump({'tag': tag, 'files': files}, f, indent=1)
        f.write('\n')

    # sueltos, sin carpeta mons: arrastrarla a la tarjeta y elegir "reemplazar" borraria todos los sprites
    mapszip, sdzip = (os.path.join(root, 'build', f'tamapoke-{n}.zip') for n in ('maps', 'sd'))
    mons = os.path.join(root, 'tools', 'sdcard', 'mons')
    sprites = sorted(n for n in os.listdir(mons) if n != '.DS_Store')
    with zipfile.ZipFile(mapszip, 'w', zipfile.ZIP_DEFLATED) as z:
        for n in names:
            z.write(os.path.join(trips, n), n)
    with zipfile.ZipFile(sdzip, 'w', zipfile.ZIP_DEFLATED) as z:
        for folder, some in ((mons, sprites), (trips, names)):
            for n in some:
                z.write(os.path.join(folder, n), 'mons/' + n)
    files = load_list(root)  # lo que ha quedado escrito
    check(mapszip, files)
    check(sdzip, files, 'mons/', ['mons/' + n for n in sprites])


def main():
    if len(sys.argv) == 3 and sys.argv[1] == 'pack':
        pack(sys.argv[2])
    elif len(sys.argv) == 4 and sys.argv[1] == 'check':
        if b'! needcrc' not in read(ROOT, 'web', 'firmware', 'tamapoke.bin'):  # lo dicen los que conocen los mapas nuevos
            sys.exit('ERROR: web/firmware/tamapoke.bin es un programa viejo, que no sabe recibir los mapas')
        for name, data in check(sys.argv[2], load_list(ROOT)).items():
            with open(os.path.join(sys.argv[3], name), 'wb') as f:
                f.write(data)
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
