// Tests de web/sendmaps.js con una placa de mentira (contesta como sdmon.cpp) y un reloj que salta solo hasta lo
// siguiente que tenga que pasar: ni puerto, ni navegador, ni esperas.
//
//   node --test test/test_sendmaps.mjs
import test from 'node:test';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { crc32 } from 'node:zlib';

const web = name => readFileSync(new URL('../web/' + name, import.meta.url), 'utf8');
const { fetchMaps, sendMaps, setupMaps } = await import('data:text/javascript,' + encodeURIComponent(web('sendmaps.js')));

const hex = data => crc32(data).toString(16).padStart(8, '0');
const file = (name, size = 5000) => {
  const data = Uint8Array.from({ length: size }, (_, i) => (i * 7 + name.charCodeAt(5)) % 251);
  return { name, size, crc: hex(data), data };
};
const NAMES = ['trip01.bin', 'trip02.bin', 'trip03.bin', 'trips.bin'];
const FILES = NAMES.map(n => file(n));

class Clock {
  t = 0;
  timers = [];
  now = () => this.t;
  after = (ms, fn) => {
    const timer = { at: this.t + ms, fn };
    this.timers.push(timer);
    return () => { this.timers = this.timers.filter(x => x !== timer); };
  };
  async run(promise) {
    let done = false;
    promise.then(() => { done = true; }, () => { done = true; });
    for (;;) {
      await new Promise(setImmediate);  // que acabe todo lo que no espera a nada
      if (done) return promise;
      assert.ok(this.timers.length, 'se ha quedado colgado');
      const next = this.timers.reduce((a, b) => b.at < a.at ? b : a);
      this.timers = this.timers.filter(x => x !== next);
      this.t = Math.max(this.t, next.at);
      next.fn();
    }
  }
}

// Con la forma de SerialPort. Opciones:
//   has: lo que hay ya en la tarjeta    old: programa viejo, sin SDCRC    nocard: sin tarjeta    busy: no se abre
//   faults: { fichero: lo que pasa en cada intento, o siempre si es un texto }    mute: { fichero: SDCRC sin contestar }
//   says: { fichero: lo que contesta a cada SDCRC, en vez de lo que hay }    hurts: { fichero: el otro que se estropea al
//   guardarlo }    stuck: 'cancel', 'write' o 'close', lo que no acaba nunca    talkMute: como talk, si no contesta al SDCRC
//   talk: segundos que sigue hablando al conectar    talkAfter: igual, tras cada ERR de un PUT
//   noise: el juego imprime cosas por medio    glue: lo que sale pegado delante del crc
//   pieces: cada linea llega en varias veces    delay: { linea: ms que tarda }
class FakePort {
  constructor(clock, o = {}) {
    Object.assign(this, { clock, o, card: { ...o.has }, log: [], puts: [], asks: [], early: 0, at: 0, talkEnd: 0, tries: {} });
    this.buf = new Uint8Array();
    this.readable = this.writable = null;
  }

  async open(options) {
    this.opens = (this.opens ?? 0) + 1;
    if (this.o.busy) throw new DOMException('Failed to open serial port.', 'NetworkError');
    this.options = options;
    const never = what => this.o.stuck === what ? new Promise(() => {}) : undefined;
    this.readable = new ReadableStream({ start: c => { this.out = c; }, cancel: () => never('cancel') });
    this.writable = new WritableStream({ write: chunk => never('write') ?? this.rx(chunk) });
    if (this.o.talk) this.chatter(this.o.talk);
  }

  async close() {
    if (this.readable?.locked || this.writable?.locked) throw new TypeError('locked');
    this.closed = true;
    if (this.o.stuck === 'close') await new Promise(() => {});
  }

  setSignals() { assert.fail('no se tocan DTR ni RTS: reinicia la placa'); }

  unplug() {
    this.out.error(new DOMException('The device has been lost.', 'NetworkError'));
    this.readable = this.writable = this.out = null;
  }

  // mientras habla no atiende: lo que le llegue se pierde
  chatter(seconds) {
    this.talkEnd = this.clock.t + seconds * 1000;
    for (let ms = 0; ms <= seconds * 1000; ms += 500) this.clock.after(ms, () => this.emit('p001.bin 1234\r\n'));
  }

