#!/usr/bin/env python3
"""Tests de las herramientas del taller (tools/) y de los ficheros generados.

  python3 test/test_tools.py
"""
import csv
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import unittest
import zipfile
import zlib

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TOOLS = os.path.join(ROOT, 'tools')
sys.path.insert(0, TOOLS)


def nombres_gyms():
    """Los nombres de gyms.h por idioma: {'EN': {'leader', 'city', 'badge', 'league'}, 'ZH': ...},
    cada uno el literal tal cual (con comillas), o None si en ese idioma sale el ingles."""
    import test_i18n_formats as fmt
    with open(os.path.join(ROOT, 'gyms.h'), encoding='utf-8') as fh:
        gh = fh.read()
    cad = r'"(?:[^"\\]|\\.)*"'
    personas = re.findall(r'\{ (' + cad + r'), (?:TY_\w+|0xFF),', gh)  # los 72 lideres y los 45 de la liga
    ciudades = re.findall(r'\}, (' + cad + '), (' + cad + r') \},', gh)
    assert len(personas) == 72 + 45 and len(ciudades) == 72, 'gyms.h sin 72 gimnasios y 45 de liga'
    en = {'leader': personas[:72], 'city': [c for c, _ in ciudades], 'badge': [b for _, b in ciudades],
          'league': personas[72:]}
    out = {'EN': en}
    for lang in fmt.LANGS[1:]:
        m = re.search(r'\bGYM_NAMES_' + lang + r'\b[^{]*\{(.*?)\n\};', gh, re.S)
        if not m:  # sin tabla: todo en ingles
            out[lang] = {k: [None] * len(v) for k, v in en.items()}
            continue
        todos = [None if t == 'nullptr' else t for t in fmt.ENTRY_RE.findall(m.group(1)) if not t.startswith('//')]
        assert len(todos) == 3 * 72 + 45, f'GYM_NAMES_{lang} tiene {len(todos)} nombres'
        out[lang] = {'leader': todos[:72], 'city': todos[72:144], 'badge': todos[144:216], 'league': todos[216:]}
    return out


@unittest.skipUnless(shutil.which('ffmpeg'), 'sin ffmpeg')
class TestVoice(unittest.TestCase):
    """tools/voice.py deja las grabaciones en el unico formato que la placa toca (voice.h)."""

    def test_convierte_a_wav_16k_mono_16_bits(self):
        import struct
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'grab.m4a')  # como las del movil: 44,1 kHz estereo, con silencio delante
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=stereo:d=1',
                            '-f', 'lavfi', '-i', 'sine=frequency=440:duration=1:sample_rate=44100',
                            '-filter_complex', '[1]aformat=channel_layouts=stereo[s];[0][s]concat=n=2:v=0:a=1',
                            src], check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, '--desde', '13', src],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, r.stderr)
            with open(os.path.join(out, '13.wav'), 'rb') as fh:
                h = fh.read()
            self.assertEqual(h[:4], b'RIFF')
            fmt, ch, rate = struct.unpack('<HHI', h[20:28])
            bits = struct.unpack('<H', h[34:36])[0]
            self.assertEqual((fmt, ch, rate, bits), (1, 1, 16000, 16))
            self.assertEqual(h[36:40], b'data')  # cabecera minima: sin LIST
            segundos = (len(h) - 44) / 32000
            self.assertLess(segundos, 1.4)  # el segundo de silencio de delante se quita
            self.assertGreater(segundos, 0.7)

    def test_una_grabacion_en_silencio_es_un_error(self):
        with tempfile.TemporaryDirectory() as tmp:
            src = os.path.join(tmp, 'mudo.m4a')
            subprocess.run(['ffmpeg', '-v', 'error', '-f', 'lavfi', '-i', 'anullsrc=r=44100:cl=mono:d=2', src],
                           check=True)
            out = os.path.join(tmp, 'voces')
            r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), out, src],
                               capture_output=True, text=True)
            self.assertNotEqual(r.returncode, 0)
            self.assertFalse(os.path.exists(os.path.join(out, '00.wav')))  # ni rota ni vacia
            self.assertEqual([f for f in os.listdir(out) if f.endswith('.wav')], [])

    def test_no_pasa_de_14(self):
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'voice.py'), '/tmp/x', '--desde', '13', 'a', 'b'],
                           capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0)


@unittest.skipUnless(importlib.util.find_spec('serial'), 'sin pyserial')  # send_sd.py lo importa al empezar
class TestSendSd(unittest.TestCase):
    def test_dir_sin_ficheros_no_sube_los_sprites(self):
        # sin *.wav, "--dir voice/<amigo>" subia todos los sprites a esa carpeta: ahora para antes de abrir el puerto
        r = subprocess.run([sys.executable, os.path.join(TOOLS, 'send_sd.py'), '--port', '/dev/no-existe',
                            '--dir', 'voice/1a2b3c4d'], capture_output=True, text=True, timeout=30)
        self.assertNotEqual(r.returncode, 0)
        self.assertIn('voice/1a2b3c4d', r.stderr)
        self.assertNotIn('puerto', r.stdout)


