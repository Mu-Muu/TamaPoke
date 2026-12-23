#pragma once
#include <stdint.h>
#include <stddef.h>

// Juegos con un amigo (friend_play.ino) por el enlace de "见面" (link.h): los mensajes y las
// reglas que no necesitan la placa, para probarlas en el PC. Van cifrados y solo entre amigos
// que se oyen; tipos 0x20.. de linkproto.h. Nada de esto da puntos.
//
// Quien empieza algo (una carrera, un gimnasio) es el que manda: sortea y calcula, y el otro
// solo enseña lo que le llega. Asi las dos pantallas ven lo mismo.

// lo que sabe hacer cada placa (HELLO.caps): asi una puede ir por delante de la otra
enum : uint32_t {
  CAP_LINK = 1u << 0, CAP_PLAY = 1u << 1, CAP_GIFT = 1u << 2, CAP_RACE = 1u << 3, CAP_GYM = 1u << 4,
  CAP_MAIL = 1u << 5,  // correo de lejos (mail.h): al verse se dicen su buzon
  CAP_TRADE = 1u << 6, // intercambio de uno de la granja (TradeTx)
};
#define FRIEND_CAPS (CAP_LINK | CAP_PLAY | CAP_GIFT | CAP_RACE | CAP_GYM | CAP_MAIL | CAP_TRADE)

enum : uint8_t {
  FM_DEX = 0x20,         // lo que he criado (la pokedex en bits): para su "visto por un amigo"
  FM_PLAY = 0x21,        // vamos a jugar juntos (los dos a la pantalla de jugar)
  FM_TAP = 0x22,         // toque a mi compañero mientras se juega: dos a la vez = chocar los cinco
  FM_GIFT = 0x23,        // te regalo esto (txid, objeto)
  FM_GIFT_ANS = 0x24,    // lo cojo / no
  FM_INVITE = 0x25,      // ¿vienes? (carrera o gimnasio)
  FM_INVITE_ANS = 0x26,  // si (con mi compañero como atleta) / no
  FM_RACE = 0x27,        // la carrera ya decidida
  FM_ROUND = 0x28,       // una prueba del gimnasio ya decidida
  FM_GYM_END = 0x29,     // como acabo el gimnasio
  FM_CANCEL = 0x2A,      // lo dejo (el que invito se fue)
  FM_MAILBOX = 0x2B,     // mi buzon para el correo de lejos (url, nombre y clave; mailbox.h)
  FM_TRADE = 0x2C,       // intercambio: te doy este (txid, empiezo o contesto, y su ficha entera)
  FM_TRADE_OK = 0x2D,    // si a la pareja (txid y las dos especies)
  FM_TRADE_DONE = 0x2E,  // el tuyo ya esta guardado en mi granja
  FM_TRADE_NO = 0x2F,    // no, o lo dejo (txid y por que: FT_*)
};
enum : uint8_t { FK_RACE = 1, FK_GYM = 2 };
enum : uint8_t { FW_OK = 0, FW_NO, FW_BUSY, FW_CANT };  // respuesta a una invitacion

#define FRIEND_TAP_MS 1000UL     // chocar los cinco: los dos toques con menos de esto
#define FRIEND_ASK_MS 30000UL    // lo que se espera a que el otro conteste (regalo, invitacion)
#define FRIEND_GIFT_IN_MS 25000UL  // el que recibe el regalo, algo menos: un si tarde llegaba cuando el otro ya se lo quedo
#define FRIEND_PLAY_MS 18000UL   // lo que dura jugar juntos (tres juegos de 6 s: correr, pelota, bailar)
#define FRIEND_TRADE_MS 60000UL  // intercambio: lo que espera quien ofrece a que el otro elija, y luego a los dos si
#define FRIEND_TRADE_PICK_MS 55000UL  // el que elige, algo menos: asi su oferta llega antes de que el otro lo deje
#define FRIEND_TRADE_COMMIT_MS 10000UL  // con los dos si: tiempo para guardar y decirlo (aunque se acabe el plazo)
#define FRIEND_TRADE_RESEND_MS 1000UL   // con mi si y sin acabar: se repite (lo que se pierda)

// un compañero como atleta (sport.h Athlete) y como se ve
struct FAthlete {
  int16_t dex = 0;
  uint8_t gA = 100, gD = 100, gS = 100, tA = 0, tD = 0, tS = 0;
  uint8_t mega = 0, shiny = 0;
};
#define F_ATH_LEN 10

