// TamaPoke - tamagotchi pixel art inspirado en la gen 1
// para Waveshare ESP32-S3-Touch-AMOLED-1.75
//
// Librerias (Library Manager o repo de Waveshare):
//   - "GFX Library for Arduino" (moononournation), con soporte CO5300 QSPI
//   - "SensorLib" (Lewis He), driver tactil CST9217
//
// Placa: ESP32S3 Dev Module | Flash 16MB | PSRAM: OPI PSRAM | USB CDC On Boot: Enabled
//
// Los sprites y la tabla de especies se generan con tools/sprites.py (emit).

#include <Arduino.h>
#include <Wire.h>
#include "Arduino_GFX_Library.h"
#include "TouchDrvCSTXXX.hpp"
#include <ImuDrv.hpp>  // acelerometro QMI8658 (sacudidas)
#include <U8g2lib.h>  // formato de fuente U8g2 (la china es la recortada de zhfont.h)
#include "zhfont.h"   // fuente china recortada (tools/make_zh_font.py)
#include "cyrfont.h"  // fuente cirilica para el ruso (tools/make_cyr_font.py)
#include <esp_sleep.h>
#include <nvs.h>  // nvs_get_stats (HEALTH)
#include <driver/gpio.h>
#include "pin_config.h"
#include "species.h"
#include "dex.h"
#include "pet.h"
#include "blobsafe.h"  // guardar sin que un corte borre nada
#include "mega.h"
#include "sport.h"
#include "gym.h"
#include "gyms.h"   // lideres, medallas y equipos (tools/gen_gyms.py)
#include "fun.h"    // ocio: actividades segun el tipo
#include "sdmon.h"
#include "rtcbat.h"
#include "i18n.h"
#include "audio.h"
#include "blit.h"
#include "power.h"
#include "farm.h"
#include "regions.h"
#include "yard.h"     // la principal vista desde arriba (yard.ino)
#include "hud.h"      // las pildoras de los ajustes y la fila de las monedas
#include "eggspot.h"  // donde caen los huevos (eggs.ino)
#include "persona.h"  // como es cada especie (habit.ino)
#include "travel.h"   // los viajes (travel_ui.ino)
#include "tripsave.h" // y como se guardan
#include "places.h"   // y sus mapas
#include "mapbook.h"  // mapa de viajes (mapbook_ui.ino)
#include "tripdata.h" // lo que hay de los viajes en la tarjeta
#include "rel.h"      // el cariño entre los de casa...
#include "duo.h"      // ...y sus escenas de dos (duos.ino)
#include "chess.h"
#include "wifisync.h"
#include "shake.h"
#include "steps.h"
#include "stackchan.h"
#include "phonesteps.h"
#include "playtimer.h"  // descanso de los padres (rest_ui.ino)
#include "link.h"     // "见面": otra placa por ESP-NOW
#include "friendmsg.h" // y los juegos con un amigo (friend_play.ino)
#include "photos.h"
#include "guest.h"
#include "mailbox.h"  // correo con amigos lejos (mail_ui.ino)
#include "voicemsg.h"
#include "voice.h"    // la voz de los amigos en el correo
#include "holiday.h"
#include "memoir.h"
#include "backup.h"
#include "walltime.h"
#include "config.h"
#include "narrowtext.h"
#include <Preferences.h>

// Version del firmware. Subir este numero en cada release (y manifest.json para
// el instalador web). Se muestra en la pantalla de ajustes y por serie al arrancar.
// version de esta fork: la fecha en que se publica (la base es la v1.18 de socquique)
#define FW_VERSION "2026.12.31"
// commit de la build del instalador web: lo pasa tools/build_web.sh con -DFW_BUILD; vacio al compilar a mano
#ifndef FW_BUILD
#define FW_BUILD ""
#endif

Arduino_DataBus *bus = new Arduino_ESP32QSPI(
  LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3, true /*compartido: ver fastcanvas.h*/);