class TestWebMaps(unittest.TestCase):
    """tools/web_maps.py: la lista de los mapas y los dos zip de la Release."""

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = tmp.name
        self.data = {f'trip0{n}.bin': b'paquete %d' % n for n in range(1, 7)}
        self.data['trips.bin'] = bytes(18) + b'\x06' + b'resto'  # en el byte 18, cuantos paquetes
        for name, b in self.data.items():
            self.escribe(b, 'build', 'trips', name)
        for name in ('p001.bin', 'thumbs.bin', '.DS_Store'):
            self.escribe(b'x', 'tools', 'sdcard', 'mons', name)
        self.escribe(self.fuente(), 'tools', 'web_maps.py')
        self.escribe(b'\xe9\x00! needcrc\x00', 'web', 'firmware', 'tamapoke.bin')

    def fuente(self):
        with open(os.path.join(TOOLS, 'web_maps.py'), 'rb') as f:
            return f.read()

    def escribe(self, b, *path):
        path = os.path.join(self.dir, *path)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(b)

    def correr(self, *args):
        return subprocess.run([sys.executable, os.path.join(self.dir, 'tools', 'web_maps.py'), *args],
                              capture_output=True, text=True, cwd=self.dir)

    def test_pack(self):
        r = self.correr('pack', 'v2026.12.23')
        self.assertEqual(r.returncode, 0, r.stderr)
        with open(os.path.join(self.dir, 'web', 'maps', 'maps.json'), encoding='utf-8') as f:
            lista = json.load(f)
        self.assertEqual(lista, {'tag': 'v2026.12.23', 'files': [
            {'name': n, 'size': len(b), 'crc': f'{zlib.crc32(b):08x}'} for n, b in self.data.items()]})
        for n, b in self.data.items():
            with open(os.path.join(self.dir, 'web', 'maps', n), 'rb') as f:
                self.assertEqual(f.read(), b)
        with zipfile.ZipFile(os.path.join(self.dir, 'build', 'tamapoke-maps.zip')) as z:
            self.assertEqual({n: z.read(n) for n in z.namelist()}, self.data)  # sin carpeta mons
        with zipfile.ZipFile(os.path.join(self.dir, 'build', 'tamapoke-sd.zip')) as z:
            self.assertEqual({n: z.read(n) for n in z.namelist()}, {'mons/p001.bin': b'x', 'mons/thumbs.bin': b'x',
                             **{'mons/' + n: b for n, b in self.data.items()}})

    def test_pack_no_vale_si_falta_un_paquete_o_la_etiqueta_es_de_las_viejas(self):
        self.assertNotEqual(self.correr('pack', 'fork-2026-12-21').returncode, 0)
        os.remove(os.path.join(self.dir, 'build', 'trips', 'trip04.bin'))
        self.assertNotEqual(self.correr('pack', 'v2026.12.23').returncode, 0)
        self.assertFalse(os.path.exists(os.path.join(self.dir, 'build', 'tamapoke-maps.zip')))

    def test_check_no_deja_pasar_nada_que_no_sea_lo_de_la_lista(self):
        self.assertEqual(self.correr('pack', 'v2026.12.23').returncode, 0)
        d = self.data
        casos = {'bien': d, 'falta': {n: b for n, b in d.items() if n != 'trip02.bin'}, 'sobra': {**d, 'otro.bin': b''},
                 'en una carpeta': {'mons/' + n: b for n, b in d.items()}, 'nombre': {n.upper(): b for n, b in d.items()},
                 'crc': {**d, 'trip02.bin': b'paquete X'}, 'tamano': {**d, 'trip02.bin': b'paquete'}}
        for caso, files in casos.items():
            with self.subTest(caso=caso):
                out = os.path.join(self.dir, 'out ' + caso)
                os.makedirs(out)
                path = os.path.join(self.dir, 'x.zip')
                with zipfile.ZipFile(path, 'w') as z:
                    for n, b in files.items():
                        z.writestr(n, b)
                r = self.correr('check', path, out)
                self.assertEqual(r.returncode == 0, caso == 'bien', r.stderr)
                self.assertEqual(sorted(os.listdir(out)), sorted(d) if caso == 'bien' else [])

    def test_la_lista_solo_puede_llevar_los_mapas(self):
        import web_maps
        def uno(name='trip01.bin', size=9, crc='0123abcd'):
            return {'name': name, 'size': size, 'crc': crc}
        def cargar(lista):
            self.escribe(json.dumps({'tag': 'v1', 'files': lista}).encode(), 'web', 'maps', 'maps.json')
            return web_maps.load_list(self.dir)
        trips = uno('trips.bin')
        for lista in ([uno(), trips], [uno('trip10.bin', size=8 << 20), trips]):
            self.assertEqual(cargar(lista), lista)
        malas = [[], [trips], [uno()], [uno(), uno(), trips], [uno(), trips, trips]]
        malas += [[uno(n), trips] for n in ('p001.bin', 'trip00.bin', 'trip11.bin', 'trip1.bin', 'TRIP01.bin', 'trip01.bin\n')]
        malas += [[uno(size=n), trips] for n in (0, -1, 1.5, '9', (8 << 20) + 1)]
        malas += [[uno(crc=c), trips] for c in ('', '1234567', 'ABCDEF01', '012345678')]
        for lista in malas:
            with self.subTest(lista=lista), self.assertRaisesRegex(SystemExit, 'maps.json tiene que llevar'):
                cargar(lista)
        web_maps.load_list(ROOT)  # la de verdad

    def test_check_no_vale_con_un_programa_viejo(self):
        self.assertEqual(self.correr('pack', 'v2026.12.23').returncode, 0)
        self.escribe(b'\xe9\x00SDCRC', 'web', 'firmware', 'tamapoke.bin')
        out = tempfile.mkdtemp(dir=self.dir)
        r = self.correr('check', os.path.join(self.dir, 'build', 'tamapoke-maps.zip'), out)
        self.assertIn('programa viejo', r.stderr)
        self.assertEqual((r.returncode, os.listdir(out)), (1, []))

    def test_en_el_repo_van_la_lista_y_no_los_mapas(self):
        r = subprocess.run(['git', 'ls-files', '--cached', '--others', '--exclude-standard', 'web/maps'],
                           capture_output=True, text=True, cwd=ROOT)
        self.assertEqual(r.stdout.split(), ['web/maps/maps.json'], r.stderr)


class TestL10nWeb(unittest.TestCase):
    """tools/l10n_web.py: las traducciones de la pagina del instalador, cada una en su bloque."""

    ENLACE = 'See <a href="https://x.y/z">the <b>list</b></a> in <code>mons</code>'

    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = tmp.name
        self.pagina('One &amp; <b>two</b>', 'Three')
        self.escribe('l10n.json', {'es': {'title': 'T', 'blocks': [['One & two', 'Uno y <b>dos</b>'], ['Three', 'Tres']]},
                                   'fr': {'title': 'F', 'blocks': [['One & two', 'Un et <b>deux</b>'], ['Three', 'Trois']]}})

    def escribe(self, name, data):
        with open(os.path.join(self.dir, name), 'w', encoding='utf-8') as f:
            f.write(data if isinstance(data, str) else json.dumps(data))

    def pagina(self, *bloques):
        self.escribe('index.html', '<body>\n' + '\n'.join(
            f'<div data-l="en">{b}</div><div data-l="zh">中</div>' for b in bloques) + '<p>\n</body>')

    def correr(self, *args):
        return subprocess.run([sys.executable, os.path.join(TOOLS, 'l10n_web.py'), '--web', self.dir, *args],
                              capture_output=True, text=True, encoding='utf-8')

    def bloques(self, lang='es'):
        with open(os.path.join(self.dir, 'l10n.json'), encoding='utf-8') as f:
            return [b and b[1] for b in json.load(f)[lang]['blocks']]

    def test_recoloca_por_el_texto_en_ingles(self):
        self.pagina('Three', 'New <div>in</div>', 'One &amp;\n  <b>two</b>', 'Three!')
        r = self.correr()
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual(self.bloques(), ['Tres', None, 'Uno y <b>dos</b>', None])
        self.assertEqual(self.bloques('fr'), ['Trois', None, 'Un et <b>deux</b>', None])
        self.assertEqual(json.loads(self.correr('--missing').stdout),
                         [{'n': 1, 'en': 'New <div>in</div>'}, {'n': 3, 'en': 'Three!'}])

    def test_fill(self):
        self.pagina('Three', self.ENLACE)
        self.correr()
        bueno = '<code>mons</code>: mira <a href="https://x.y/z">la <b>lista</b></a>'  # el orden puede cambiar
        malos = [bueno.replace('x.y', 'x.w'), bueno.replace('>mons', '>monos'), bueno.replace('<b>lista</b>', 'lista'),
                 bueno.replace('</b></a>', '</a></b>'), bueno + '<b>', bueno + '<br>', '', None]
        for t in malos:
            with self.subTest(t=t):
                self.escribe('f.json', [{'n': 0, 'en': 'Three', 't': 'TRES'}, {'n': 1, 'en': self.ENLACE, 't': t}])
                self.assertNotEqual(self.correr('--fill', os.path.join(self.dir, 'f.json'), 'es').returncode, 0)
                self.assertEqual(self.bloques(), ['Tres', None])  # ni siquiera el que estaba bien
        self.escribe('f.json', [{'n': 0, 'en': self.ENLACE, 't': bueno}])  # el numero de otro bloque
        self.assertNotEqual(self.correr('--fill', os.path.join(self.dir, 'f.json'), 'es').returncode, 0)
        self.escribe('f.json', [{'n': 1, 'en': self.ENLACE, 't': bueno}])
        r = self.correr('--fill', os.path.join(self.dir, 'f.json'), 'es')
        self.assertEqual(r.returncode, 0, r.stderr)
        self.assertEqual((self.bloques(), self.bloques('fr')), (['Tres', bueno], ['Trois', None]))

    def test_las_de_la_pagina_estan_en_su_sitio(self):
        for name in ('index.html', 'l10n.json'):
            shutil.copy(os.path.join(ROOT, 'web', name), self.dir)
        with open(os.path.join(self.dir, 'l10n.json'), encoding='utf-8') as f:
            antes = f.read()
        self.assertEqual(self.correr().returncode, 0)
        with open(os.path.join(self.dir, 'l10n.json'), encoding='utf-8') as f:
            self.assertEqual(f.read(), antes, 'corre python3 tools/l10n_web.py')