struct FInvite {
  uint8_t kind = 0;  // FK_*
  uint8_t a = 0;     // carrera: la prueba; gimnasio: la region
  uint8_t b = 0;     // gimnasio: 0..7 (8 = la liga)
};
#define F_INVITE_LEN 3

struct FInviteAns {
  uint8_t kind = 0, answer = FW_NO;
  FAthlete ath;  // con FW_OK
  uint8_t isNew = 0xFF;  // 1: nunca gane aqui; 0: ya gane; 0xFF: no se sabe
};
#define F_INVITE_ANS_LEN (2 + F_ATH_LEN)  // sin isNew (placas anteriores)
#define F_INVITE_ANS_COOP_LEN (F_INVITE_ANS_LEN + 1)

struct FRace {  // en el orden del que invita: 0 el, 1 el invitado, 2 el rival
  uint8_t ev = 0;
  int16_t dex[3] = { 0, 0, 0 };
  uint8_t shiny[3] = { 0, 0, 0 };
  float marks[3] = { 0, 0, 0 };
};
#define F_RACE_LEN 22

struct FRound {  // una prueba del gimnasio: el equipo (los dos amigos) contra el lider
  uint8_t round = 0, ev = 0, wins = 0, lost = 0;  // marcador antes de esta prueba
  uint8_t league = 0, member = 0;                 // liga: 0..4 a quien se reta; gimnasio: 0
  uint8_t region = 0, gym = 0;                    // gym 8 = la liga
  int16_t mineDex = 0, foeDex = 0;
  uint8_t mineShiny = 0, mineHelper = 0;          // mineHelper: lo hace el compañero del invitado
  float marks[2] = { 0, 0 };                      // 0 el equipo, 1 el lider
};
#define F_ROUND_LEN 22

struct FGymEnd {
  uint8_t won = 0, region = 0, gym = 0, member = 0;
  uint8_t bothNew = 0;  // primera victoria de los dos
};
#define F_GYM_END_LEN 4  // sin bothNew (placas anteriores)
#define F_GYM_END_COOP_LEN (F_GYM_END_LEN + 1)

size_t fPutAth(uint8_t *b, const FAthlete &a);
bool fGetAth(const uint8_t *b, size_t n, FAthlete &a);
size_t fPutInvite(uint8_t *b, const FInvite &v);
bool fGetInvite(const uint8_t *b, size_t n, FInvite &v);
size_t fPutInviteAns(uint8_t *b, const FInviteAns &v);
bool fGetInviteAns(const uint8_t *b, size_t n, FInviteAns &v);
size_t fPutRace(uint8_t *b, const FRace &r);
bool fGetRace(const uint8_t *b, size_t n, FRace &r);
size_t fPutRound(uint8_t *b, const FRound &r);
bool fGetRound(const uint8_t *b, size_t n, FRound &r);
size_t fPutGymEnd(uint8_t *b, const FGymEnd &e);
bool fGetGymEnd(const uint8_t *b, size_t n, FGymEnd &e);
size_t fPutGift(uint8_t *b, uint32_t tx, uint8_t item);  // 5 bytes (y la respuesta: tx, si/no)
bool fGetGift(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &item);

// chocar los cinco: cada placa apunta su toque y el del otro (al llegar); si estan a menos de
// FRIEND_TAP_MS, choca (una vez por pareja de toques)
struct HiFive {
  uint32_t mine = 0, theirs = 0;
  bool haveMine = false, haveTheirs = false;
  bool tapMine(uint32_t now);    // true: acaba de chocar
  bool tapTheirs(uint32_t now);
  void reset() { haveMine = haveTheirs = false; }
 private:
  bool check();
};

// regalos: el que regala lo saca de la mochila cuando le dicen que si (mientras espera, el panel
// tapa la pantalla y no se usa); si dicen que no o no contestan, se lo queda; el que recibe
// apunta los txid ya cogidos para no cogerlo dos veces si la respuesta se perdio y el otro repite
struct GiftOut {
  bool on = false;
  uint32_t tx = 0, until = 0;
  uint8_t item = 0;
  void start(uint32_t t, uint8_t it, uint32_t now) { on = true; tx = t; item = it; until = now + FRIEND_ASK_MS; }
  // llega la respuesta: true si era la nuestra (si dice que si, quien llama quita item)
  bool answer(uint32_t t) { if (!on || t != tx) return false; on = false; return true; }
  bool expired(uint32_t now) const { return on && (int32_t)(now - until) >= 0; }
};
#define GIFT_SEEN 8
struct GiftSeen {
  uint32_t tx[GIFT_SEEN] = {};
  uint8_t n = 0, pos = 0;
  bool seen(uint32_t t) const;
  void add(uint32_t t);
};

