#include "mailbox.h"
#include "blobsafe.h"
#include "link.h"
#include "config.h"
#include "sdmon.h"  // sdReady
#include "voicemsg.h"
#include "pet.h"  // ITEM_COUNT, PET_DEX_MAX: lo que llega tiene que existir en esta placa
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <nvs.h>

// Ver mailbox.h. El cerrojo protege todo lo de abajo: la tarea de red (nucleo 0) y el bucle
// principal (nucleo 1) lo tocan los dos.

struct Friend {
  uint64_t pid;
  uint8_t key[LINK_KEY];
  MailBox box;
  bool hasBox;
  int8_t guestCaps;
  uint8_t caps;      // lo que sabe recibir (MAIL_CAP_*), de su ultima carta, y CAPS_DICHO. En la NVS: "c" + 12 hex
  char nombre[LINK_NAME + 1];  // el ultimo que dijo en una carta
  bool nombreNuevo;            // y aun no lo sabe link.cpp, que es del bucle principal (mailTick)
  uint32_t subeFallo, subeEspera;  // cuando fallo la ultima voz que se le subio (0: no), y cuanto se espera
};
#define VOZ_NO_MS (4 * 3600000UL)  // su buzon la rechazo (4xx: un Worker de antes)
static bool vozEsperando(const Friend &f) { return f.subeFallo && millis() - f.subeFallo < f.subeEspera; }
#define CAPS_DICHO 0x80  // ya se le ha dicho lo que sabe recibir esta placa
uint8_t mailMyCaps = strstr(MAILBOX_URL, "//ntfy.sh") ? 0 : MAIL_CAP_VOICE;

static char miNombre[LINK_NAME + 1] = "";  // linkMyName(), para la tarea de red
static bool miPropio = false;              // lo puso el niño: hay que decirlo aunque no haya nada mas que decir

static SemaphoreHandle_t mx = nullptr;
static Friend fr[MAIL_FRIENDS];
static uint8_t frN = 0;
static MailOut outq[MAIL_OUTQ];
static MailMsg inq[MAIL_INQ];
static uint8_t inN = 0;
static MailSeen seen;
static uint32_t cursor = 0;  // la hora (del buzon) del ultimo mensaje recogido
static char myBox[MAIL_BOX_MAX] = "";
static uint64_t self = 0;
static bool wantNow = false;
static uint32_t lastSync = 0;
static bool synced = false;
// la hora de pared la pone el bucle principal (mailTick): leer el RTC por I2C desde la tarea de red
// chocaria con el tactil
static uint32_t wallNow = 0;
static uint32_t lastPollWall = 0;  // la hora de pared al empezar la ultima recogida buena (los regalos caducados)
// lo de la NVS ya se leyo. Hasta entonces ni se manda, ni se recoge, ni se guarda: las colas vacias pisaban las buenas
static bool loaded = false;
static bool sinAmigos = false;  // no hay ninguno, y alguno no se deja leer: se vuelve a mirar cada minuto (amigosAt)
static uint32_t amigosAt = 0;
static bool outPend = false, inPend = false;  // lo de la RAM no esta (entero) en la NVS: lo guarda mailTick

// la voz que sale y la que entra, de paso entre la tarjeta (bucle principal) y la red. De una en una
struct Voz {
  uint32_t id = 0, n = 0;
  uint8_t *buf = nullptr;
};
static Voz vozSale, vozEntra;
static uint32_t pideVoz = 0;     // la que sale y no esta en memoria
static uint32_t fallaId = 0;     // la que no se deja bajar, cuantas veces y cuando fue la ultima
static uint8_t fallaN = 0;
static uint32_t fallaAt = 0;
static uint32_t dejadas[4];      // a las que se renuncio: lo que se relee del buzon no las trae otra vez, solo si las repiten
static uint8_t dejaN = 0;

static void lock() { if (mx) xSemaphoreTake(mx, portMAX_DELAY); }
static void unlock() { if (mx) xSemaphoreGive(mx); }
void mailLock() { lock(); }
void mailUnlock() { unlock(); }

static void boxKey(uint64_t pid, char *k) {  // clave NVS (15 como mucho): "b" + 12 hex
  snprintf(k, 15, "b%012llx", (unsigned long long)(pid & 0xFFFFFFFFFFFFull));
}
static void capsPon(Friend &f, uint8_t caps) {  // con el cerrojo; solo si cambia (la NVS congela al escribir)
  if (f.caps == caps) return;
  f.caps = caps;
  char k[16];
  boxKey(f.pid, k);
  k[0] = 'c';
  Preferences p;
  p.begin("mail", false);
  p.putUChar(k, caps);
  p.end();
}

// si guardar la cola falla (NVS llena), no se vuelve a intentar enseguida: las respuestas de estancias se
// reintentan solas en cada vuelta del bucle y reescribian la NVS sin parar
static uint32_t outFailAt = 0;  // cuando fallo (0: no fallo); se compara sin signo, sin problema al dar la vuelta

static uint32_t failNow() { uint32_t t = millis(); return t ? t : UINT32_MAX; }  // nunca despues de ahora

static bool saveOut() {
  Preferences p;
  p.begin("mail", false);
  bool ok = blobPut(p, "out", outq, sizeof(outq)) == sizeof(outq);
  p.end();
  outPend = !ok;
  outFailAt = ok ? 0 : failNow();
  return ok;
}

static bool saveIn() {  // false: no cupo, y la NVS se queda como estaba (la cuenta nueva con la cola vieja perdia cartas)
  Preferences p;
  p.begin("mail", false);
  bool ok = blobPut(p, "in", inq, sizeof(inq)) == sizeof(inq);
  inPend = !ok || !p.putUChar("inN", inN) || blobPut(p, "seen", &seen, sizeof(seen)) != sizeof(seen);
  if (inPend) outFailAt = failNow();
  p.end();
  return ok;
}

static void saveCursor() {
  Preferences p;
  p.begin("mail", false);
  p.putUInt("cur", cursor);
  p.end();
}