  emit(text) { this.out?.enqueue(new TextEncoder().encode(text)); }

  say(...lines) {
    for (const line of lines) {
      const text = (this.o.noise ? 'wifi: conectado\r\n' : '') + line + '\r\n';
      this.at = Math.max(this.at, this.clock.t) + (this.o.delay?.[line] ?? 0);
      for (const s of this.o.pieces ? text.match(/[^]{1,2}/g) : [text]) {
        if (this.o.pieces) this.at += 5;
        if (this.at > this.clock.t) this.clock.after(this.at - this.clock.t, () => this.emit(s));
        else this.emit(s);
      }
    }
  }

  rx(chunk) {
    if (!this.out) throw new DOMException('The device has been lost.', 'NetworkError');
    this.first ??= this.clock.t;
    if (this.clock.t <= this.talkEnd && this.talkEnd) { this.early++; return; }
    assert.ok(chunk.length <= 2048);
    this.buf = Uint8Array.from([...this.buf, ...chunk]);
    while (this.put ? this.block() : this.command());
  }

  command() {
    const end = this.buf.indexOf(10);
    if (end < 0) return false;
    const line = new TextDecoder().decode(this.buf.subarray(0, end));
    this.buf = this.buf.slice(end + 1);
    this.log.push(line);
    const [verb, path, num] = line.split(' ');
    const name = path?.replace('mons/', '');
    if (verb === 'PUT') this.start(name, num);
    else if (verb === 'SDCRC' && !this.o.old) this.sdcrc(name);
    return true;
  }

  sdcrc(name) {
    this.asks.push({ name, at: this.clock.t });
    if (this.o.mute?.[name]) {
      this.o.mute[name]--;
      if (this.o.talkMute) this.chatter(this.o.talkMute);
      return;
    }
    const says = this.o.says?.[name]?.shift();
    if (says) return this.say(...says);
    const data = this.o.nocard ? null : this.card[name];
    if (!data) this.say('ERR');
    else this.say(`${this.o.glue ?? ''}${hex(data)} ${data.length}`, 'DONE');
  }

  start(name, num) {
    const [size, crc] = num.split(':');
    const n = this.tries[name] = (this.tries[name] ?? 0) + 1;
    this.puts.push({ name, at: this.clock.t });
    const faults = this.o.faults?.[name] ?? [];
    const what = typeof faults === 'string' ? faults : faults[n - 1];
    if (this.o.nocard) return this.fail('! nocard');
    if (what === 'ERR') return this.fail();
    if (what === 'stray') return this.say('ERR', 'DONE');
    if (what === 'dead') return;
    if (what?.startsWith('! ') && what !== '! write') return this.fail(what);
    this.put = { name, size: +size, crc, data: [], what };
    this.say('OK');
    this.wait();
  }

  fail(...why) {
    this.put = null;
    this.say(...why, 'ERR');
    if (this.o.talkAfter) this.chatter(this.o.talkAfter);
  }

  wait() {  // 5 s sin nada desde que contesto, y lo da por perdido
    this.stop?.();
    this.stop = this.clock.after(Math.max(0, this.at - this.clock.t) + 5000, () => this.fail('! timeout'));
  }

  block() {
    const p = this.put;
    const want = Math.min(2048, p.size - p.data.length);
    if (this.buf.length < want) return false;
    const block = this.buf.subarray(0, want);
    this.buf = this.buf.slice(want);
    this.stop();
    if (p.data.length) {  // en el segundo bloque
      if (p.what === 'unplug') { this.unplug(); return false; }
      if (p.what === '! write') { this.fail('! write'); return false; }
      if (p.what === 'silent') { this.put = null; return false; }
      if (p.what === 'lose') { p.what = ''; this.wait(); return false; }
      if (p.what === 'overrun') {  // se lleno el buffer del navegador: error, y otro readable
        p.what = '';
        this.emit('media lin');
        this.out.error(new DOMException('Buffer overrun', 'BufferOverrunError'));
        this.readable = new ReadableStream({ start: c => { this.out = c; } });
      }
    }
    p.data.push(...block);
    if (p.what === 'late') {  // mas de lo que se espera el #
      p.what = '';
      this.at = this.clock.t + 35500;
    }
    this.say('#');
    if (p.data.length < p.size) { this.wait(); return true; }
    this.put = null;
    const data = Uint8Array.from(p.data);
    if (hex(data) !== p.crc) { this.fail('! verify ' + hex(data)); return false; }
    if (p.what === 'rot') data[9] ^= 1;  // dice que bien, y en la tarjeta queda otra cosa
    this.card[p.name] = data;
    const other = this.o.hurts?.[p.name];
    if (other) this.card[other] = this.card[other].with(3, 99);
    if (p.what === 'slow') this.at = this.clock.t + 21000;  // mas de lo que se espera el DONE
    this.say('! crc ' + p.crc, 'DONE');
    return true;
  }
}