Arduino_CO5300 *panel = new Arduino_CO5300(
  bus, LCD_RESET, 0 /*rotation*/, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
// Framebuffer completo en PSRAM: dibujamos todo y hacemos flush() (sin parpadeo)
NarrowCanvas *gfx = new NarrowCanvas(LCD_WIDTH, LCD_HEIGHT, panel, LCD_CS);

TouchDrvCST92xx touch;
// fuente CJK activa: de momento siempre false, la carga llegara con el
// soporte de japones/coreano/chino (ver PR #13)
bool gCjkFont = false;
bool gCyrFont = false;  // fuente cirilica activa (ruso)
#define TOUCH_ADDR 0x5A  // CST9217
Pet pet;

// sprite animado de la SD para la especie actual (si existe el archivo)
SdMon mon;          // sprite B/N (respaldo y minijuego si no hay PMD)
PmdMon pmd;         // sprite PMD multi-accion (pantalla principal)
PmdMon evoPmd;      // forma anterior, solo durante el parpadeo de evolucion
int16_t monFor = -2;
bool monShinyFor = false;
bool monMegaFor = false;

// comportamiento del bicho en pantalla
struct {
  uint8_t mode = 0;     // 0 idle, 1 paseo, 2 gesto one-shot
  uint8_t act = PMD_IDLE;
  uint32_t t0 = 0;      // inicio de la animacion en curso
  uint32_t until = 0;   // fin del estado actual
  float x = 233, targetX = 233;
  float y = YARD_CY, targetY = YARD_CY;  // solo en el patio: en el paisaje pisa siempre en PET_GROUND
  uint8_t activity = 0; // ACT_*: que esta haciendo por su cuenta
} beh;
// vida propia del bicho (cuando esta contento y nadie le pide nada)
enum : uint8_t { ACT_IDLE = 0, ACT_LOOK, ACT_WALK, ACT_GESTURE, ACT_HOP, ACT_BALL, ACT_DOZE, ACT_SIT, ACT_SEEK, ACT_HABIT, ACT_COUNT };  // HABIT: la costumbre de su especie (habit.ino)
// expresiones sobre la cabeza (en un bocadillo redondo)
enum : uint8_t { EMO_NONE = 0, EMO_HEART, EMO_NOTE, EMO_EXCLAIM, EMO_QUESTION, EMO_SWEAT, EMO_DOTS, EMO_ZZZ,
                 EMO_ANGRY, EMO_SPARK, EMO_FOOD };
int8_t forceAct = -1;  // consola ACT n: la proxima actividad (pruebas)
uint8_t emote = EMO_NONE;
uint32_t emoteUntil = 0;
struct { bool on = false; float x = 0, vx = 0; uint32_t last = 0; } ball;  // pelota para jugar solo
// comer y jugar: cada vez una forma distinta (al azar)
uint8_t eatStyle = 0, playStyle = 0;
uint32_t eatStart = 0;
uint32_t walkLast = 0;  // instante del ultimo paso del paseo (0 = ninguno aun)
#define PET_GROUND 304  // linea de suelo de la mascota
PmdMon galleryPmd;  // sprite grande de la vista detalle de la galeria (PMD/TPK2, legal)

// galeria pokedex
bool galleryOpen = false;
bool galleryDirty = false;
// la pokedex abre en el menu de regiones; dentro de una region, paginas de 16
int galleryRegion = 0;      // region que se ve (0-8): una pagina por region
bool galleryGrid = false;   // dentro de la region (rejilla); false = su portada
int galleryPage = 0;        // pagina dentro de la region
int16_t galleryDetail = 0;  // dex en vista detalle, 0 = rejilla
// DEXALL (consola serie, pruebas): la galeria muestra toda la pokedex como
// vista, animada y a color. Solo en RAM: no registra nada ni se guarda.
bool galleryShowAll = false;

bool screenOff = false;       // pulsacion corta del boton PWR
uint8_t userDim = 0;          // nivel de brillo elegido en ajustes (power.h): 0 alto, 1 medio, 2 bajo
bool tempF = false;           // temperatura en grados F (ajustes; solo lo que se enseña)
bool yardView = true;         // la principal: true = el patio (lo normal), false = el paisaje (ajustes; yard.ino)
bool batAlways = false;       // en el patio, siempre el porcentaje de la bateria (ajustes; yard.ino)
bool clock12 = false;         // relojes en 12 h con AM/PM (ajustes, issue #15; por defecto 24 h)
bool cardOpen = false;        // ficha del bicho (deslizar vertical)
bool kbOpen = false;          // teclado para renombrar al bicho
char nameBuf[12] = "";
uint8_t nameLen = 0;
uint8_t cardPage = 0;         // 0 perfil, 1 combate, 2-3 medallas, 4 progreso
#define CARD_PAGES 5
bool clockOpen = false;       // pantalla de ajuste de hora (deslizar abajo)
// el RTC perdio la hora al arrancar y aun no hablo con el NTP: la hora sembrada puede ir horas atras. Las
// estancias (plazos entre dos placas) esperan a saberla (guestClock)
bool clockUnsure = false;
// La duda se guarda (NVS "clk", fuera de la copia de seguridad): tras un reinicio, o un apagado con el boton
// (el PMU apaga el ESP32 pero el RTC sigue con la hora sembrada), al arrancar se daba por buena. Se escribe
// solo al cambiar: al sembrar y al llegar la hora de verdad
static void clockUnsureSave(bool v) {
  Preferences p;
  if (p.begin("clk", false)) {
    p.putBool("unsure", v);
    p.end();
  }
}

void clockSure() {
  if (!clockUnsure) return;
  clockUnsure = false;
  clockUnsureSave(false);
}

// escena de bano: espuma sobre el bicho y limpieza al reventar
uint32_t bathUntil = 0;
bool bathPending = false;
struct { int16_t x, y; uint8_t r, ph; } bubbles[14];
uint32_t feedMenuUntil = 0;   // selector de comida abierto hasta este millis

// las 9 especies con sprite propio en flash (respaldo sin SD): dex -> indice
int flashIdxForDex(int16_t dex) {
  static const int8_t IDX[10] = { -1, 3, 4, 5, 0, 1, 2, 6, 7, 8 };
  return (dex >= 1 && dex <= 9) ? IDX[dex] : -1;
}

#define CX 233  // centro de la pantalla redonda
#define CY 233
#define PET_CY 202  // centro vertical del sprite

static const uint16_t INK_K = 0x18C4;  // spriteColor('k')

// botones de icono siguiendo el arco inferior de la pantalla redonda
// (los exteriores van mas altos para no salirse del circulo)
struct Btn {
  int16_t cx, cy;
  const char *const *icon;
};
Btn buttons[4] = {
  { 140, 390, SPR_ICON_FOOD },   // comer
  { 202, 404, SPR_ICON_PLAY },   // jugar
  { 264, 404, SPR_ICON_LIGHT },  // luz
  { 326, 390, SPR_ICON_CLEAN },  // bano
};
#define BTN_HALF 26  // boton de 52x52
#define BTN_HIT 36   // radio tactil (un poco mas generoso)
#define FEED_X 134    // selector de comida: 3 casillas de 66 px (baya, chuche, medicina)
#define FEED_Y 288    // y encima, si hay, otra fila con pescado y frutas (lo del ocio)
#define FEED_H 72
#define FEED_Y2 (FEED_Y - FEED_H - 6)
#define STATUS_Y 22   // fila de arriba: racha, temperatura, bateria y puntos (centrada; mas abajo cabe mas)
int16_t gPtsX0 = 258, gPtsX1 = 330, gPtsY0 = 0, gPtsY1 = 48;  // donde quedaron los puntos (tocarlos abre la tienda)

// grietas del huevo (pixeles 'k' sobre el sprite)
static const uint8_t CRACK1[][2] = { {15,8},{16,9},{15,10} };
static const uint8_t CRACK2[][2] = { {11,13},{12,14},{11,15},{20,12},{19,13},{20,14} };
// estrellas del modo noche
static const uint16_t STARS[][2] = { {120,140},{330,120},{370,210},{95,230},{280,90},{160,95} };

bool wasPressed = false;
// eleccion de inicial (primera partida): Bulbasaur / Charmander / Squirtle, 3 filas
static const int16_t STARTER_DEX[3] = { 1, 4, 7 };
#define STARTER_ROW_Y 110
#define STARTER_ROW_H 70
#define STARTER_ROW_GAP 8
#define STARTER_BK_W 220
#define STARTER_BK_X (CX - STARTER_BK_W / 2)
#define STARTER_BK_Y 350
#define STARTER_BK_H 42
// el idioma, abajo del todo: los ajustes no se abren hasta elegir inicial
#define STARTER_LANG_W 110
#define STARTER_LANG_X (CX - STARTER_LANG_W / 2)
#define STARTER_LANG_Y 400
#define STARTER_LANG_H 38
static const char *const LANG_CODES[LANG_COUNT] = { "EN", "ZH", "ES", "FR", "DE", "IT", "PT", "JA", "KO", "RU", "NL" };
bool starterAskRestore = false;
// boton-CTA de evolucion (centrado, mitad de pantalla; en el patio, entre los puntos y los huevos, que
// con sus lunas y su aviso llegan hasta y=171)
#define EVO_BTN_W 256
#define EVO_BTN_H (ctaHigh() ? 50 : 64)
#define EVO_BTN_X (CX - EVO_BTN_W / 2)
#define EVO_BTN_Y (ctaHigh() ? 114 : 172)
// el mismo boton en la ficha "成长" (ultima pagina): apagado si aun no puede evolucionar
#define CEVO_BTN_W 200
#define CEVO_BTN_H 44
#define CEVO_BTN_X (CX - CEVO_BTN_W / 2)
#define CEVO_BTN_Y 304
// boton-CTA de despedida (mas ancho: lleva el nombre + frase)
#define FAR_BTN_W (ctaHigh() ? 384 : 408)  // mas arriba, la pantalla redonda es mas estrecha
#define FAR_BTN_H (ctaHigh() ? 41 : 58)
#define FAR_BTN_X (CX - FAR_BTN_W / 2)
#define FAR_BTN_Y (ctaHigh() ? 110 : 176)
// el CST9217 avisa por el pin INT cuando hay datos tactiles; lo usamos para no
// leer el bus I2C mientras el chip esta dormido (esa lectura se colgaba ~1s)
volatile bool gTouchIrq = false;
void IRAM_ATTR touchIsr() { gTouchIrq = true; }
bool gTouchLog = false;  // TOUCHLOG (consola): traza de cada gesto, para diagnostico
// acelerometro (mismo bus I2C que el tactil): agitar el huevo / marear al compañero
SensorQMI8658 imu;
bool imuOk = false;
bool gImuLog = false;  // IMULOG (consola): modulo de la aceleracion, para afinar umbrales
ShakeDetector shaker;
StepDetector stepper;
// FIFO del QMI8658: las muestras se guardan aunque la CPU duerma (light sleep:
// solo despierta cada 200 ms) y se procesan todas al leerlas (console.ino)
#define IMU_SAMPLE_MS 16     // 62,5 Hz
#define IMU_LSB_PER_G 4096.0f  // +-8 g
uint8_t imuAddr = 0;         // direccion I2C del QMI8658 (0x6B o 0x6A)
uint8_t imuFifoCtrl = 0;     // FIFO_CTRL tal como lo deja SensorLib (stream, 128)
bool imuFifoOk = false;
uint32_t dizzyUntil = 0;  // mareado (solo visual: no cambia ninguna estadistica)
#define DIZZY_MS 4000
uint8_t gPhase = PH_DAY;  // PH_DAY / PH_TWILIGHT / PH_NIGHT (por la salida y la puesta del sol)
Weather gWxView;          // el tiempo de este frame
// consola CLOCKAT: hora (minuto del dia) que enseñan los relojes, solo en pantalla (-1 = la real)
int16_t gClockForce = -1;
uint32_t shownClock(uint32_t e) { return gClockForce < 0 ? e : e - e % 86400 + (uint32_t)gClockForce * 60; }
int8_t gWxForce = -1, gPhaseForce = -1;  // consola WXSET / PHASE: ver un tiempo o una luz sin esperar
// fiestas: la de hoy (la calcula render) y el cumpleaños del dueño (NVS "fest", consola BDAY)
uint8_t gHoliday = HOL_NONE;
int8_t gHolForce = -1;  // consola HOLI n: ver una fiesta sin esperar a su dia
int8_t gSeasonForce = -1;  // consola SEASON n: ver una estacion
uint8_t gBdayM = 0, gBdayD = 0;
// bocadillo: lo que dice el compañero de vez en cuando
const char *bubbleText = nullptr;
char bubbleBuf[96];
uint32_t bubbleUntil = 0, nextBubble = 0;
// visita de un compañero de la granja (cruza el paisaje, saluda y se va)
PmdMon visitorPmd;
struct {
  bool on = false;
  int8_t dir = 1;      // +1 hacia la derecha
  uint8_t phase = 0;   // 0 llega, 1 saluda, 2 se va
  float x = 0, stopX = 0;
  uint32_t t0 = 0, until = 0, last = 0;
  char name[24] = "";
} vis;
uint32_t nextVisit = 0;
// el de la granja que anda por el patio (yard.ino) y lo que hace con el compañero (duos.ino)
PmdMon farmPmd;
enum { YR_IN, YR_STAY, YR_LEAVE, YR_OUT };  // llega, se queda, va hacia el lado, sale
struct {
  int16_t dex = 0;  // 0: no hay nadie
  uint8_t phase = YR_IN, act = PMD_IDLE;
  const char *say = nullptr;  // al tocarlo otra vez, algo suyo
  int8_t side = 1;
  float x = 0, y = 0, gx = 0, gy = 0;
  int topY = 0;
  uint32_t last = 0, wander = 0, change = 0, nameUntil = 0, still = 0;  // still: desde cuando esta parado
  bool slow = false;  // se va sin prisa: se ha despedido del bebe
  uint32_t aside = 0, plan = 0;  // el compañero le viene encima o esta en medio: hasta entonces va a (sx, sy); cuando lo miro
  float sx = 0, sy = 0;
  int8_t esq = 0;  // con la pelota y un invitado: su esquina (-1, 1)
} yf;
uint32_t yfNext = 0;
int16_t yfBefore = 0;

// para el siguiente drawPmdActM, y solo ese: inclinado (pixeles del dibujo, la fila de arriba), encogido (filas
// que se quitan de la mitad de abajo), en espejo o sin pintar
struct PmdWarp { int8_t lean; uint8_t sink; bool flip, gone; } pmdWarp = {};
// ajustes, el boton de la copia: elegir (guardar ya / restaurar) y despues confirmar
enum : uint8_t { BK_NONE = 0, BK_MENU, BK_ASK_RESTORE, BK_ASK_SAVE };
uint8_t backupAsk = BK_NONE;
// sus dos botones: anchos al elegir, SI / NO al confirmar
#define BK_BTN_Y 252
#define BK_BTN_H 52
#define BK_MENU_X0 78
#define BK_MENU_X1 240
#define BK_MENU_W 148
#define BK_YES_X 118
#define BK_NO_X 248
#define BK_YN_W 100
bool statsOpen = false;   // ajustes: pagina de estadisticas
// cima del ultimo sprite PMD dibujado (gorros, complementos, mareo, bocadillo)
int gPmdTopY = 304 - 150, gPmdTopX = 233;
int hatDiv = 1;  // los gorros y complementos, a la mitad sobre el compañero del patio
uint32_t lastRender = 0;
uint32_t sdEpoch = 0;  // +1 cada vez que se recarga la SD (las miniaturas cambian)
// proteccion del AMOLED: atenuado por inactividad
uint32_t lastInteract = 0;
uint32_t lastUserAt = 0;     // ultimo toque de verdad (comer solo y demas no cuentan): cuidarse solo
uint8_t dimStage = 0;        // 0 despierto, 1 atenuado (90s), 2 casi apagado (5min)
bool swallowGesture = false; // el toque que despierta no acciona nada
uint32_t holdStart = 0;     // pulsacion larga sobre el bicho
uint32_t confirmUntil = 0;  // dialogo "soltar?" activo hasta este millis
uint32_t actionUntil = 0;   // dialogo de pulsacion larga: recoger (granja) / soltar
#define ACT_X0 100  // sus dos botones
#define ACT_X1 238
#define ACT_W 128
// aviso breve sobre cualquier pantalla ("primero el huevo", "falta la SD")
const char *toastMsg = nullptr;
uint32_t toastUntil = 0;
void toast(const char *m) { toastMsg = m; toastUntil = millis() + 2500; }

// granja (compañeros guardados en la SD)
bool farmOpen = false;
bool hubOpen = false;    // a la izquierda de la principal: granja y pruebas deportivas
bool chOpen = false;     // torneo y pruebas de los gimnasios (sports.ino)
bool gymsOpen = false;   // gimnasios (gyms.ino)
bool mapbookOpen = false; // mapa de viajes (mapbook_ui.ino)
bool mapbookDirty = false;
bool funOpen = false;    // ocio: huerto, pesca, mina, expedicion (fun.ino)
bool linkOpen = false;   // "见面": otra placa cerca (link_ui.ino)
bool friendsOpen = false; // "好友": amigos (ver "见面" y el correo de lejos, mail_ui.ino)
PmdMon mailPmd;          // el mensajero que trae el correo a la principal
PmdMon guestPmd;         // el invitado que se queda en casa
GuestState gst;
static GuestHere guestFake;
static int32_t guestTimeOffset = 0;
static uint64_t guestDeclinedPid = 0;
uint32_t grassFxUntil = 0;  // consola GRASSFX: la mata de la hierba se ve un rato (solo se ve)
// consola SHOTNAME: en las capturas, un nombre neutro en vez del del dueño y los de los amigos
// (solo se ve, solo RAM; vacio = los de verdad)
char shotName[17] = "";
const char *shownName(const char *real) { return shotName[0] ? shotName : real; }
PmdMon rivalPmd[2];      // torneo: los rivales; gimnasio: el del jugador (si no es el compañero) y el del lider
// las pruebas (sport.h): nombre, que cuenta, tipos con ventaja y color (torneo y gimnasios)
static const StrId EV_NAME[EV_COUNT] = { S_EV_SPRINT, S_EV_HURDLES, S_EV_SWIM, S_EV_LONGJUMP, S_EV_HIGHJUMP,
                                         S_EV_LIFT, S_EV_CLIMB, S_EV_DIVE, S_EV_SKATE, S_EV_TORCH, S_EV_TRAIL };
static const StrId EV_HOW[EV_COUNT] = { S_HOW_SPRINT, S_HOW_HURDLES, S_HOW_SWIM, S_HOW_LONGJUMP, S_HOW_HIGHJUMP,
                                        S_HOW_LIFT, S_HOW_CLIMB, S_HOW_DIVE, S_HOW_SKATE, S_HOW_TORCH, S_HOW_TRAIL };
static const StrId EV_BONUS[EV_COUNT] = { S_BONUS_SPRINT, S_BONUS_HURDLES, S_BONUS_SWIM, S_BONUS_LONGJUMP,
                                          S_BONUS_HIGHJUMP, S_BONUS_LIFT, S_BONUS_CLIMB, S_BONUS_DIVE,
                                          S_BONUS_SKATE, S_BONUS_TORCH, S_BONUS_TRAIL };
static const uint16_t EV_COL[EV_COUNT] = { 0xC2A8, 0xEB44, 0x2C7B, 0xC4E9, 0x8B9A,
                                           0x7BEF, 0x9407, 0x4C98, 0x4DB8, 0xEA87, 0x5A6E };
bool farmDirty = false;
int farmPage = 0;
int farmDetail = -1;  // indice en la granja en vista detalle, -1 = rejilla
bool albumOpen = false;  // album de recuerdos (dentro de la granja)
int albumPage = 0;

// tienda (pagina 0: comprar) y mochila (pagina 1: usar)
bool shopOpen = false;
bool shopDirty = false;
int shopPage = 0;

// resumen de la ultima sincronizacion del ajedrez: se enseña una vez
ChessReport lastReport;
bool reportPending = false;
bool syncRequested = false;  // consola SYNC o recien guardado el wi-fi: sincronizar ya
uint8_t choiceKind = 0;     // dialogo de decision: 0 ninguno, 1 evolucion, 2 despedida
uint32_t choiceUntil = 0;   // se cierra solo a este millis
int16_t tX0, tY0, tXl, tYl; // gesto en curso (inicio y ultima posicion)
uint32_t tStart = 0;
bool holdFired = false;
bool touchOnGuest = false;  // el gesto empezo sobre el invitado (guest_scene.ino): no es para el compañero
bool touchInScene = false;  // empezo en un juego con el invitado: si el juego acaba con el dedo puesto, no sigue en la principal
bool touchOnFarm = false;   // empezo sobre el de la granja que anda por el patio (yard.ino): tampoco
int8_t touchOnEgg = -1;     // y en cual de los huevos del patio (eggs.ino); -1: en ninguno
bool touchOnMail = false;   // empezo sobre el mensajero o con su carta abierta (mail_ui.ino): no es para el compañero
bool gestureMoved = false;  // el dedo se ha movido en este gesto (ya no es pulsacion larga)
// caricia: pasar el dedo de un lado a otro sobre el bicho
bool strokeFired = false;   // este gesto ya fue caricia (al levantar no es toque ni deslizar)
int16_t strokeLastX = 0, strokeExt = 0;
int8_t strokeDir = 0;
uint8_t strokeTurns = 0;
uint32_t lastStroke = 0;
// reaccion del bicho a un gesto: accion PMD (o REACT_SPIN) durante un rato
#define REACT_SPIN 0xFE    // vuelta: mira a un lado y a otro muy rapido
#define REACT_BOUNCE 0xFD  // saltitos en el sitio (con su tamaño de siempre: la accion
                           // Hop de PMD tiene un lienzo alto y se dibujaria mas pequeño)
uint8_t reactAct = 0;
uint32_t reactUntil = 0;
float walkSpeed = 30.0f;  // px/s del paseo (mas rapido si lo arrastras o lo inclinas)
// arrastrar: pulsar quieto sobre el bicho un momento y luego mover el dedo
bool dragOn = false, dragFired = false, earlyMove = false;
// circulo alrededor del bicho: angulo acumulado
float circAng = 0, circLast = 0;
bool circHave = false, circFired = false;
// toques sobre el bicho: doble toque, cosquillas
uint32_t lastPetTap = 0, tapTimes[16];
uint8_t tapCount = 0;
uint32_t lastTickle = 0, lastAnnoy = 0;
// orientacion: boca abajo apaga y duerme; inclinado, el bicho va hacia abajo
FaceDown faceDown;        // boca abajo se apaga la pantalla (power.h)
#define TILT_SIGN 1       // si al inclinar va hacia el lado alto, cambiar a -1
// celebraciones: subir de nivel y cosecha de la granja
uint32_t levelUpUntil = 0, harvestUntil = 0, hockeyUntil = 0, weekUntil = 0;
uint16_t levelUpShow = 0;
uint32_t unlockUntil = 0;  // region recien abierta (cartel)
uint8_t unlockShow = 0;
char harvestMsg[48];
char hockeyMsg[64];  // cartel de la practica de hockey: minutos de hoy y puntos
StrId phoneBanner = S_HOCKEY_BANNER;  // su titulo: hockey o premio de casa (los dos vienen del movil)
// nombre de cada objeto de la tienda (orden de ITEM_*)
static const StrId ITEM_NAME[ITEM_COUNT] = {
  S_ITEM_CANDY, S_ITEM_MEDICINE, S_ITEM_POTION_STR, S_ITEM_POTION_SPD, S_ITEM_SHINY_CHARM,
  S_ITEM_EGG_COMMON, S_ITEM_EGG_RARE, S_ITEM_EGG_LEGEND, S_ITEM_POTION_HATCH, S_ITEM_MEGA_STONE,
  S_ITEM_FRUIT_STA, S_ITEM_FRUIT_RES, S_ITEM_FRUIT_VIT, S_ITEM_FRUIT_GOLD, S_ITEM_FISH, S_ITEM_PEARL, S_ITEM_SHARD,
  S_ITEM_EGG_WATER, S_ITEM_EGG_FOSSIL, S_ITEM_POTION_END, S_ITEM_MINT, S_ITEM_SHINY_CANDY,
};

// ---------- compartido entre pestañas (las .ino se unen por orden alfabetico) ----------
// selector de comida, fila de arriba: pescado y frutas que haya en la mochila
static int feedExtras(uint8_t out[5]) {
  static const uint8_t ITEMS[5] = { ITEM_FISH, ITEM_FRUIT_STA, ITEM_FRUIT_RES, ITEM_FRUIT_VIT, ITEM_FRUIT_GOLD };
  int n = 0;
  for (uint8_t it : ITEMS)
    if (pet.bag[it]) out[n++] = it;
  return n;
}
#define C565(r, g, b) ((uint16_t)((((r) >> 3) << 11) | (((g) >> 2) << 5) | ((b) >> 3)))
#define HORIZON 232  // linea donde el cielo se encuentra con el suelo
#define C_GOLD C565(0xf0, 0xc0, 0x30)
#define C_RED C565(0xe0, 0x22, 0x22)
bool gNight = false;  // noche real (por hora) o durmiendo: lo fija render()
uint8_t gTextSize = 1;
int gFontAscent = 0;  // px de la Y de setCur() a la linea base con el tamano activo, 0 = fuente clasica
#define CJK_FONT_ZH u8g2_font_tp_zh16
#define CJK_FONT_ZH_S u8g2_font_tp_zh12
#define CYR_FONT u8g2_font_tp_cyr  // ruso: la 5x8 de U8g2 con otro punto (cyrfont.h)
#define CYR_ADV 5                          // avance fijo de la 5x8 (la latina, 6)
int gAsc16 = 0, gAsc12 = 0, gAlt16 = 0, gAlt12 = 0;  // de cada fuente china, medidos: ascenso y alto de sus letras
int gAscCyr = 0;             // y el de la cirilica
uint8_t gReqSize = 1;        // ultimo tamano pedido (textW lo restaura)
bool screenKeyValid = false;  // (el renderer del host lo invalida entre escenas)
uint32_t lastScreenKey = 0;

void setup() {
  Serial.setRxBufferSize(8192);  // la transferencia a SD llega en bloques de 2 KB
  Serial.begin(115200);
  // CRITICO: sin esto, Serial.print BLOQUEA el juego cuando no hay un
  // monitor serie abierto en el host (el bufer TX del USB CDC se llena
  // y nadie lo vacia) -> con timeout 0 los mensajes se descartan
  Serial.setTxTimeoutMs(0);
  if (FW_BUILD[0]) Serial.printf("TamaPoke fw v%s (%s)\n", FW_VERSION, FW_BUILD);
  else Serial.printf("TamaPoke fw v%s\n", FW_VERSION);
  blobRepair();  // lo que un corte dejo a medio guardar, antes de leer nada
  loadLang();  // idioma guardado (ES por defecto)
  Wire.begin(IIC_SDA, IIC_SCL);
  // CST9217 (tactil), AXP2101 (PMU) y PCF85063 (RTC) comparten este bus I2C.
  // Red de seguridad para PMU/RTC (SensorLib NO respeta este timeout en el
  // tactil; el cuelgue del tactil dormido se resuelve gateando por INT, ver
  // handleTouch).
  Wire.setTimeOut(50);

  // CRITICO: encender la alimentacion del panel (BLDO1=OLED VDD 3.3V) ANTES de
  // inicializar el display. Si el PMU se reseteo (drenaje total), este rail
  // queda OFF y la pantalla se ve negra aunque el resto de la placa funcione.
  pmuEnablePanel();

  // QSPI a 80MHz (por defecto 40): el flush del framebuffer es el cuello de
  // botella del fps (~56ms a 40MHz). Si el panel mostrara basura, bajar a 40M.
  if (!gfx->begin(80000000)) Serial.println("gfx->begin() fallo");
  gfx->onTop = drawOnTop;
  {  // nivel de brillo (ya desde el primer fotograma, sin fogonazo) y unidad de temperatura
    Preferences p;
    p.begin("tamapoke", true);
    userDim = p.getUChar("bri", 0) % BRIGHT_LEVELS;
    tempF = p.getBool("tempf", false);
    clock12 = p.getBool("h12", false);
    yardView = p.getBool("yard", true);
    batAlways = p.getBool("batpc", false);
    p.end();
  }
  panel->setBrightness((uint8_t)(180 * userBrightPct(userDim) / 100));
  applyLangFont();  // fuente del idioma guardado (clasica salvo CJK)

  touch.setPins(TP_RESET, TP_INT);
  bool touchOk = false;
  for (int i = 0; i < 3 && !touchOk; i++) {  // a veces falla al primer intento
    touchOk = touch.begin(Wire, 0x5A, IIC_SDA, IIC_SCL);
    if (!touchOk) delay(150);
  }
  if (!touchOk) Serial.println("CST9217 no detectado");
  // begin() deja el chip en modo comando (lee la identidad y no sale);
  // hace falta un reset por hardware para que vuelva a reportar toques
  touch.reset();
  touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
  touch.setMirrorXY(true, true);  // el panel esta montado girado 180 grados
  // INT activo-bajo: salta cuando hay datos. Gatea las lecturas I2C (ver loop)
  pinMode(TP_INT, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(TP_INT), touchIsr, FALLING);

  if (imu.begin(Wire, QMI8658_L_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) imuAddr = QMI8658_L_SLAVE_ADDRESS;
  else if (imu.begin(Wire, QMI8658_H_SLAVE_ADDRESS, IIC_SDA, IIC_SCL)) imuAddr = QMI8658_H_SLAVE_ADDRESS;
  imuOk = imuAddr != 0;
  if (imuOk) {
    // 62,5 Hz: SensorLib elige el codigo por la tabla de 6DOF (56 -> 0x7), que con
    // solo el acelerometro son 62,5 Hz (pedir 125 daba 250). Filtro al 13 % del
    // ODR (~8 Hz): el de por defecto (2,7 %) se comeria aqui pisadas y sacudidas.
    imu.configAccel(AccelFullScaleRange::FS_8G, 56.0f, SensorQMI8658::LpfMode::MODE_3);
    imu.enableAccel();
    // los pasos los cuenta steps.h con estas muestras (el podometro del chip no
    // cuenta); la FIFO guarda las ultimas 128 (2 s) y se lee a mano (console.ino)
    imuFifoOk = imu.configFifo(SensorQMI8658::FifoMode::STREAM, SensorQMI8658::FifoSamples::SAMPLES_128) &&
                imuReg(0x14, &imuFifoCtrl, 1);
    imuFifoCtrl &= 0x7F;  // sin FIFO_rd_mode
    if (!imuFifoOk) Serial.println("FIFO del QMI8658 no disponible");
  } else {
    Serial.println("QMI8658 no detectado");
  }

  pet.seedFn = eggNewSeed;
  pet.begin();
  // algo que no se deja leer (y que no se guardaria en todo el rato) puede ser solo de este arranque: se prueba otro, uno
  if ((pet.frozen || pet.aMedias()) && esp_reset_reason() != ESP_RST_SW) {
    Serial.println("partida: algo no se deja leer, se arranca otra vez");
    ESP.restart();
  }
  {  // la NVS al arrancar (ver printMemHealth): si va casi llena, que se vea en el registro
    nvs_stats_t nv = {};
    if (nvs_get_stats(nullptr, &nv) == ESP_OK)
      Serial.printf("nvs: %u de %u entradas usadas%s\n", (unsigned)nv.used_entries, (unsigned)nv.total_entries,
                    nv.available_entries < 60 ? " (CASI LLENA: los guardados pueden fallar)" : "");  // free_entries cuenta tambien la pagina de reserva
  }
  sdBegin();
  rtcBegin();
  if (backupResume()) restartRestored();  // un corte la dejo a medias
  thumbs.load();
  farmLoad(pet);  // especies de la granja: no salen de huevo ni de evolucion

  // reloj real: aplica el tiempo que estuvo apagado
  batBegin();
  pwrSetup();
  uint32_t e = rtcEpoch();
  if (e == 0) {
    // Sin pila de respaldo, el PCF85063 pierde la hora al cortar la
    // alimentacion. Sembrar siempre la fecha fija haria RETROCEDER el tiempo de
    // juego respecto a lo ya guardado, y eso rompe la racha, la edad y la hora
    // de la escena. Se siembra con la ultima hora vista, si es posterior, para
    // que el tiempo no vaya nunca hacia atras. Los minutos apagado se pierden
    // igual (sin RTC no hay forma de saberlos), pero nada se descuadra.
    uint32_t seed = 1767225600UL;             // RTC virgen de verdad
    uint32_t seen = pet.savedEpoch();         // usa la NVS que pet ya tiene abierta
    if (seen > seed) seed = seen;
    rtcSetEpoch(seed);
    e = rtcEpoch();
    clockUnsure = true;
    clockUnsureSave(true);
    Serial.printf("RTC sin hora: sembrado en %u%s\n", seed,
                  seen > 1767225600UL ? " (desde la ultima hora guardada)" : "");
  }
  if (!clockUnsure) {  // sembrada en un arranque anterior y aun sin NTP: sigue sin saberse
    Preferences p;
    if (p.begin("clk", false)) {
      clockUnsure = p.getBool("unsure", false);
      p.end();
    }
    if (clockUnsure) Serial.println("RTC: hora aun sin confirmar (sembrada antes, sin NTP desde entonces)");
  }
  pet.syncClock(e);
  playTimerBegin(millis(), e);  // antes del primer fotograma: un reinicio en descanso no enseña el juego
  if (restActive()) pet.setGuardian(true, true);
  powerBootLog(e);  // por que arranco (diagnostico de apagones: consola POWER)
  // arranca con la pantalla encendida: si dormia por tenerla apagada, despierta
  // (de noche sigue dormido hasta la mañana)
  pet.screenNap(false);
  duosBegin();

  audioBegin();  // ES8311 + I2S + amplificador (suena un jingle de arranque)

  {
    Preferences f;
    f.begin("fest", true);
    gBdayM = f.getUChar("bm", 0);
    gBdayD = f.getUChar("bd", 0);
    f.end();
  }

  tripBegin();  // de viaje o en casa (travel_ui.ino)

  // el correo antes que la tarea de red: ella usa su cerrojo y su cola (mailNetSync)
  mailBegin();  // correo con amigos lejos (lo que salia o llego se conserva)
  guestBegin();
  netSetUsb(usbPresent());
  netBegin();  // tiempo cada hora y, con USB, Stack-chan (en el otro nucleo)
  linkSetGameHandler(friendRx);  // "见面": los mensajes de los juegos con un amigo
  if (backupPending()) toast(T(S_BK_FAIL));  // hasta que se guarde o se restaure a mano

  lastInteract = lastUserAt = millis();
}

// carga/descarga el sprite de SD cuando cambia la especie
void ensureMon() {
  if (pet.speciesId == monFor && monShinyFor == pet.shiny && monMegaFor == pet.isMega() && !sdDirty) return;
  // los ficheros recien recibidos pueden incluir un thumbs.bin nuevo, que se
  // cargaba solo en setup(): sin esto no se veia en la galeria hasta reiniciar
  if (sdDirty) { thumbs.unload(); thumbs.load(); sdEpoch++; }
  sdDirty = false;
  monFor = pet.speciesId;
  monShinyFor = pet.shiny;
  monMegaFor = pet.isMega();
  const bool aqui = pet.evolving() && yardOn();  // evoluciona donde esta
  mon.unload();
  pmd.unload();
  if (!aqui) {
    beh.x = 233;
    beh.y = YARD_CY;
    eggsStand(beh.x, beh.y);
  }
  beh.targetX = beh.x;
  beh.targetY = beh.y;
  beh.mode = 0;
  beh.until = 0;
  if (pet.speciesId >= 1 && pet.speciesId <= DEX_COUNT) {
    if (monMegaFor) pmd.load(pet.speciesId, pet.shiny, true);  // megaevolucionado (mega.h)
    if (!pmd.loaded) pmd.load(pet.speciesId, pet.shiny);       // principal: PMD
    if (!pmd.loaded) mon.load(pet.speciesId, pet.shiny);  // respaldo: B/N
  }
}

// el resto de HEALTH (el latido y la consola), para ver en la placa lo que va justo: lo minimo que
// les ha quedado libre a la pila del bucle (8 KB; la sincronizacion del ajedrez hace TLS aqui) y a
// la de la tarea de red, la PSRAM libre (sprites, fondo, descargas) y las entradas usadas de la NVS:
// con esta tabla de particiones son 20 KB, y si se llena los guardados fallan sin avisar
static uint32_t frames = 0, framesMs = 0, frameMax = 0, lapMax = 0;  // desde el ultimo HEALTH: cuanto tarda un fotograma, y la vuelta mas larga
void printMemHealth() {
  nvs_stats_t nv = {};
  nvs_get_stats(nullptr, &nv);
  Serial.printf(" stk=%u net=%u psram=%u psmin=%u nvs=%u/%u\n", (unsigned)uxTaskGetStackHighWaterMark(nullptr),
                (unsigned)netStackFree(), (unsigned)ESP.getFreePsram(), (unsigned)ESP.getMinFreePsram(),
                (unsigned)nv.used_entries, (unsigned)nv.total_entries);
  Serial.printf("frame=%u/%u ms lap=%u ms\n", (unsigned)(frames ? framesMs / frames : 0), (unsigned)frameMax, (unsigned)lapMax);
  frames = framesMs = frameMax = lapMax = 0;
}

void loop() {
  uint32_t now = millis();
  pet.update(now);
  {  // acaba la despedida (o soltarlo): los huevos salen bajo el dedo y un toque ya elegia uno
    static bool habiaCer = false;
    bool cer = pet.ceremony != CER_NONE;
    if (habiaCer && !cer) tapGuard(800);
    habiaCer = cer;
  }

  // el amplificador sigue al estado de sueno (la llamada sale sola si no cambia).
  // Aqui cubre todas las vias: el boton de luz, el sueno nocturno y el que llega
  // aplicado desde la progresion offline.
  audioSetSleeping(pet.sleeping);

  // avisa con un sonido cuando el bicho pasa a estar listo para evolucionar
  // (incluye el caso de cumplir al despertar). canEvolveNow es false durmiendo.
  static bool wasEvoReady = false;
  bool evoReady = pet.wantEvolveButton() && !guestCompanionAbroad();  // de visita no hay boton (suena al volver)
  if (evoReady && !wasEvoReady) sfxPlay(SFX_MEDAL);
  wasEvoReady = evoReady;
  // aviso sombrio cuando el bicho esta a punto de escaparse por abandono
  static bool wasRunReady = false;
  bool runReady = pet.canRunawayNow() && !guestCompanionAbroad();
  if (runReady && !wasRunReady) sfxPlay(SFX_DENY);
  wasRunReady = runReady;

  handleTouch();
  handleShake(now);
  handleSerial();
  ensureMon();

  // pulsacion corta del PWR: pantalla on/off
  static uint32_t lastPwr = 0;
  if (now - lastPwr > 250) {
    lastPwr = now;
    if (pwrShortPressed()) {
      screenOff = !screenOff;
      faceDown.used(now);
      pet.screenNap(screenOff);  // pantalla apagada = a dormir; encendida = despierta
      if (!screenOff) wakeUI();
    }
  }
  // con bateria y 5 min sin tocarla se apaga sola, como con el boton (autoScreenOff, power.h)
  static uint32_t noUsbSince = 0;
  PowerCtx pw = powerCtx(now);
  if (pw.usb) noUsbSince = 0;
  else if (!noUsbSince) noUsbSince = now ? now : 1;
  if (autoScreenOff(pw, noUsbSince ? now - noUsbSince : 0)) {
    screenOff = true;
    pet.screenNap(true);
  }

  updateBrightness(now);

  // bateria al limite seguro (sin USB): se guarda la partida y se apaga el PMU antes de que la
  // celda baje mas; el RTC conserva la hora
  if (batShouldShutdown() && !usbPresent()) {
    pet.flushSave();
    panel->setBrightness(0);
    batPowerOff();
  }

  // vuelca el autoguardado periodico SOLO con la pantalla atenuada/apagada o
  // durmiendo: la escritura a NVS congela ~1s ambos cores (caché de flash off),
  // y aqui no hay animacion que se corte ni dedo esperando respuesta. Con 90s
  // de inactividad la pantalla ya atenua, asi que se vuelca enseguida; el uso
  // activo persiste igual por los guardados de cada accion (comer/jugar/...).
  if (pet.savePending() && (screenOff || dimStage >= 1 || pet.sleeping)) {
    pet.flushSave();
  }

  // red: con USB se queda en linea para Stack-chan; sus ordenes se hacen aqui
  static uint32_t lastUsb = 0;
  if (now - lastUsb > 2000) {
    lastUsb = now;
    bool usb = usbPresent();
    netSetUsb(usb && !pet.frozen);  // en la prueba del nido, sin linea: lo que llegara se perderia
    // enchufado y sin que nadie lo atienda 10 min, o descansando (tambien con bateria): se cuida solo
    pet.setGuardian(restActive() || (usb && idleSince(now, lastUserAt) > 10UL * 60 * 1000), restActive());
  }
  stackchanService();
  // "见面": la radio habla con otra placa (link.cpp). Si se cerro sola (3 min sin tocar), la pagina tambien
  if (linkActive()) {
    linkSetSelf(pet.isEgg() || pet.vacant ? 0 : pet.speciesId, pet.shiny, pet.level());
    linkLoop(now);
    // en la pagina, lo que llega de la otra placa (alguien que llega o se va, una pregunta) enciende la
    // pantalla: si no, con USB el reloj de espera taparia la pregunta (no cuenta como toque)
    static uint8_t vistos = 0, vistoSt = LP_IDLE;
    uint8_t n = linkNearbyCount(), st = linkPairing().st;
    if (linkOpen && (n != vistos || st != vistoSt)) wakeScreen(now);
    vistos = n;
    vistoSt = st;
    // la pregunta de amistad sale sola (o al volver de la pagina de un amigo) bajo el dedo: el toque
    // que iba a una fila la contestaba, casi siempre que no
    static bool promptVisto = false;
    // tapada aun no se ve: otra pagina encima (una carrera a la que se fue desde la lista, la tienda...), la de un
    // amigo o una pregunta suya
    bool prompt = pageSeen(linkOpen) && !wifiPortalActive() && !friendScreenOpen() && !friendOverlay() && st == LP_PROMPT;
    if (prompt && !promptVisto) tapGuard(600);
    promptVisto = prompt;
  }
  friendLoop(now);  // juegos con un amigo: plazos, la pokedex y la foto del dia
  // correo con amigos lejos: la hora para la tarea de red; al cerrar "见面" los amigos pueden haber
  // cambiado (o su buzon); un regalo que no llego en 14 dias vuelve; el mensajero de la principal
  mailTick(pet.lastSeenEpoch);
  static bool linkEra = false;
  if (linkEra && !linkActive()) mailRefreshFriends();
  linkEra = linkActive();
  uint8_t devuelto;
  if (!pet.frozen && !pet.sinBolsa() && mailTakeRefund(devuelto)) {
    if (!friendTestMode() && devuelto < ITEM_COUNT) {
      pet.give(devuelto, 1);
      pet.flushSave();
      mailTick(pet.lastSeenEpoch);  // y ya guardado, fuera de la cola (al reves, un corte en medio lo perdia)
      if (pet.vacant) tapGuard(600);  // un huevo que vuelve mete una fila en el selector, bajo el dedo
    }
    toast(T(S_ML_BACK));
  }
  if (!pet.frozen || guestFake.on) guestTick(now);
  if (!pet.frozen) mailVisitTick(now);
  vozTick(now);
  if (linkOpen && !linkActive()) linkOpen = false;

  // hora del NTP (al arrancar y cada hora): si el reloj se ha ido mas de 10 s
  // (o se paro sin corriente), se corrige. Sin aplicar progresion: si estuvo
  // parado, ese rato no cuenta para el bicho.
  uint32_t utcNtp;
  if (netTimeTake(utcNtp) && utcNtp > 1700000000) {
    clockSure();  // ya se sabe la hora (corregida abajo si hacia falta)
    uint32_t wall = wallFromUtc(utcNtp), rtc = rtcEpoch();
    int32_t diff = (int32_t)(wall - rtc);
    if (diff >= 10 || diff <= -10) {
      rtcMoveTo(wall);
      pet.setClock(wall);
      Serial.printf("hora: corregida %+ld s\n", (long)diff);
    }
  }
  uint8_t lugar = netPlaceNews();  // ciudad nueva del portal Wi-Fi (el reloj se corrige con el NTP de detras)
  if (lugar) toast(T(lugar == 1 ? S_PLACE_OK : S_PLACE_BAD));

  // portal de configuracion del wi-fi: al guardar, cerrar y sincronizar
  if (wifiPortalActive() && wifiPortalLoop()) {
    delay(1500);  // que el movil reciba la pagina de "guardado"
    wifiPortalStop();
    pet.setEasyRegions(wifiPortalEasy());
    toast(T(S_WIFI_SAVED));
    syncRequested = true;
  }

  // sincronizacion diaria del ajedrez: la primera vez que se ve un dia nuevo
  // (a medianoche si esta encendida; si estaba apagada, al encenderla). Si
  // falla, se reintenta a los 30 min. Sin cuenta de chess.com no se intenta.
  static uint32_t nextSyncCheck = 0;
  if (!wifiPortalActive() && !linkActive() && !pet.frozen && (syncRequested || (int32_t)(now - nextSyncCheck) >= 0)) {
    nextSyncCheck = now + 60000;
    if (syncRequested || (wifiHasCreds() && rtcEpoch() / 86400 != chessSyncDay())) {
      bool manual = syncRequested;
      syncRequested = false;
      if (chessHasAccount() && !runChessSync(manual)) nextSyncCheck = now + 30UL * 60 * 1000;
    }
  }

  // anota la hora real cada 30 s (se persiste en cada save del juego)
  static uint32_t lastClock = 0;
  if (now - lastClock > 30000) {
    lastClock = now;
    uint32_t e = rtcEpoch();
    if (e) pet.lastSeenEpoch = e;
    pet.setWeather(petWeather());
    // de noche, si nadie le apaga la luz, se duerme solo (y por la mañana se levanta)
    if (pet.lastSeenEpoch)
      pet.nightCheck((int)((pet.lastSeenEpoch / 60) % 1440), idleSince(now, lastInteract) > 10UL * 60 * 1000);
  }
  tripTick(now);  // a las 7, a otro sitio (travel_ui.ino)

  // copia de seguridad diaria en la SD (una sola: la nueva sustituye a la de ayer),
  // con la pantalla a oscuras o el bicho dormido (vuelca antes lo pendiente)
  static uint32_t backupDay = 0, nextBackupTry = 0;
  if (sdReady && !pet.frozen && pet.lastSeenEpoch && (screenOff || dimStage >= 1 || pet.sleeping) &&
      (int32_t)(now - nextBackupTry) >= 0) {
    nextBackupTry = now + 60000;
    uint32_t d = pet.lastSeenEpoch / 86400, e;
    if (!backupDay) backupDay = backupInfo(e) ? e / 86400 : 1;  // 1: aun no hay ninguna
    // una partida recien empezada (NVS borrada, o placa nueva antes de RESTORE) no pisa la unica
    // copia: aun eligiendo inicial, o con solo el inicial en la Pokedex. La copia a mano (SAVE NOW) si
    if (d != backupDay && !pet.awaitingStarter() && pet.registeredCount() >= 2 && !backupPending()) {
      pet.flushSave();
      if (backupSave(pet.lastSeenEpoch)) backupDay = d;
      else nextBackupTry = now + 3600000UL;
    }
  }

  visitTick(now);
  yardFarmTick(now);
  eggsTick(now);
  duosTick(now);
  bubbleTick(now);

  // comer: cada vez una forma (y a veces lo dice)
  static bool comia = false;
  if (pet.eating() && !comia) {
    eatStart = now;
    const bool fav = pet.lastFood == (personaOf(pet.speciesId).candy ? FOOD_CANDY : FOOD_BERRY);
    eatStyle = fav ? 1 : random(4);  // lo que mas le gusta, dando saltitos
    if (eatStyle == 1) showEmote(EMO_HEART, EAT_ANIM_MS);
    if (eatStyle == 2) showEmote(EMO_NOTE, EAT_ANIM_MS);
    if (fav || eatStyle == 3 || !random(3)) {
      int r = fav ? random(3) : 2;
      bubbleText = r < 2 ? personaLike(pet.speciesId, r ? PK_FLAVOR : PK_FOOD) : petSay(PS_YUM, S_SAY_YUM);
      bubbleUntil = now + max((uint32_t)EAT_ANIM_MS, (uint32_t)3000);
    }
  }
  comia = pet.eating();
  // jugar: saltitos, vuelta, pelota, pose o salto con "que divertido"
  static uint16_t jugadas = 0xFFFF;
  if (jugadas == 0xFFFF) jugadas = pet.playSeq;
  if (pet.playSeq != jugadas) {
    jugadas = pet.playSeq;
    const uint8_t fav = personaOf(pet.speciesId).play;
    playStyle = random(2) ? fav : random(5);
    if (playStyle == 0) { react(REACT_BOUNCE, 1800, nullptr); showEmote(EMO_NOTE, 1800); }
    else if (playStyle == 1) { react(REACT_SPIN, 1500, nullptr); showEmote(EMO_SPARK, 1500); }
    else if (playStyle == 2 && pmd.has(PMD_WALKL)) {  // a la pelota un rato
      behEnd(now);
      beh.activity = ACT_BALL;
      beh.mode = 0;
      ball.on = true;
      ball.x = beh.x + 40;
      ball.vx = 160;
      ball.last = now;
      beh.until = now + 6000;
      showEmote(EMO_EXCLAIM, 1000);
    } else if (playStyle == 3) { react(pmd.has(PMD_POSE) ? PMD_POSE : REACT_BOUNCE, 1600, nullptr); showEmote(EMO_HEART, 1600); }
    else react(REACT_BOUNCE, 1500, petSay(PS_FUN, S_SAY_FUN));
    if (playStyle == fav && random(2)) {
      bubbleText = personaLike(pet.speciesId, PK_PLAY);
      bubbleUntil = now + 3000;
    }
  }
  // se tomo una medicina el solo
  if (pet.takeSelfMed()) {
    bubbleText = T(S_SAY_SELFMED);
    bubbleUntil = now + 4000;
    sfxPlay(SFX_EAT);
  }
  // megaevoluciono (piedra) o volvio a su forma (paso el dia)
  bool megaOn;
  if (pet.takeMegaChange(megaOn)) {
    bubbleText = T(megaOn ? S_SAY_MEGA : S_SAY_MEGA_END);
    bubbleUntil = now + 4000;
    showEmote(megaOn ? EMO_EXCLAIM : EMO_DOTS, 2000);
  }
  // pasos de hoy que manda el movil (Atajo de iPhone): cuentan los que pasen de los de la placa
  uint32_t movil;
  uint16_t hk;
  if (phoneHockeyTake(hk)) {  // minutos de hockey (Atajo del movil)
    uint8_t pts = pet.hockey(hk);
    if (!pts && pet.hockeyPts >= HOCKEY_PTS_MAX)  // ya tenia los de hoy
      snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_HOCKEY_MAX_FMT), pet.hockeyMin);
    else
      snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_HOCKEY_FMT), pet.hockeyMin, pts);
    phoneBanner = S_HOCKEY_BANNER;
    hockeyUntil = now + 8000;
    if (pts) {
      sfxPlay(SFX_MEDAL);
      pet.flushSave();  // ya: con la pantalla encendida no se guardaria en 90 s (un corte los perdia)
    }
    Serial.printf("hockey: +%u min, hoy %u min, +%u puntos\n", hk, pet.hockeyMin, pts);
  }
  uint8_t premioCasa;
  if (phoneRewardTake(premioCasa)) {  // premio de casa (Atajo del movil de un padre)
    uint8_t pts = pet.reward(premioCasa);
    snprintf(hockeyMsg, sizeof(hockeyMsg), T(S_REWARD_FMT), pts, pet.rewardPts);
    phoneBanner = S_REWARD_BANNER;
    hockeyUntil = now + 8000;
    wakeScreen(now);  // que se vea: con USB la pantalla suele estar en el reloj de espera
    if (pts) {
      sfxPlay(SFX_MEDAL);
      pet.flushSave();  // el movil ya dijo "ok": que no se pierda con un corte en los 90 s siguientes
    }
    Serial.printf("premio de casa: pide %u, da %u, hoy %u\n", premioCasa, pts, pet.rewardPts);
  }
  if (phoneStepsTake(movil)) {
    pet.phoneSteps(movil);
    Serial.printf("pasos del movil: %lu, hoy %lu\n", (unsigned long)movil, (unsigned long)pet.stepsToday);
  }
  // descanso de los padres pedido desde el movil (phonesteps.cpp) y cuenta de cada segundo
  uint16_t ptPlay, ptRest;
  uint8_t ptCmd = phoneTimerTake(ptPlay, ptRest);
  if (ptCmd == 1) {
    if (playTimerStart(ptPlay, ptRest, now, rtcEpoch())) {
      if (screenOff) { screenOff = false; pet.screenNap(false); }
      wakeScreen(now);
      toast(T(S_PT_STARTED));
    } else {
      toast(T(S_NAME_FAIL));
    }
  } else if (ptCmd == 2) {
    if (playTimerStop()) {
      restOnStopped();
      toast(T(S_PT_STOPPED));
    } else {
      toast(T(S_NAME_FAIL));
    }
  }
  restTimerTick(now);
  // diez mil pasos hoy: premio (se ve al encender la pantalla si estaba apagada)
  if (!screenOff && pet.takeStepBonus()) {
    bubbleText = T(S_SAY_STEP_BONUS);
    bubbleUntil = now + 5000;
    sfxPlay(SFX_MEDAL);
    showEmote(EMO_HEART, 2000);
  }

  // region nueva abierta (se registraron todas las de huevo de la anterior)
  static uint32_t lastUnlockCheck = 0;
  static uint8_t knownUnlocked = 0;
  if (now - lastUnlockCheck > 5000 && !hatchOn()) {
    lastUnlockCheck = now;
    uint8_t u = pet.unlockedRegions();
    if (knownUnlocked && u > knownUnlocked) {
      unlockShow = u - 1;
      unlockUntil = now + 6000;
      sfxPlay(SFX_MEDAL);
    }
    knownUnlocked = u;
  }

  // subio de nivel (mismo individuo): a celebrarlo. Cambiar de especie (nacer,
  // evolucionar, sacar de la granja) solo reinicia la cuenta.
  static int16_t lvSpecies = -2;
  static uint16_t lvLast = 0;
  if (pet.speciesId != lvSpecies || pet.isEgg()) {
    lvSpecies = pet.speciesId;
    lvLast = pet.level();
  } else if (pet.level() > lvLast) {
    lvLast = pet.level();
    levelUpShow = lvLast;
    levelUpUntil = now + 3000;
  }

  // si la tarjeta ha dejado de leerse un rato, lo que hay que mirar o apuntar en ella espera a que vuelva
  const bool cardNow = farmReady() || gCard.st == CARD_ABSENT;

  // cosecha de la granja: por la mañana, la primera vez que se mira la pantalla
  static uint32_t lastHarvestTry = 0;
  if (cardNow && now - lastHarvestTry > 20000 && dimStage == 0 && mainScreenFree() && !pet.isEgg()) {
    lastHarvestTry = now;
    uint8_t hp, hi;
    if (pet.farmHarvest(farmReady() ? farmCount() : 0, hp, hi)) {
      char p1[16];
      snprintf(p1, sizeof(p1), T(S_HARVEST_PTS_FMT), hp);
      snprintf(harvestMsg, sizeof(harvestMsg), "%s%s%s", hp ? p1 : "", hp && hi != 0xFF ? "  " : "",
               hi != 0xFF ? T(ITEM_NAME[hi]) : "");
      harvestUntil = now + 6000;
      sfxPlay(SFX_MEDAL);
    }
  }

  // pasos (steps.h, con las muestras de la FIFO) cada 5 s; tambien cambia de dia la cuenta
  static uint32_t lastStepRead = 0;
  if (imuOk && now - lastStepRead > 5000) {
    lastStepRead = now;
    pet.addSteps(stepper.take());
  }

  // album: cada final se apunta en la SD
  MemRec mem;
  if (cardNow && pet.takeMemoir(mem) && !pet.frozen) memoirAdd(mem);

  // latido de salud cada 5 min (para el soak test; se descarta si no hay monitor)
  static uint32_t lastHealth = 0;
  if (now - lastHealth > 300000) {
    lastHealth = now;
    Serial.printf("HEALTH up=%lus heap=%u min=%u bat=%d%% mv=%d chg=%d usb=%d dim=%u off=%d",
                  (unsigned long)(now / 1000), ESP.getFreeHeap(), ESP.getMinFreeHeap(),
                  batPercent(), batMillivolts(), batCharging() ? 1 : 0,
                  usbPresent() ? 1 : 0, dimStage, screenOff ? 1 : 0);
    printMemHealth();
  }

  // Ritmo de dibujo (power.h): 10 fps con el bicho en uso, menos cuanto mas rato sin tocar,
  // 85 ms en juego/saco (margen seguro para que el redibujado no pise el envio DMA del frame
  // anterior: a 40-65 ms solapaba y causaba flashes negros).
  // Con la pantalla apagada no se dibuja: a brillo 0 no se ve nada, pero el redibujado y el
  // flush DMA del framebuffer del lienzo seguian corriendo a 10 fps, y medido son unos 50 ms de
  // trabajo por cada 100 (16 de ellos el volcado: fastcanvas.h). Cada render repinta la escena
  // entera, asi que no queda nada a medias; y al quedarse lastRender congelado, el primer
  // frame tras despertar sale en el acto.
  PowerCtx pc = powerCtx(millis());
  netSetAwake(netStayOnline(pc));  // con bateria, la red mientras este despierta (el movil, Stack-chan)
  audioSetIdle(!amplifierWanted(pc));  // el amplificador consume en reposo
  batSetPollMs(powerCacheMs(pc));
  uint32_t interval = frameIntervalMs(pc);
  bool drewFrame = false;
  if (interval && now - lastRender >= interval) {
    lastRender = now;
    uint32_t t = millis();
    drewFrame = render();
    t = millis() - t;
    if (drewFrame) { frames++; framesMs += t; frameMax = max(frameMax, t); }
  }
  lapMax = max(lapMax, (uint32_t)(millis() - now));
  // cede la CPU en los pases que no dibujan: sin esto el loop gira a pleno rendimiento
  // entre frames; 1 ms no se nota en el tactil (se lee cada 20 ms) y el frame no se retrasa
  if (!drewFrame) idleWait(pc);
}

