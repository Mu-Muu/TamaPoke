#!/usr/bin/env python3
"""Envia los sprites empaquetados a la SD de la placa por USB.

  python3 tools/send_sd.py                  # envia tools/sdcard/mons/*.bin
  python3 tools/send_sd.py --port /dev/cu.usbmodem101
  python3 tools/send_sd.py --ls             # lista lo que hay en la SD
  python3 tools/send_sd.py --port P tools/sdcard/mons/m*.bin   # solo esos
  python3 tools/send_sd.py --dir voice/1a2b3c4d voces/*.wav     # a otra carpeta (las voces: tools/voice.py)

Los ficheros de los viajes (trips.bin y trip01.bin ... trip10.bin) se comprueban otra vez al acabar, y trips.bin
va siempre el ultimo: si falla algun tripNN.bin, no se manda.
"""
import argparse
import contextlib
import glob
import os
import re
import sys
import time
import zlib
import serial
try:
    from termios import error as TermiosError  # pyserial la deja salir al vaciar un puerto que ya no esta
except ImportError:  # Windows
    TermiosError = OSError

LIMIT = 8 * 1024 * 1024  # lo que acepta la placa (PUT_MAX en sdmon.cpp)
RETRIES = 3              # veces que se repite un fichero que falla
SETTLE = 6               # s: la placa tarda hasta 5 en dar por perdido el anterior
QUIET_MAX = 120          # s: lo mas que se espera a que se calle (medido: un LS a medias la tiene 48 sin atender)
ASKS = 3                 # veces que se pide el SDCRC si no contesta
INUTIL = ('! path', '! size', '! needcrc')  # repetirlo da lo mismo

def find_port():
    ports = glob.glob('/dev/cu.usbmodem*')
    if not ports:
        sys.exit("no encuentro la placa (/dev/cu.usbmodem*)")
    return ports[0]

def wait_line(ser, expect, timeout=10, seen=None):
    """Espera esa linea. False si llega ERR o se acaba el tiempo. seen: lista donde dejar las demas."""
    end = time.time() + timeout
    while time.time() < end:
        line = ser.readline().decode(errors='replace').strip()
        if not line:
            continue
        if line != '#':
            print(f"  placa: {line}")
        if line == expect:
            return True
        if line == 'ERR':
            if seen is not None:
                seen.append(line)
            return False
        if seen is not None:
            seen.append(line)
    return False

def wait_quiet(ser, quiet=SETTLE):
    """Espera a que la placa acabe lo que este diciendo (quiet s seguidos callada, y SETTLE en total) y devuelve
    lo que ha dicho. Entretanto no atiende ordenes, y las que le esperan acaban dentro de un fichero: si no se calla,
    no se le manda nada."""
    t0 = heard = time.time()
    said = []
    while time.time() - t0 < QUIET_MAX:
        if line := ser.readline():
            said.append(line.decode(errors='replace').strip())
            heard = time.time()
        elif time.time() - heard >= quiet and time.time() - t0 >= SETTLE:
            ser.reset_input_buffer()
            return said
    sys.exit("la placa no deja de hablar: desconectala, vuelve a conectarla y vuelve a ejecutarlo")

def read_back_time(size):
    """Lo que se le da a la placa para leer entero un fichero de la tarjeta."""
    return 20 + 5 * size / (1024 * 1024)

def accept_time(size):
    """Hasta el OK: si quedo algo a medias, antes lee varias veces lo que hay (mas o menos igual de grande)."""
    return 5 + 4 * size / (1024 * 1024)

def crc_of(path):
    crc = 0
    with open(path, 'rb') as f:
        while chunk := f.read(65536):
            crc = zlib.crc32(chunk, crc)
    return crc

@contextlib.contextmanager
def conexion(name):
    """Si se va el puerto a medias, dice en que fichero y acaba."""
    try:
        yield
    except (serial.SerialException, OSError, TermiosError) as e:
        sys.exit(f"se corto la conexion con la placa en {name} ({e}): vuelve a ejecutarlo")

def put(ser, path, name, size, crc, seen):
    """Un intento de mandar un fichero: None si falla; si no, si la placa lo ha comprobado (las viejas no).
    seen: lista donde dejar lo que dice la placa."""
    ser.write(f"PUT {name} {size}:{crc:08x}\n".encode())
    if not wait_line(ser, 'OK', accept_time(size), seen):
        print("   la placa no acepto el PUT")
        return None
    seen.append('OK')
    t0 = time.time()
    with open(path, 'rb') as f:
        while chunk := f.read(2048):
            ser.write(chunk)
            if not wait_line(ser, '#', 30, seen):  # el ack del bloque
                print("   fallo la transferencia")
                return None
    if not wait_line(ser, 'DONE', read_back_time(size), seen):
        print("   fallo la transferencia")
        return None
    print(f"   ok ({size / 1024 / max(0.01, time.time() - t0):.0f} KB/s)")
    return any('! crc ' in line for line in seen)  # delante puede haber algo que imprimiera el juego