async function send(o, files = FILES, cut = null) {
  const clock = new Clock();
  const port = new FakePort(clock, o);
  const steps = [], marks = [];
  const code = await clock.run(sendMaps(port, files, (step, at) => steps.push({ step, ...at }), clock, cut,
    name => marks.push(name)));
  if (port.options) assert.ok(port.closed, 'el puerto se queda abierto');
  for (const line of port.log) assert.match(line, /^(SDCRC mons\/(trip(\d\d|s)\.bin)?|PUT mons\/trip(\d\d|s)\.bin \d+:[0-9a-f]{8})$/);
  return { code, port, steps, marks, clock, puts: port.puts.map(p => p.name) };
}
const complete = port => assert.deepEqual(port.card, Object.fromEntries(FILES.map(f => [f.name, f.data])));
const crcLine = (f, size = f.size) => `${f.crc} ${size}`;
const having = (...names) => Object.fromEntries(FILES.filter(f => names.includes(f.name)).map(f => [f.name, f.data]));

test('normal: llega todo, se comprueba y se cierra', async () => {
  const { code, port, puts, steps } = await send({});
  assert.equal(code, 'ok');
  complete(port);
  assert.deepEqual(puts, NAMES);
  assert.equal(port.options.baudRate, 115200);
  assert.deepEqual([...new Set(steps.map(s => s.step))], ['check', 'send', 'verify']);
});

test('B1: al conectar, espera a que la placa acabe de hablar', async () => {
  const { code, port } = await send({ talk: 48 });
  assert.equal(code, 'ok');
  assert.equal(port.early, 0, 'le ha hablado antes de tiempo');
  assert.ok(port.first >= 49000 && port.first < 49100, `${port.first}`);
});

test('B1: si no se calla en 120 s, no se le manda nada mas', async () => {
  const { code, port } = await send({ talk: 125 });
  assert.equal(code, 'failed');
  assert.equal(port.first, undefined);
  const again = await send({ faults: { 'trip01.bin': ['ERR'] }, talkAfter: 125 });
  assert.equal(again.code, 'failed');
  assert.deepEqual(again.puts, ['trip01.bin']);
});

test('B1: antes de repetir, 6 s seguidos callada', async () => {
  const faults = { 'trip01.bin': ['ERR'] };
  let { code, port } = await send({ faults });
  assert.equal(code, 'ok');
  assert.ok(port.puts[1].at - port.puts[0].at >= 6000);
  ({ code, port } = await send({ faults, talkAfter: 48 }));
  assert.equal(code, 'ok');
  assert.equal(port.early, 0, 'le ha hablado antes de tiempo');
  assert.equal(port.puts[1].at - port.puts[0].at, 54000);
  // contesta cuando ya no se la esperaba (a los 35,5 s), y 5 s despues lo da por perdido
  ({ code, port } = await send({ faults: { 'trip01.bin': ['late'] } }));
  assert.equal(code, 'ok');
  assert.equal(port.puts.length, 5);
  assert.equal(port.puts[1].at - port.puts[0].at, 35500 + 5000 + 6000);
});

test('B1: antes de volver a preguntar, tambien', async () => {
  for (const name of ['', 'trip01.bin']) {
    const { code, port } = await send({ mute: { [name]: 1 }, talkMute: 40 });
    assert.equal(code, 'ok');
    assert.equal(port.early, 0, 'le ha hablado antes de tiempo');
    const [one, two] = port.asks.filter(a => a.name === name);
    assert.equal(two.at - one.at, 46000);
  }
});