// estado de consumo actual (ver power.h)
PowerCtx powerCtx(uint32_t now) {
  PowerCtx c;
  c.idleMs = idleSince(now, lastInteract);
  c.screenOff = screenOff;
  c.sleeping = pet.sleeping;
  c.usb = usbPresent();
  c.charging = batCharging();
  c.batPct = batPercent();
  c.userDim = userDim;
  return c;
}

// el usuario ha interactuado: vuelve el ritmo normal de dibujo (sin esperar al proximo
// frame de un ritmo lento) y el amplificador se enciende antes de que suene nada
void wakeUI() {
  uint32_t now = millis();
  lastUserAt = now;
  wakeScreen(now);
}

// solo la pantalla (lo usan tambien los eventos visibles, que no son un toque)
void wakeScreen(uint32_t now) {
  uint32_t iv = frameIntervalMs(powerCtx(now));
  bool slow = !iv || iv > 100;  // pantalla apagada o ritmo lento: se dibuja ya, sin esperar al frame
  lastInteract = now;
  // el frame forzado respeta los 85 ms entre redibujados (si no, solapa el DMA del anterior)
  if (slow) lastRender = (now - lastRender >= 85) ? 0 : lastRender - 15;
  audioSetIdle(false);
}

// brillo segun sueno + inactividad (proteccion del AMOLED) y bateria
void updateBrightness(uint32_t now) {
  // los eventos visibles despiertan la pantalla solos
  if (!screenOff && (pet.evolving() || pet.ceremony || pet.eating() || pet.showHeart())) {
    if (dimStageFor(idleSince(now, lastInteract)) != DIM_AWAKE) wakeScreen(now);  // comer solo no es un toque
    else lastInteract = now;
  }
  PowerCtx c = powerCtx(now);
  dimStage = dimStageFor(c.idleMs);
  uint8_t target = brightnessFor(c);
  static uint8_t current = 255;
  if (target != current) {
    current = target;
    panel->setBrightness(target);
  }
}