def send(ser, path, name, size, crc, primero):
    """put(), repitiendo si puede servir. Si no va a entrar ningun fichero, acaba."""
    acepta, seen = False, []
    for n in range(RETRIES + 1):
        if n:
            print(f"   reintento {n} de {RETRIES}")
            said = wait_quiet(ser)
            if 'DONE' in said and 'ERR' not in seen:  # el de antes, que llego tarde
                return any('! crc ' in line for line in seen + said)
        seen = []
        checked = put(ser, path, name, size, crc, seen)
        if checked is not None:
            return checked
        if any('! nocard' in line for line in seen):  # solo se mira al arrancar
            sys.exit("la placa no tiene tarjeta: ponla bien, reinicia la placa y vuelve a ejecutarlo")
        if any(why in line for line in seen for why in INUTIL):
            return None
        acepta = acepta or 'OK' in seen
    if primero and not acepta:
        sys.exit(f"la placa no ha aceptado {name} ni una vez, y no se sigue: mira si es ese el puerto y si la "
                 "tarjeta esta bien puesta (hay que reiniciar la placa)")
    return None

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--port')
    ap.add_argument('--ls', action='store_true')
    ap.add_argument('--dir', default='mons', help='carpeta de la SD: mons (por defecto) o voice/<amigo>')
    ap.add_argument('files', nargs='*', help='solo estos .bin (por defecto, todo tools/sdcard/mons)')
    args = ap.parse_args()
    d = args.dir.strip('/')
    # antes de abrir el puerto: sin ficheros solo vale para mons (los sprites de siempre); con --dir
    # voice/<amigo> y sin *.wav se subian los 290 MB de sprites a esa carpeta
    if not args.ls and not args.files and d != 'mons':
        sys.exit(f"--dir {d}: di que ficheros subir (por ejemplo voces/*.wav)")

    port = args.port or find_port()
    print(f"puerto {port}")
    ser = serial.Serial(port, 115200, timeout=1)
    with conexion(port):
        wait_quiet(ser, 1)

    if args.ls:
        ser.write(b'LS\n' if d == 'mons' else f'LS /{d}\n'.encode())
        wait_line(ser, 'DONE', 5)
        return

    files = sorted(args.files) or sorted(glob.glob(os.path.join(os.path.dirname(__file__), 'sdcard', 'mons', '*.bin')))
    if not files:
        sys.exit("no hay .bin; ejecuta antes tools/pack_pmd.py")

    todos = [(path, f"{d}/{os.path.basename(path)}") for path in files]
    todos.sort(key=lambda t: t[1] == 'mons/trips.bin')  # el ultimo: dice que mapas hay en los demas
    fallos = 0
    paquetes_mal = []
    viajes = []  # los que hay que volver a comprobar
    sin_comprobar = False
    primero = True
    for path, name in todos:
        paquete = re.fullmatch(r'mons/trip(0[1-9]|10)\.bin', name)
        size = os.path.getsize(path)
        print(f"-> {name} ({size/1024:.0f} KB)")
        checked = None
        if name == 'mons/trips.bin' and paquetes_mal:
            print(f"   no se manda: no se pudo subir {', '.join(paquetes_mal)}")
        elif size > LIMIT:
            print(f"   demasiado grande: {size} bytes, y el tope son {LIMIT}")
        else:
            crc = crc_of(path)
            with conexion(name):
                checked = send(ser, path, name, size, crc, primero)
            primero = False
        if checked is None:
            fallos += 1
            if paquete:
                paquetes_mal.append(name)
        elif not checked:
            sin_comprobar = True
        elif paquete or name == 'mons/trips.bin':
            viajes.append((name, size, crc))

    for name, size, crc in viajes:
        print(f"comprobando {name}")
        hay = None
        for n in range(ASKS):
            seen = []
            with conexion(name):
                if n:
                    wait_quiet(ser)
                ser.reset_input_buffer()
                ser.write(f"SDCRC {name}\n".encode())
                done = wait_line(ser, 'DONE', read_back_time(size), seen)
            hay = done and next(filter(None, (re.search(r'([0-9a-f]{8} \d+)$', line) for line in seen)), None)
            if hay:
                break
        if not hay and 'ERR' in seen:
            print("   la placa no puede leer ese fichero de la tarjeta")
            fallos += 1
        elif not hay:
            print("   la placa no contesta: no se ha podido comprobar")
            fallos += 1
        elif hay[1] != f"{crc:08x} {size}":
            print("   lo que hay en la tarjeta no es lo que se mando")
            fallos += 1
    if sin_comprobar:
        print("firmware viejo: no se ha comprobado lo que quedo en la tarjeta")
    if fallos:
        sys.exit(f"{fallos} de {len(files)} no se subieron")
    print("listo")

if __name__ == '__main__':
    main()