test('B2: el programa viejo no contesta: se pregunta 3 veces y no se manda nada', async () => {
  const { code, port, clock } = await send({ old: true });
  assert.equal(code, 'old');
  assert.deepEqual(port.log, Array(3).fill('SDCRC mons/'));
  assert.equal(clock.t, 1000 + 3 * 3000 + 2 * 6000);
});

test('B2: si contesta a la tercera, es el nuevo', async () => {
  for (const name of ['', 'trip01.bin']) {
    const { code, port } = await send({ mute: { [name]: 2 } });
    assert.equal(code, 'ok');
    complete(port);
  }
  // si luego deja de contestar, no es que sea viejo
  assert.equal((await send({ mute: { 'trip01.bin': 9 } })).code, 'failed');
});

test('B3: lo que ya esta igual no se manda', async () => {
  assert.deepEqual((await send({ has: having('trip01.bin', 'trip03.bin') })).puts, ['trip02.bin', 'trips.bin']);
  const all = await send({ has: having(...NAMES) });
  assert.equal(all.code, 'ok');
  assert.deepEqual(all.puts, []);
  // uno del mismo tamano y otro contenido no es igual
  const other = FILES[1].data.with(3, 99);
  assert.deepEqual((await send({ has: { ...having(...NAMES), 'trip02.bin': other } })).puts, ['trip02.bin']);
  // ni con el mismo crc y otro tamano
  const says = { 'trip02.bin': [[crcLine(FILES[1], 4999), 'DONE']] };
  assert.deepEqual((await send({ has: having(...NAMES), says })).puts, ['trip02.bin']);
});

test('B3: solo es igual con el crc, el tamano y DONE en la misma respuesta', async () => {
  const has = having(...NAMES);
  const [f] = FILES;
  // a medias: se pregunta otra vez
  for (const half of [[crcLine(f)], ['DONE']]) {
    const { code, port, puts } = await send({ has, says: { [f.name]: [half] } });
    assert.equal(code, 'ok');
    assert.deepEqual(puts, []);
    assert.equal(port.asks.filter(a => a.name === f.name).length, 3);
    // y si nunca llega entera, no esta bien: ni antes de mandar ni al final
    assert.equal((await send({ has, says: { [f.name]: [half, half, half] } })).code, 'failed');
    assert.equal((await send({ has, says: { [f.name]: [[crcLine(f), 'DONE'], half, half, half] } })).code, 'failed');
  }
  assert.deepEqual((await send({ has, says: { [f.name]: [[crcLine(f), 'ERR']] } })).puts, [f.name]);
  assert.equal((await send({ has, says: { [f.name]: [[crcLine(f), 'DONE'], [crcLine(f), 'ERR']] } })).code, 'failed');
});

test('B3: el que se corto la otra vez va primero, aunque parezca bueno', async () => {
  for (const cut of NAMES) {
    const { code, port, puts } = await send({ has: having(...NAMES) }, FILES, cut);
    assert.equal(code, 'ok');
    assert.deepEqual(puts, [cut]);
    assert.ok(port.log[1].startsWith('PUT'), 'antes solo se mira si el programa es el nuevo');
  }
  assert.deepEqual((await send({}, FILES, 'trip03.bin')).puts, ['trip03.bin', 'trip01.bin', 'trip02.bin', 'trips.bin']);
  // trips.bin: el solo, luego los demas, y otra vez al final si hace falta
  assert.deepEqual((await send({}, FILES, 'trips.bin')).puts, ['trips.bin', ...NAMES.slice(0, 3)]);
  assert.deepEqual((await send({ faults: { 'trips.bin': ['rot'] } }, FILES, 'trips.bin')).puts, ['trips.bin', ...NAMES]);
  // si no entra, no se manda ningun otro; uno que ya no esta en la lista no cuenta
  assert.deepEqual(new Set((await send({ faults: { 'trip02.bin': 'dead' } }, FILES, 'trip02.bin')).puts), new Set(['trip02.bin']));
  assert.deepEqual((await send({ has: having(...NAMES) }, FILES, 'trip09.bin')).puts, []);
});

