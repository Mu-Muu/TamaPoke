// El buzon propio (tools/mailbox-worker) con un KV de mentira: las cartas como siempre, y las voces aparte
import test from 'node:test';
import assert from 'node:assert/strict';
import worker from '../tools/mailbox-worker/src/worker.js';

const CAJA = 'tp0123456789abcdef0123';
function monta(KEY) {
  const kv = new Map();
  const MAIL = {
    async put(k, v, o) { kv.set(k, { v, ...o }); },
    async get(k, tipo) {
      const x = kv.get(k);
      if (!x) return null;
      return tipo === 'arrayBuffer' ? x.v : x.v;
    },
    async delete(k) { kv.delete(k); },
    async list({ prefix }) {
      return { keys: [...kv.keys()].filter((k) => k.startsWith(prefix)).sort().map((name) => ({ name, metadata: kv.get(name).metadata })), list_complete: true };
    },
  };
  const pide = (metodo, ruta, body, key) =>
    worker.fetch(new Request('https://buzon.test' + ruta, { method: metodo, body, headers: key ? { 'X-Key': key } : {} }), { MAIL, KEY }, { waitUntil() {} });
  return { kv, pide };
}
const voz = (n) => Uint8Array.from({ length: n }, (_, i) => (i * 31) & 255);

test('una voz se sube, se baja igual y se borra', async () => {
  const { kv, pide } = monta();
  const ruta = `/${CAJA}/blob/0a1b2c3d`;
  assert.equal((await pide('GET', ruta)).status, 404);
  assert.equal((await pide('POST', ruta, voz(80040))).status, 200);
  const r = await pide('GET', ruta);
  assert.equal(r.status, 200);
  assert.equal(r.headers.get('content-length'), '80040');
  assert.deepEqual(new Uint8Array(await r.arrayBuffer()), voz(80040));
  assert.equal([...kv.values()][0].expirationTtl, 15 * 86400);
  assert.equal((await pide('DELETE', ruta)).status, 200);
  assert.equal((await pide('GET', ruta)).status, 404);
  assert.equal((await pide('DELETE', ruta)).status, 200);  // otra vez: igual
});

test('las voces no salen con las cartas ni se mezclan entre buzones', async () => {
  const { pide } = monta();
  await pide('POST', `/${CAJA}/blob/00000001`, voz(10));
  await pide('POST', `/${CAJA}`, 'carta');
  const t = await (await pide('GET', `/${CAJA}/json?poll=1&since=all`)).text();
  assert.equal(t.trim().split('\n').length, 1);
  assert.equal(JSON.parse(t).message, 'carta');
  assert.equal((await pide('GET', `/${CAJA}x/blob/00000001`)).status, 404);
});

test('tamaño, nombre, metodo y clave', async () => {
  const { kv, pide } = monta('secreto');
  const ruta = `/${CAJA}/blob/00000001`;
  for (const m of ['POST', 'GET', 'DELETE']) assert.equal((await pide(m, ruta, m === 'POST' ? voz(5) : undefined)).status, 403);
  assert.equal(kv.size, 0);
  assert.equal((await pide('POST', ruta, voz(100 * 1024), 'secreto')).status, 200);
  assert.equal((await pide('POST', ruta, voz(100 * 1024 + 1), 'secreto')).status, 400);
  assert.equal((await pide('POST', ruta, new Uint8Array(0), 'secreto')).status, 400);
  for (const id of ['1', '0000000G', '000000001'])
    assert.equal((await pide('POST', `/${CAJA}/blob/${id}`, voz(5), 'secreto')).status, 404, id);
  assert.equal((await pide('PUT', ruta, voz(5), 'secreto')).status, 404);
  assert.equal((await pide('POST', `/${CAJA}`, 'x'.repeat(4097), 'secreto')).status, 400);  // las cartas, como antes
});