int nvsReadBlob(uint32_t h, const char *key, void *d, size_t n) {
  char copy[16];
  snprintf(copy, sizeof(copy), "~%s", key);
  for (int i = 0; i < 3; i++) {  // un fallo puede ser de una vez
    size_t len = 0;
    esp_err_t e = nvs_get_blob(h, key, nullptr, &len);
    if (e == ESP_ERR_NVS_NOT_FOUND && nvs_get_blob(h, copy, nullptr, &len) == ESP_ERR_NVS_NOT_FOUND) return 0;
    if (e != ESP_OK) continue;
    if (len != n) return 0;
    if (nvs_get_blob(h, key, d, &len) == ESP_OK) return 1;
  }
  return -1;
}

static bool readOk(esp_err_t e) { return e == ESP_OK || e == ESP_ERR_NVS_NOT_FOUND; }

static void load() {  // con el cerrojo cogido
  nvs_handle_t h;
  if (nvs_open("mail", NVS_READWRITE, &h) != ESP_OK) return;
  memset(outq, 0, sizeof(outq));
  memset(inq, 0, sizeof(inq));
  seen = MailSeen();
  inN = 0;
  uint8_t cuantas = 0, gk = 0;
  size_t n = sizeof(myBox);
  esp_err_t e = nvs_get_str(h, "box", myBox, &n);
  loaded = (readOk(e) || e == ESP_ERR_NVS_INVALID_LENGTH) && readOk(nvs_get_u32(h, "cur", &cursor)) &&
           readOk(nvs_get_u8(h, "inN", &cuantas)) && readOk(nvs_get_u8(h, "gk", &gk)) &&
           nvsReadBlob(h, "out", outq, sizeof(outq)) >= 0 && nvsReadBlob(h, "in", inq, sizeof(inq)) >= 0 &&
           nvsReadBlob(h, "seen", &seen, sizeof(seen)) >= 0;
  nvs_close(h);
  if (!loaded) return;
  Preferences p;
  p.begin("mail", false);
  inN = cuantas > MAIL_INQ ? 0 : cuantas;
  if (seen.repair()) Serial.println("correo: lista de vistos estropeada, vaciada");
  // un corte entre la cola y lo demas: la cuenta acaba en el primer hueco (popAt lo deja a 0), y lo que ya esta
  // en la cola esta visto (si no, el buzon lo volvia a dar y el regalo salia dos veces)
  bool falta = false;
  for (uint8_t i = 0; i < inN; i++) {
    if (!inq[i].id) inN = i;
    else if (!seen.seen(inq[i].id)) { seen.add(inq[i].id); falta = true; }
  }
  if (falta) blobPut(p, "seen", &seen, sizeof(seen));
  if (!gk) {  // el byte de estancia era relleno en las colas antiguas
    for (auto &m : inq) m.gx = 0;
    for (auto &o : outq) o.msg.gx = 0;
    if (blobPut(p, "in", inq, sizeof(inq)) == sizeof(inq) &&
        blobPut(p, "out", outq, sizeof(outq)) == sizeof(outq))
      p.putUChar("gk", 1);
  }
  p.end();
}

void mailBegin() {
  if (!mx) mx = xSemaphoreCreateMutex();
  lock();
  loaded = false;
  self = 0;
  for (int i = 0; i < 5 && !loaded; i++) load();
  if (!loaded) {
    outFailAt = failNow();
    Serial.println("correo: no se deja leer, se reintenta");
  }
  for (int i = 0; i < 5 && !self; i++) {
    Preferences l;
    l.begin("link", true);
    self = l.getULong64("pid", 0);
    l.end();
  }
  unlock();
  mailRefreshFriends();
}

// la hora, y lo que quedo a medias: leer lo guardado (cada 10 s) o guardar lo de la RAM (cada minuto si falla)
void mailTick(uint32_t wall) {
  lock();
  wallNow = wall;
  for (uint8_t k = 0; k < frN; k++)
    if (!vozEsperando(fr[k])) fr[k].subeFallo = 0;  // ya paso (y millis() da la vuelta)
  if ((!loaded || outPend || inPend) && (!outFailAt || millis() - outFailAt >= (loaded ? 60000u : 10000u))) {
    if (!loaded) {
      load();
      outFailAt = loaded ? 0 : failNow();
    }
    if (outPend) saveOut();
    if (inPend) saveIn();
  }
  const bool otra = sinAmigos && millis() - amigosAt >= 60000;
  uint64_t de[MAIL_FRIENDS];
  char nom[MAIL_FRIENDS][LINK_NAME + 1];
  uint8_t n = 0;
  for (uint8_t k = 0; k < frN; k++)
    if (fr[k].nombreNuevo) {
      fr[k].nombreNuevo = false;
      de[n] = fr[k].pid;
      memcpy(nom[n++], fr[k].nombre, sizeof(nom[0]));
    }
  unlock();
  for (uint8_t k = 0; k < n; k++) linkSetFriendName(de[k], nom[k]);
  if (otra) mailRefreshFriends();
}

void mailTellName() {
  lock();
  strncpy(miNombre, linkMyName(), LINK_NAME);
  miPropio = true;  // tambien al volver al de fabrica: ellos tienen el otro
  for (uint8_t k = 0; k < frN; k++) capsPon(fr[k], fr[k].caps & ~CAPS_DICHO);  // saluda() lo lleva
  wantNow = true;
  unlock();
}