// ---------- intercambio de uno de la granja ----------
// Cada uno ofrece uno de su granja (su ficha entera va en la oferta) y los dos dicen que si. Nunca
// se pierde ninguno: lo peor que puede pasar (un mensaje que no llega, uno que se va o se reinicia)
// es que los dos se queden con una copia. Por eso cada placa:
//   1. guarda el suyo (el que llega) solo con mi si y el suyo (un DONE suyo tambien es su si),
//   2. dice DONE ("el tuyo ya esta a salvo en mi granja"),
//   3. y solo con su DONE quita el mio. Guardar va siempre antes que quitar.
// Mi si se repite cada FRIEND_TRADE_RESEND_MS hasta su DONE, y a un si repetido de un intercambio
// ya guardado se contesta otra vez DONE (el mio se pudo perder).
enum : uint8_t { FT_NO = 0, FT_HAVE, FT_SAME, FT_NONE, FT_BUSY, FT_GONE };  // por que no (FM_TRADE_NO)
#define FT_OK 0xFF  // TradeIO::canTrade: se puede
enum : uint8_t { TR_IDLE = 0, TR_ASKED, TR_PICK, TR_PAIR, TR_END };
// lo que el intercambio le dice a la pantalla (Trade::rx y Trade::loop)
enum : uint8_t { TE_NONE = 0, TE_OFFER_IN, TE_PAIR, TE_REPICK, TE_NO, TE_FAIL, TE_DONE };
#define F_TRADE_REC_MAX 96  // la ficha (PetRec, 64 bytes hoy) cabe de sobra
#define F_TRADE_HDR 7       // txid, quien (0 empiezo / 1 contesto), especie

size_t fPutTrade(uint8_t *b, uint32_t tx, uint8_t answer, int16_t dex, const uint8_t *rec, uint8_t len);
bool fGetTrade(const uint8_t *b, size_t n, uint32_t &tx, uint8_t &answer, int16_t &dex, const uint8_t *&rec,
               uint8_t &len);

// lo que hace la placa (en las pruebas, una de mentira)
struct TradeIO {
  virtual bool send(uint8_t type, const uint8_t *b, uint16_t n) = 0;
  virtual bool farmHas(int16_t dex) = 0;
  virtual uint8_t canTrade() = 0;                               // FT_OK, o el FT_* de por que no (al preguntarme)
  virtual bool store(const uint8_t *rec, uint8_t len) = 0;      // el suyo, a mi granja
  virtual bool remove(int16_t dex) = 0;                         // el mio, fuera de mi granja
  virtual ~TradeIO() {}
};

struct Trade {
  uint8_t st = TR_IDLE;
  uint32_t tx = 0, until = 0, resendAt = 0;
  bool host = false;                       // empece yo
  int16_t mine = 0, theirs = 0;            // las dos especies
  uint8_t mineRec[F_TRADE_REC_MAX], mineLen = 0, theirRec[F_TRADE_REC_MAX], theirLen = 0;
  bool iOk = false, theyOk = false, stored = false, gotDone = false, removed = false;
  uint8_t why = FT_NO;                     // con TE_NO / TE_FAIL / TE_REPICK
  int16_t blocked[4] = { 0, 0, 0, 0 };     // las que dijo que ya tiene (para no elegirlas otra vez)
  GiftSeen done;                           // txid ya guardados (a un si repetido: DONE otra vez)

  bool active() const { return st != TR_IDLE && st != TR_END; }
  bool isBlocked(int16_t dex) const;
  // el jugador
  bool offer(TradeIO &io, uint32_t t, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now);  // empiezo
  bool pick(TradeIO &io, int16_t dex, const uint8_t *rec, uint8_t len, uint32_t now);              // contesto
  bool confirm(TradeIO &io, uint32_t now);                                                         // si
  void cancel(TradeIO &io, uint8_t reason);  // no, o me voy (antes de guardar; despues no se puede)
  void reset();  // a cero, menos los txid ya guardados
  // lo que llega (FM_TRADE*) y cada vuelta del bucle; devuelven un TE_*
  uint8_t rx(TradeIO &io, uint8_t type, const uint8_t *b, uint16_t n, uint32_t now);
  uint8_t loop(TradeIO &io, uint32_t now);

 private:
  void sendNo(TradeIO &io, uint32_t t, uint8_t reason);
  void sendOk(TradeIO &io);
  void sendDone(TradeIO &io, uint32_t t);
  uint8_t commit(TradeIO &io, uint32_t now);  // guardar / quitar lo que toque
};
