// voicemsg.cpp: la voz comprimida, y cerrada para el buzon
#include "framework.h"
#include "../voicemsg.h"
#include <math.h>
#include <string>
#include <vector>

static std::vector<int16_t> habla(uint32_t n, double fuerza) {  // algo parecido a una voz: armonicos que suben y bajan, y ruido
  std::vector<int16_t> v(n);
  uint32_t r = 1;
  double fase = 0;
  for (uint32_t i = 0; i < n; i++) {
    const double t = i / (double)VOICE_RATE, e = 0.55 + 0.45 * sin(t * 20);
    fase += 2 * M_PI * (220 + 40 * sin(t * 9)) / VOICE_RATE;
    double s = 0;
    for (int k = 1; k <= 6; k++) s += sin(fase * k) / k;
    r = r * 1103515245u + 12345u;
    v[i] = (int16_t)(fuerza * (e * s / 2.5 + ((int)(r >> 16 & 255) - 128) / 12800.0) + 300);  // y algo de continua
  }
  return v;
}

TEST(voicemsg, comprimida_se_oye_igual) {
  for (uint32_t n : { 1u, 2u, 3u, 8001u, VOX_MAX_N}) {
    const auto pcm = habla(n, 9000);
    std::vector<uint8_t> vox(VOX_BYTES(n));
    CHECK_EQ(voxPack(pcm.data(), n, 7, vox.data()), VOX_BYTES(n));
    CHECK(voxOk(vox.data(), (uint32_t)vox.size(), 7));
    CHECK_EQ(voxSamples(vox.data()), n);
    std::vector<int16_t> out(n);
    voxUnpack(vox.data(), out.data());
    if (n < 100) continue;
    // la mejor recta de una a otra (quita la ganancia y la continua) y lo que sobra es el ruido
    double ma = 0, mb = 0, ab = 0, aa = 0, bb = 0;
    for (uint32_t i = 0; i < n; i++) ma += pcm[i], mb += out[i];
    ma /= n, mb /= n;
    for (uint32_t i = 0; i < n; i++) ab += (pcm[i] - ma) * (out[i] - mb), aa += (pcm[i] - ma) * (pcm[i] - ma), bb += (out[i] - mb) * (out[i] - mb);
    const double c2 = ab * ab / (aa * bb), db = 10 * log10(c2 / (1 - c2));
    CHECK(db >= 20);
    CHECK(fabs(mb) < 60);  // sin continua
  }
}

TEST(voicemsg, un_susurro_sube_y_un_grito_no_se_corta) {
  for (double fuerza : { 100.0, 3000.0, 30000.0 }) {
    const auto pcm = habla(16000, fuerza);
    std::vector<uint8_t> vox(VOX_BYTES(16000));
    std::vector<int16_t> out(16000);
    voxPack(pcm.data(), 16000, 1, vox.data());
    voxUnpack(vox.data(), out.data());
    int top = 0;
    for (int16_t s : out) top = std::max(top, abs((int)s));
    CHECK(fuerza < 200 ? top > 600 && top < 8000 : top > 20000 && top < 32000);
  }
  std::vector<int16_t> nada(400, 0), lleno(400, -32768);
  std::vector<uint8_t> vox(VOX_BYTES(400));
  CHECK(voxPack(nada.data(), 400, 1, vox.data()) && voxPack(lleno.data(), 400, 1, vox.data()));
  for (int i = 0; i < 400; i++) lleno[i] = i & 1 ? 32767 : -32768;
  CHECK(voxPack(lleno.data(), 400, 1, vox.data()) != 0);
  CHECK_EQ(voxPack(nada.data(), 0, 1, vox.data()), 0u);
  CHECK_EQ(voxPack(nada.data(), VOX_MAX_N + 1, 1, vox.data()), 0u);
}

// lo fuerte que suena (rms) entre dos muestras de lo que se oira
static double fuerza(const std::vector<int16_t> &v, uint32_t a, uint32_t b) {
  double e = 0;
  for (uint32_t i = a; i < b; i++) e += (double)v[i] * v[i];
  return sqrt(e / (b - a));
}
static std::vector<int16_t> alAmigo(const std::vector<int16_t> &pcm) {
  std::vector<uint8_t> vox(VOX_BYTES(pcm.size()));
  std::vector<int16_t> out(pcm.size());
  voxPack(pcm.data(), (uint32_t)pcm.size(), 1, vox.data());
  voxUnpack(vox.data(), out.data());
  return out;
}

TEST(voicemsg, un_golpe_no_deja_la_voz_baja) {
  const auto pcm = habla(48000, 2500);
  const double sola = fuerza(alAmigo(pcm), 0, 14000);
  CHECK(sola > 6500);
  uint32_t r = 9;
  for (uint32_t donde : { 16000u, 30123u, 46400u }) {
    auto con = pcm;
    for (uint32_t i = donde; i < donde + 1600; i++) {  // 0,1 s de golpe, hasta el tope
      r = r * 1103515245u + 12345u;
      con[i] = (int16_t)((int)(r >> 16 & 0xFFFF) - 32768);
    }
    const auto out = alAmigo(con);
    CHECK(fabs(20 * log10(fuerza(out, 0, 14000) / sola)) < 1);
    for (int16_t s : out) CHECK(abs((int)s) < 32000);
  }
}