void mailRefreshFriends() {
  amigosAt = millis();
  linkFriendsLoad();
  lock();
  strncpy(miNombre, linkMyName(), LINK_NAME);
  miPropio |= linkMyNameSet();
  Friend tmp[MAIL_FRIENDS] = {};
  uint8_t n = 0;
  Preferences p;
  p.begin("mail", true);
  for (uint8_t i = 0; i < linkFriendCount() && n < MAIL_FRIENDS; i++) {
    if (linkFriendRam(i)) continue;  // de prueba (LINK PAIRTEST): sin correo
    const LinkFriend &f = linkFriendAt(i);
    Friend &d = tmp[n++];
    d.pid = f.pid;
    d.guestCaps = -1;
    for (int j = 0; j < frN; j++)
      if (fr[j].pid == d.pid) {
        d.guestCaps = fr[j].guestCaps;
        d.caps = fr[j].caps;
        memcpy(d.nombre, fr[j].nombre, sizeof(d.nombre));
        d.nombreNuevo = fr[j].nombreNuevo;
        d.subeFallo = fr[j].subeFallo;
        d.subeEspera = fr[j].subeEspera;
      }
    memcpy(d.key, f.key, LINK_KEY);
    char k[16];
    boxKey(f.pid, k);
    d.hasBox = p.getBytes(k, &d.box, sizeof(d.box)) == sizeof(d.box) && mailBoxValid(d.box.box);
    k[0] = 'c';
    d.caps = p.getUChar(k, d.caps);  // si no se deja leer, lo que se sabia
  }
  p.end();
  // otra clave con un amigo (se volvieron a emparejar): lo que aun no confirmo iba cerrado con la vieja y alli
  // ya no se abre. Sale otra vez ya, con la nueva (si no, esperaba al reintento de 4 h y el plazo pasaba)
  bool resend = false;
  for (uint8_t n2 = 0; n2 < n; n2++)
    for (uint8_t j = 0; j < frN; j++)
      if (fr[j].pid == tmp[n2].pid && memcmp(fr[j].key, tmp[n2].key, LINK_KEY))
        for (auto &o : outq)
          if (o.on && o.to == tmp[n2].pid && o.msg.type != MT_ACK) {
            o.nextAt = 0;
            resend = true;
          }
  if (resend) {
    saveOut();
    wantNow = true;
  }
  if (!self) {
    Preferences l;
    l.begin("link", true);
    self = l.getULong64("pid", 0);
    l.end();
  }
  memcpy(fr, tmp, sizeof(Friend) * n);
  frN = n;
  sinAmigos = !n && linkFriendsLost();
  unlock();
}

uint64_t mailSelf() {
  lock();
  uint64_t pid = self;
  unlock();
  return pid;
}

void mailMyBox(MailBox &b) {
  lock();
  if (!myBox[0] && loaded) {  // la primera vez (con la radio encendida: esp_random es aleatorio de verdad)
    snprintf(myBox, sizeof(myBox), "tp%08lx%08lx%04lx", (unsigned long)esp_random(), (unsigned long)esp_random(),
             (unsigned long)(esp_random() & 0xFFFF));
    Preferences p;
    p.begin("mail", false);
    p.putString("box", myBox);
    p.end();
  }
  memset(&b, 0, sizeof(b));
  strncpy(b.url, MAILBOX_URL, sizeof(b.url) - 1);
  strncpy(b.box, myBox, sizeof(b.box) - 1);
  strncpy(b.auth, MAILBOX_KEY, sizeof(b.auth) - 1);
  unlock();
}

// por "见面": url\0box\0auth\0, lo que sabe recibir, y el nombre (largo y letras). Los programas de antes no leen el final
size_t mailBoxToWire(const MailBox &b, uint8_t *out, size_t cap) {
  size_t n = 0;
  for (const char *s : { b.url, b.box, b.auth }) {
    size_t l = strlen(s) + 1;
    if (n + l > cap) return 0;
    memcpy(out + n, s, l);
    n += l;
  }
  if (n < cap) out[n++] = mailMyCaps;
  const size_t l = strlen(miNombre);
  if (n + 1 + l <= cap) {
    out[n++] = (uint8_t)l;
    memcpy(out + n, miNombre, l);
    n += l;
  }
  return n;
}

bool mailBoxFromWire(const uint8_t *b, size_t n, MailBox &out, uint8_t *caps, char *name) {
  memset(&out, 0, sizeof(out));
  char *dst[3] = { out.url, out.box, out.auth };
  size_t cap[3] = { sizeof(out.url), sizeof(out.box), sizeof(out.auth) };
  size_t pos = 0;
  for (int f = 0; f < 3; f++) {
    size_t l = 0;
    while (pos + l < n && b[pos + l]) l++;
    if (pos + l >= n || l >= cap[f]) return false;  // sin el 0 final o demasiado largo
    memcpy(dst[f], b + pos, l);
    pos += l + 1;
  }
  if (caps) *caps = pos < n ? b[pos] : 0;
  if (name) {
    name[0] = 0;
    if (pos + 2 < n && b[pos + 1] <= n - pos - 2) linkCleanName(b + pos + 2, b[pos + 1], name);
  }
  bool http = !strncmp(out.url, "https://", 8) || !strncmp(out.url, "http://", 7);
  return http && mailBoxValid(out.box);
}

void mailSetFriendBox(uint64_t pid, const MailBox &b) {
  lock();
  char k[16];
  boxKey(pid, k);
  Preferences p;
  p.begin("mail", false);
  MailBox old;
  bool igual = p.getBytes(k, &old, sizeof(old)) == sizeof(old) && !memcmp(&old, &b, sizeof(b));
  if (!igual) blobPut(p, k, &b, sizeof(b));  // solo si cambio (la NVS congela al escribir)
  p.end();
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) {
      fr[i].box = b;
      fr[i].hasBox = true;
      if (!igual) fr[i].subeFallo = 0;  // otro buzon: a este no se le ha preguntado
    }
  unlock();
  // sin la direccion: la de un Worker propio es de ese amigo (MAIL INFO la enseña si hace falta)
  if (!igual) Serial.printf("correo: buzon de un amigo apuntado (%s)\n", strncmp(b.url, "https://ntfy.sh", 15) ? "propio" : "ntfy.sh");
}

void mailSetFriendCaps(uint64_t pid, uint8_t caps) {
  lock();
  Friend nuevo = {}, *f = &nuevo;  // recien hecho amigo aun no esta en fr: solo se guarda
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) f = &fr[i];
  if (f == &nuevo) {
    f->pid = pid;
    char k[16];
    boxKey(pid, k);
    k[0] = 'c';
    Preferences p;
    p.begin("mail", true);
    f->caps = p.getUChar(k, 0);
    p.end();
  }
  capsPon(*f, (caps & ~CAPS_DICHO) | (f->caps & CAPS_DICHO));
  unlock();
}

void mailForget(uint64_t pid) {  // ya no es amigo: su buzon no se queda ocupando sitio
  lock();
  char k[16];
  boxKey(pid, k);
  Preferences p;
  p.begin("mail", false);
  p.remove(k);
  k[0] = 'c';
  p.remove(k);
  p.end();
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) {  // ni se le escribe ni se le apunta nada mas
      fr[i] = fr[--frN];
      break;
    }
  unlock();
}

