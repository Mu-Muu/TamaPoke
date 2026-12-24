#pragma once
#include <stdint.h>
#include <stddef.h>
#include "mail.h"
#include "voice.h"  // VOICE_RATE

// Mensajes de voz entre amigos (MT_VOICE): lo que no necesita la placa, con tests en test/test_voicemsg.cpp.
// La voz (16 kHz mono) va comprimida en IMA ADPCM, 4 bits por muestra: 10 s son 80 KB. En la tarjeta y en el
// buzon es lo mismo, un "vox": "TPV1" | id (4) | muestras (4) | ADPCM. Al buzon va cerrado con la clave de la
// pareja, aparte de la carta (que solo lleva el id): POST <buzon>/<box>/blob/<id>, ver tools/mailbox-worker.
//   /voice/out/<id>.vox   grabado y aun sin acuse       /voice/in/<id>.vox   recibido y sin abrir
//   /voice/<amigo>/last.vox   el ultimo que se abrio de ese amigo
#define VOX_MAX_S 10
#define VOX_MAX_N ((uint32_t)VOX_MAX_S * VOICE_RATE)
#define VOX_HEAD 12
#define VOX_BYTES(n) (VOX_HEAD + ((uint32_t)(n) + 1) / 2)
#define VOX_MAX VOX_BYTES(VOX_MAX_N)
// cerrado: 64 libres (para firmar sin copiar) | nonce | cifrado | etiqueta. Lo que se manda empieza en +64
#define VOX_PRE 64
#define VOX_SEAL (MAIL_NONCE + MAIL_TAG)

struct Adpcm {
  int32_t v = 0;
  int i = 0;
  int16_t dec(uint8_t n);
  uint8_t enc(int16_t s);
};
// deja lo grabado en un vox (out: VOX_BYTES(n)): sin continua y con la
// voz bien alta (como mucho x16), aunque haya un golpe, y sin que nada se corte. Los bytes, o 0
uint32_t voxPack(const int16_t *pcm, uint32_t n, uint32_t id, uint8_t *out);
bool voxOk(const uint8_t *vox, uint32_t bytes, uint32_t id);  // es un vox entero y es ese
void voxSetId(uint8_t *vox, uint32_t id);
uint32_t voxSamples(const uint8_t *vox);
void voxUnpack(const uint8_t *vox, int16_t *pcm);  // voxSamples(vox) muestras
// cierra en buf (VOX_PRE + VOX_SEAL + n) lo que hay en buf + VOX_PRE + MAIL_NONCE; los bytes que se mandan
uint32_t voxSeal(const uint8_t key[16], const uint8_t nonce[MAIL_NONCE], uint8_t *buf, uint32_t n);
// lo recibido, desde buf + VOX_PRE (n bytes): lo abre alli mismo, en buf + VOX_PRE + MAIL_NONCE; 0 si no es suyo
uint32_t voxOpen(const uint8_t key[16], uint8_t *buf, uint32_t n);

inline void voxPath(char *out, size_t cap, bool salida, uint32_t id) {
  snprintf(out, cap, "/voice/%s/%08lx.vox", salida ? "out" : "in", (unsigned long)id);
}
inline void voxLastPath(char *out, size_t cap, uint64_t friendPid) {
  snprintf(out, cap, "/voice/%08lx/last.vox", (unsigned long)(friendPid >> 32));
}
