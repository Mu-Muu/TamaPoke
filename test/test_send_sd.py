#!/usr/bin/env python3
"""Tests de tools/send_sd.py con una placa de mentira y un reloj de mentira: ni puerto, ni pyserial, ni esperas.

  python3 test/test_send_sd.py
"""
import contextlib
import io
import os
import sys
import tempfile
import types
import unittest
import zlib
from unittest import mock

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
with mock.patch.dict(sys.modules, serial=types.ModuleType('serial')):
    import send_sd


class Clock:
    def __init__(self):
        self.now = 1000.0

    def time(self):
        return self.now

    def sleep(self, s):
        self.now += s


class FakeSerialException(OSError):  # como la de pyserial
    pass


class Board:
    """Contesta como sdmon.cpp. old: el firmware de antes, que no comprueba nada ni conoce SDCRC.
    fail: {(nombre, intento): que pasa}; delay: {linea: segundos que tarda}; glue: lo que sale pegado delante
    del crc; mute: {nombre: cuantas veces no contesta al SDCRC}."""

    def __init__(self, clock, old=False, fail=None, delay=None, glue='', mute=None):
        self.clock, self.old, self.fail, self.delay = clock, old, fail or {}, delay or {}
        self.glue, self.mute, self.gone = glue, mute or {}, None
        self.timeout = 1
        self.out = []  # (cuando, linea)
        self.last = 0
        self.files, self.tries, self.log = {}, {}, []
        self.put = None
        self.starts = []

    def say(self, *lines):
        for line in lines:
            self.last = max(self.last, self.clock.now) + self.delay.get(line, 0)
            self.out.append((self.last, line))

    def reset_input_buffer(self):
        if self.gone:
            raise self.gone
        self.out = [o for o in self.out if o[0] > self.clock.now]

    def readline(self):
        if self.out and self.out[0][0] <= self.clock.now + self.timeout:
            when, line = self.out.pop(0)
            self.clock.now = max(self.clock.now, when)
            return line.encode() + b'\r\n'
        self.clock.now += self.timeout
        return b''

    def write(self, data):
        if self.put:
            return self.block(data)
        cmd = data.decode()
        assert cmd.endswith('\n')
        self.log.append(cmd.strip())
        verb, *args = cmd.split()
        if verb == 'LS':
            self.say('p001.bin 4', 'DONE')
        elif verb == 'PUT':
            self.start(*args)
        elif verb == 'SDCRC' and not self.old:
            b = self.files.get(args[0])
            if self.fail.get((args[0], 'SDCRC')) == 'unplug':
                raise OSError(6, 'Device not configured')
            if self.mute.get(args[0], 0) > 0:
                self.mute[args[0]] -= 1
                return
            what = self.fail.get((args[0], 'SDCRC'))
            if what in ('sin DONE', 'con ERR', 'tamano'):  # el crc bueno, y lo demas no
                return self.say(f"{zlib.crc32(b):08x} {len(b) + (what == 'tamano')}",
                                *{'sin DONE': [], 'con ERR': ['ERR'], 'tamano': ['DONE']}[what])
            if what:
                b = None if what == 'ERR' else b'otra cosa'
            self.say(*(['ERR'] if b is None else [f'{self.glue}{zlib.crc32(b):08x} {len(b)}', 'DONE']))

    def start(self, name, num):
        n = self.tries[name] = self.tries.get(name, 0) + 1
        self.starts.append(self.clock.now)
        size, _, crc = num.partition(':')
        what = self.fail.get((name, n)) or self.fail.get((name, '*'))
        if what == 'refuse':
            return self.say('! open', 'ERR')
        if what and what.startswith('! '):
            return self.say(self.glue + what, 'ERR')
        if what == 'ERR':
            return self.say('ERR')
        if what == 'dead':  # no hay nadie al otro lado
            return
        self.put = dict(name=name, size=int(size), crc=crc, data=b'', what=what)
        self.say('OK')

    def block(self, data):
        p = self.put
        assert len(data) <= 2048
        p['data'] += data
        if p['what'] == 'unplug' and len(p['data']) > 2048:
            raise FakeSerialException('device disconnected')
        if p['what'] == 'gone':  # da error y, antes de repetir, ya no esta el puerto
            self.put, self.gone = None, send_sd.TermiosError(6, 'Device not configured')
            return self.say('! write', 'ERR')
        if p['what'] == 'write' and len(p['data']) > 2048:
            self.put = None
            return self.say('! write', 'ERR')
        if p['what'] == 'mute' and len(p['data']) > 2048:  # se queda callada, y contesta tarde
            self.put = None
            self.delay['! timeout'] = 32
            self.say('! timeout', 'ERR')
            del self.delay['! timeout']
            return
        self.say('#')
        if len(p['data']) < p['size']:
            return
        self.put = None
        if p['what'] == 'verify':
            return self.say('! verify 00000000', 'ERR')
        self.files[p['name']] = p['data']
        if not self.old:
            assert p['crc'] == f"{zlib.crc32(p['data']):08x}", p['crc']
            self.say(self.glue + '! crc ' + p['crc'])
        self.say('DONE')


