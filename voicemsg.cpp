#include "voicemsg.h"
#include "linkproto.h"  // linkSha256, linkPut/Get
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <functional>

using std::max;
using std::min;

static const int16_t PASO[89] = { 7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80,
  88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060,
  1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630,
  9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767 };
static const int8_t SALTO[8] = { -1, -1, -1, -1, 2, 4, 6, 8 };

static int32_t tope16(int32_t x) { return x > 32767 ? 32767 : x < -32768 ? -32768 : x; }

int16_t Adpcm::dec(uint8_t n) {
  int st = PASO[i], d = st >> 3;
  if (n & 4) d += st;
  if (n & 2) d += st >> 1;
  if (n & 1) d += st >> 2;
  v = tope16(n & 8 ? v - d : v + d);
  i += SALTO[n & 7];
  if (i < 0) i = 0;
  if (i > 88) i = 88;
  return (int16_t)v;
}

uint8_t Adpcm::enc(int16_t s) {
  int st = PASO[i], d = s - v;
  uint8_t n = 0;
  if (d < 0) { n = 8; d = -d; }
  if (d >= st) { n |= 4; d -= st; }
  if (d >= st >> 1) { n |= 2; d -= st >> 1; }
  if (d >= st >> 2) n |= 1;
  dec(n);  // el que comprime va por donde ira el que descomprime
  return n;
}

static const uint32_t TROZO = VOICE_RATE / 50;
static const int32_t VOX_TOPE = 26000;

uint32_t voxPack(const int16_t *pcm, uint32_t n, uint32_t id, uint8_t *out) {
  if (!n || n > VOX_MAX_N) return 0;
  int64_t suma = 0;
  for (uint32_t k = 0; k < n; k++) suma += pcm[k];
  const int32_t m = (int32_t)(suma / (int64_t)n);
  // la ganancia lleva al tope el pico de la voz: por trozos de 20 ms, el que solo pasa medio segundo
  // de lo grabado (asi un golpe, que es corto, no la deja baja). Como mucho x16
  static uint16_t pico[VOX_MAX_N / TROZO + 1], orden[VOX_MAX_N / TROZO + 1];  // solo la llama el bucle
  const uint32_t nt = (n + TROZO - 1) / TROZO, puesto = min((uint32_t)25, nt / 4);
  for (uint32_t t = 0; t < nt; t++) {
    int32_t p = 1;
    for (uint32_t k = t * TROZO; k < min((t + 1) * TROZO, n); k++) p = max(p, abs(pcm[k] - m));
    pico[t] = orden[t] = (uint16_t)p;  // cabe: 65535 como mucho
  }
  std::nth_element(orden, orden + puesto, orden + nt, std::greater<uint16_t>());
  const int32_t g = min(VOX_TOPE * 256 / orden[puesto], (int32_t)(16 * 256));
  // y el trozo que con ella se pasaria del tope, menos; entre trozo y trozo cambia poco a poco
  auto gt = [&](uint32_t t) { return min(g, VOX_TOPE * 256 / pico[t]); };
  memcpy(out, "TPV1", 4);
  linkPut32(out + 4, id);
  linkPut32(out + 8, n);
  uint8_t *p = out + VOX_HEAD;
  Adpcm c;
  int32_t g0 = 0, g1 = 0;  // al empezar y al acabar el trozo: la menor de las dos que se tocan
  for (uint32_t k = 0; k < n; k++) {
    const uint32_t t = k / TROZO, i = k % TROZO;
    if (!i) {
      g0 = t ? g1 : gt(0);
      g1 = t + 1 < nt ? min(gt(t), gt(t + 1)) : gt(t);
    }
    const int32_t gk = g0 + (g1 - g0) * (int32_t)i / (int32_t)TROZO;
    uint8_t x = c.enc((int16_t)tope16((pcm[k] - m) * gk / 256));
    if (k & 1) p[k / 2] |= x << 4;
    else p[k / 2] = x;
  }
  return VOX_BYTES(n);
}

uint32_t voxSamples(const uint8_t *vox) { return linkGet32(vox + 8); }
void voxSetId(uint8_t *vox, uint32_t id) { linkPut32(vox + 4, id); }

bool voxOk(const uint8_t *vox, uint32_t bytes, uint32_t id) {
  if (bytes < VOX_HEAD || memcmp(vox, "TPV1", 4) || linkGet32(vox + 4) != id) return false;
  uint32_t n = voxSamples(vox);
  return n && n <= VOX_MAX_N && VOX_BYTES(n) == bytes;
}

void voxUnpack(const uint8_t *vox, int16_t *pcm) {
  const uint32_t n = voxSamples(vox);
  Adpcm c;
  for (uint32_t k = 0; k < n; k++) pcm[k] = c.dec((vox[VOX_HEAD + k / 2] >> (k & 1 ? 4 : 0)) & 15);
}

// ---------- cerrar y abrir: como mailSeal, pero largo y con sus propias claves ----------

static void clave(const uint8_t key[16], const char *tag, uint8_t out[32]) {
  uint8_t in[26];
  memcpy(in, tag, 10);
  memcpy(in + 10, key, 16);
  linkSha256(in, sizeof(in), out);
}

static void cifra(const uint8_t key[16], const uint8_t *nonce, uint8_t *d, uint32_t n) {
  uint8_t in[32 + MAIL_NONCE + 4], ks[32];
  clave(key, "TPvoice en", in);
  memcpy(in + 32, nonce, MAIL_NONCE);
  for (uint32_t off = 0; off < n; off += 32) {
    linkPut32(in + 32 + MAIL_NONCE, off / 32);
    linkSha256(in, sizeof(in), ks);
    for (uint32_t k = 0; k < 32 && off + k < n; k++) d[off + k] ^= ks[k];
  }
}

// HMAC-SHA256 de buf[VOX_PRE .. +n]: los 64 de delante son para su clave, asi no hay que copiar 80 KB
static void firma(const uint8_t key[16], uint8_t *buf, uint32_t n, uint8_t out[32]) {
  uint8_t mac[32], fuera[64 + 32];
  clave(key, "TPvoice ma", mac);
  for (int k = 0; k < 64; k++) {
    uint8_t c = k < 32 ? mac[k] : 0;
    buf[k] = c ^ 0x36;
    fuera[k] = c ^ 0x5c;
  }
  linkSha256(buf, VOX_PRE + n, fuera + 64);
  linkSha256(fuera, sizeof(fuera), out);
}

uint32_t voxSeal(const uint8_t key[16], const uint8_t nonce[MAIL_NONCE], uint8_t *buf, uint32_t n) {
  uint8_t *s = buf + VOX_PRE, tag[32];
  memcpy(s, nonce, MAIL_NONCE);
  cifra(key, nonce, s + MAIL_NONCE, n);
  firma(key, buf, MAIL_NONCE + n, tag);
  memcpy(s + MAIL_NONCE + n, tag, MAIL_TAG);
  return n + VOX_SEAL;
}

uint32_t voxOpen(const uint8_t key[16], uint8_t *buf, uint32_t n) {
  if (n <= VOX_SEAL) return 0;
  const uint32_t len = n - VOX_SEAL;
  uint8_t *s = buf + VOX_PRE, tag[32], dif = 0;
  firma(key, buf, MAIL_NONCE + len, tag);
  for (int k = 0; k < MAIL_TAG; k++) dif |= tag[k] ^ s[MAIL_NONCE + len + k];
  if (dif) return 0;
  cifra(key, s, s + MAIL_NONCE, len);
  return len;
}