TEST(voicemsg, de_cualquier_largo_sin_cortarse) {
  for (uint32_t n : { 1u, 2u, 319u, 320u, 321u, 639u, 641u, 8000u, VOX_MAX_N - 1, VOX_MAX_N })
    for (double f : { 20.0, 9000.0, 30000.0 }) {
      auto pcm = habla(n, f);
      pcm[n - 1] = 32767;  // un chasquido al final
      for (int16_t s : alAmigo(pcm)) CHECK(abs((int)s) < 32000);
    }
}

TEST(voicemsg, nunca_mas_baja_que_llevando_el_pico_al_tope) {
  uint32_t r = 5;
  for (int k = 0; k < 60; k++) {
    r = r * 1103515245u + 12345u;
    const uint32_t n = 1000 + (r >> 8) % 40000;
    auto pcm = habla(n, 40 + (r >> 4) % 26000);
    if (k & 1) for (uint32_t i = 0; i < n; i++) pcm[i] = (int16_t)(pcm[i] * (i * 8 / n % 3) / 2);  // con pausas
    double m = 0;
    int top = 1;
    for (int16_t s : pcm) m += s;
    m /= n;
    for (int16_t s : pcm) top = std::max(top, (int)fabs(s - m));
    std::vector<int16_t> antes(n);
    for (uint32_t i = 0; i < n; i++) antes[i] = (int16_t)((pcm[i] - m) * std::min(16.0, 26000.0 / top));
    const auto out = alAmigo(pcm);
    CHECK(fuerza(out, 0, n) >= fuerza(antes, 0, n) * 0.97);
    for (int16_t s : out) CHECK(abs((int)s) < 32000);
  }
}

TEST(voicemsg, un_fichero_a_medias_o_de_otro_no_vale) {
  const auto pcm = habla(999, 5000);
  std::vector<uint8_t> vox(VOX_BYTES(999));
  const uint32_t b = voxPack(pcm.data(), 999, 0xABCD, vox.data());
  CHECK(!voxOk(vox.data(), b, 0xABCE));
  for (uint32_t k = 0; k < b; k++) CHECK(!voxOk(vox.data(), k, 0xABCD));
  auto mal = vox;
  mal[0] ^= 1;
  CHECK(!voxOk(mal.data(), b, 0xABCD));
  for (int k = 8; k < 12; k++) {  // las muestras que dice no son las que hay
    mal = vox;
    mal[k] ^= 0x40;
    CHECK(!voxOk(mal.data(), b, 0xABCD));
  }
  voxSetId(vox.data(), 5);
  CHECK(voxOk(vox.data(), b, 5));
}

TEST(voicemsg, cerrada_solo_la_abre_el_amigo_y_entera) {
  uint8_t key[16] = { 1, 2, 3 }, otra[16] = { 1, 2, 4 }, nonce[MAIL_NONCE] = { 9, 8, 7 };
  for (uint32_t n : { 1u, 31u, 32u, 33u, 500u }) {
    std::vector<uint8_t> buf(VOX_PRE + VOX_SEAL + n, 0);
    for (uint32_t k = 0; k < n; k++) buf[VOX_PRE + MAIL_NONCE + k] = (uint8_t)(k * 7);
    const std::vector<uint8_t> claro(buf.begin() + VOX_PRE + MAIL_NONCE, buf.begin() + VOX_PRE + MAIL_NONCE + n);
    const uint32_t s = voxSeal(key, nonce, buf.data(), n);
    CHECK_EQ(s, n + VOX_SEAL);
    if (n > 30) CHECK(memcmp(claro.data(), &buf[VOX_PRE + MAIL_NONCE], n) != 0);
    auto abre = [&](std::vector<uint8_t> b, const uint8_t *k, uint32_t largo) {
      std::fill(b.begin(), b.begin() + VOX_PRE, 0xEE);  // lo de delante no viaja
      const uint32_t r = voxOpen(k, b.data(), largo);
      return r == n && !memcmp(claro.data(), &b[VOX_PRE + MAIL_NONCE], n);
    };
    CHECK(abre(buf, key, s));
    CHECK(!abre(buf, otra, s));
    for (uint32_t k = 0; k < s; k++) {
      auto mal = buf;
      mal[VOX_PRE + k] ^= 0x10;
      CHECK(!abre(mal, key, s));
      CHECK(!abre(buf, key, k));
    }
  }
}

// vectores de Python (hashlib/hmac), para que las dos placas y las pruebas hablen de lo mismo siempre
TEST(voicemsg, el_formato_no_cambia) {
  uint8_t key[16], nonce[MAIL_NONCE], buf[VOX_PRE + VOX_SEAL + 40];
  for (int k = 0; k < 16; k++) key[k] = (uint8_t)k;
  for (int k = 0; k < MAIL_NONCE; k++) nonce[k] = (uint8_t)(100 + k);
  for (int k = 0; k < 40; k++) buf[VOX_PRE + MAIL_NONCE + k] = (uint8_t)k;
  const uint32_t n = voxSeal(key, nonce, buf, 40);
  char hex[2 * (VOX_SEAL + 40) + 1];
  for (uint32_t k = 0; k < n; k++) snprintf(hex + 2 * k, 3, "%02x", buf[VOX_PRE + k]);
  CHECK_EQ(std::string(hex), std::string("6465666768696a6b6c6d6e6f327306e3596410e779845bbd5fa451b4fa3b46e9ae6b540b374006979998b5507bc5c54ce38e85acfb05793127cd55bbc80e3b1c55ef89dd"));
}