bool mailFriendReady(uint64_t pid) {
  lock();
  bool ok = false;
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) ok = fr[i].hasBox;
  unlock();
  return ok;
}

int8_t mailFriendGuestCaps(uint64_t pid) {
  lock();
  int8_t caps = -1;
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid) caps = fr[i].guestCaps;
  unlock();
  return caps;
}

bool mailSend(uint64_t to, MailMsg m, uint32_t *sentId, bool control) {
  lock();
  uint32_t now = wallNow;
  int slot = -1, free = 0;
  for (int i = 0; i < MAIL_OUTQ; i++)
    if (!outq[i].on) {
      if (slot < 0) slot = i;
      free++;
    }
  // postales a un amigo apagado llenaban la cola y luego no se podia contestar a una invitacion
  if (!control && free <= MAIL_OUT_RESERVE) slot = -1;
  if (outFailAt && millis() - outFailAt >= 10000) outFailAt = 0;
  if (!loaded || outFailAt) slot = -1;
  bool ok = false;
  if (slot >= 0) {
    m.from = self;
    if (m.type != MT_VOICE || !m.id)
      do m.id = esp_random(); while (!m.id);
    MailOut &o = outq[slot];
    o = MailOut();
    o.on = true;
    o.to = to;
    o.firstAt = o.nextAt = now;
    o.msg = m;
    ok = saveOut();
    if (ok) {
      if (sentId) *sentId = m.id;
      wantNow = true;
    } else {
      o.on = false;
    }
  }
  unlock();
  return ok;
}

uint32_t mailNewId() {
  uint32_t id;
  do id = esp_random(); while (!id);
  return id;
}

bool mailFriendVoice(uint64_t pid) {
  lock();
  bool ok = false;
  for (uint8_t i = 0; i < frN; i++)
    if (fr[i].pid == pid)
      ok = fr[i].hasBox && !strstr(fr[i].box.url, "//ntfy.sh") && (fr[i].caps & MAIL_CAP_VOICE) &&
           !(fr[i].subeEspera == VOZ_NO_MS && vozEsperando(fr[i]));
  unlock();
  return ok;
}

uint32_t mailVoiceWanted() {
  lock();
  bool sigue = !loaded;  // confirmada, caducada o anulada: ya no hace falta
  for (auto &o : outq) sigue |= o.on && o.msg.id == pideVoz;
  if (!sigue) pideVoz = 0;
  uint32_t id = pideVoz;
  unlock();
  return id;
}

void mailVoiceGive(uint32_t id, uint8_t *buf, uint32_t n) {
  lock();
  free(vozSale.buf);
  vozSale.id = id;
  vozSale.buf = buf;
  vozSale.n = n;
  if (pideVoz == id) pideVoz = 0;
  wantNow = true;
  unlock();
}

bool mailVoiceTake(uint32_t &id, uint8_t *&buf, uint32_t &n) {
  lock();
  bool hay = vozEntra.buf;
  if (hay) {
    id = vozEntra.id;
    buf = vozEntra.buf;
    n = vozEntra.n;
    vozEntra = Voz();
  }
  unlock();
  return hay;
}

// una voz recibida que aun no esta en la tarjeta (con el cerrojo): su sitio en la bandeja, o -1
static int vozPendiente() {
  for (uint8_t i = 0; i < inN; i++)
    if (inq[i].type == MT_VOICE && inq[i].sticker != MAIL_VOICE_READY) return i;
  return -1;
}

static void ponAcuse(uint64_t to, uint32_t de) {  // con el cerrojo
  uint32_t id;
  do id = esp_random(); while (!id);
  if (mailQueueAck(outq, MAIL_OUTQ, to, self, de, id, wallNow) > 0) saveOut();
}

static void popAt(int i);
// una voz que no se deja bajar o guardar (con el cerrojo). A las MAIL_VOICE_TRIES, o `ya`, se olvida la carta como si no
// hubiera llegado: sin acuse, el amigo la repite entera
static void vozMal(uint32_t id, bool ya) {
  if (fallaId != id) fallaN = 0;
  fallaId = id;
  fallaAt = millis();
  if (++fallaN < MAIL_VOICE_TRIES && !ya) return;
  fallaId = 0;
  for (uint8_t k = 0; k < inN; k++)
    if (inq[k].id == id) {
      dejadas[dejaN++ % 4] = id;
      seen.forget(id);
      popAt(k);
      break;
    }
  Serial.println("voz: no se deja bajar, se espera a que la repita");
}
void mailVoiceLost(uint32_t id) {
  lock();
  vozMal(id, false);
  unlock();
}

void mailVoiceSaved(uint32_t id) {
  lock();
  for (uint8_t i = 0; i < inN; i++) {
    MailMsg &m = inq[i];
    if (m.id != id || m.type != MT_VOICE || m.sticker == MAIL_VOICE_READY) continue;
    m.sticker = MAIL_VOICE_READY;
    if (!saveIn()) {  // no quedo apuntado: sin acuse. Se vuelve a bajar
      m.sticker = 0;
      vozMal(id, false);
      break;
    }
    fallaId = 0;
    for (uint8_t k = 0; k < frN; k++)
      if (fr[k].pid == m.from && fr[k].hasBox) ponAcuse(m.from, id);
    wantNow = true;  // que salga el acuse, y a por la siguiente
    break;
  }
  unlock();
}

uint8_t mailOutCount(uint64_t to) {
  lock();
  uint8_t n = 0;
  for (auto &o : outq)
    if (o.on && o.to == to && o.msg.type != MT_ACK) n++;
  unlock();
  return n;
}

// Se llama con el cerrojo cogido.
static MailOut *findOut(uint32_t id) {
  for (auto &o : outq)
    if (o.on && o.msg.id == id) return &o;
  return nullptr;
}

bool mailOutHas(uint32_t id) {
  lock();
  bool found = !loaded || findOut(id);  // sin leer no se sabe: aun no se da por recibida
  unlock();
  return found;
}

bool mailOutCancel(uint32_t id) {
  lock();
  MailOut *o = findOut(id);
  bool ok = false;
  if (o) {
    o->on = false;
    ok = saveOut();
    if (!ok) o->on = true;
  }
  unlock();
  return ok;
}