test('un DONE que llega tarde vale: no se manda otra vez', async () => {
  const { code, puts, marks } = await send({ faults: { 'trip01.bin': 'slow' } });
  assert.equal(code, 'ok');
  assert.deepEqual(puts, NAMES);
  assert.equal(marks.at(-1), null);
});

test('un DONE suelto tras un ERR no vale', async () => {
  const { code, puts } = await send({ faults: { 'trip01.bin': ['stray'] } });
  assert.equal(code, 'ok');
  assert.deepEqual(puts, ['trip01.bin', ...NAMES]);
});

test('B1: si la otra vez se corto, al conectar espera 6 s', async () => {
  assert.equal((await send({}, FILES, 'trip02.bin')).port.first, 6000);
  assert.equal((await send({})).port.first, 1000);
});

test('B3: se apunta el que se manda, y solo se borra con DONE', async () => {
  assert.deepEqual((await send({})).marks, NAMES.flatMap(n => [n, null]));
  assert.deepEqual((await send({ has: having(...NAMES) })).marks, []);
  const marks = async what => (await send({ has: having(...NAMES.slice(1)), faults: { 'trip01.bin': what } })).marks;
  assert.deepEqual(await marks(['ERR']), ['trip01.bin', 'trip01.bin', null]);
  assert.deepEqual(await marks(['unplug']), ['trip01.bin']);
  assert.deepEqual(await marks('! rename'), Array(4).fill('trip01.bin'));
  assert.deepEqual((await send({ nocard: true }, FILES, 'trip02.bin')).marks, ['trip02.bin']);
  assert.deepEqual(await marks('dead'), Array(4).fill('trip01.bin'));
});

test('B3: tras un corte, lo primero es el que se corto', async () => {
  for (const cut of NAMES) {
    // trip02.bin esta, pero es el de antes
    const first = await send({ faults: { [cut]: ['unplug'] }, has: { 'trip02.bin': new Uint8Array(70) } });
    assert.equal(first.code, 'unplugged');
    assert.equal(first.puts.at(-1), cut);
    const again = await send({ has: first.port.card });
    assert.equal(again.code, 'ok');
    assert.deepEqual(again.puts, NAMES.slice(NAMES.indexOf(cut)));
    complete(again.port);
  }
  // tambien si antes habia uno que no entraba
  const bad = await send({ faults: { 'trip01.bin': 'ERR', 'trip02.bin': ['unplug'] } });
  assert.equal(bad.puts.at(-1), 'trip01.bin');
});

test('B4: trips.bin el ultimo, este donde este en la lista', async () => {
  const { code, puts } = await send({}, [FILES[3], ...FILES.slice(0, 3)]);
  assert.equal(code, 'ok');
  assert.deepEqual(puts, NAMES);
});

test('B4: si falla un paquete, trips.bin no se manda', async () => {
  for (const name of NAMES.slice(0, 3)) {
    const { code, puts } = await send({ faults: { [name]: 'ERR' } });
    assert.equal(code, 'failed');
    assert.ok(!puts.includes('trips.bin'));
  }
});

test('B5: al final se pregunta otra vez por cada uno, y tienen que cuadrar todos', async () => {
  const { port } = await send({});
  assert.deepEqual(port.log.slice(-4), NAMES.map(n => 'SDCRC mons/' + n));
  for (const name of NAMES) assert.equal((await send({ faults: { [name]: ['rot'] } })).code, 'failed');
  // tambien los que ya estaban: uno se estropea mientras se manda otro
  const { code, puts } = await send({ has: having('trip01.bin'), hurts: { 'trip02.bin': 'trip01.bin' } });
  assert.equal(code, 'failed');
  assert.deepEqual(puts, NAMES.slice(1));
});

test('B6: lo que no cuadra con la lista no se manda, y la placa ni se toca', async () => {
  const bad = [
    { ...FILES[1], data: FILES[1].data.with(3, 99) },
    { ...FILES[1], data: FILES[1].data.subarray(1) },
    { ...FILES[1], size: 4999 },
  ];
  for (const f of bad) {
    const { code, port } = await send({}, [FILES[0], f, FILES[3]]);
    assert.equal(code, 'download');
    assert.equal(port.opens, undefined);
  }
});

