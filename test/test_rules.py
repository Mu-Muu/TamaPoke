#!/usr/bin/env python3
"""Reglas del firmware que se ven en el codigo fuente (las demas, en test_rules.cpp).

Miran el orden de las llamadas o quien llama a quien, no el texto exacto: si una regla deja de
encontrar lo que vigila tambien falla, para que alguien la ponga al dia.

  python3 test/test_rules.py
"""
import os
import re
import unittest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IDENT = re.compile(r'[A-Za-z_]\w*')
NO_FUNC = {'if', 'for', 'while', 'switch', 'catch', 'return', 'sizeof', 'defined'}


def limpia(src, textos=True):
    """Sin comentarios, y del mismo largo. textos=True: tampoco lo que va entre comillas."""
    def tapa(m):
        t = m.group(0)
        if t[0] == '/' or t.startswith('R"'):
            return re.sub(r'[^\n]', ' ', t)
        return t[0] + ' ' * (len(t) - 2) + t[-1] if textos else t
    return re.sub(r'//[^\n]*|/\*.*?\*/|R"(\w*)\(.*?\)\1"|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)+\'', tapa, src, flags=re.S)


def cierra(s, i):
    """La posicion del parentesis o llave que cierra el de s[i]."""
    n = 0
    for k in range(i, len(s)):
        n += (s[k] in '([{') - (s[k] in ')]}')
        if not n:
            return k
    raise AssertionError('sin cerrar: ' + s[i:i + 60])


def argumentos(s, i):
    """Los de la llamada que abre en s[i], separados por sus comas."""
    fin, out, ini, n, comillas = cierra(s, i), [], i + 1, 0, False
    for k in range(i + 1, fin):
        if s[k] == '"' and s[k - 1] != '\\':
            comillas = not comillas
        if comillas:
            continue
        n += (s[k] in '([{') - (s[k] in ')]}')
        if s[k] == ',' and not n:
            out.append(s[ini:k].strip())
            ini = k + 1
    return out + [s[ini:fin].strip()] if s[i + 1:fin].strip() else []


class Func:
    def __init__(self, fichero, nombre, linea, cuerpo):
        self.fichero, self.nombre, self.linea, self.cuerpo = fichero, nombre, linea, cuerpo

    def __repr__(self):
        return f'{self.fichero}:{self.linea} {self.nombre}'


def funciones(fichero, s):
    out = []
    for m in re.finditer(r'([A-Za-z_]\w*(?:::~?\w+)?)\s*\(', s):
        if m.group(1) in NO_FUNC:
            continue
        try:
            fin = cierra(s, m.end() - 1)
        except AssertionError:
            continue
        a = re.match(r'\s*(?:const\s*|override\s*|noexcept\s*)*\{', s[fin + 1:])
        if a:
            ini = fin + a.end()
            out.append(Func(fichero, m.group(1), s.count('\n', 0, m.start()) + 1, s[ini:cierra(s, ini) + 1]))
    return out


def condiciones(cuerpo, pos):
    """Las de los if (...) { } dentro de los que esta pos."""
    out = []
    for m in re.finditer(r'\bif\s*\(', cuerpo[:pos]):
        fin = cierra(cuerpo, m.end() - 1)
        a = re.match(r'\s*\{', cuerpo[fin + 1:])
        if a and fin + a.end() < pos < cierra(cuerpo, fin + a.end()):
            out.append(re.sub(r'\s+', '', cuerpo[m.end():fin]))
    return out


def exige(cuerpo, pos):
    """Lo que se cumple seguro en pos: los trozos unidos por && de esos if."""
    out = []
    for c in condiciones(cuerpo, pos):
        n, ini, trozos = 0, 0, []
        for k, x in enumerate(c):
            n += (x in '([{') - (x in ')]}')
            if not n and c[k:k + 2] == '||':
                trozos = []
                break
            if not n and c[k:k + 2] == '&&':
                trozos.append(c[ini:k])
                ini = k + 2
        else:
            trozos.append(c[ini:])
        out += trozos
    return out