class TestPrivacyCheck(unittest.TestCase):
    """Es la red de seguridad antes de publicar: un argumento mal puesto no puede acabar en un "limpio"
    sobre otra cosa (antes, --tree sin REV escaneaba en silencio los archivos locales)."""

    def correr(self, *args):
        return subprocess.run([sys.executable, os.path.join(TOOLS, 'privacy_check.py'), *args],
                              capture_output=True, text=True, cwd=ROOT, stdin=subprocess.DEVNULL, timeout=60)

    def test_tree_y_commits_sin_rev_fallan(self):
        for opt in ('--tree', '--commits'):
            with self.subTest(opt=opt):
                r = self.correr(opt)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('limpio', r.stdout)

    def test_argumentos_de_mas_o_desconocidos_fallan(self):
        for args in (('--tree', 'HEAD', 'otro'), ('--commits', 'HEAD', 'otro'), ('--arbol', 'HEAD'),
                     ('HEAD',), ('--hook', 'a', 'b', 'c')):
            with self.subTest(args=args):
                r = self.correr(*args)
                self.assertNotEqual(r.returncode, 0, r.stdout)
                self.assertNotIn('limpio', r.stdout)


class TestToolsCompile(unittest.TestCase):
    def test_todos_los_scripts_compilan(self):
        scripts = sorted(f for f in os.listdir(TOOLS) if f.endswith('.py'))
        self.assertTrue(scripts, 'no se encontro ningun script en tools/')
        for name in scripts:
            with self.subTest(script=name):
                with open(os.path.join(TOOLS, name), encoding='utf-8') as fh:
                    src = fh.read()
                try:
                    compile(src, name, 'exec')
                except SyntaxError as e:
                    self.fail(f'{name} no compila: {e}')

    def test_los_scripts_ejecutables_declaran_shebang(self):
        for name in sorted(f for f in os.listdir(TOOLS) if f.endswith('.py')):
            path = os.path.join(TOOLS, name)
            if not os.access(path, os.X_OK):
                continue
            with open(path) as fh:
                self.assertTrue(fh.readline().startswith('#!'),
                                f'{name} es ejecutable pero no tiene shebang')


class TestDexData(unittest.TestCase):
    """Invariantes de la fuente de datos de la Pokedex."""

    @classmethod
    def setUpClass(cls):
        from dex_data import DEX, TYPE_ACCENTS, CLASSIC, RARE, LEGENDARY, SLUGS
        from dex_stats import BASE_STATS
        from dex_names import LOCAL_NAMES
        cls.DEX, cls.ACCENTS, cls.CLASSIC = DEX, TYPE_ACCENTS, CLASSIC
        cls.RARE, cls.LEGENDARY, cls.SLUGS = RARE, LEGENDARY, SLUGS
        cls.STATS, cls.NAMES = BASE_STATS, LOCAL_NAMES
        cls.byNum = {row[0]: row for row in DEX}

    def test_estan_las_1025_especies_sin_huecos_ni_repetidos(self):
        nums = [row[0] for row in self.DEX]
        self.assertEqual(len(nums), 1025)
        self.assertEqual(sorted(nums), list(range(1, 1026)))

    def test_los_slugs_son_unicos_y_en_minusculas(self):
        slugs = [row[1] for row in self.DEX]
        self.assertEqual(len(set(slugs)), len(slugs), 'hay slugs repetidos')
        for s in slugs:
            self.assertEqual(s, s.lower(), f'slug con mayusculas: {s}')
            self.assertTrue(s.isascii(), f'slug no ASCII: {s}')

    def test_los_nombres_de_pantalla_son_ascii_en_mayusculas(self):
        # la fuente GFX del firmware no tiene acentos ni minusculas
        for num, slug, display, *_ in self.DEX:
            self.assertTrue(display.isascii(), f'{num} {display} no es ASCII')
            self.assertEqual(display, display.upper(), f'{num} {display} lleva minusculas')
            self.assertLessEqual(len(display), 12, f'{num} {display} no cabe en pantalla')

    def test_las_evoluciones_apuntan_a_especies_reales(self):
        for num, slug, display, tipo, evo, lvl in self.DEX:
            if evo:
                self.assertIn(evo, self.byNum, f'{display} evoluciona a {evo}, que no existe')
                self.assertNotEqual(evo, num, f'{display} evoluciona a si mismo')
                self.assertGreater(lvl, 0, f'{display} evoluciona sin nivel')
            else:
                self.assertEqual(lvl, 0, f'{display} es forma final pero tiene nivel {lvl}')

    def test_ninguna_cadena_evolutiva_hace_bucle(self):
        for num in self.byNum:
            seen, cur = set(), num
            while cur and self.byNum[cur][4]:
                self.assertNotIn(cur, seen, f'bucle evolutivo desde {num}')
                seen.add(cur)
                cur = self.byNum[cur][4]
                self.assertLessEqual(len(seen), 5, f'cadena demasiado larga desde {num}')

    def test_todos_los_tipos_tienen_color(self):
        for num, slug, display, tipo, *_ in self.DEX:
            self.assertIn(tipo, self.ACCENTS, f'{display}: tipo "{tipo}" sin color')

    def test_los_colores_son_hex_de_6_digitos(self):
        for tipo, col in self.ACCENTS.items():
            self.assertRegex(col, r'^#[0-9a-fA-F]{6}$', f'color raro en {tipo}: {col}')

    def test_las_rarezas_apuntan_a_formas_base(self):
        evolucionadas = {row[4] for row in self.DEX if row[4]}
        for num in sorted(self.RARE | self.LEGENDARY):
            self.assertIn(num, self.byNum, f'rareza para una especie inexistente: {num}')
            self.assertNotIn(num, evolucionadas,
                             f'{self.byNum[num][2]} solo sale por evolucion: la rareza no le sirve')
        self.assertFalse(self.RARE & self.LEGENDARY, 'una especie no puede ser rara y legendaria')

    def test_los_iniciales_clasicos_existen(self):
        from dex_data import BRANCHES
        evolucionadas = {row[4] for row in self.DEX if row[4]} | {t for v in BRANCHES.values() for t in v}
        for num in self.CLASSIC:
            self.assertIn(num, self.byNum, f'inicial inexistente: {num}')
            self.assertNotIn(num, evolucionadas, f'{self.byNum[num][2]} no puede ser inicial')

    def test_hay_stats_base_de_todas(self):
        for num in self.byNum:
            self.assertIn(num, self.STATS, f'faltan stats de {self.byNum[num][2]}')
            hp, atk, dfn, spe = self.STATS[num]
            for v in (hp, atk, dfn, spe):
                self.assertTrue(0 < v <= 255, f'stat fuera de rango en {self.byNum[num][2]}: {v}')

    def test_los_nombres_traducidos_cuadran_con_su_fuente(self):
        # zh, ja y ko van en UTF-8 con una fuente U8g2, asi que el limite util son
        # CARACTERES, no bytes (cada hanzi, kana o hangul ocupa 3). es, fr, de e it
        # van con la fuente GFX como los ingleses: ASCII en mayusculas, y solo si
        # no son como el ingles (los iguales caen al de DEX_TBL).
        for num, langs in self.NAMES.items():
            self.assertIn(num, self.byNum, f'nombre traducido de una especie inexistente: {num}')
            for lang, name in langs.items():
                self.assertIn(lang, ('zh', 'es', 'fr', 'de', 'it', 'ja', 'ko'), f'idioma inesperado: {lang}')
                self.assertTrue(name, f'{num} {lang} vacio')
                if lang in ('zh', 'ja', 'ko'):
                    self.assertLessEqual(len(name), 8, f'{num} {lang} no cabe en pantalla: {name}')
                    self.assertFalse(name.isascii(), f'{num} {lang} sin caracteres propios: {name}')
                    continue
                self.assertTrue(name.isascii(), f'{num} {lang} no es ASCII: {name}')
                self.assertEqual(name, name.upper(), f'{num} {lang} lleva minusculas: {name}')
                self.assertLessEqual(len(name), 12, f'{num} {lang} no cabe en pantalla: {name}')
                self.assertNotEqual(name, self.byNum[num][2], f'{num} {lang} es como el ingles: sobra')
        # los japoneses y coreanos estan todos; frances y aleman casi
        for lang, minimo in (('zh', 1025), ('ja', 1025), ('ko', 1025), ('fr', 800), ('de', 800)):
            self.assertGreaterEqual(sum(lang in v for v in self.NAMES.values()), minimo, lang)