test('B7: cada fallo tiene su codigo', async () => {
  assert.deepEqual((await send({ nocard: true })).puts, ['trip01.bin']);
  assert.equal((await send({ nocard: true })).code, 'nocard');
  assert.equal((await send({ busy: true })).code, 'busy');
  for (const why of ['! write', '! open']) assert.equal((await send({ faults: { 'trip02.bin': why } })).code, 'write');
  assert.equal((await send({ faults: { 'trip02.bin': ['unplug'] } })).code, 'unplugged');
});

test('B8: se repite 3 veces, menos lo que no tiene arreglo', async () => {
  for (const what of ['ERR', 'dead', 'silent', 'lose', '! write', '! verify 00000000']) {
    const good = await send({ faults: { 'trip02.bin': [what, what, what] } });
    assert.equal(good.code, 'ok', what);
    complete(good.port);
    assert.equal((await send({ faults: { 'trip02.bin': what } })).puts.filter(n => n === 'trip02.bin').length, 4, what);
  }
  for (const what of ['! path', '! size', '! needcrc']) {
    const { code, puts } = await send({ faults: { 'trip02.bin': what } });
    assert.equal(code, 'failed');
    assert.deepEqual(puts, ['trip01.bin', 'trip02.bin']);
  }
});

test('C: un error leve de lectura no es quedarse sin cable', async () => {
  const { code, port, puts } = await send({ faults: { 'trip02.bin': ['overrun'] } });
  assert.equal(code, 'ok');
  complete(port);
  assert.deepEqual(puts, NAMES);  // la media linea de antes no se junta con lo que viene
});

test('B9: lo que no acaba nunca no deja el puerto a medias', async () => {
  for (const [stuck, code, wait] of [['cancel', 'ok', 2000], ['close', 'ok', 2000], ['write', 'old', 2000]]) {
    const got = await send({ stuck, has: having(...NAMES) });
    assert.equal(got.code, code);
    assert.equal(got.clock.t, (stuck === 'write' ? 22000 : 1000) + wait);
  }
  // sin poder escribir, el puerto ya abierto se cierra
  const clock = new Clock();
  const port = new FakePort(clock);
  const { open } = port;
  port.open = async function (options) { await open.call(this, options); this.writable.getWriter = () => { throw new TypeError('locked'); }; };
  await assert.rejects(clock.run(sendMaps(port, FILES, () => {}, clock)), TypeError);
  assert.ok(port.closed);
});

test('las esperas son las de send_sd.py', async () => {
  const tries = async delay => (await send({ delay }, [FILES[0]])).puts.length;
  assert.equal(await tries({ OK: 4900 }), 1);
  assert.equal(await tries({ OK: 5500 }), 4);
  assert.equal(await tries({ '#': 29900 }), 1);
  assert.equal(await tries({ '#': 30500 }), 4);
  assert.equal(await tries({ DONE: 19900 }), 1);
  // lo que se manda y lo que tarda crece con el tamano
  const big = file('trip01.bin', 1 << 20);
  assert.equal((await send({ delay: { OK: 8900, DONE: 24900 } }, [big])).puts.length, 1);
});

test('C: el juego imprime por medio, y las lineas llegan a trozos', async () => {
  for (const o of [{ noise: true }, { pieces: true }, { glue: 'wifi ' }, { noise: true, pieces: true, glue: 'x' }]) {
    const { code, port, puts } = await send({ ...o, has: having('trip01.bin') });
    assert.equal(code, 'ok');
    assert.deepEqual(puts, NAMES.slice(1));
    complete(port);
  }
});

// ---- la pagina ----

const html = web('index.html');