class Reglas(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.src, cls.limpio, cls.funcs = {}, {}, []
        for f in sorted(os.listdir(ROOT)):
            # config_private.h es de cada uno: ni se abre
            if f.endswith(('.ino', '.cpp', '.h')) and f != 'config_private.h':
                with open(os.path.join(ROOT, f), encoding='utf-8') as fh:
                    cls.src[f] = fh.read()
                cls.limpio[f] = limpia(cls.src[f])
        for f, s in cls.limpio.items():
            cls.funcs += funciones(f, s)
        cls.libres = {}
        for fn in cls.funcs:
            if '::' not in fn.nombre:
                cls.libres.setdefault(fn.nombre, []).append(fn)

    def func(self, nombre):
        fs = [f for f in self.funcs if f.nombre == nombre]
        self.assertEqual(len(fs), 1, f'{nombre}: se esperaba una sola funcion con ese nombre')
        return fs[0]

    def lleva(self, s, patron, msg):  # sin volcar el codigo entero, como assertRegex
        self.assertTrue(re.search(patron, s), msg)

    def con(self, patron):
        """Las funciones que llevan ese patron: tiene que haber alguna."""
        fs = [f for f in self.funcs if re.search(patron, f.cuerpo)]
        self.assertTrue(fs, f'ya no hay nada con {patron}: hay que poner al dia esta regla')
        return fs

    def llega(self, fichero, codigo, malo, salvo=()):
        """El camino de llamadas desde ese trozo hasta algo que cumpla malo, o None. Tambien las funciones que
        solo se nombran (se dan para que las llame otro); los metodos (x.f()), no. Por las de salvo no se sigue."""
        cola, visto = [(fichero, codigo, [])], set()
        while cola:
            f, s, camino = cola.pop(0)
            m = malo.search(s)
            if m:
                return ' -> '.join(camino + [m.group(0)])
            for m in IDENT.finditer(s):
                n = m.group(0)
                if n not in self.libres or n in salvo or re.search(r'(\.|->|::)\s*$', s[max(0, m.start() - 4):m.start()]):
                    continue
                cand = [x for x in self.libres[n] if x.fichero == f] or self.libres[n]
                for x in cand:
                    if id(x) not in visto:
                        visto.add(id(x))
                        cola.append((x.fichero, x.cuerpo, camino + [n]))
        return None

    # ---------- textos ----------
    def test_los_argumentos_de_cada_texto_cuadran_con_su_formato(self):
        with open(os.path.join(ROOT, 'test', 'test_i18n.cpp'), encoding='utf-8') as fh:
            tabla = dict(re.findall(r'\{\s*(S_\w+),\s*"([^"]*)"\s*\}', fh.read()))
        self.assertGreater(len(tabla), 80, 'no se encontro EXPECTED en test_i18n.cpp')
        vistas = 0
        for f, src in self.src.items():
            s = limpia(src, textos=False)
            for m in re.finditer(r'\bsnprintf\s*\(', s):
                a = argumentos(s, m.end() - 1)
                t = re.fullmatch(r'T\((.*)\)', a[2], re.S) if len(a) > 2 else None
                ids = re.findall(r'\bS_[A-Z0-9_]+\b', t.group(1)) if t else []
                if not ids or '[' in t.group(1) or '+' in t.group(1):  # el texto viene en una variable: no se sabe cual
                    continue
                vistas += 1
                donde = f'{f}:{s.count(chr(10), 0, m.start()) + 1}'
                for sid in ids:
                    pide = [x for x in tabla.get(sid, '').split(',') if x]
                    self.assertEqual(len(a) - 3, len(pide), f'{donde}: {sid} pide {pide} y se le da {a[3:]}')
                    for p, arg in zip(pide, a[3:]):
                        # solo lo que se ve sin duda en la llamada
                        texto = re.match(r'"|T\(|\w*[nN]ame\(', arg)
                        numero = re.match(r'\d|\((unsigned|long|int|u?int\d+_t)\b[^()]*\)', arg)
                        self.assertFalse(numero if p == '%s' else texto, f'{donde}: {sid} pide {p} y se le da {arg}')
        self.assertGreater(vistas, 80, 'el patron de snprintf ya no encuentra las llamadas')

    # ---------- partida, granja y copia ----------
    def test_se_guarda_el_nuevo_antes_de_quitar_el_viejo(self):
        # el orden del intercambio con un amigo lo prueba test_friend.cpp
        f = self.func('farmSwapIn')
        quita = [m.start() for m in re.finditer(r'\bfarmTake\s*\(', f.cuerpo)]
        self.assertTrue(quita)
        antes = 0
        for q in quita:  # cada una, despues de guardar al que entra, o porque era el mismo
            self.lleva(f.cuerpo[antes:q], r'\b(importRec|sameMon)\s*\(', f'{f}: se quita antes de guardar')
            antes = q + 1
        self.assertLess(f.cuerpo.index('farmPut('), f.cuerpo.rindex('importRec('), f'{f}: el de ahora, a la granja lo primero')
        for fin in (r'\bpet\.commitHatch\s*\(', r'\bpet\.startCollect\s*\('):  # deja de ser el compañero
            for f in self.con(fin):
                if f.nombre == 'handleSerial':  # ordenes de prueba
                    continue
                self.lleva(f.cuerpo[:re.search(fin, f.cuerpo).start()], r'\bfarmPut\s*\(', f'{f}: antes hay que guardarlo')

    # lo que NO va en la copia, y por que. Un espacio nuevo tiene que ir aqui o en NS (backup.cpp)
    SIN_COPIA = {
        'clk': 'si la hora de esta placa es de fiar',
        'wifi': 'las claves del wifi no salen de la placa (backup.h)',
        'place': 'la ciudad y su desfase: se ponen con el wifi',
        'phone': 'el codigo del movil de esta placa',
        'ptimer': 'descanso y codigo de los padres: restaurar una copia no los quita ni los devuelve',
        'diag': 'diagnostico de los arranques',
        'nvs.net80211': 'del ESP-IDF',
    }

    def test_todo_lo_que_se_guarda_va_en_la_copia_o_se_dice_por_que_no(self):
        ns = set(re.findall(r'"([^"]+)"', re.search(r'\bNS\[\]\s*=\s*\{([^}]*)\}', self.src['backup.cpp']).group(1)))
        usados = {}
        for f, src in self.src.items():
            for n in re.findall(r'(?:\.begin|\bnvs_open)\s*\(\s*"([^"/]+)"', limpia(src, textos=False)):
                usados.setdefault(n, f)
        self.assertLessEqual({'tamapoke', 'mail', 'wifi'}, set(usados))
        for n, f in usados.items():
            self.assertTrue((n in ns) != (n in self.SIN_COPIA), f'"{n}" ({f}): o en NS de backup.cpp o en SIN_COPIA, y solo en uno')

    def test_blobRepair_va_antes_que_la_nvs_y_las_tareas(self):
        s = self.func('setup').cuerpo
        self.assertEqual(s.count('blobRepair('), 1)
        antes = s[:s.index('blobRepair(')]
        self.assertEqual(antes.count('{') - antes.count('}'), 1, 'blobRepair() tiene que correr siempre')
        mal = self.llega('TamaPoke.ino', antes, re.compile(r'\b(Preferences|prefs|nvs_\w+|xTaskCreate\w*|pet\s*\.\s*begin)\b'))
        self.assertIsNone(mal, 'antes de blobRepair() ya se usa la NVS o hay otra tarea')

    def test_volver_a_arrancar_por_no_leer_no_se_repite_sin_fin(self):
        s = self.limpio['TamaPoke.ino']
        self.lleva(s, r'\bpet\.begin\(\);\s*if\s*\(\(pet\.frozen \|\| pet\.aMedias\(\)\) && esp_reset_reason\(\) != ESP_RST_SW\) \{[^}]*\bESP\.restart\(\);',
                   'solo si no se viene ya de un reinicio')

    def test_una_partida_nueva_no_pisa_la_unica_copia(self):
        n = 0
        for f in self.con(r'\bbackupSave\s*\('):
            if f.nombre in ('handleSerial', 'clockTap'):  # a mano, si
                continue
            for m in re.finditer(r'\bbackupSave\s*\(', f.cuerpo):
                n += 1
                seguro = exige(f.cuerpo, m.start())
                self.assertIn('!pet.awaitingStarter()', seguro, f'{f}: aun eligiendo inicial')
                minimo = [int(x.group(1)) for c in seguro for x in [re.fullmatch(r'pet\.registeredCount\(\)>=(\d+)', c)] if x]
                self.assertTrue(minimo and max(minimo) >= 2, f'{f}: con solo el inicial en la Pokedex')
                self.assertIn('!backupPending()', seguro, f'{f}: con la partida a medio restaurar')
        self.assertGreater(n, 0, 'ya no se encuentra la copia de cada dia')

    def test_al_restaurar_la_red_para_y_nada_se_guarda_hasta_reiniciar(self):
        guarda = re.compile(r'\b(Preferences|blobPut|nvs_set_\w+)\b|\.\s*(save|flushSave|markDirty|put\w+)\s*\(')
        fin = self.func('restartRestored')
        r = re.search(r'\bESP\s*\.\s*restart\s*\(', fin.cuerpo)
        self.assertTrue(r, 'restartRestored() tiene que reiniciar')
        # al mover la hora, el descanso de los padres (playtimer.cpp) guarda lo que le queda: solo toca su espacio, que no va en la copia
        pt = limpia(self.src['playtimer.cpp'], textos=False)
        self.lleva(pt, r'#define PT_NS "ptimer"', 'el espacio del descanso')
        self.assertIn('ptimer', self.SIN_COPIA)
        self.assertEqual(set(re.findall(r'(?:\.begin|\bnvs_open)\s*\(\s*([^,)]+)', pt)), {'PT_NS'}, 'playtimer.cpp solo escribe en lo suyo')
        self.assertIsNone(self.llega(fin.fichero, fin.cuerpo[:r.start()], guarda, salvo=('playTimerBegin', 'playTimerClockMoves')), 'se guarda encima de lo restaurado')
        # la que dejo a medias un corte: al arrancar, antes de que haya otra tarea, y reinicia
        s = self.func('setup').cuerpo
        m = re.search(r'\bif\s*\(\s*backupResume\s*\(\s*\)\s*\)\s*restartRestored\s*\(\s*\)\s*;', s)
        self.assertTrue(m, 'setup() tiene que acabar la restauracion que quedo a medias')
        self.assertIsNone(re.search(r'\b(netBegin|mailBegin|guestBegin|xTaskCreate\w*)\s*\(', s[:m.start()]), 'antes que la red y el correo')
        self.lleva(s[:m.start()], r'\brtcBegin\s*\(', 'restartRestored() mira el reloj')
        self.assertIsNone(re.search(r'\bfarmLoad\s*\(', s[:m.start()]), 'la granja se lee ya con la partida entera')
        self.lleva(s, r'\bif\s*\(\s*backupPending\s*\(\s*\)\s*\)\s*toast\s*\(', 'que se vea si no se pudo')
        self.assertEqual([f.nombre for f in self.con(r'\bbackupResume\s*\(')], ['setup'])
        n = 0
        for f in self.con(r'\bbackupRestore\s*\('):
            if f.nombre == 'backupResume':
                continue
            n += 1
            s = f.cuerpo
            m = re.search(r'\bif\s*\(\s*backupRestore\s*\(\s*\)\s*\)\s*\{', s)
            self.assertTrue(m, f'{f}: se esperaba if (backupRestore()) {{ ... }}')
            self.lleva(s[:m.start()], r'\bnetRadioTake\s*\(', f'{f}: la tarea de red puede escribir en la NVS')
            self.assertNotIn('netRadioGive', s[:m.start()], f'{f}: se suelta la red antes de restaurar')
            bien = s[m.end():cierra(s, m.end() - 1)]
            r = re.search(r'\brestartRestored\s*\(', bien)
            self.assertTrue(r, f'{f}: despues de restaurar hay que reiniciar')
            self.assertIsNone(self.llega(f.fichero, bien[:r.start()], guarda), f'{f}: se guarda encima de lo restaurado')
        self.assertGreater(n, 0)

    def test_un_regalo_no_se_pierde_entre_la_mochila_y_el_correo(self):
        """El orden de las escrituras: con un corte en medio, mejor uno de mas que uno de menos."""
        def orden(f, desde, *pasos):
            s = f.cuerpo[f.cuerpo.index(desde):]
            i = 0
            for p in pasos:
                m = re.compile(p).search(s, i)
                self.assertTrue(m, f'{f}: despues de {desde} se esperaba {" y luego ".join(pasos)}')
                i = m.end()
        manda = [f for f in self.con(r'\bbag\s*\[\s*muItem\s*\]\s*--')]
        self.assertEqual(len(manda), 1)
        orden(manda[0], 'mailSend', r'\bmailSend\s*\(', r'\bbag\s*\[\s*muItem\s*\]\s*--', r'\bflushSave\s*\(')
        self.assertNotRegex(manda[0].cuerpo[:manda[0].cuerpo.index('mailSend')], r'\bbag\s*\[[^\]]*\]\s*--')
        n = 0
        for f in self.con(r'\bmailPopArrivalId\s*\('):
            if 'pet.give' in f.cuerpo:
                n += 1
                orden(f, 'pet.give', r'\bgive\s*\(', r'\bflushSave\s*\(', r'\bmailPopArrivalId\s*\(')
                self.assertRegex(f.cuerpo, r'\bsinBolsa\(\)', f'{f}: si la mochila no se puede guardar, que espere')
        self.assertGreater(n, 0)
        for f in self.con(r'\bmailTakeRefund\s*\('):
            if f.fichero.endswith('.ino'):
                self.assertRegex(f.cuerpo, r'!pet\.sinBolsa\(\) && mailTakeRefund')
                orden(f, 'mailTakeRefund', r'\bgive\s*\(', r'\bflushSave\s*\(', r'\bmailTick\s*\(')

    def test_la_ficha_se_borra_con_el_companero_ya_guardado(self):
        cambia = [f for f in self.con(r'\bfarmTake\s*\(') if f.nombre == 'farmSwapIn']
        self.assertEqual(len(cambia), 1)
        for m in re.finditer(r'\bimportRec\s*\(sale\);\s*', cambia[0].cuerpo):
            self.assertTrue(cambia[0].cuerpo[m.end():].startswith('if (pet.guardado())'), cambia[0])

    # ---------- tarjeta, red y chips ----------
    def test_la_tarjeta_no_se_formatea_nunca(self):
        n = 0
        for f, s in self.limpio.items():
            for m in re.finditer(r'\bSD_MMC\s*\.\s*begin\s*\(', s):
                n += 1
                a = argumentos(s, m.end() - 1)
                self.assertTrue(len(a) < 3 or a[2] == 'false', f'{f}: SD_MMC.begin formatea si no monta')
            self.assertFalse(re.search(r'\b(f_mkfs|esp_vfs_fat_sdcard_format)\b', s), f)
        self.assertGreater(n, 0)

    def test_la_tarea_de_red_no_usa_el_i2c(self):
        f = self.func('netTask')
        i2c = re.compile(r'\b(rtcEpoch|rtcSetEpoch)\s*\(|\b(Wire|rtc|pmu|imu|touch)\s*\.\s*\w+')
        self.assertIsNone(self.llega(f.fichero, f.cuerpo, i2c), 'el I2C es del bucle principal (walltime.h)')

    def test_las_respuestas_http_no_se_leen_con_getString(self):
        n = 0
        for f, s in self.limpio.items():
            for v in set(re.findall(r'\bHTTPClient\s*[&*]?\s*(\w+)', s)):
                n += 1
                self.assertFalse(re.search(r'\b' + v + r'\s*(\.|->)\s*getString\s*\(', s), f'{f}: {v}.getString(): el perro guardian reinicia la placa')
        self.assertGreater(n, 0)

    def test_ninguna_lectura_i2c_pasa_de_32_bytes(self):
        n = 0
        for f in self.funcs:
            for m in re.finditer(r'\b(requestFrom|imuReg)\s*\(', f.cuerpo):
                a = argumentos(f.cuerpo, m.end() - 1)
                if f.nombre == 'imuReg':  # el largo se lo dan: se mira en quien la llama
                    continue
                n += 1
                largo = a[1] if m.group(1) == 'requestFrom' else a[2]
                if not largo.isdigit():  # calculado: como mucho, lo que mide donde se deja
                    d = re.search(r'\buint8_t\s+' + re.escape(a[1]) + r'\[(\d+)\]', f.cuerpo)
                    self.assertTrue(d, f'{f}: no se sabe cuanto lee ({largo})')
                    largo = d.group(1)
                self.assertLessEqual(int(largo), 32, f'{f}: mas de 32 bytes de golpe por I2C')
        self.assertGreater(n, 3)

    def test_con_la_radio_o_el_sonido_no_se_duerme(self):
        for f in self.con(r'\besp_light_sleep_start\s*\('):
            for m in re.finditer(r'\besp_light_sleep_start\s*\(', f.cuerpo):
                seguro = exige(f.cuerpo, m.start())
                for c in ('lightSleepAllowed(c)', '!linkActive()', '!audioBusy()', '!netRadioOn()'):
                    self.assertIn(c, seguro, f'{f}: se duerme sin mirar {c}')
                self.lleva(f.cuerpo[:m.start()], r'\bnetSleepTake\s*\(', f'{f}: se duerme sin coger la radio (netSleepTake)')

    # ---------- reloj ----------
    def test_la_hora_solo_se_cambia_avisando_al_descanso(self):
        pone = r'\brtcSetEpoch\s*\('
        self.assertEqual(sorted(f.nombre for f in self.con(pone)), ['rtcMoveTo', 'setup'], 'con rtcMoveTo(), que avisa al descanso')
        s = self.func('setup').cuerpo
        self.assertEqual(len(re.findall(pone, s)), 1, 'solo la siembra de cuando no hay hora')
        self.assertLess(re.search(pone, s).start(), re.search(r'\bplayTimerBegin\s*\(', s).start(), 'antes de leer el descanso')
        s = self.func('rtcMoveTo').cuerpo
        self.assertLess(s.index('playTimerClockMoves('), s.index('rtcSetEpoch('), 'el aviso, antes de cambiarla')

    def test_los_plazos_no_se_comparan_a_pelo_con_millis(self):
        # millis() da la vuelta a los 49,7 dias: timeLeft(x) o (int32_t)(now - x) (pet.h). Plazo: lo que se pone con
        # x = millis() + ... o x = now + ...; los de segundos (constantes _S y _SECS) son horas de verdad
        reloj = r'(?:millis\(\)|\bnow\b)'
        plazos = set()
        for s in self.limpio.values():
            for m in re.finditer(r'(\w+)(?:\[\w+\])?\s*=\s*' + reloj + r'\s*\+([^;]*);', s):
                if not re.search(r'\w_(S|SECS)\b', m.group(2)):
                    plazos.add(m.group(1))
        self.assertGreater(len(plazos), 20, 'el patron de los plazos ya no los encuentra')
        lado = r'(?:\w+(?:\.|->))*(\w+)\b(?!\s*[(.\[]|->)'
        for f, s in self.limpio.items():
            for m in re.finditer(reloj + r'\s*[<>]=?\s*' + lado + r'|(?<![-+*/.\w>])' + lado + r'\s*[<>]=?\s*' + reloj, s):
                if (m.group(1) or m.group(2)) in plazos:
                    self.fail(f'{f}:{s.count(chr(10), 0, m.start()) + 1}: {m.group(0)}: con timeLeft() (pet.h)')


if __name__ == '__main__':
    unittest.main()