class TestSendSd(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.dir = tmp.name
        self.clock = Clock()

    def file(self, name, size=5000):
        path = os.path.join(self.dir, name)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, 'wb') as f:
            f.write(bytes((i * 7 + len(name)) % 251 for i in range(size)))
        return path

    def run_tool(self, *args, **board):
        """Lo que imprime y como acaba (None: bien)."""
        self.board = Board(self.clock, **board)
        out, code = io.StringIO(), None
        fake = types.SimpleNamespace(Serial=lambda port, baud, timeout: self.board, SerialException=FakeSerialException)
        with mock.patch.object(send_sd, 'time', self.clock), mock.patch.object(send_sd, 'serial', fake), \
                mock.patch.object(sys, 'argv', ['send_sd.py', '--port', 'X', *args]), contextlib.redirect_stdout(out):
            try:
                send_sd.main()
            except SystemExit as e:
                code = e.code
        return out.getvalue(), code

    def puts(self):
        return [c.split()[1] for c in self.board.log if c.startswith('PUT')]

    def test_firmware_nuevo(self):
        a, b = self.file('p001.bin'), self.file('p002.bin', 2048)
        out, code = self.run_tool(b, a)
        self.assertIsNone(code)
        with open(a, 'rb') as f:
            data = f.read()
        self.assertEqual(self.board.log[0], f'PUT mons/p001.bin 5000:{zlib.crc32(data):08x}')
        self.assertEqual(self.board.files['mons/p001.bin'], data)
        self.assertEqual(self.puts(), ['mons/p001.bin', 'mons/p002.bin'])
        self.assertNotIn('firmware viejo', out)
        self.assertIn('listo', out)
        self.assertFalse(any(c.startswith('SDCRC') for c in self.board.log))  # solo los de los viajes

    def test_el_crc_lleva_siempre_ocho_cifras(self):
        path = os.path.join(self.dir, 'cero.bin')
        n = next(n for n in range(10000) if zlib.crc32(b'%d' % n) < 1 << 24)
        with open(path, 'wb') as f:
            f.write(b'%d' % n)
        _, code = self.run_tool(path)
        self.assertIsNone(code)
        self.assertRegex(self.board.log[0], r':0[0-9a-f]{7}$')

    def test_firmware_viejo_lo_dice_y_vale(self):
        out, code = self.run_tool(self.file('trip01.bin'), self.file('trips.bin'), old=True)
        self.assertIsNone(code)
        self.assertIn('firmware viejo: no se ha comprobado', out)
        self.assertEqual(len(self.board.files), 2)
        self.assertFalse(any(c.startswith('SDCRC') for c in self.board.log))  # no la conoce

    def test_los_usos_de_siempre(self):
        out, code = self.run_tool('--ls')
        self.assertIsNone(code)
        self.assertEqual(self.board.log, ['LS'])
        self.assertIn('p001.bin 4', out)
        self.run_tool('--ls', '--dir', 'voice/1a2b3c4d')
        self.assertEqual(self.board.log, ['LS /voice/1a2b3c4d'])
        _, code = self.run_tool('--dir', '/voice/1a2b3c4d/', self.file('00.wav'), self.file('trips.bin'))
        self.assertIsNone(code)
        self.assertEqual(self.puts(), ['voice/1a2b3c4d/00.wav', 'voice/1a2b3c4d/trips.bin'])
        self.assertFalse(any(c.startswith('SDCRC') for c in self.board.log))  # en /voice/ no es de los viajes
        _, code = self.run_tool('--dir', 'voice/1a2b3c4d')
        self.assertIn('voice/1a2b3c4d', code)
        self.assertEqual(self.board.log, [])
        with mock.patch.object(send_sd.glob, 'glob', return_value=[self.file('p001.bin')]):  # sin decir cuales
            _, code = self.run_tool()
        self.assertEqual((code, self.puts()), (None, ['mons/p001.bin']))

    def test_espera_treinta_segundos_cada_bloque(self):
        _, code = self.run_tool(self.file('p001.bin'), delay={'#': 29})
        self.assertIsNone(code)
        self.assertEqual(self.puts(), ['mons/p001.bin'])
        out, code = self.run_tool(self.file('p001.bin'), delay={'#': 32})
        self.assertIn('1 de 1', code)

    def test_espera_el_done_segun_el_tamano(self):
        big = self.file('p001.bin', 4 << 20)  # 20 + 5 x 4
        _, code = self.run_tool(big, delay={'DONE': 39})
        self.assertIsNone(code)
        _, code = self.run_tool(big, delay={'DONE': 48}, fail={('mons/p001.bin', n): 'refuse' for n in (2, 3, 4)})
        self.assertIn('1 de 1', code)
        _, code = self.run_tool(big, delay={'DONE': 42})  # tarde, pero antes de repetir: vale
        self.assertIsNone(code)
        self.assertEqual(self.puts(), ['mons/p001.bin'])
        _, code = self.run_tool(self.file('p002.bin', 100), delay={'DONE': 19})
        self.assertIsNone(code)

    def test_repite_lo_que_falla(self):
        for what in ('refuse', 'write', 'verify', 'mute'):
            with self.subTest(what=what):
                name = 'mons/p001.bin'
                out, code = self.run_tool(self.file('p001.bin'), fail={(name, n): what for n in (1, 2, 3)})
                self.assertIsNone(code)
                self.assertEqual(self.puts(), [name] * 4)
                self.assertEqual(len(self.board.files[name]), 5000)
                gaps = [b - a for a, b in zip(self.board.starts, self.board.starts[1:])]
                self.assertTrue(all(g >= 6 for g in gaps), gaps)

    def test_se_rinde_tras_tres_repeticiones_y_sigue_con_el_siguiente(self):
        out, code = self.run_tool(self.file('p001.bin'), self.file('p002.bin'), fail={('mons/p001.bin', '*'): 'write'})
        self.assertEqual(self.puts(), ['mons/p001.bin'] * 4 + ['mons/p002.bin'])
        self.assertIn('1 de 2', code)
        self.assertIn('placa: ! write', out)  # se ve por que
        self.assertNotIn('listo', out)

    def test_antes_de_repetir_tira_lo_que_quedara_por_leer(self):
        class Dirty(Board):
            def start(self, name, num):
                super().start(name, num)
                if self.tries[name] == 1:  # lineas de mas, que en el segundo intento parecerian suyas
                    self.say('OK', '#', '#', '#', 'DONE')
        with mock.patch(__name__ + '.Board', Dirty):
            _, code = self.run_tool(self.file('p001.bin'), fail={('mons/p001.bin', 1): 'refuse'})
        self.assertIsNone(code)
        self.assertEqual(self.puts(), ['mons/p001.bin'] * 2)
        self.assertEqual(len(self.board.files['mons/p001.bin']), 5000)

    def test_espera_a_que_la_placa_se_calle(self):
        class Habladora(Board):  # al conectar, o tras fallar el primer intento, sigue con una lista larga
            def __init__(self, *args, **kw):
                self.cada, self.lineas = kw.pop('cada'), kw.pop('lineas')
                super().__init__(*args, **kw)
                if not self.fail:
                    self.hablar()

            def hablar(self):
                for i in range(self.lineas):
                    self.delay[f'p{i:03}.bin 4'] = self.cada
                    self.say(f'p{i:03}.bin 4')
                self.fin = self.last

            def start(self, name, num):
                super().start(name, num)
                if self.fail and self.tries[name] == 1:
                    self.hablar()
        for fail, callada in (({}, 1), ({('mons/p001.bin', 1): 'refuse'}, 6)):
            with self.subTest(fail=fail), mock.patch(__name__ + '.Board', Habladora):
                _, code = self.run_tool(self.file('p001.bin'), fail=fail, cada=0.5, lineas=96)  # 48 s
                self.assertIsNone(code)
                self.assertGreaterEqual(self.board.starts[-1], self.board.fin + callada)
                self.assertLess(self.board.starts[-1], self.board.fin + callada + 2)
        t0 = self.clock.now
        with mock.patch.object(send_sd, 'time', self.clock):  # no se calla: a los 120 s lo deja
            with self.assertRaises(SystemExit):
                send_sd.wait_quiet(Habladora(self.clock, cada=0.5, lineas=1000))
        self.assertAlmostEqual(self.clock.now - t0, 120, delta=1)

    def test_antes_de_volver_a_preguntar_espera_a_que_se_calle(self):
        asks = []

        class Habladora(Board):  # en vez de contestar al primer SDCRC, 40 s hablando
            def write(self, data):
                if data.startswith(b'SDCRC'):
                    asks.append(self.clock.now)
                super().write(data)
                if len(asks) == 1 and not self.put:
                    self.delay['p001.bin 4'] = 0.5
                    self.say(*['p001.bin 4'] * 80)
                    self.fin = self.last
        with mock.patch(__name__ + '.Board', Habladora):
            _, code = self.run_tool(self.file('trip01.bin'), mute={'mons/trip01.bin': 1})
        self.assertIsNone(code)
        self.assertEqual(len(asks), 2)
        self.assertGreaterEqual(asks[1], self.board.fin + 6)
        self.assertLess(asks[1], self.board.fin + 8)

    def test_al_conectar_da_por_perdido_lo_de_antes(self):
        t0 = self.clock.now
        _, code = self.run_tool(self.file('p001.bin'))
        self.assertIsNone(code)
        self.assertGreaterEqual(self.board.starts[0] - t0, 6)

    def test_trips_va_el_ultimo_y_se_comprueban_todos(self):
        files = [self.file('a/trips.bin'), self.file('b/trip10.bin'), self.file('c/trip02.bin'), self.file('d/zz.bin')]
        out, code = self.run_tool(*files)
        self.assertIsNone(code)
        self.assertEqual(self.puts(), ['mons/trip10.bin', 'mons/trip02.bin', 'mons/zz.bin', 'mons/trips.bin'])
        self.assertEqual(self.board.log[4:], ['SDCRC mons/trip10.bin', 'SDCRC mons/trip02.bin', 'SDCRC mons/trips.bin'])

    def test_si_falla_un_paquete_no_se_manda_trips(self):
        files = [self.file(n) for n in ('trip01.bin', 'trip02.bin', 'trip03.bin', 'trips.bin')]
        out, code = self.run_tool(*files, fail={('mons/trip02.bin', '*'): 'verify'})
        self.assertNotIn('mons/trips.bin', self.puts())
        self.assertIn('mons/trip03.bin', self.puts())
        self.assertIn('no se manda: no se pudo subir mons/trip02.bin', out)
        self.assertIn('2 de 4', code)
        # si lo que falla no es un paquete, trips.bin va igual
        _, code = self.run_tool(self.file('p001.bin'), files[0], files[3], fail={('mons/p001.bin', '*'): 'verify'})
        self.assertIn('mons/trips.bin', self.puts())
        self.assertIn('1 de 3', code)

    def test_mas_de_8_mb_ni_se_intenta(self):
        path = self.file('trip01.bin', 1)
        os.truncate(path, 8 * 1024 * 1024 + 1)
        out, code = self.run_tool(path, self.file('trips.bin'))
        self.assertEqual(self.board.log, [])
        self.assertIn('8388609', out)
        self.assertIn('2 de 2', code)
        os.truncate(path, 8 * 1024 * 1024)
        _, code = self.run_tool(path)
        self.assertIsNone(code)

    def test_si_al_final_no_cuadra_lo_dice(self):
        out, code = self.run_tool(self.file('trip01.bin'), self.file('trips.bin'), fail={('mons/trip01.bin', 'SDCRC'): 1})
        self.assertIsNotNone(code)
        self.assertIn('no es lo que se mando', out)
        self.assertNotIn('listo', out)

    def test_sin_tarjeta_se_para_todo(self):
        a, b, c = (self.file(f'p00{n}.bin') for n in (1, 2, 3))
        for glue in ('', 'wifi '):
            _, code = self.run_tool(a, b, c, fail={('mons/p001.bin', '*'): '! nocard'}, glue=glue)
            self.assertIn('tarjeta', code)
            self.assertIn('reinicia', code)
            self.assertEqual(self.puts(), ['mons/p001.bin'])
        _, code = self.run_tool(a, b, c, fail={('mons/p002.bin', '*'): '! nocard'})  # en cualquiera
        self.assertIn('reinicia', code)
        self.assertEqual(self.puts(), ['mons/p001.bin', 'mons/p002.bin'])

    def test_si_el_primero_no_se_acepta_nunca_se_para_todo(self):
        a, b = self.file('p001.bin'), self.file('p002.bin')
        for what, old in (('ERR', True), ('dead', False)):  # firmware viejo sin tarjeta, o un puerto que no es
            with self.subTest(what=what):
                _, code = self.run_tool(a, b, old=old, fail={('mons/p001.bin', '*'): what})
                self.assertIn('puerto', code)
                self.assertIn('tarjeta', code)
                self.assertEqual(self.puts(), ['mons/p001.bin'] * 4)
        # si alguna vez dijo OK, o no es el primero, se sigue
        _, code = self.run_tool(a, b, fail={('mons/p001.bin', 1): 'write', **{('mons/p001.bin', n): 'ERR' for n in (2, 3, 4)}})
        self.assertEqual((self.puts()[-1], code), ('mons/p002.bin', '1 de 2 no se subieron'))
        c = self.file('p003.bin')
        _, code = self.run_tool(a, b, c, fail={('mons/p002.bin', '*'): 'ERR'})
        self.assertEqual((self.puts()[-1], code), ('mons/p003.bin', '1 de 3 no se subieron'))

    def test_lo_que_no_tiene_arreglo_no_se_repite(self):
        for why in ('! path', '! size', '! needcrc'):
            with self.subTest(why=why):
                out, code = self.run_tool(self.file('p001.bin'), self.file('p002.bin'), fail={('mons/p001.bin', '*'): why})
                self.assertEqual(self.puts(), ['mons/p001.bin', 'mons/p002.bin'])
                self.assertIn('1 de 2', code)

    def test_si_se_va_el_puerto_lo_dice(self):
        a, b, c = self.file('p001.bin'), self.file('trip01.bin'), self.file('trip02.bin')
        for key, what in ((1, 'unplug'), ('SDCRC', 'unplug'), (1, 'gone')):
            with self.subTest(key=key, what=what):
                _, code = self.run_tool(a, b, c, fail={('mons/trip01.bin', key): what})
                self.assertIn('mons/trip01.bin', code)
                self.assertIn('vuelve a ejecutarlo', code)

    def test_el_crc_con_algo_pegado_delante(self):
        out, code = self.run_tool(self.file('trip01.bin'), glue='wifi ')
        self.assertIsNone(code)
        self.assertNotIn('firmware viejo', out)
        self.assertEqual(self.board.log[1:], ['SDCRC mons/trip01.bin'])

    def test_si_no_contesta_al_sdcrc_se_pide_otra_vez(self):
        name = 'mons/trip01.bin'
        out, code = self.run_tool(self.file('trip01.bin'), mute={name: 2})
        self.assertIsNone(code)
        self.assertEqual(self.board.log[1:], [f'SDCRC {name}'] * 3)
        out, code = self.run_tool(self.file('trip01.bin'), mute={name: 9})
        self.assertIn('1 de 1', code)
        self.assertIn('no se ha podido comprobar', out)
        self.assertNotIn('no es lo que se mando', out)
        self.assertEqual(self.board.log[1:], [f'SDCRC {name}'] * 3)
        out, _ = self.run_tool(self.file('trip01.bin'), fail={(name, 'SDCRC'): 1})  # ese crc si ha llegado
        self.assertIn('no es lo que se mando', out)
        self.assertEqual(self.board.log[1:], [f'SDCRC {name}'])

    def test_solo_cuadra_con_crc_tamano_y_done(self):
        for what, dice, veces in (('sin DONE', 'no se ha podido comprobar', 3), ('con ERR', 'no puede leer', 3),
                                  ('tamano', 'no es lo que se mando', 1)):
            with self.subTest(what=what):
                out, code = self.run_tool(self.file('trip01.bin'), fail={('mons/trip01.bin', 'SDCRC'): what})
                self.assertIn('1 de 1', code)
                self.assertIn(dice, out)
                self.assertEqual(self.board.log[1:], ['SDCRC mons/trip01.bin'] * veces)

    def test_si_la_placa_no_puede_leerlo_lo_dice(self):
        out, code = self.run_tool(self.file('trip01.bin'), fail={('mons/trip01.bin', 'SDCRC'): 'ERR'})
        self.assertIn('1 de 1', code)
        self.assertIn('no puede leer', out)
        self.assertNotIn('no contesta', out)

    def test_espera_el_ok_segun_el_tamano(self):
        big = self.file('p001.bin', 4 * 1024 * 1024)
        _, code = self.run_tool(big, delay={'OK': 18})
        self.assertIsNone(code)


if __name__ == '__main__':
    unittest.main(verbosity=2)
