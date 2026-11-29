#!/usr/bin/env python3
"""Saca de PokeAPI los nombres oficiales de cada idioma y escribe tools/dex_names.py.

  python3 tools/gen_names.py

El ingles sale de dex_data.py. Chino, japones (katakana, ja-Hrkt) y coreano van
en UTF-8 tal cual porque se pintan con una fuente U8g2. Espanol, frances, aleman
e italiano van como el ingles (mayusculas ASCII sin acentos, ascii_up), y solo
si no coinciden con el ingles: los iguales caen al de DEX_TBL. El portugues no
tiene nombres en PokeAPI: usa los ingleses. Usa los CSV de PokeAPI (los mismos
que gen_dex_modern.py, en tools/downloads/pokeapi/).
"""
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from gen_dex_modern import tabla, ascii_up  # noqa: E402
from dex_data import DEX  # noqa: E402

DEX_MAX = 1025  # ultima especie (gen 9)

# idioma de PokeAPI -> clave en LOCAL_NAMES (en el orden de Lang)
IDIOMAS = {'zh-hans': 'zh', 'es': 'es', 'fr': 'fr', 'de': 'de', 'it': 'it', 'ja-hrkt': 'ja', 'ko': 'ko'}
LATINOS = ('es', 'fr', 'de', 'it')

# Erratas de PokeAPI que se corrigen al generar: caracteres tradicionales en
# zh-hans, que ademas no estan en GB2312 (la fuente china).
CORRECCIONES = {
    (312, 'zh'): '负电拍拍',  # Minun: 負
    (973, 'zh'): '缠红鹤',    # Flamigo: 纏
    (990, 'zh'): '铁辙迹',    # Iron Treads: 轍
}
# nombres que se quedan en ingles: chocan con la lista de palabras de tools/privacy_check.py
EN_INGLES = {(275, 'fr')}  # Shiftry


def main():
    langs = {r['id']: r['identifier'] for r in tabla('languages')}
    pantalla = {row[0]: row[2] for row in DEX}
    crudos = {}  # (num, clave) -> nombre de PokeAPI
    for r in tabla('pokemon_species_names'):
        num = int(r['pokemon_species_id'])
        lg = langs.get(r['local_language_id'])
        if num <= DEX_MAX and (lg in IDIOMAS or lg == 'en'):
            crudos[(num, IDIOMAS.get(lg, lg))] = r['name']
    out = {}
    for num in range(1, DEX_MAX + 1):
        fila = {}
        for lg in IDIOMAS.values():
            nm = crudos.get((num, lg))
            if nm is None or (num, lg) in EN_INGLES:
                continue
            if lg in LATINOS:
                nm = ascii_up(nm)
                if not nm.isascii():
                    sys.exit(f'{num} {lg}: {nm!r} no es ASCII')
                # igual que el ingles (o que el de PokeAPI, como NIDORANF): nada
                if nm in (pantalla[num], ascii_up(crudos[(num, 'en')])):
                    continue
            fila[lg] = CORRECCIONES.get((num, lg), nm)
        if fila:
            out[num] = fila

    path = os.path.join(os.path.dirname(__file__), 'dex_names.py')
    with open(path, 'w', encoding='utf-8') as f:
        f.write('# -*- coding: utf-8 -*-\n')
        f.write('"""GENERADO por tools/gen_names.py desde PokeAPI - no editar a mano.\n\n')
        f.write('Nombres oficiales por idioma. zh, ja y ko en UTF-8 tal cual (fuente U8g2);\n')
        f.write('es, fr, de e it en mayusculas ASCII, solo los que no son como el ingles.\n"""\n\n')
        f.write('LOCAL_NAMES = {\n')
        for num in sorted(out):
            f.write(f'    {num}: {out[num]!r},\n')
        f.write('}\n')
    cuenta = {lg: sum(lg in v for v in out.values()) for lg in IDIOMAS.values()}
    print(f'guardado {os.path.normpath(path)}: {len(out)} especies con nombre propio {cuenta}')


if __name__ == '__main__':
    main()