bool mailFindArrival(uint8_t kind, MailMsg &m, uint8_t skip) {
  lock();
  int i = mailArrivalIndex(inq, inN, kind, skip);
  if (i >= 0) m = inq[i];
  unlock();
  return i >= 0;
}

bool mailPeekArrival(MailMsg &m, uint8_t at) {
  lock();
  bool ok = at < inN;
  if (ok) m = inq[at];
  unlock();
  return ok;
}

static void popAt(int i) {
  memmove(inq + i, inq + i + 1, sizeof(MailMsg) * (inN - i - 1));
  inq[--inN] = MailMsg();
  saveIn();
}

void mailPopArrival() {
  lock();
  if (inN) popAt(0);
  unlock();
}

bool mailInHas(uint32_t id) {
  lock();
  bool found = !loaded;  // sin leer no se sabe: no se borra nada
  for (uint8_t i = 0; i < inN; i++) found |= inq[i].id == id;
  unlock();
  return found;
}

bool mailPopArrivalId(uint32_t id) {
  lock();
  int i = 0;
  while (i < inN && inq[i].id != id) i++;
  bool found = i < inN;
  if (found) popAt(i);
  unlock();
  return found;
}

bool mailFakeArrival(const MailMsg &m) {
  lock();
  bool ok = loaded && inN < MAIL_INQ;
  if (ok) inq[inN++] = m;  // sin guardar: solo para verlo
  unlock();
  return ok;
}

// en el bucle principal: lo que lleva 14 dias sin acuse se deja; un regalo vuelve a la mochila.
// Antes, los plazos de lo que salio sin hora (0) o con el reloj adelantado se recolocan a ahora
bool mailTakeRefund(uint8_t &item) {
  lock();
  uint32_t now = wallNow;
  if (!now || !loaded) { unlock(); return false; }
  bool got = false, recolocado = false;
  for (auto &o : outq) recolocado |= mailOutFixClock(o, now);
  if (recolocado) saveOut();
  if (lastPollWall > now) lastPollWall = 0;  // el reloj fue hacia atras: esa recogida ya no dice nada de estos plazos
  for (auto &o : outq) {
    if (!mailOutRefundReady(o, now, lastPollWall)) continue;
    o.on = false;
    if (o.msg.type == MT_GIFT) {  // la cola se guarda en la vuelta siguiente, con el regalo ya en la mochila y guardada:
      item = o.msg.item;          // al reves, un corte entre las dos escrituras lo perdia
      got = outPend = true;
      outFailAt = 0;
      break;
    }
    saveOut();
  }
  unlock();
  return got;
}

void mailSyncSoon() { lock(); wantNow = true; unlock(); }
void mailSyncCancel() { lock(); wantNow = false; fallaId = 0; unlock(); }
bool mailSyncDue(bool usb) {
  lock();
  bool due = wantNow || (usb && (!synced || millis() - lastSync >= MAIL_EVERY_USB_MS));
  // una voz a medio bajar no espera a la proxima vez: otra vez a los 30 s (pocas veces: MAIL_VOICE_TRIES)
  due |= fallaId && millis() - fallaAt >= MAIL_VOICE_RETRY_MS;
  unlock();
  return due;
}
bool mailSyncWanted() { return mailSyncDue(false); }

// ---------- la red ----------

// El cuerpo de la respuesta, leido a mano. HTTPClient::getString() espera los datos dando vueltas
// sin soltar la CPU (delay(0)): en la tarea de red (CPU 0) el perro guardian salta a los 5 s y
// reinicia la placa, y al encenderla vuelta a empezar. Aqui se espera de verdad, como mucho
// MAIL_BODY_MS; si no llega entero se quedan solo las lineas completas (lo demas, la proxima vez).
#define MAIL_BODY_MS 8000
#define MAIL_BODY_MAX 16384
#define MAIL_LOOKBACK_S 120  // segundos que se vuelven a pedir antes del cursor (ver mailNetSync)
static bool leerCuerpo(HTTPClient &h, String &out) {  // true: llego entero
  out = "";
  int len = h.getSize();  // -1: sin Content-Length, hasta que cierren (HTTP/1.0: nunca troceado)
  WiFiClient *st = h.getStreamPtr();
  if (!st) return len <= 0;  // ya cerrada y sin nada pendiente: vacia (un buzon sin nada nuevo), entera
  // mas de MAIL_BODY_MAX (el Worker guarda 30 dias y la primera vez lo da todo): antes no se leia
  // nada, el cursor no avanzaba y el buzon se quedaba atascado para siempre. Ahora se leen los
  // primeros MAIL_BODY_MAX (las lineas enteras) y lo demas, la proxima vez desde el nuevo cursor
  if (len > 0) out.reserve(len < MAIL_BODY_MAX ? len : MAIL_BODY_MAX + 256);
  uint8_t buf[256];
  uint32_t t0 = millis();
  while (len != 0 && millis() - t0 < MAIL_BODY_MS && out.length() <= MAIL_BODY_MAX) {
    int n = st->available();
    if (n <= 0) {
      if (!st->connected()) break;  // ya no llega nada mas
      delay(10);
      continue;
    }
    if (n > (int)sizeof(buf)) n = sizeof(buf);
    if (len > 0 && n > len) n = len;
    n = st->read(buf, n);
    if (n <= 0) {
      delay(1);
      continue;
    }
    out.concat((const char *)buf, n);
    if (len > 0) len -= n;
  }
  bool entero = len == 0 || (len < 0 && !st->connected());
  Serial.printf("correo: %u B en %lu ms%s\n", out.length(), (unsigned long)(millis() - t0), entero ? "" : " (incompleto)");
  if (!entero) {
    int k = out.lastIndexOf('\n');
    out = k >= 0 ? out.substring(0, k + 1) : String();
  }
  return entero;
}

static void cabeceras(HTTPClient &h) {
  h.setTimeout(8000);
  h.setUserAgent("TamaPoke/2026.11 (+https://github.com/Mu-Muu/TamaPoke)");
}

