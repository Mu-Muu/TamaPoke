#!/usr/bin/env python3
"""Las traducciones de la pagina del instalador (web/l10n.json): un hueco por bloque data-l="en" de web/index.html,
en el mismo orden. Un hueco vacio (null) sale en ingles.

  python3 tools/l10n_web.py                       recoloca las traducciones buscando su texto en ingles (tras meter,
                                                  mover o quitar bloques). Las de un ingles que ya no esta se quitan
  python3 tools/l10n_web.py --missing             lo que falta en algun idioma, en JSON: [{"n": 9, "en": "<b>..."}]
  python3 tools/l10n_web.py --fill FICHERO fr     mete en ese idioma lo del fichero: la lista de --missing con la
                                                  traduccion en "t". Si las etiquetas, los enlaces o lo que va en
                                                  <code> no son los del ingles, no mete nada
"""
import argparse
import html
import json
import os
import re
import sys
from html.parser import HTMLParser

WEB = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'web')


class Blocks(HTMLParser):
    """El HTML de dentro de cada bloque data-l="en"."""

    def __init__(self, text):
        super().__init__(convert_charrefs=False)
        self.text, self.blocks, self.open = text, [], None  # open: [etiqueta, cuantas abiertas, donde empieza]
        self.starts = [0] + [m.end() for m in re.finditer('\n', text)]
        self.feed(text)

    def pos(self):
        line, col = self.getpos()
        return self.starts[line - 1] + col

    def handle_starttag(self, tag, attrs):
        if self.open:
            self.open[1] += tag == self.open[0]
        elif ('data-l', 'en') in attrs:
            self.open = [tag, 1, self.pos() + len(self.get_starttag_text())]

    def handle_endtag(self, tag):
        if self.open and tag == self.open[0]:
            self.open[1] -= 1
            if not self.open[1]:
                self.blocks.append(self.text[self.open[2]:self.pos()])
                self.open = None


class Shape(HTMLParser):
    """Lo que una traduccion no puede cambiar: etiquetas con sus atributos (los enlaces) y lo que va en <code>.
    El orden si puede cambiar."""

    def __init__(self, text):
        super().__init__()
        self.items, self.stack, self.ok = [], [], True
        self.feed(text)
        self.close()
        self.ok = self.ok and not self.stack
        self.items.sort()

    def handle_starttag(self, tag, attrs):
        self.items.append(repr((tag, attrs)))
        self.stack.append(tag)

    def handle_endtag(self, tag):
        self.ok = self.ok and bool(self.stack) and self.stack.pop() == tag

    def handle_data(self, data):
        if 'code' in self.stack:
            self.items.append('code: ' + data)


def plain(text):
    """Como plain() en web/index.html."""
    return re.sub(r'\s+', ' ', html.unescape(re.sub(r'<[^>]*>', '', text))).strip()


def why_not(en, t):
    """Por que t no vale como traduccion de en, o None."""
    if not isinstance(t, str) or not plain(t):
        return 'vacia'
    a, b = Shape(en), Shape(t)
    if not b.ok:
        return 'etiquetas mal cerradas'
    if a.items != b.items:
        return f'no coincide: {sorted(set(a.items) ^ set(b.items)) or "alguna etiqueta esta repetida o falta"}'
    return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    g = ap.add_mutually_exclusive_group()
    g.add_argument('--missing', action='store_true')
    g.add_argument('--fill', nargs=2, metavar=('FICHERO', 'IDIOMA'))
    ap.add_argument('--web', default=WEB, help=argparse.SUPPRESS)  # para los tests
    args = ap.parse_args()
    path = os.path.join(args.web, 'l10n.json')
    with open(os.path.join(args.web, 'index.html'), encoding='utf-8') as f:
        blocks = Blocks(f.read()).blocks
    with open(path, encoding='utf-8') as f:
        l10n = json.load(f)
    for tr in l10n.values():
        known = dict(b for b in tr['blocks'] if b)
        tr['blocks'] = [[plain(en), known[plain(en)]] if plain(en) in known else None for en in blocks]

    if args.missing:
        gaps = [{'n': n, 'en': en} for n, en in enumerate(blocks) if not all(tr['blocks'][n] for tr in l10n.values())]
        return print(json.dumps(gaps, ensure_ascii=False, indent=1))
    if args.fill:
        source, lang = args.fill
        if lang not in l10n:
            sys.exit(f'no hay idioma {lang}: {", ".join(l10n)}')
        with open(source, encoding='utf-8') as f:
            new = json.load(f)
        bad = []
        for b in new:
            n, en = b['n'], b['en']
            why = why_not(en, b.get('t')) if 0 <= n < len(blocks) and blocks[n] == en else 'el ingles no es el de la pagina'
            if why:
                bad.append(f'{n}: {why}')
            else:
                l10n[lang]['blocks'][n] = [plain(en), b['t']]
        if bad:
            sys.exit('no se ha metido nada:\n' + '\n'.join(bad))
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(l10n, f, ensure_ascii=False, indent=0)
    for lang, tr in l10n.items():
        print(f'{lang}: {sum(map(bool, tr["blocks"]))} de {len(blocks)}')


if __name__ == '__main__':
    main()
