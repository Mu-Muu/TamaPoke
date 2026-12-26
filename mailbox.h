#pragma once
#include <Arduino.h>
#include "mail.h"

// Correo con amigos lejos (ver mail.h): el estado (mi buzon, el de cada amigo, lo que sale, lo que
// ha llegado y aun no se ha visto) en la NVS "mail". La red la hace la tarea de red (mailNetSync,
// con el Wi-Fi conectado); lo que se ve, el bucle principal (mail_ui.ino). Entre las dos, un cerrojo.
//
// Cada cuanto: con USB cada MAIL_EVERY_USB_MS; con bateria cuando se conecta para el tiempo (cada 3 h)
// o cuando se pide ("立即收发", mailSyncSoon).

#define MAIL_FRIENDS 4
#define MAIL_OUTQ 8
#define MAIL_INQ 8
#define MAIL_EVERY_USB_MS (15UL * 60 * 1000)
#define MAIL_URL_MAX 72
#define MAIL_BOX_MAX 28
#define MAIL_AUTH_MAX 40

struct MailBox {  // donde se le escribe a alguien
  char url[MAIL_URL_MAX];
  char box[MAIL_BOX_MAX];
  char auth[MAIL_AUTH_MAX];  // vacio = sin clave (ntfy.sh)
};

void mailBegin();                                // en setup (despues de la NVS)
void mailTick(uint32_t wallEpoch);               // el bucle principal: la hora de pared (sin I2C en la red)
void mailRefreshFriends();                       // amigos y claves (link.h) para la tarea de red
void mailMyBox(MailBox &b);                      // el mio, para decirselo a un amigo al verse
// lo que llega por "见面": su buzon y, detras, lo que sabe recibir (0 si es un programa de antes)
// y su nombre ("" si no lo dice)
bool mailBoxFromWire(const uint8_t *b, size_t n, MailBox &out, uint8_t *caps = nullptr, LinkTag *tag = nullptr);
#define MAIL_WIRE_MAX (MAIL_URL_MAX + MAIL_BOX_MAX + MAIL_AUTH_MAX + 1 + LINK_TAG_MAX)
size_t mailBoxToWire(const MailBox &b, uint8_t *out, size_t cap);
void mailSetFriendBox(uint64_t pid, const MailBox &b);
extern uint8_t mailMyCaps;                       // lo que se puede mandar a esta placa (MAIL_CAP_*)
void mailSetFriendCaps(uint64_t pid, uint8_t caps);  // lo que se le puede mandar a el
void mailTellName();                             // el mio cambio (linkMyName): se le dice a cada amigo, una vez
void mailForget(uint64_t pid);                   // deja de ser amigo: se borra su buzon
bool mailFriendReady(uint64_t pid);              // ya sabemos su buzon
int8_t mailFriendGuestCaps(uint64_t pid);        // -1 si aun no ha llegado nada de ese amigo
// a la cola (from, id y horas los pone esto). control: invitaciones y respuestas de estancias, que tienen
// plazo de horas: pueden usar los MAIL_OUT_RESERVE huecos que las postales y regalos no llenan
bool mailSend(uint64_t to, MailMsg m, uint32_t *sentId = nullptr, bool control = false);
#define MAIL_OUT_RESERVE 2
// mensajes de voz (voicemsg.h). La tarjeta solo la toca el bucle principal, asi que la voz pasa de uno a otra por
// memoria: buf es de PSRAM (malloc) con el vox en buf + VOX_PRE + MAIL_NONCE, y cambia de dueño al darlo o tomarlo
bool mailFriendVoice(uint64_t pid);              // se le puede mandar una voz: lo sabe recibir, y su buzon no acaba de rechazar otra
uint32_t mailNewId();                            // para un MT_VOICE: su fichero va antes que la carta (mailSend no se lo cambia)
uint32_t mailVoiceWanted();                      // el id de la que toca mandar y hay que traer de la tarjeta; 0: ninguna
void mailVoiceGive(uint32_t id, uint8_t *buf, uint32_t n);        // aqui esta
bool mailVoiceTake(uint32_t &id, uint8_t *&buf, uint32_t &n);     // ha llegado una: guardala...
void mailVoiceSaved(uint32_t id);                // ...y ya esta en la tarjeta: se puede enseñar, y sale el acuse
void mailVoiceLost(uint32_t id);                    // no se pudo guardar: se baja otra vez, unas cuantas veces
#define MAIL_VOICE_READY 1                       // MailMsg::sticker de una voz recibida: ya esta en la tarjeta
#define MAIL_VOICE_TRIES 5                       // veces que se intenta bajar antes de esperar a que la repitan
#define MAIL_VOICE_RETRY_MS 30000UL
uint8_t mailOutCount(uint64_t to);               // postales y regalos aun sin acuse
bool mailOutHas(uint32_t id);
bool mailInHas(uint32_t id);
bool mailOutCancel(uint32_t id);
bool mailFindArrival(uint8_t kind, MailMsg &m, uint8_t skip = 0);
bool mailPopArrivalId(uint32_t id);
bool mailPeekArrival(MailMsg &m, uint8_t at = 0);  // lo que llego y no se ha visto (0: lo primero)
void mailPopArrival();                           // ya se vio
bool mailFakeArrival(const MailMsg &m);          // consola MAIL FAKE: solo para verlo
bool mailTakeRefund(uint8_t &item);              // un regalo que nunca llego: vuelve a la mochila
void mailSyncSoon();                             // "立即收发"
void mailSyncCancel();                           // no hay red: ya se intentara con el tiempo
bool mailSyncDue(bool usb);                      // tarea de red: ¿toca?
bool mailSyncWanted();                           // tarea de red con bateria: alguien pidio "ya"
void mailNetSync();                              // tarea de red, con el Wi-Fi conectado
uint64_t mailSelf();
void mailInfo();                                 // consola MAIL INFO

// el cerrojo del correo, para leer su NVS ("mail") sin que la tarea de red la cambie a medias
// (la copia de seguridad, backup.cpp)
void mailLock();
void mailUnlock();

// un bloque de la NVS: 1, leido; 0, no esta (o mide otra cosa); -1, esta y no se deja leer, o solo queda su copia
// (blobsafe.h). getBytes da 0 en todos: tomar un fallo por "vacio" y luego guardar borraba lo que habia
int nvsReadBlob(uint32_t h, const char *key, void *d, size_t n);