// storage: lo de localStorage, o null si no se puede usar    hang: el fichero que no acaba de bajar
function page(o = {}, { cancel, fetchBad, hang, storage = {}, list = FILES.map(({ data, ...f }) => f) } = {}) {
  const clock = new Clock();
  const port = new FakePort(clock, o);
  const el = () => ({ on: {}, addEventListener(t, f) { this.on[t] = f; }, removeAttribute(a) { delete this[a]; } });
  const ids = {};
  for (const id of ['maps-usb', 'maps-go', 'maps-bar', 'maps-count']) {
    assert.ok(html.includes(`id="${id}"`));
    ids[id] = { ...el(), hidden: true };
  }
  const texts = [...html.matchAll(/data-m="(\w+)" hidden/g)].map(m => ({ dataset: { m: m[1] }, hidden: true }));
  const fetched = [];
  const win = {
    ...el(),
    get localStorage() {
      if (!storage) throw new DOMException('Access is denied for this document.', 'SecurityError');
      return {
        getItem: k => storage[k] ?? null,
        setItem(k, v) { storage[k] = v; },
        removeItem(k) { delete storage[k]; },
      };
    },
    removeEventListener(t) { delete this.on[t]; },
    fetch: async (url, { signal }) => {
      const name = url.replace('maps/', '');
      fetched.push(name);
      if (name === hang) return new Promise((_, no) => signal.addEventListener('abort', () => no(signal.reason)));
      if (name === 'maps.json') return Response.json({ tag: 'v1', files: list });
      return name === fetchBad ? new Response('', { status: 404 }) : new Response(FILES.find(f => f.name === name).data);
    },
    navigator: {
      serial: {
        requestPort: async options => {
          assert.deepEqual(options, { filters: [{ usbVendorId: 0x303A }] });
          if (cancel) throw new DOMException('No port selected by the user.', 'NotFoundError');
          return port;
        },
      },
    },
  };
  const doc = { getElementById: id => ids[id], querySelectorAll: () => texts };
  const shown = () => texts.filter(t => !t.hidden).map(t => t.dataset.m);
  const click = async () => {
    setupMaps(doc, win, clock);
    await clock.run(ids['maps-go'].on.click());
    assert.deepEqual([ids['maps-go'].disabled, win.on.beforeunload], [false, undefined]);
    return shown().join();
  };
  return { clock, port, ids, win, doc, shown, click, fetched };
}

test('la pagina recuerda el que se corto y al volver a pulsar lo manda primero', async () => {
  const storage = {};
  const first = page({ faults: { 'trip02.bin': ['unplug'] } }, { storage });
  const { rx } = first.port;
  first.port.rx = function (chunk) {  // apuntado antes de que salga el PUT
    const put = /^PUT mons\/(\S+)/.exec(new TextDecoder().decode(chunk));
    if (put) assert.deepEqual(Object.values(storage), [put[1]]);
    return rx.call(this, chunk);
  };
  assert.equal(await first.click(), 'unplugged');
  assert.deepEqual(Object.values(storage), ['trip02.bin']);
  const again = page({ has: having(...NAMES) }, { storage });  // la placa lo ha arreglado al arrancar: parece bueno
  assert.equal(await again.click(), 'ok');
  assert.deepEqual(again.port.puts.map(p => p.name), ['trip02.bin']);
  assert.deepEqual(storage, {});
  const none = page({}, { storage: null });
  assert.equal(await none.click(), 'ok');
  complete(none.port);
});

test('B9: pase lo que pase al cerrar, el boton vuelve', async () => {
  for (const [stuck, end] of [['cancel', 'ok'], ['close', 'ok'], ['write', 'old']]) assert.equal(await page({ stuck }).click(), end);
});

test('B6: con una lista que no puede ser, no se baja ni se manda nada', async () => {
  const [a, , , trips] = FILES.map(({ data, ...f }) => f);
  const bad = [[], [trips], [a], [a, a, trips], [a, trips, trips], undefined,
    ...['p001.bin', 'trip00.bin', 'trip11.bin', 'trip1.bin', 'TRIP01.bin', '../trip01.bin', 'trip01.bin\n'].map(name => [{ ...a, name }, trips]),
    ...[0, -1, 1.5, '5000', 8 * 1024 * 1024 + 1].map(size => [{ ...a, size }, trips]),
    ...['', a.crc.slice(1), 'ABCDEF01', a.crc + '0'].map(crc => [{ ...a, crc }, trips])];
  for (const list of bad) {
    const p = page({}, { list: list ?? null });
    assert.equal(await p.click(), 'download', JSON.stringify(list));
    assert.deepEqual(p.fetched, ['maps.json']);
    assert.equal(p.port.opens, undefined);
  }
  const { files } = JSON.parse(web('maps/maps.json'));  // la de verdad si vale: llega a pedir los ficheros
  const real = page({}, { list: files, fetchBad: 'trip01.bin' });
  await real.click();
  assert.equal(real.fetched.length, 1 + files.length);
});