class TestGeneratedFiles(unittest.TestCase):
    """dex.h esta generado: si no coincide con su generador, alguien lo edito a mano."""

    def test_gen_dex_reproduce_dex_h(self):
        tmp = tempfile.mkdtemp(prefix='tamapoke-gen-')
        try:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_dex.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_dex.py fallo:\n{r.stderr}')
            generated = os.path.join(tmp, 'dex.h')
            self.assertTrue(os.path.exists(generated), 'gen_dex.py no escribio dex.h')
            with open(generated) as a, open(os.path.join(ROOT, 'dex.h')) as b:
                self.assertEqual(a.read(), b.read(),
                                 'dex.h no coincide con lo que genera tools/gen_dex.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')
        finally:
            shutil.rmtree(tmp, ignore_errors=True)

    @unittest.skipUnless(importlib.util.find_spec('PIL'), 'sin Pillow')
    def test_make_yard_reproduce_yard_art_h(self):
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            shutil.copytree(os.path.join(TOOLS, 'assets', 'yard'), os.path.join(tmp, 'tools', 'assets', 'yard'))
            shutil.copy(os.path.join(TOOLS, 'make_yard.py'), os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'make_yard.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'make_yard.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, 'yard_art.h')) as a, open(os.path.join(ROOT, 'yard_art.h')) as b:
                self.assertEqual(a.read(), b.read(), 'yard_art.h no coincide con tools/make_yard.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')

    def test_make_places_reproduce_places_data_h(self):
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.mkdir(os.path.join(tmp, 'tools'))
            for f in ('make_places.py', 'places.csv'):
                shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
            shutil.copy(os.path.join(ROOT, 'travel.h'), tmp)  # de ahi sale cuantos caben
            shutil.copy(os.path.join(ROOT, 'places_data.h'), tmp)  # comprueba ademas que nadie cambia de numero
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'make_places.py')], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'make_places.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, 'places_data.h')) as a, open(os.path.join(ROOT, 'places_data.h')) as b:
                self.assertEqual(a.read(), b.read(), 'places_data.h no coincide con tools/places.csv '
                                 '(vuelve a generarlo en vez de editarlo a mano)')

    def test_make_places_usa_el_limite_de_travel_h(self):
        import make_places
        with open(os.path.join(ROOT, 'travel.h'), encoding='utf-8') as fh:
            h = fh.read()
        n = int(re.search(r'#define TRAVEL_MAX (\d+)', h).group(1))
        self.assertEqual(make_places.MAX, n, 'tools/make_places.py y travel.h no dicen lo mismo')
        with open(os.path.join(TOOLS, 'places.csv'), encoding='utf-8-sig', newline='') as fh:
            sitios = min(len(list(csv.DictReader(fh))), make_places.BOARD)  # solo van los de la placa
        for caben in (sitios, sitios - 1):  # justo, y uno de menos
            with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
                os.mkdir(os.path.join(tmp, 'tools'))
                for f in ('make_places.py', 'places.csv'):
                    shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
                with open(os.path.join(tmp, 'travel.h'), 'w', encoding='utf-8') as fh:
                    fh.write(h.replace(f'#define TRAVEL_MAX {n}', f'#define TRAVEL_MAX {caben}'))
                r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'make_places.py')], capture_output=True, text=True)
                self.assertEqual(r.returncode == 0, caben == sitios, r.stderr)

    def test_make_mapbook_reproduce_mapbook_data_h(self):
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.mkdir(os.path.join(tmp, 'tools'))
            shutil.copy(os.path.join(TOOLS, 'make_mapbook.py'), os.path.join(tmp, 'tools'))
            shutil.copy(os.path.join(ROOT, 'places_data.h'), tmp)
            script = os.path.join(tmp, 'tools', 'make_mapbook.py')
            r1 = subprocess.run([sys.executable, script], capture_output=True, text=True)
            self.assertEqual(r1.returncode, 0, f'make_mapbook.py fallo:\n{r1.stderr}')
            with open(os.path.join(tmp, 'mapbook_data.h'), encoding='utf-8') as fh:
                gen1 = fh.read()
            r2 = subprocess.run([sys.executable, script], capture_output=True, text=True)
            self.assertEqual(r2.returncode, 0, f'make_mapbook.py (2a vez) fallo:\n{r2.stderr}')
            with open(os.path.join(tmp, 'mapbook_data.h'), encoding='utf-8') as fh:
                gen2 = fh.read()
            self.assertEqual(gen1, gen2, 'make_mapbook.py no es estable entre ejecuciones')
            self.assertTrue(gen1.splitlines()[0].startswith('// GENERADO - no editar'))
            with open(os.path.join(ROOT, 'mapbook_data.h'), encoding='utf-8') as fh:
                self.assertEqual(gen1, fh.read(), 'mapbook_data.h no coincide con tools/make_mapbook.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')

    def test_mapbook_reglas_de_contorno_y_puntos(self):
        import math
        import make_mapbook as mb

        places = mb.parse_places(os.path.join(ROOT, 'places_data.h'))
        by_idx = {idx: (zone, region, ground) for idx, _id, zone, region, ground in places}
        with open(os.path.join(ROOT, 'mapbook_data.h'), encoding='utf-8') as fh:
            src = fh.read()

        # parsea zonas y puntos directamente del fichero generado
        z_blocks = re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+),\s*(\d+),\s*\{(.*?)\}\s*\},', src, re.S)
        dots_m = re.search(r'MAPBOOK_DOTS\[[^\]]+\]\s*=\s*\{(.*?)\};', src, re.S)
        self.assertIsNotNone(dots_m, 'no se encontro MAPBOOK_DOTS en mapbook_data.h')
        dots = [(int(p), int(x), int(y)) for p, x, y in re.findall(r'\{\s*(\d+),\s*(\d+),\s*(\d+)\s*\}', dots_m.group(1))]
        self.assertEqual(len(dots), len(places), 'cada sitio de places_data debe tener un punto')
        self.assertEqual(sorted(p for p, _x, _y in dots), list(range(len(places))))

        for z_s, reg_s, first_s, count_s, poly_s in z_blocks:
            z, reg, first, count = int(z_s), int(reg_s), int(first_s), int(count_s)
            poly = [(int(x), int(y)) for x, y in re.findall(r'\{\s*(\d+),\s*(\d+)\s*\}', poly_s)]
            self.assertEqual(len(poly), mb.VERTS)
            zdots = dots[first:first + count]
            self.assertEqual(len(zdots), count)
            by_band = {0: [], 1: [], 2: []}
            for p_idx, x, y in zdots:
                pz, preg, pgr = by_idx[p_idx]
                self.assertEqual((pz, preg), (z, reg), f'sitio {p_idx} en zona equivocada')
                self.assertTrue(mb.point_in_poly(x, y, poly), f'zona {z} sitio {p_idx} fuera del contorno')
                self.assertLessEqual(math.hypot(x - mb.SCREEN_CX, y - mb.SCREEN_CY), mb.DOT_R_MAX,
                                     f'zona {z} sitio {p_idx} demasiado cerca del borde de la pantalla')
                self.assertTrue(mb.DOT_Y_MIN <= y <= mb.DOT_Y_MAX,
                                f'zona {z} sitio {p_idx} pisa el titulo o el pie (y={y})')
                th = math.atan2(y - mb.MAP_CY, x - mb.MAP_CX)
                u = math.hypot(x - mb.MAP_CX, y - mb.MAP_CY) / mb.ray_radius(th, poly)
                by_band[mb.band_of(pgr)].append(u)
            for i in range(len(zdots)):
                for j in range(i + 1, len(zdots)):
                    d2 = (zdots[i][1] - zdots[j][1]) ** 2 + (zdots[i][2] - zdots[j][2]) ** 2
                    self.assertGreaterEqual(d2, mb.MIN_DIST ** 2,
                                            f'zona {z}: sitios {zdots[i][0]} y {zdots[j][0]} a menos de {mb.MIN_DIST} px')
            if by_band[0] and by_band[1]:
                self.assertLess(sum(by_band[0]) / len(by_band[0]), sum(by_band[1]) / len(by_band[1]),
                                f'zona {z}: montaña/nieve/cueva deberian ir mas al centro')
            if by_band[1] and by_band[2]:
                self.assertLess(sum(by_band[1]) / len(by_band[1]), sum(by_band[2]) / len(by_band[2]),
                                f'zona {z}: costa/mar deberian ir mas al borde')

    def test_mapbook_aguanta_135_sitios_en_una_zona(self):
        import math
        import make_mapbook as mb

        synth = [(i, 'GR_SHORE' if i < 40 else 'GR_MOUNTAIN' if i < 80 else 'GR_MEADOW') for i in range(135)]
        poly = mb.make_outline(1)
        dots = mb.layout_zone(1, synth, poly)
        self.assertEqual(len(dots), 135)
        for _p, x, y in dots:
            self.assertTrue(mb.point_in_poly(x, y, poly))
            self.assertLessEqual(math.hypot(x - mb.SCREEN_CX, y - mb.SCREEN_CY), mb.DOT_R_MAX)
            self.assertTrue(mb.DOT_Y_MIN <= y <= mb.DOT_Y_MAX)
        for i in range(len(dots)):
            for j in range(i + 1, len(dots)):
                d2 = (dots[i][1] - dots[j][1]) ** 2 + (dots[i][2] - dots[j][2]) ** 2
                self.assertGreaterEqual(d2, mb.MIN_DIST ** 2)

    def test_gen_mega_list_reproduce_megas_ts(self):
        archivo = 'website/lib/megas.ts'
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            shutil.copytree(TOOLS, os.path.join(tmp, 'tools'))
            mega_h = shutil.copy(os.path.join(ROOT, 'mega.h'), tmp)
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_mega_list.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_mega_list.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, archivo), 'rb') as a, open(os.path.join(ROOT, archivo), 'rb') as b:
                generado = a.read()
                self.assertEqual(generado, b.read(), f'{archivo} no coincide con tools/gen_mega_list.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')
            with open(mega_h, encoding='utf-8') as fh:
                tabla = re.search(r'\bMEGA_FORMS\[\]\s*=\s*\{(.*?)\};', fh.read(), re.S)
            self.assertIsNotNone(tabla, 'no se encontro MEGA_FORMS en mega.h')
            formas = sum(linea.lstrip().startswith('{') for linea in tabla.group(1).splitlines())
            entradas = sum(linea.lstrip().startswith(b'{ dex:') for linea in generado.splitlines())
            self.assertEqual(entradas, formas, f'{archivo} debe incluir una entrada por forma de MEGA_FORMS')

    @unittest.skipUnless(shutil.which('c++'), 'sin compilador de C++')
    def test_gen_event_ranks_reproduce_eventRanks_ts(self):
        archivo = 'website/lib/eventRanks.ts'
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            exe = os.path.join(tmp, 'gen_event_ranks')
            r = subprocess.run(['c++', '-std=c++17', '-ffp-contract=off', '-I', os.path.join(ROOT, 'test', 'shim'),
                                '-o', exe, os.path.join(TOOLS, 'gen_event_ranks.cpp')], capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_event_ranks.cpp no compila:\n{r.stderr}')
            r = subprocess.run([exe], capture_output=True)
            self.assertEqual(r.returncode, 0, 'gen_event_ranks fallo')
        with open(os.path.join(ROOT, archivo), 'rb') as fh:
            self.assertEqual(r.stdout, fh.read(), f'{archivo} no coincide con tools/gen_event_ranks.cpp '
                             '(vuelve a generarlo en vez de editarlo a mano)')
        # 9 regiones x (sin, con legendarios) x 11 pruebas, 5 cada una, todas con nombre
        texto = r.stdout.decode('utf-8')
        nombres = set(re.findall(r'^  (\d+): \{ en: "[^"]+", zh: "[^"]+" \},$', texto, re.M))
        listas = re.findall(r'^      \[([\d, ]*)\],$', texto, re.M)
        self.assertEqual(len(listas), 9 * 2 * 11)
        for lista in listas:
            numeros = lista.split(', ')
            self.assertEqual(len(numeros), 5)
            self.assertTrue(set(numeros) <= nombres, f'sin nombre en RANK_MONS: {lista}')

    def test_gen_gyms_reproduce_gyms_h(self):
        with tempfile.TemporaryDirectory(prefix='tamapoke-gen-') as tmp:
            os.mkdir(os.path.join(tmp, 'tools'))
            for f in ('gen_gyms.py', 'gyms_data.json'):
                shutil.copy(os.path.join(TOOLS, f), os.path.join(tmp, 'tools'))
            r = subprocess.run([sys.executable, os.path.join(tmp, 'tools', 'gen_gyms.py')],
                               capture_output=True, text=True)
            self.assertEqual(r.returncode, 0, f'gen_gyms.py fallo:\n{r.stderr}')
            with open(os.path.join(tmp, 'gyms.h'), 'rb') as a, open(os.path.join(ROOT, 'gyms.h'), 'rb') as b:
                self.assertEqual(a.read(), b.read(), 'gyms.h no coincide con lo que genera tools/gen_gyms.py '
                                 '(vuelve a generarlo en vez de editarlo a mano)')

    def test_los_nombres_de_gyms_van_como_los_pinta_su_fuente(self):
        # latino: la 5x7 (CP437, un byte por letra, acentos en octal); chino, japones y
        # coreano: U8g2 en UTF-8
        import test_i18n_formats as fmt
        for lang, partes in nombres_gyms().items():
            for parte, lits in partes.items():
                for lit in lits:
                    if lit is None:
                        continue
                    data = fmt.literal_bytes(lit)
                    with self.subTest(idioma=lang, parte=parte, nombre=lit):
                        if lang in fmt.CJK:
                            try:
                                data.decode('utf-8')
                            except UnicodeDecodeError as e:
                                self.fail(f'{lang} {lit}: no es UTF-8 ({e})')
                        else:
                            self.assertTrue(lit.isascii(), f'{lang} {lit}: los acentos van en octal (CP437)')
                            self.assertFalse(fmt.utf8_multibyte(data), f'{lang} {lit}: parece UTF-8')
                            self.assertTrue(all(b <= 0xA5 for b in data),  # 0x80-0xA5: las letras con acento
                                            f'{lang} {lit}: lleva bytes que no son letras de CP437')

    def test_los_ficheros_generados_avisan_de_que_lo_son(self):
        for name in ('dex.h', 'species.h', 'zhfont.h', 'cyrfont.h', 'mapbook_data.h',
                     'website/lib/megas.ts', 'website/lib/eventRanks.ts'):
            with open(os.path.join(ROOT, name), encoding='utf-8') as fh:
                head = fh.read(400)
            self.assertIn('GENERADO', head, f'{name} deberia decir que esta generado')


class TestSketchSanity(unittest.TestCase):
    """Comprobaciones baratas sobre el .ino que no necesitan compilarlo."""

    @classmethod
    def setUpClass(cls):
        # el sketch esta repartido en pestañas: TamaPoke.ino y las demas .ino
        cls.ino = {}
        for nombre in sorted(f for f in os.listdir(ROOT) if f.endswith('.ino')):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                cls.ino[nombre] = fh.read()
        assert 'TamaPoke.ino' in cls.ino

    def test_ningun_numero_de_pokedex_cabe_en_8_bits(self):
        # Desde gen 2-3 hay especies por encima de 255: un uint8_t las trunca
        # en silencio (la 257 cargaba el sprite de la 1). Ni parametros ni
        # variables de 8 bits con nombre de especie en el firmware.
        # (los arrays como dexReg[] son bitmaps de bytes: esos si)
        patron = re.compile(r'\buint8_t[\s*&]+(dex\w*|species\w*|eggTarget|evolvesTo|galleryDetail)\b(?!\s*\[)')
        fuentes = [f for f in os.listdir(ROOT) if f.endswith(('.ino', '.cpp', '.h'))]
        for nombre in fuentes:
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                for lineno, line in enumerate(fh, 1):
                    code = line.split('//')[0]
                    with self.subTest(fichero=nombre, linea=lineno):
                        self.assertIsNone(patron.search(code), f'{nombre}:{lineno}: {code.strip()}')

    def test_el_sketch_no_lleva_caracteres_no_ascii_en_literales_de_pantalla(self):
        # los comentarios pueden llevar lo que quieran; los literales, no:
        # la fuente GFX es ASCII y un acento sale como basura
        for nombre, texto in self.ino.items():
            for lineno, line in enumerate(texto.splitlines(), 1):
                code = line.split('//')[0]
                for chunk in code.split('"')[1::2]:
                    self.assertTrue(chunk.isascii(),
                                    f'{nombre}:{lineno}: literal no ASCII: {chunk!r}')

    def test_las_llaves_estan_equilibradas(self):
        for nombre, texto in self.ino.items():
            self.assertEqual(texto.count('{'), texto.count('}'),
                             f'llaves descompensadas en {nombre}')

    def test_el_idioma_se_puede_elegir_antes_que_el_inicial(self):
        # los ajustes no se abren hasta elegir inicial: el boton va en esa misma
        # pantalla, sin pisar el de la copia y entero dentro del circulo (radio 231)
        d = {k: int(v) for k, v in re.findall(r'#define (STARTER_\w+|CX|CY) (\d+)\b', self.ino['TamaPoke.ino'])}
        arriba, abajo = d['STARTER_LANG_Y'], d['STARTER_LANG_Y'] + d['STARTER_LANG_H']
        self.assertGreater(arriba, d['STARTER_BK_Y'] + d['STARTER_BK_H'])
        self.assertLess((d['STARTER_LANG_W'] / 2) ** 2 + (abajo - d['CY']) ** 2, 231 ** 2)
        # un codigo por idioma: si falta uno, el array lo rellena con un puntero nulo
        with open(os.path.join(ROOT, 'i18n.h'), encoding='utf-8') as fh:
            idiomas = re.findall(r'\bLANG_([A-Z]{2})\b', fh.read().split('LANG_COUNT')[0])
        codigos = re.search(r'LANG_CODES\[LANG_COUNT\] = \{(.*?)\}', self.ino['TamaPoke.ino']).group(1)
        self.assertEqual(re.findall(r'"(\w+)"', codigos), idiomas)
        # sin el idioma en la clave, la pantalla no se repinta al tocarlo
        self.assertIn('if (starter) h = mixKey(h, gLang);', self.ino['text.ino'])

    def test_sin_tarjeta_un_rato_la_cosecha_y_el_album_esperan(self):
        s = self.ino['TamaPoke.ino']
        self.assertIn('const bool cardNow = farmReady() || gCard.st == CARD_ABSENT;', s)
        self.assertIn('if (cardNow && now - lastHarvestTry > 20000', s)
        self.assertIn('if (cardNow && pet.takeMemoir(mem)', s)

    def test_el_porcentaje_de_la_bateria_se_guarda_y_repinta_los_ajustes(self):
        self.assertIn('batAlways = p.getBool("batpc", false);', self.ino['TamaPoke.ino'])
        self.assertIn('p.putBool("batpc", batAlways);', self.ino['screens.ino'])
        self.assertIn('h = mixKey(h, batAlways);', self.ino['text.ino'])
        # el toque usa las mismas medidas que prueba test_hud.cpp
        self.assertIn('pillAt(x, y)', self.ino['screens.ino'])



class TestChinoEnLaFuente(unittest.TestCase):
    """Todo el chino, japones y coreano que se pinta esta en la fuente recortada (zhfont.h).

    Arduino_GFX no dibuja nada si falta el glifo (ni avanza el cursor), asi que
    un caracter que no este en la fuente desapareceria sin avisar. La fuente
    lleva solo lo que se usa: al cambiar un texto o un nombre hay que
    regenerarla con tools/make_zh_font.py, y este test avisa si se olvida.
    """

    def test_textos_y_nombres_chinos_estan_en_la_fuente(self):
        import make_zh_font

        with open(os.path.join(ROOT, 'tools', 'zh_font_chars.txt'), encoding='utf-8') as fh:
            en_fuente = set(fh.read().strip())
        usados = {chr(c) for c in make_zh_font.used_chars()}
        self.assertTrue(usados)
        faltan = ''.join(sorted(usados - en_fuente))
        self.assertFalse(faltan, f'faltan en la fuente (python3 tools/make_zh_font.py <bdf>): {faltan}')
        self.assertIn('椪', en_fuente)  # el de Ogerpon, que GB2312 no tenia
        for c in 'ピカチュウ피카츄♀':  # kana, hangul y el de Nidoran
            self.assertIn(c, en_fuente)

    def test_los_nombres_de_los_sitios_se_pintan_enteros(self):
        import make_zh_font as m

        with open(os.path.join(ROOT, 'places_data.h'), encoding='utf-8') as fh:
            src = fh.read()
        nombres = m.place_names()
        self.assertEqual(len(nombres), int(re.search(r'#define PLACES_N (\d+)', src)[1]))
        with open(os.path.join(ROOT, 'zhfont.h'), encoding='utf-8') as fh:
            tablas = re.findall(r'u8g2_font_tp_zh(\d+)\[\d+\] = \{(.*?)\};', fh.read(), re.S)
        self.assertEqual([t[0] for t in tablas], ['16', '12'])
        for alto, cuerpo in tablas:  # en los bytes de las dos fuentes, no solo en la lista
            fuente = bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', cuerpo))
            for n in nombres:
                glifos = [m.decode_font(fuente, ord(c)) for c in n]
                self.assertTrue(all(g and g[0] for g in glifos), f'{n}: le falta una letra en la de {alto} px')
                # de titulo (tamaño 3: la de 12 px al doble) cabe en un cartel de 300
                self.assertLessEqual(sum(g[4] for g in glifos) * (2 if alto == '12' else 1), 300, n)
        for n in re.findall(r'^  \{ "\w+", "[^"]+", "([^"]+)"', src, re.M):  # en los demas idiomas, el ingles
            self.assertTrue(n.isascii() and len(n) * 18 <= 300, n)

    def test_el_codificador_de_fuentes_lee_lo_que_escribe(self):
        import make_zh_font as m

        # glifos de mentira: un cuadrado, una cruz, uno vacio (espacio) y uno unicode
        cuadro = [[1] * 6 for _ in range(6)]
        cruz = [[1 if r == 3 or c == 3 else 0 for c in range(7)] for r in range(7)]
        glifos = {32: (0, 0, 0, 0, 4, []), 65: (6, 6, 1, 0, 8, cuadro), 103: (7, 7, 0, -2, 8, cruz),
                  0x4E2D: (7, 7, 0, -1, 9, cruz), 0x692A: (6, 6, 2, 1, 10, cuadro)}
        fuente = m.build_font(glifos)
        for c, g in glifos.items():
            self.assertEqual(m.decode_font(fuente, c), g, chr(c))
        self.assertIsNone(m.decode_font(fuente, 0x4E00))


def fuente_cirilica():
    """Los bytes de u8g2_font_tp_cyr tal como estan en cyrfont.h."""
    with open(os.path.join(ROOT, 'cyrfont.h'), encoding='utf-8') as fh:
        cuerpo = fh.read().split('= {', 1)[1]
    return bytes(int(x, 16) for x in re.findall(r'0x([0-9a-f]{2})', cuerpo))


# donde suele estar la libreria U8g2 de Arduino (macOS y Linux), para regenerar la fuente
U8G2_FONTS_C = next((p for p in (os.path.expanduser('~/Documents/Arduino/libraries/U8g2/src/clib/u8g2_fonts.c'),
                                 os.path.expanduser('~/Arduino/libraries/U8g2/src/clib/u8g2_fonts.c'))
                     if os.path.exists(p)), None)


class TestFuenteCirilica(unittest.TestCase):
    """El ruso se pinta con cyrfont.h (tools/make_cyr_font.py): la 5x8 cirilica de U8g2.

    Como con la china, una letra que no este en la fuente no se pinta ni avanza
    el cursor. Y textW() no mide el ruso: cuenta letras x CYR_ADV, asi que todas
    tienen que avanzar eso mismo.
    """

    def test_todo_el_ruso_esta_en_la_fuente(self):
        import make_zh_font
        import test_i18n_formats as fmt

        fuente = fuente_cirilica()
        with open(os.path.join(ROOT, 'i18n.cpp'), encoding='utf-8') as fh:
            src = fh.read()
        letras = set()
        for tabla in ('STRINGS', 'MED_NAME', 'MED_DSC'):
            fila = fmt.extract_table(src, tabla, len(fmt.LANGS))[fmt.LANGS.index('RU')]
            for lit in fila:
                self.assertIsNotNone(lit, f'{tabla}: el ruso esta entero, sin nullptr')
                letras |= set(fmt.literal_bytes(lit).decode('utf-8'))
        self.assertIn('Й', letras)
        faltan = ''.join(sorted(c for c in letras if make_zh_font.decode_font(fuente, ord(c)) is None))
        self.assertFalse(faltan, f'faltan en cyrfont.h: {faltan}')

    def test_todas_las_letras_avanzan_lo_que_cuenta_textW(self):
        import make_cyr_font
        import make_zh_font

        with open(os.path.join(ROOT, 'TamaPoke.ino'), encoding='utf-8') as fh:
            avance = int(re.search(r'#define\s+CYR_ADV\s+(\d+)', fh.read()).group(1))
        fuente = fuente_cirilica()
        for c in make_cyr_font.CODES:
            g = make_zh_font.decode_font(fuente, c)
            self.assertIsNotNone(g, chr(c))
            self.assertEqual(g[4], avance, f'{chr(c)} avanza {g[4]} px')

    def test_el_punto_es_un_punto_y_no_un_mas(self):
        import make_zh_font

        w, h, _, y, _, _ = make_zh_font.decode_font(fuente_cirilica(), ord('.'))
        self.assertEqual((w, h, y), (2, 2, 0), 'el punto de la 5x8 es una cruz de 3x3: va el de la 5x7')

    @unittest.skipUnless(U8G2_FONTS_C, 'sin la libreria U8g2 de Arduino')
    def test_make_cyr_font_reproduce_cyrfont_h(self):
        import make_cyr_font

        with open(os.path.join(ROOT, 'cyrfont.h'), encoding='utf-8') as fh:
            self.assertEqual(make_cyr_font.generate(U8G2_FONTS_C), fh.read(),
                             'cyrfont.h no coincide con tools/make_cyr_font.py (regeneralo)')


class TestBuffersDeTexto(unittest.TestCase):
    """Cada snprintf(buf, sizeof(buf), T(S_x), ...) cabe en su buffer en TODOS los idiomas.

    Los buffers se dimensionaron cuando toda cadena era de un byte por
    caracter. En UTF-8 un kana o una silaba hangul ocupan 3, y snprintf corta
    en silencio: a veces se pierden cifras ("きろく 2" por "きろく 219") y a
    veces corta a mitad de un caracter, que la fuente ya no sabe dibujar. No lo
    avisa ni el compilador ni la pantalla, asi que se comprueba aqui con el
    peor caso de cada argumento segun su tipo:

      %u / %d  -> 5 cifras (todos los argumentos son de 16 bits o menos)
      %lu      -> 10 cifras
      %s       -> lo que declare ARGS_S; un %s sin declarar hace fallar el
                  test, para que quien lo anada piense cuanto puede ocupar
    """

    ARGS_S = {  # que puede llegar por cada %s, en orden
        'S_NAME_FMT': ('estrella', 'nombre_o_apodo'),
        'S_RELEASE_FMT': ('nombre',),
        'S_FAREWELL_BTN': ('nombre_o_apodo',),
        'S_RUNAWAY_BTN': ('nombre_o_apodo',),
        'S_REGION_DONE_FMT': ('region',),
        'S_VISIT_FMT': ('nombre_o_apodo',),
        'S_HOL_BIRTHDAY': ('dueño',),
        'S_SAY_LOVE': ('dueño',),
        'S_VS_FMT': ('nombre', 'nombre'),  # los dos rivales del sports day
        'S_GYMS_TITLE_FMT': ('region',),
        'S_ROUND_FMT': ('lider',),        # lider de gimnasio o de la liga (gyms.h)
        'S_GOT_BADGE_FMT': ('medalla_gym',),
        'S_ALSO_GOT_FMT': ('objeto',),
        'S_COOP_GIFT_FMT': ('regalo_equipo',),
        'S_GOOD_AT_FMT': ('prueba', 'prueba'),  # las dos pruebas del torneo en que destaca
        'S_LINK_ASK_FMT': ('nombre_o_dueño',),  # "见面": el compañero de otra placa, o el dueño si es amigo
        'S_ME_FMT': ('dueño',),
        'S_LINK_DONE_FMT': ('dueño',),           # el nombre que manda la otra placa (LINK_NAME = 16)
        'S_FR_GIFT_IN_FMT': ('dueño',),          # juegos con un amigo (friend_play.ino)
        'S_FR_GIFT_IN2_FMT': ('objeto',),
        'S_FR_GIFT_GOT_FMT': ('objeto',),
        'S_FR_TRADE_IN_FMT': ('dueño',),           # intercambio (friend_play.ino)
        'S_FR_TRADE_GOT_FMT': ('nombre_o_apodo',),
        'S_FR_TRADE_HAS_FMT': ('dueño',),
        'S_SHINY_NOW_FMT': ('nombre_o_apodo',),      # caramelo shiny (shop.ino)
        'S_HATCH_WHY_FMT': ('nombre',),              # el que ya esta en la granja (eggs.ino)
        'S_FR_RACE_IN_FMT': ('dueño',),
        'S_FR_GYM_IN_FMT': ('dueño',),
        'S_FR_GO_Q_FMT': ('prueba_o_lider',),    # la prueba de la carrera o el lider del gimnasio
        'S_ML_CARRIES_FMT': ('nombre_o_apodo',), # amigos lejos (mail_ui.ino): el mensajero
        'S_ML_VISIT_Q_FMT': ('dueño',),
        'S_ML_FROM_CARD_FMT': ('dueño',),
        'S_ML_FROM_GIFT_FMT': ('dueño',),
        'S_ML_VISITED_FMT': ('dueño', 'nombre'),
        'S_G_WAIT_FMT': ('dueño',),
        'S_G_LATE_FMT': ('dueño',),
        'S_G_STAYING_FMT': ('nombre',),
        'S_G_DECLINED_FMT': ('dueño',),
        'S_G_TRAVEL_FMT': ('nombre',),
        'S_G_AT_FMT': ('nombre',),
        'S_G_AWAY_FMT': ('nombre', 'dueño'),
        'S_G_ASK_FMT': ('dueño',),
        'S_G_INVITED_FMT': ('dueño',),
        'S_G_GO_FMT': ('nombre_o_apodo', 'dueño'),
        'S_GS_WELCOME': ('dueño', 'nombre'),
        'S_MEGA_NAME_FMT': ('nombre_o_apodo', 'mega_tag'),  # la ficha de la granja (farm_ui.ino)
        'S_TRIP_MISSING': ('fichero_viaje',),    # los ajustes (travel_ui.ino)
        'S_TRIP_UPDATE': ('fichero_viaje',),
    }
    CIFRAS = {'u': 5, 'd': 5, 'lu': 10}
    ESPEC = re.compile(r'%0?\d*(lu|u|d|s)')

    @classmethod
    def setUpClass(cls):
        import test_i18n_formats as fmt
        from dex_data import DEX
        from dex_names import LOCAL_NAMES

        def leer(nombre):
            with open(os.path.join(ROOT, nombre), encoding='utf-8') as fh:
                return fh.read()

        cls.LANGS = fmt.LANGS
        cuerpo = re.search(r'enum\s+StrId[^{]*\{(.*?)\}', leer('i18n.h'), re.S).group(1)
        ids = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo)
        filas = fmt.extract_table(leer('i18n.cpp'), 'STRINGS', len(cls.LANGS))
        # nullptr (sin traducir) es el ingles, que es lo que pinta T()
        en = filas[cls.LANGS.index('EN')]
        cls.LIT = {sid: [fila[k] if fila[k] is not None else en[k] for fila in filas]
                   for k, sid in enumerate(ids)}
        cls.ino = {f: leer(f).splitlines() for f in sorted(os.listdir(ROOT)) if f.endswith('.ino')}
        cls.APODO = int(re.search(r'char\s+nick\[(\d+)\]', leer('pet.h')).group(1)) - 1
        cls.DUENO = int(re.search(r'sizeof\(OWNER_NAME\)\s*<=\s*(\d+)', leer('config.h')).group(1)) - 1
        # gyms.h: nombres de lideres (y de la liga) y de medallas en cada idioma; el que
        # falta sale en ingles (gymLeaderName...)
        gym = nombres_gyms()

        def mas_largo(lang, *partes):
            return max(len(fmt.literal_bytes(loc or en)) for p in partes
                       for loc, en in zip(gym[lang][p], gym['EN'][p]))

        cls.GYM = {}
        for lang in cls.LANGS:
            cls.GYM[('lider', lang)] = mas_largo(lang, 'leader', 'league')
            cls.GYM[('medalla_gym', lang)] = mas_largo(lang, 'badge')
        cuerpo_items = re.search(r'StrId\s+ITEM_NAME\[\w+\]\s*=\s*\{(.*?)\}', leer('TamaPoke.ino'), re.S).group(1)
        cls.ITEMS = re.findall(r'\b(S_[A-Z0-9_]+)\b', cuerpo_items)
        base = max(len(row[2].encode()) for row in DEX)
        cls.NOMBRE = {}
        for lang in cls.LANGS:
            propios = [n[lang.lower()] for n in LOCAL_NAMES.values() if lang.lower() in n]
            cls.NOMBRE[lang] = max([base] + [len(n.encode('utf-8')) for n in propios])

    @staticmethod
    def bytes_literal(literal):
        """Bytes que ocupa en memoria un literal C escrito como en el fuente."""
        cuerpo = literal[1:-1].encode('utf-8')
        n = i = 0
        while i < len(cuerpo):
            if cuerpo[i] == 0x5C:  # barra invertida: \ooo octal, o \n \" \\ ...
                j = i + 1
                while j < len(cuerpo) and j < i + 4 and 0x30 <= cuerpo[j] <= 0x37:
                    j += 1
                i = j if j > i + 1 else i + 2
            else:
                i += 1
            n += 1
        return n

    def peor_caso(self, sid, li):
        lang, lit = self.LANGS[li], self.LIT[sid][li]
        total = self.bytes_literal(lit) + 1  # + terminador
        pendientes = list(self.ARGS_S.get(sid, ()))
        for m in self.ESPEC.finditer(lit):
            total -= len(m.group(0))
            if m.group(1) != 's':
                total += self.CIFRAS[m.group(1)]
                continue
            self.assertTrue(pendientes, f'{sid}: tiene un %s sin declarar en ARGS_S')
            arg = pendientes.pop(0)
            if arg == 'estrella':
                total += 1
            elif arg == 'nombre':
                total += self.NOMBRE[lang]
            elif arg == 'nombre_o_apodo':
                total += max(self.NOMBRE[lang], self.APODO)
            elif arg == 'dueño':  # OWNER_NAME (config.h, con su tope)
                total += self.DUENO
            elif arg == 'nombre_o_dueño':
                total += max(self.NOMBRE[lang], self.DUENO)
            elif arg == 'prueba_o_lider':
                total += max(max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_')),
                             self.GYM[('lider', lang)])
            elif arg == 'region':
                total += max(self.bytes_literal(self.LIT[f'S_REGION_{k}'][li]) for k in range(1, 10))
            elif arg in ('lider', 'medalla_gym'):
                total += self.GYM[(arg, lang)]
            elif arg == 'prueba':
                total += max(self.bytes_literal(v[li]) for k, v in self.LIT.items() if k.startswith('S_EV_'))
            elif arg == 'objeto':
                total += max(self.bytes_literal(self.LIT[s][li]) for s in self.ITEMS)
            elif arg == 'regalo_equipo':
                huevo = max(self.bytes_literal(self.LIT[s][li]) for s in ('S_ITEM_EGG_RARE', 'S_ITEM_EGG_LEGEND'))
                fruta = self.bytes_literal(self.LIT['S_ITEM_FRUIT_GOLD'][li])
                total += max(self.bytes_literal(self.LIT['S_ITEM_EGG_COMMON'][li]), huevo + 3 + fruta)
            elif arg == 'mega_tag':  # " X" / " Y" (tag[4])
                total += 3
            elif arg == 'fichero_viaje':
                total += len('trip10.bin')
        return total

    def test_cada_texto_formateado_cabe_en_su_buffer_en_todos_los_idiomas(self):
        llamada = re.compile(r'snprintf\((\w+),\s*sizeof\(\1\),\s*T\((S_[A-Z0-9_]+)\)')
        revisadas = 0
        for fichero, lineas in self.ino.items():
            for n, linea in enumerate(lineas, 1):
                m = llamada.search(linea.split('//')[0])
                if not m:
                    continue
                var, sid = m.groups()
                tam = next((int(d.group(1)) for k in range(n - 2, -1, -1)
                            for d in [re.search(r'\bchar\s+(?:\w+\s*\[\d+\]\s*,\s*)*' + var + r'\s*\[(\d+)\]', lineas[k])]
                            if d), None)
                if tam is None:  # buffer global: esta en el principal, que va delante
                    tam = next((int(d.group(1)) for l in self.ino['TamaPoke.ino']
                                for d in [re.match(r'char\s+' + var + r'\s*\[(\d+)\]', l)] if d), None)
                self.assertIsNotNone(tam, f'{fichero}:{n}: no encuentro la declaracion de {var}')
                revisadas += 1
                for li, lang in enumerate(self.LANGS):
                    with self.subTest(fichero=fichero, linea=n, id=sid, idioma=lang):
                        peor = self.peor_caso(sid, li)
                        self.assertLessEqual(
                            peor, tam,
                            f'{fichero}:{n}: {var}[{tam}] con {sid} en {lang} necesita {peor} bytes')
        self.assertGreater(revisadas, 10, 'el patron de snprintf ya no encuentra las llamadas')

    def test_el_efecto_de_cada_capacidad_cabe_en_su_buffer(self):
        # drawAbility (screens.ino) recibe el id como parametro: snprintf(l, sizeof(l), T(fx), pct)
        # no lo ve el patron de arriba. Cortado a mitad de una letra, ademas, el byte suelto
        # se come la primera letra de la etiqueta siguiente ("СКР" salia "АКР").
        lineas = self.ino['screens.ino']
        ini = next(i for i, l in enumerate(lineas) if 'void drawAbility(' in l)
        tam = next(int(m.group(1)) for l in lineas[ini:ini + 6] for m in [re.search(r'char\s+l\[(\d+)\]', l)] if m)
        for sid in ('S_FX_STA_FMT', 'S_FX_VIT_FMT', 'S_FX_RES_FMT'):
            for li, lang in enumerate(self.LANGS):
                with self.subTest(id=sid, idioma=lang):
                    self.assertLessEqual(self.peor_caso(sid, li), tam, f'l[{tam}] con {sid} en {lang}')

if __name__ == '__main__':
    unittest.main(verbosity=2)
