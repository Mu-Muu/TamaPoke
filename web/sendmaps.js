// El boton que mete los mapas nuevos en la tarjeta de la placa por USB, sin sacarla. El protocolo es el de
// tools/send_sd.py (PUT y SDCRC en sdmon.cpp). Solo setupMaps(), al final, toca la pagina.
// Test: node --test test/test_sendmaps.mjs

const BLOCK = 2048;
const RETRIES = 3;       // veces que se repite un fichero que falla
const ASKS = 3;          // veces que se pide el SDCRC si no contesta
const PROBE = 3000;      // ms que se le dan para contestar al SDCRC que no lee nada
const QUIET = 1000;      // ms callada para dar por acabado lo que estuviera diciendo
const QUIET_MAX = 120000;
const ACK = 30000;       // ms para el # de cada bloque
const SETTLE = 6000;     // lo mismo, antes de repetir: tarda hasta 5 s en dar por perdido un fichero a medias
const CLOSE = 2000;      // ms para cada cosa que hay que cerrar
const DOWNLOAD = 120000; // ms para bajar cada fichero
const USELESS = ['! path', '! size', '! needcrc'];  // repetirlo da lo mismo
const MB = 1024 * 1024;
const acceptTime = size => 5000 + 4000 * size / MB;
const readBackTime = size => 20000 + 5000 * size / MB;

const TABLE = Array.from({ length: 256 }, (_, n) => {
  for (let i = 0; i < 8; i++) n = n & 1 ? n >>> 1 ^ 0xEDB88320 : n >>> 1;
  return n;
});
function crcOf(data) {
  let c = -1;
  for (const b of data) c = TABLE[(c ^ b) & 255] ^ c >>> 8;
  return (~c >>> 0).toString(16).padStart(8, '0');
}

class Fail extends Error {  // message: el codigo que se devuelve
}

const realClock = {
  now: () => performance.now(),
  after: (ms, fn) => { const t = setTimeout(fn, ms); return () => clearTimeout(t); },
};

// Espera a que fn acabe, bien o mal, pero no mas de CLOSE
function atMost(clock, fn) {
  return new Promise(done => {
    const cancel = clock.after(CLOSE, done);
    fn().catch(() => {}).finally(() => { cancel(); done(); });
  });
}

// La placa: lo que dice, linea a linea
class Board {
  constructor(port, clock, remember) {
    this.port = port;
    this.clock = clock;
    this.remember = remember;
    this.lines = [];
    this.part = '';
    this.heard = 0;  // cuando dijo algo por ultima vez
    this.wake = () => {};
    this.writer = port.writable.getWriter();
    this.pumping = this.pump();
  }

  async pump() {
    while (this.port.readable && !this.gone) {  // tras un error leve (se lleno el buffer) hay otro readable
      this.reader = this.port.readable.getReader();
      try {
        for (;;) {
          const { value, done } = await this.reader.read();
          if (done) { this.gone = true; break; }
          this.part += String.fromCharCode(...value);
          const all = this.part.split('\n');
          this.part = all.pop();
          this.lines.push(...all.map(s => s.trim()).filter(Boolean));
          this.heard = this.clock.now();
          this.wake();
        }
      } catch {  // si se ha ido, port.readable es null
        this.part = '';  // lo que faltaba de esa linea se ha perdido
      }
      this.reader.releaseLock();
    }
    this.gone = true;
    this.wake();
  }

  // hasta que diga algo o pasen ms
  news(ms) {
    if (this.gone) throw new Fail('unplugged');
    return new Promise(done => {
      const cancel = this.clock.after(ms, done);
      this.wake = () => { cancel(); done(); };
    });
  }

  // sin esperar: si la placa no lee, el tiempo lo pone la respuesta
  write(data) {
    this.writing = this.writer.write(data).catch(() => { this.gone = true; this.wake(); });
  }

  // Espera a que acabe lo que este diciendo (ms seguidos callada) y lo tira: entretanto no atiende ordenes, y las que
  // le esperan acaban dentro de un fichero. Devuelve lo que ha dicho. Si no se calla, no se le manda nada
  async quiet(ms) {
    const start = this.clock.now();
    for (;;) {
      const now = this.clock.now(), left = Math.max(start, this.heard) + ms - now;
      if (left <= 0) break;
      if (now - start >= QUIET_MAX) throw new Fail('failed');
      await this.news(Math.min(left, start + QUIET_MAX - now));
    }
    const said = this.lines;
    this.lines = [];
    this.part = '';
    return said;
  }