test('B6: lo que no acaba de bajar en 120 s no se ha bajado', async t => {
  for (const hang of ['maps.json', 'trip02.bin']) {
    const p = page({}, { hang });
    t.mock.method(AbortSignal, 'timeout', ms => {
      const c = new AbortController();
      p.clock.after(ms, () => c.abort(new DOMException('signal timed out', 'TimeoutError')));
      return c.signal;
    });
    assert.equal(await p.click(), 'download');
    assert.equal(p.clock.t, 120000);
    assert.equal(p.port.opens, undefined);
  }
});

test('la pagina pone el boton en marcha', () => {
  assert.match(html, /<script type="module">\s*import \{ setupMaps \} from '\.\/sendmaps\.js';\s*setupMaps\(\);\s*<\/script>/);
});

test('B7: cerrar la lista de puertos no es un fallo', async () => {
  const p = page({}, { cancel: true });
  setupMaps(p.doc, p.win, p.clock);
  await p.clock.run(p.ids['maps-go'].on.click());
  assert.deepEqual(p.shown(), []);
  assert.equal(p.ids['maps-go'].disabled, false);
  assert.equal(p.port.opens, undefined);
});

test('B6: si no se puede bajar uno, la placa ni se toca', async () => {
  const p = page({}, { fetchBad: 'trip03.bin' });
  await assert.rejects(fetchMaps(p.win.fetch));
  setupMaps(p.doc, p.win, p.clock);
  await p.clock.run(p.ids['maps-go'].on.click());
  assert.deepEqual(p.shown(), ['download']);
  assert.equal(p.port.opens, undefined);
});

test('B9: mientras manda, boton apagado, aviso al cerrar y por donde va; luego todo como estaba', async () => {
  for (const [o, end] of [[{}, 'ok'], [{ nocard: true }, 'nocard'], [{ old: true }, 'old']]) {
    const p = page(o);
    setupMaps(p.doc, p.win, p.clock);
    const { 'maps-usb': usb, 'maps-go': go, 'maps-bar': bar, 'maps-count': count } = p.ids;
    assert.equal(usb.hidden, false);
    const seen = [];
    const rx = p.port.rx;
    p.port.rx = function (chunk) {
      assert.equal(go.disabled, true);
      let asks = false;
      p.win.on.beforeunload({ preventDefault() { asks = true; } });
      assert.ok(asks);
      seen.push([p.shown().join(), bar.hidden, count.textContent].join());
      return rx.call(this, chunk);
    };
    await p.clock.run(go.on.click());
    assert.deepEqual(p.shown(), [end]);
    assert.deepEqual([go.disabled, bar.hidden, count.textContent, p.win.on.beforeunload], [false, true, '', undefined]);
    assert.ok(seen.includes('check,false,'));
    if (end === 'ok') assert.ok(seen.includes('send,false,2/4 · 40%') && seen.includes('verify,false,'), seen.join('\n'));
  }
});

test('D: sin Web Serial el boton sigue oculto', () => {
  const p = page();
  p.win.navigator = {};
  setupMaps(p.doc, p.win, p.clock);
  assert.equal(p.ids['maps-usb'].hidden, true);
  assert.match(html, /<div id="maps-usb" hidden>/);
});

test('F: cada mensaje esta en la pagina, en ingles y en chino', () => {
  const codes = ['loading', 'check', 'send', 'verify', 'ok', 'download', 'busy', 'old', 'nocard', 'write', 'unplugged', 'failed'];
  const found = Object.fromEntries([...html.matchAll(/<p[^>]*data-m="(\w+)" hidden>(.*)<\/p>/g)].map(m => [m[1], m[2]]));
  assert.deepEqual(Object.keys(found).sort(), codes.sort());
  for (const text of Object.values(found)) assert.match(text, /data-l="en">[^<]+.*data-l="zh">[^<]*[\u4e00-\u9fff]/);
});