static int http(bool post, const String &url, const char *auth, const String &body, String *resp, bool *whole = nullptr) {
  bool tls = url.startsWith("https://");
  WiFiClientSecure sc;
  WiFiClient pc;
  if (tls) sc.setInsecure();  // da igual quien conteste: el contenido va cifrado y firmado
  HTTPClient h;
  cabeceras(h);
  if (resp) h.useHTTP10(true);  // la respuesta se lee a mano (leerCuerpo): entera, sin trozos
  if (!h.begin(tls ? (WiFiClient &)sc : pc, url)) return -1;
  if (auth && *auth) h.addHeader("X-Key", auth);
  int code;
  if (post) {
    h.addHeader("Content-Type", "text/plain");
    code = h.POST(body);
  } else {
    code = h.GET();
  }
  if (resp && code == 200) {
    bool e = leerCuerpo(h, *resp);
    if (whole) *whole = e;
  }
  h.end();
  return code;
}

static String boxUrl(const MailBox &b) {
  String u = b.url;
  if (!u.endsWith("/")) u += "/";
  return u + b.box;
}

// la voz `id` de un buzon (tools/mailbox-worker). metodo "POST": sube los n bytes de d; "GET": baja en d como mucho
// n, y n queda con los que hay; "DELETE": la borra. El codigo HTTP; -1 tambien si no llego entera
static int httpVoz(const char *metodo, const MailBox &b, uint32_t id, uint8_t *d, uint32_t &n) {
  char cola[20];
  snprintf(cola, sizeof(cola), "/blob/%08lx", (unsigned long)id);
  String url = boxUrl(b) + cola;
  bool tls = url.startsWith("https://"), baja = !strcmp(metodo, "GET");
  WiFiClientSecure sc;
  WiFiClient pc;
  if (tls) sc.setInsecure();  // va cerrada y firmada (voxSeal)
  HTTPClient h;
  cabeceras(h);
  if (baja) h.useHTTP10(true);
  if (!h.begin(tls ? (WiFiClient &)sc : pc, url)) return -1;
  if (b.auth[0]) h.addHeader("X-Key", b.auth);
  h.addHeader("Content-Type", "application/octet-stream");
  uint32_t t0 = millis();
  int code = h.sendRequest(metodo, baja ? nullptr : d, baja ? 0 : n);
  if (baja && code == 200) {
    int len = h.getSize();  // -1: hasta que cierren
    WiFiClient *st = h.getStreamPtr();
    uint32_t got = 0, ult = millis();
    while (st && got < n && (len < 0 || got < (uint32_t)len) && millis() - ult < MAIL_BODY_MS && ult - t0 < 60000) {
      int k = st->available();
      if (k <= 0) {
        if (!st->connected()) break;
        delay(5);
        continue;
      }
      k = st->read(d + got, (int)min((uint32_t)k, n - got));
      if (k <= 0) { delay(1); continue; }
      got += k;
      ult = millis();
    }
    if (len > (int)n || (len >= 0 && got < (uint32_t)len)) code = -1;  // demasiado larga, o cortada
    n = got;
  } else if (baja) n = 0;
  h.end();
  Serial.printf("voz: %s http %d, %lu B en %lu ms\n", metodo, code, (unsigned long)(n), (unsigned long)(millis() - t0));
  return code;
}

// sube la voz de una carta que toca mandar: el codigo HTTP, o 0 si aun no esta en memoria (la pide a la tarjeta)
static int subeVoz(const Friend &f, uint32_t id) {
  lock();
  Voz v;
  if (vozSale.id == id && vozSale.buf) {
    v = vozSale;
    vozSale = Voz();
  } else if (!vozEsperando(f)) pideVoz = id;  // con dos en cola, cada una pedia la siguiente y la red no descansaba
  unlock();
  if (!v.buf) return 0;
  uint8_t nonce[MAIL_NONCE];
  for (int k = 0; k < MAIL_NONCE; k += 4) linkPut32(nonce + k, esp_random());
  uint32_t n = voxSeal(f.key, nonce, v.buf, v.n);
  int code = httpVoz("POST", f.box, id, v.buf + VOX_PRE, n);
  free(v.buf);  // si hay que repetir, se vuelve a pedir
  lock();
  for (uint8_t k = 0; k < frN; k++)
    if (fr[k].pid == f.pid) {
      fr[k].subeFallo = code == 200 ? 0 : failNow();
      fr[k].subeEspera = code >= 400 && code < 500 ? VOZ_NO_MS : 60000;
    }
  unlock();
  return code;
}

// baja la primera voz que falte (una por vuelta)
static void bajaVoz() {
  lock();
  int i = vozEntra.buf ? -1 : vozPendiente();
  MailMsg m;
  if (i >= 0) m = inq[i];
  uint8_t key[LINK_KEY];
  bool amigo = false;
  for (uint8_t k = 0; k < frN && i >= 0; k++)
    if (fr[k].pid == m.from) {
      memcpy(key, fr[k].key, LINK_KEY);
      amigo = true;
    }
  if (i < 0 && !vozEntra.buf) fallaId = 0;
  unlock();
  if (i < 0) return;
  uint32_t n = 0;
  uint8_t *buf = amigo ? (uint8_t *)ps_malloc(VOX_PRE + VOX_SEAL + VOX_MAX + 1) : nullptr;
  if (buf) {
    MailBox me;
    mailMyBox(me);
    uint32_t cap = VOX_SEAL + VOX_MAX + 1;  // uno de mas: una mas larga no se toma por buena
    if (httpVoz("GET", me, m.id, buf + VOX_PRE, cap) == 200) n = voxOpen(key, buf, cap);
    if (n && !voxOk(buf + VOX_PRE + MAIL_NONCE, n, m.id)) n = 0;
  }
  lock();
  if (n) {
    vozEntra.id = m.id;
    vozEntra.buf = buf;
    vozEntra.n = n;
    fallaAt = millis();  // falta guardarla: la cuenta sigue hasta mailVoiceSaved
  } else {
    free(buf);
    vozMal(m.id, !amigo);
  }
  unlock();
}

// un acuse de voz recibido: ya no hace falta en el buzon del amigo (si no se borra, caduca sola)
#define VOZ_BORRA 4
static struct { uint64_t to; uint32_t id; } borra[VOZ_BORRA];
static uint8_t borraN = 0;
static void borraVoces() {
  for (uint8_t i = 0; i < borraN; i++) {
    lock();
    MailBox b;
    bool hay = false;
    for (uint8_t k = 0; k < frN; k++)
      if (fr[k].pid == borra[i].to && fr[k].hasBox) {
        b = fr[k].box;
        hay = true;
      }
    unlock();
    uint32_t n = 0;
    if (hay) httpVoz("DELETE", b, borra[i].id, nullptr, n);
  }
  borraN = 0;
}