  // true si llega esa linea; false si llega ERR o se acaba el tiempo. seen: las demas
  async wait(expect, ms, seen = []) {
    const end = this.clock.now() + ms;
    for (;;) {
      while (this.lines.length) {
        const line = this.lines.shift();
        if (line === expect) return true;
        seen.push(line);
        if (line === 'ERR') return false;
      }
      const left = end - this.clock.now();
      if (left <= 0) return false;
      await this.news(left);
    }
  }

  // SDCRC, hasta ASKS veces: lo que read(lineas, si acabo en DONE) saque de una respuesta, o undefined
  async ask(name, ms, read) {
    for (let n = 0; n < ASKS; n++) {
      if (n) await this.quiet(SETTLE);
      this.lines = [];
      this.write(new TextEncoder().encode(`SDCRC mons/${name}\n`));
      const seen = [];
      const done = await this.wait('DONE', ms, seen);
      const got = read(seen, done);
      if (got !== undefined) return got;
    }
  }

  // Por una carpeta: el programa nuevo dice ERR enseguida, y el viejo no conoce la orden
  isNew() {
    return this.ask('', PROBE, seen => seen.includes('ERR') || undefined);
  }

  // true si el de la tarjeta es este, false si no; undefined si no hay una respuesta entera
  same(f) {
    return this.ask(f.name, readBackTime(f.size), (seen, done) => {
      if (!done) return seen.includes('ERR') ? false : undefined;  // ERR: no esta, o no se puede leer
      // delante puede haber algo que imprimiera el juego
      const hit = seen.map(s => /[0-9a-f]{8} \d+$/.exec(s)).find(Boolean);
      return hit ? hit[0] === `${f.crc} ${f.size}` : undefined;
    });
  }

  // un intento. seen: lo que dice la placa
  async put(f, seen, part) {
    this.write(new TextEncoder().encode(`PUT mons/${f.name} ${f.size}:${f.crc}\n`));
    if (!await this.wait('OK', acceptTime(f.size), seen)) return false;
    for (let at = 0; at < f.size; at += BLOCK) {
      part(at / f.size);
      this.write(f.data.subarray(at, at + BLOCK));
      if (!await this.wait('#', ACK, seen)) return false;
    }
    part(1);
    return this.wait('DONE', readBackTime(f.size), seen);
  }

  async send(f, part) {
    let seen;
    for (let n = 0; n <= RETRIES; n++) {
      // el DONE de antes puede llegar tarde; tras un ERR ya no es suyo
      const late = n && (await this.quiet(SETTLE)).includes('DONE') && !seen.includes('ERR');
      seen = [];
      this.remember(f.name);
      // con ERR sigue apuntado: en la tarjeta puede quedar algo a medias (sin tarjeta, o si no pudo renombrar)
      if (late || await this.put(f, seen, part)) return this.remember(null);
      const said = why => seen.some(s => s.includes(why));
      if (said('! nocard')) throw new Fail('nocard');  // la placa solo la busca al arrancar
      if (USELESS.some(said)) break;
    }
    throw new Fail(seen.some(s => /! (write|open)/.test(s)) ? 'write' : 'failed');
  }

  // suelta el puerto, sin cerrarlo
  async release() {
    this.gone = true;
    await atMost(this.clock, async () => {
      await this.reader.cancel().catch(() => {});  // quiza ya no esta
      await this.pumping;
    });
    await atMost(this.clock, async () => this.writing);
    this.writer.releaseLock();
  }
}