// Pausa de un pase del bucle que no ha dibujado. Con la pantalla apagada, o encendida pero casi
// apagada (5 min sin tocar), y sin USB se duerme la CPU (light sleep) hasta el proximo frame o
// 200 ms: despierta por el temporizador o por un toque (el INT del tactil baja). Con USB no, para
// no perder el puerto serie de la tarjeta SD: se mira sin cache, por si se acaba de enchufar.
void idleWait(PowerCtx c) {
  // no se duerme justo tras dibujar (el volcado DMA del frame sigue en marcha) ni con un aviso sonando
  // con "见面" abierto tampoco: la radio tiene que oir a la otra placa
  // ni con la radio aun encendida: la tarea de red la apaga en cuanto la placa puede dormir, y un
  // light sleep en medio cortaria la conexion (tambien la sincronizacion de cada 3 h con bateria)
  if (lightSleepAllowed(c) && !linkActive() && millis() - lastRender >= 100 && !audioBusy() && !netRadioOn()) {
    c.usb = usbPresentNow();
    if (!lightSleepAllowed(c)) { delay(idleDelayMs(c)); return; }
    // apagada con PWR el toque no cuenta: ni impide dormir (un dedo apoyado en el bolsillo) ni despierta
    bool tactil = touchWakes(c);
    if (tactil && digitalRead(TP_INT) == LOW) { gTouchIrq = true; delay(1); return; }  // toque pendiente: no se duerme
    if (!netSleepTake()) { delay(idleDelayMs(c)); return; }  // la radio wifi en uso: no se duerme
    uint32_t ms = POWER_SLEEP_MS;
    uint32_t iv = frameIntervalMs(c);
    if (iv) {  // pantalla encendida: hasta el proximo frame
      uint32_t due = lastRender + iv - millis();
      if ((int32_t)due < (int32_t)ms) ms = (int32_t)due > 1 ? due : 1;
    }
    esp_sleep_enable_timer_wakeup((uint64_t)ms * 1000);
    if (tactil) {
      gpio_wakeup_enable((gpio_num_t)TP_INT, GPIO_INTR_LOW_LEVEL);
      esp_sleep_enable_gpio_wakeup();
    }
    esp_light_sleep_start();
    netSleepGive();
    // la interrupcion del tactil vuelve a ser por flanco (como la dejo attachInterrupt); un toque
    // que ya haya bajado la linea se registra a mano
    if (tactil) {
      gpio_wakeup_disable((gpio_num_t)TP_INT);
      gpio_set_intr_type((gpio_num_t)TP_INT, GPIO_INTR_NEGEDGE);
      if (digitalRead(TP_INT) == LOW) gTouchIrq = true;
    }
    return;
  }
  delay(idleDelayMs(c));
}