// manda lo que toque (copia fuera del cerrojo: la red tarda). fallos: lo que ya fallo en esta vuelta,
// que no se reintenta en la misma (cada intento sin respuesta tarda hasta 8 s con la radio cogida); sin
// conexion con el buzon, nada mas hasta la proxima vuelta
static_assert(MAIL_OUTQ <= 8, "fallos es un uint8_t: un bit por mensaje");
static void sendDue(uint32_t now, uint8_t &fallos) {
  for (int i = 0; i < MAIL_OUTQ; i++) {
    if (fallos & (1u << i)) continue;
    lock();
    MailOut o = outq[i];
    bool due = mailOutDue(o, now) && !mailOutExpired(o, now);  // un regalo caducado ya no sale: espera a la recogida
    Friend f;
    bool found = false;
    for (uint8_t k = 0; k < frN && due; k++)
      if (fr[k].pid == o.to && fr[k].hasBox) {
        f = fr[k];
        found = true;
      }
    unlock();
    if (!due || !found) continue;
    int voz = o.msg.type == MT_VOICE ? subeVoz(f, o.msg.id) : 200;  // primero la voz; con ella alli, la carta
    if (!voz) continue;
    uint8_t plain[MAIL_PLAIN_MAX], nonce[MAIL_NONCE], sealed[MAIL_SEALED_MAX];
    o.msg.from = mailSelf();  // pudo entrar en la cola sin saberse aun
    mailEncode(plain, o.msg);
    lock();
    const size_t pn = mailTail(plain, mailMyCaps, miNombre);
    unlock();
    for (int k = 0; k < MAIL_NONCE; k += 4) linkPut32(nonce + k, esp_random());
    size_t sn = mailSeal(f.key, nonce, plain, pn, sealed);
    char b64[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
    if (!sn || !b64Encode(sealed, sn, b64, sizeof(b64))) continue;
    int code = voz == 200 ? http(true, boxUrl(f.box), f.box.auth, String(b64), nullptr) : voz;
    Serial.printf("correo: manda tipo %u a %08lx: http %d\n", o.msg.type, (unsigned long)(o.to >> 32), code);
    if (code != 200) {
      fallos |= (uint8_t)(1u << i);
      // conecto y no se sabe si llego: cuenta como que salio, y no vuelve a la mochila sin mirar antes su acuse
      if (code < -1 || code >= 500) {
        lock();
        if (outq[i].on && outq[i].msg.id == o.msg.id && o.msg.type == MT_GIFT && !outq[i].tries) {
          outq[i].tries = 1;
          saveOut();
        }
        unlock();
      }
      if (WiFi.status() != WL_CONNECTED) {  // sin red: nada mas en esta vuelta
        fallos = 0xFF;
      } else if (code < 0) {  // el buzon de ese amigo no contesta: lo demas para el, la proxima vuelta
        lock();             // (solo lo suyo: un buzon caido no deja sin correo a los otros amigos)
        for (int j = i + 1; j < MAIL_OUTQ; j++)
          if (outq[j].on && outq[j].to == o.to) fallos |= (uint8_t)(1u << j);
        unlock();
      }
      continue;
    }
    lock();
    if (outq[i].on && outq[i].msg.id == o.msg.id) {
      mailOutSent(outq[i], now);
      saveOut();
    }
    unlock();
  }
}

// un mensaje recogido: de que amigo es (la clave que lo abre) y que hacer. "otraVez": es de la hora
// del cursor, que ya se recogio la vez pasada (since la incluye): si ya se habia visto, nada (ni acuse)
static void received(uint32_t now, const char *b64, bool otraVez) {
  uint8_t sealed[MAIL_SEALED_MAX], plain[64];
  size_t sn = b64Decode(b64, sealed, sizeof(sealed)), pn = 0;
  if (!sn) return;
  lock();
  MailMsg m;
  int who = -1;
  for (uint8_t k = 0; k < frN && who < 0; k++)
    if (mailOpen(fr[k].key, sealed, sn, plain, pn) && mailDecode(plain, pn, m) && m.from == fr[k].pid) who = k;
  if (who < 0) {  // de nadie conocido (o estropeado): se ignora
    unlock();
    return;
  }
  fr[who].guestCaps = (m.gx & 0x80) ? 1 : 0;
  // (lo que se relee del buzon solo añade: puede ser una que llego tarde, o una de antes de ponerse al dia)
  capsPon(fr[who], (mailCaps(plain, pn) & ~CAPS_DICHO) | (fr[who].caps & (otraVez ? 0xFF : CAPS_DICHO)));
  // lo releido, solo si dice otro: una carta de antes, vuelta a leer, no deshace el nombre que dio despues al verse
  char nom[LINK_NAME + 1];
  if (mailName(plain, pn, nom) && (!otraVez || strcmp(nom, fr[who].nombre))) {
    memcpy(fr[who].nombre, nom, sizeof(nom));
    fr[who].nombreNuevo = true;
  }
  if (!mailMsgUsable(m, ITEM_COUNT, PET_DEX_MAX)) {  // de un firmware mas nuevo: sin acuse, que no se pierda
    unlock();
    Serial.printf("correo: tipo %u de %08lx con algo que esta placa no tiene: no se confirma\n", m.type,
                  (unsigned long)(m.from >> 32));
    return;
  }
  bool cambio = false;
  if (m.type == MT_ACK) {
    for (auto &o : outq)
      if (o.to == m.from && mailOutAcked(o, m.ackOf)) {
        cambio = true;
        if (o.msg.type == MT_VOICE && borraN < VOZ_BORRA) borra[borraN++] = { o.to, m.ackOf };
      }
    if (cambio) saveOut();
    unlock();
    return;
  }
  bool nuevo = !seen.seen(m.id);
  if (m.type == MT_VOICE) {
    if (nuevo && !sdReady) {  // sin tarjeta no hay donde guardarla: como si no hubiera llegado
      unlock();
      return;
    }
    m.sticker = 0;  // aun no esta aqui (lo pone mailVoiceSaved, no quien manda)
  }
  bool dejada = false;
  for (uint32_t d : dejadas) dejada |= d == m.id;
  if (otraVez && (!nuevo || dejada)) {
    unlock();
    return;
  }
  if (nuevo && mailInboxRoom(inN, MAIL_INQ, m)) {  // las postales dejan sitio a las de estancias (plazo de horas)
    const MailSeen antes = seen;
    seen.add(m.id);
    inq[inN++] = m;
    if (saveIn()) Serial.printf("correo: llega tipo %u de %08lx\n", m.type, (unsigned long)(m.from >> 32));
    else {  // no cabe: como si no hubiera llegado, y sin acuse. Lo vuelve a mandar
      inq[--inN] = MailMsg();
      seen = antes;
    }
  }
  bool falta = false;  // una voz sin bajar: su acuse sale cuando este en la tarjeta (mailVoiceSaved)
  for (uint8_t k = 0; k < inN; k++) falta |= inq[k].id == m.id && m.type == MT_VOICE && inq[k].sticker != MAIL_VOICE_READY;
  // acuse (tambien a un repetido: se perdio el anterior). Sin su buzon no saldria nunca y llenaba la cola de
  // salida (14 dias): se guarda igual y se confirma cuando lo repita, ya con el buzon (al veros)
  if (m.type != MT_VISIT && fr[who].hasBox && !falta && (!nuevo || seen.seen(m.id))) ponAcuse(m.from, m.id);
  unlock();
}

// a cada amigo, una vez (y otra cuando cambia mi nombre): lo que sabe recibir esta placa y como me llamo, en un acuse de nada (alli no se ve). Asi, con las dos al
// dia, la voz se ofrece sin esperar a la primera carta
static void saluda() {
  if (!mailMyCaps && !miPropio) return;
  lock();
  for (uint8_t k = 0; k < frN; k++) {
    uint8_t libres = 0;
    for (auto &o : outq) libres += !o.on;
    if (!fr[k].hasBox || (fr[k].caps & CAPS_DICHO) || libres <= MAIL_OUT_RESERVE) continue;
    ponAcuse(fr[k].pid, 0);
    capsPon(fr[k], fr[k].caps | CAPS_DICHO);
  }
  unlock();
}

void mailNetSync() {
  lock();
  wantNow = false;
  lastSync = millis();
  synced = true;
  bool ready = frN;  // sin amigos tambien, si queda algo por salir: un regalo a quien ya no lo es vuelve tras recoger
  for (auto &o : outq) ready |= o.on;
  ready = ready && loaded && self;
  bool inbox = myBox[0];
  uint32_t now = wallNow, lastCursor = cursor;
  const bool ciego = sinAmigos;  // el bucle puede volver a leerlos a mitad de la recogida
  if (!ready) fallaId = 0;
  unlock();
  if (!ready || WiFi.status() != WL_CONNECTED) return;
  uint8_t fallos = 0;
  saluda();
  sendDue(now, fallos);
  // lo mio: lo que haya en mi buzon desde la ultima vez (incluida esa hora: los repetidos se reconocen)
  if (inbox) {
    MailBox me;
    mailMyBox(me);
    String resp;
    // un poco antes del cursor: la lista del buzon (Cloudflare KV) tarda en enseñar lo recien escrito,
    // y una visita de hora anterior al cursor que aun no salia se saltaba para siempre (las visitas no
    // se reenvian). Lo repetido ya se reconoce (seen) y no se vuelve a entregar
    uint32_t desde = lastCursor > MAIL_LOOKBACK_S ? lastCursor - MAIL_LOOKBACK_S : lastCursor;
    String url = boxUrl(me) + "/json?poll=1&since=" + (lastCursor ? String(desde) : String("all"));
    bool whole = false;
    int code = http(false, url, me.auth, String(), &resp, &whole);
    uint32_t maxT = lastCursor;
    int lines = 0;
    for (int a = 0; a < (int)resp.length();) {
      int b = resp.indexOf('\n', a);
      if (b < 0) b = resp.length();
      String line = resp.substring(a, b);
      a = b + 1;
      uint32_t t;
      char msg[(MAIL_SEALED_MAX + 2) / 3 * 4 + 1];
      if (!mailParseLine(line.c_str(), t, msg, sizeof(msg))) continue;
      lines++;
      received(now, msg, lastCursor && t <= lastCursor);
      if (t > maxT) maxT = t;
    }
    lock();
    // un acuse que no quedo en la NVS, o sin saber de quien es nada: se vuelve a pedir
    if (outPend || ciego || sinAmigos) maxT = lastCursor;
    if (maxT != lastCursor) {
      cursor = maxT;
      saveCursor();
    }
    unlock();
    if (code == 200) {
      lock();
      if (mailPollComplete(code, whole, lines)) {
        if (!ciego && !sinAmigos) lastPollWall = now;  // los acuses que habia ya se vieron
      }
      else if (maxT != lastCursor) wantNow = true;  // queda mas: otra recogida ya, desde el cursor nuevo
      // (sin avanzar nada, la de siempre: si no, se repetia sin parar)
      unlock();
    }
    Serial.printf("correo: recoge http %d, %d mensajes\n", code, lines);
  }
  bajaVoz();
  borraVoces();
  sendDue(now, fallos);  // los acuses de lo que acaba de llegar (lo que fallo arriba, la proxima vuelta)
}

void mailInfo() {
  lock();
  Serial.printf("correo: yo %08lx buzon %s en %s%s, cursor %lu, %u amigos, %u por ver\n", (unsigned long)(self >> 32),
                myBox[0] ? myBox : "(aun no)", MAILBOX_URL, MAILBOX_KEY[0] ? " (con clave)" : "", (unsigned long)cursor,
                frN, inN);
  for (uint8_t i = 0; i < frN; i++)
    Serial.printf("  amigo %08lx: %s\n", (unsigned long)(fr[i].pid >> 32), fr[i].hasBox ? fr[i].box.url : "(sin buzon: veros una vez)");
  for (auto &o : outq)
    if (o.on)
      Serial.printf("  sale tipo %u a %08lx, intentos %u, id %08lx\n", o.msg.type, (unsigned long)(o.to >> 32), o.tries,
                    (unsigned long)o.msg.id);
  unlock();
}