// files: [{ name, size, crc, data }]. show(step, { n, total, part }): por donde va, con step check, send o verify.
// cut: el fichero que se quedo a medias la otra vez, o null. remember(name): se va a mandar ese; remember(null): ya no
// esta a medias. Devuelve 'ok' o el codigo del error (cada uno tiene su texto en index.html, data-m)
export async function sendMaps(port, files, show = () => {}, clock = realClock, cut = null, remember = () => {}) {
  // antes de tocar la placa
  if (files.some(f => f.data.length !== f.size || crcOf(f.data) !== f.crc)) return 'download';
  try {
    await port.open({ baudRate: 115200, bufferSize: 8192 });
  } catch {
    return 'busy';
  }
  let board;
  try {
    board = new Board(port, clock, remember);
    const send = (f, n, total) => board.send(f, part => show('send', { n, total, part }));
    show('check');
    await board.quiet(cut ? SETTLE : QUIET);  // si se corto hace nada, quiza aun espera el resto
    if (!await board.isNew()) return 'old';
    // El que se corto va antes que nada, aunque parezca bueno: en la tarjeta puede compartir sitio con lo que quedo a
    // medias, y eso solo lo arregla mandar ese mismo (putClean en sdmon.cpp)
    const torn = files.find(f => f.name === cut);
    if (torn) {
      await send(torn, 1, 1);
      show('check');
    }
    // trips.bin, el ultimo: dice que mapas hay en los demas
    const order = [...files].sort((a, b) => (a.name === 'trips.bin') - (b.name === 'trips.bin'));
    const todo = [];
    for (const f of order) {
      const same = await board.same(f);
      if (same === undefined) return 'failed';
      if (!same) todo.push(f);
    }
    for (const [i, f] of todo.entries()) await send(f, i + 1, todo.length);
    show('verify');
    for (const f of order) if (!await board.same(f)) return 'failed';
    return 'ok';
  } catch (e) {
    if (e instanceof Fail) return e.message;
    throw e;
  } finally {
    await board?.release();
    await atMost(clock, async () => port.close());
  }
}

// Lo que puede llevar maps.json (lo mismo que mira tools/web_maps.py)
function goodList(files) {
  const names = files.map(f => f.name);
  return names.includes('trips.bin') && names.length > 1 && new Set(names).size === names.length && files.every(f =>
    /^(trip(0[1-9]|10)|trips)\.bin$/.test(f.name) && Number.isInteger(f.size) && f.size >= 1 && f.size <= 8 * MB
    && /^[0-9a-f]{8}$/.test(f.crc));
}

export async function fetchMaps(get = fetch) {
  const load = async name => {
    const r = await get('maps/' + name, { cache: 'no-cache', signal: AbortSignal.timeout(DOWNLOAD) });
    if (!r.ok) throw new Error(name + ': ' + r.status);
    return r;
  };
  const { files } = await (await load('maps.json')).json();
  if (!goodList(files)) throw new Error('maps.json');
  return Promise.all(files.map(async f => ({ ...f, data: new Uint8Array(await (await load(f.name)).arrayBuffer()) })));
}

const CUT = 'tp-maps-cut';  // en localStorage: el fichero que se esta mandando

// La parte de la pagina: #maps-usb (oculto si el navegador no puede), #maps-go, #maps-bar y los textos [data-m]
export function setupMaps(doc = document, win = window, clock = realClock) {
  const { serial } = win.navigator;
  if (!serial) return;
  const [usb, go, bar, count] = ['maps-usb', 'maps-go', 'maps-bar', 'maps-count'].map(id => doc.getElementById(id));
  const show = (step, at) => {
    for (const m of doc.querySelectorAll('[data-m]')) m.hidden = m.dataset.m !== step;
    bar.hidden = !['loading', 'check', 'send', 'verify'].includes(step);
    count.textContent = at ? `${at.n}/${at.total} · ${Math.floor(at.part * 100)}%` : '';
    if (at) bar.value = (at.n - 1 + at.part) / at.total;
    else bar.removeAttribute('value');  // sin valor: en marcha, sin saber cuanto falta
  };
  const remember = name => {
    try {
      if (name) win.localStorage.setItem(CUT, name);
      else win.localStorage.removeItem(CUT);
    } catch { /* no se puede guardar: se manda igual */ }
  };
  const warn = e => { e.preventDefault(); e.returnValue = ''; };
  usb.hidden = false;
  go.addEventListener('click', async () => {
    go.disabled = true;
    show('');
    let step = '';
    try {
      const port = await serial.requestPort({ filters: [{ usbVendorId: 0x303A }] });
      win.addEventListener('beforeunload', warn);
      show('loading');
      const files = await fetchMaps(win.fetch.bind(win)).catch(() => null);
      let cut = null;
      try { cut = win.localStorage.getItem(CUT); } catch { /* no se puede leer */ }
      step = files ? await sendMaps(port, files, show, clock, cut, remember) : 'download';
    } catch (e) {
      if (e.name !== 'NotFoundError') {  // esa: cerro la lista sin elegir puerto, y no es un fallo
        console.error(e);
        step = 'failed';
      }
    }
    win.removeEventListener('beforeunload', warn);
    go.disabled = false;
    show(step);
  });
}
