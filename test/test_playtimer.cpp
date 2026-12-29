// playtimer.cpp: el descanso que pone un padre. Lo escribio quien revisa, antes que el codigo: no se cambia para que pase
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "../blobsafe.h"
#include "../playtimer.h"

namespace {
const uint32_t HORA = 1800000000u;
uint32_t ms, rtc;
void limpia() {
  mockNvsReset(); mockNvsFull(false); mockNvsCap(0); mockNvsCutAt(0); mockNvsFailOnce(nullptr);
  ms = 5000; rtc = HORA;
  playTimerBegin(ms, rtc);
}
// segundos encendida, de uno en uno; junta los avisos
std::string corre(uint32_t s, bool busy = false) {
  static const char *N[] = { "", "5", "1", "R", "F" };
  std::string v;
  while (s--) { ms += 1000; if (rtc) rtc++; v += N[playTimerTick(ms, rtc, busy)]; }
  return v;
}
void apagada(uint32_t s, bool relojParado = false) {  // y vuelve a encenderse
  rtc = relojParado ? 1000 : rtc + s;
  ms = 3000;
  blobRepair();
  playTimerBegin(ms, rtc);
}
}  // namespace

TEST(playtimer, juega_avisa_descansa_y_vuelve) {
  limpia();
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  CHECK(corre(10) == "");
  CHECK(playTimerStart(30, 20, ms, rtc));
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK_EQ(playTimerLeft(), 1800u);
  CHECK(corre(1499) == "");
  CHECK(corre(2) == "5");
  CHECK(corre(240) == "1");
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK(corre(60) == "R");
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(playTimerLeft() >= 1198 && playTimerLeft() <= 1200);
  CHECK(corre(1195) == "");
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(corre(10) == "F");
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  CHECK(corre(4000) == "");  // una sola vez
}
TEST(playtimer, limites) {
  limpia();
  CHECK(!playTimerStart(241, 20, ms, rtc));
  CHECK(!playTimerStart(30, 4, ms, rtc));
  CHECK(!playTimerStart(30, 721, ms, rtc));
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  CHECK(playTimerStart(240, 720, ms, rtc));
  CHECK(playTimerStart(0, 5, ms, rtc));  // ya; y cambia lo que hubiera
  CHECK(corre(1) == "R");
  CHECK(playTimerLeft() <= 300 && playTimerLeft() >= 298);
}
TEST(playtimer, ratos_cortos_sin_avisos_viejos) {
  limpia();
  CHECK(playTimerStart(5, 5, ms, rtc));  // empieza justo en 5: ese aviso no hace falta
  CHECK(corre(239) == "");
  CHECK(corre(2) == "1");
  limpia();
  CHECK(playTimerStart(1, 5, ms, rtc));
  CHECK(corre(59) == "");
  CHECK(corre(2) == "R");
}
TEST(playtimer, espera_si_esta_a_medias_pero_no_siempre) {
  limpia();
  CHECK(playTimerStart(1, 10, ms, rtc));
  CHECK(corre(100, true) == "");
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK_EQ(playTimerLeft(), 0u);
  CHECK(corre(1) == "R");
  CHECK(playTimerLeft() >= 598);  // el descanso, entero desde que empieza
  limpia();
  CHECK(playTimerStart(1, 10, ms, rtc));
  CHECK(corre(60 + PT_GRACE_S - 2, true) == "");
  CHECK(corre(5, true) == "R");
}
TEST(playtimer, apagarla_no_ayuda) {
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  corre(600);
  apagada(300);
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK(playTimerLeft() >= 895 && playTimerLeft() <= 905);
  apagada(1000);  // el rato acabo apagada: el descanso ya va por 100 s
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(playTimerLeft() >= 1090 && playTimerLeft() <= 1110);
  for (int i = 0; i < 20; i++) { corre(3); apagada(2); }
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(playTimerLeft() >= 980 && playTimerLeft() <= 1015);
  apagada(1100);
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  apagada(1);
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
}
TEST(playtimer, cambiar_la_hora_no_ayuda) {
  for (int32_t salto : { 13 * 3600, -13 * 3600, 3600, -3600, 700000000, -700000000 }) {
    limpia();
    CHECK(playTimerStart(30, 20, ms, rtc));
    corre(600);
    rtc += salto;  // otra ciudad, o el NTP
    corre(5);
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    CHECK(playTimerLeft() >= 1185 && playTimerLeft() <= 1200);
    apagada(100);
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    CHECK(playTimerLeft() >= 1080 && playTimerLeft() <= 1105);
    corre(1110);
    CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
    const uint32_t q = playTimerLeft();
    rtc += salto;
    corre(5);
    CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
    CHECK(playTimerLeft() + 15 >= q && playTimerLeft() <= q);
    apagada(10);
    CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
    CHECK(playTimerLeft() + 30 >= q && playTimerLeft() <= q);
  }
}
TEST(playtimer, reloj_parado_sin_corriente) {
  limpia();
  CHECK(playTimerStart(0, 20, ms, rtc));
  corre(600);
  apagada(0, true);  // la hora vuelve a empezar: nunca mas de lo que se puso
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(playTimerLeft() <= 1200 && playTimerLeft() > 0);
  const uint32_t q = playTimerLeft();
  corre(5);
  rtc = HORA + 90000;  // y luego llega la buena
  corre(5);
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK(playTimerLeft() + 15 >= q && playTimerLeft() <= q);
}
TEST(playtimer, sin_hora_tambien_cuenta) {
  limpia();
  rtc = 0;
  playTimerBegin(ms, 0);
  CHECK(playTimerStart(1, 5, ms, 0));
  CHECK(corre(62) == "R");
  CHECK(corre(310) == "F");
}
TEST(playtimer, una_lectura_mala_del_reloj_no_cuenta) {
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  corre(100);
  const int w = mockNvsWrites();
  for (int i = 0; i < 20; i++) { ms += 1000; rtc++; playTimerTick(ms, i % 2 ? 0 : rtc, false); }
  corre(1);
  CHECK(playTimerLeft() >= 1675 && playTimerLeft() <= 1682);
  CHECK_EQ(mockNvsWrites(), w);  // guardar congela la pantalla ~1 s: solo al empezar, cambiar de fase o de hora
}
TEST(playtimer, guarda_poco) {
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  const int w = mockNvsWrites();
  corre(1790);
  CHECK_EQ(mockNvsWrites(), w);
}
TEST(playtimer, millis_da_la_vuelta) {
  limpia();
  ms = 0xFFFFFFFFu - 20000;
  playTimerBegin(ms, rtc);
  CHECK(playTimerStart(1, 5, ms, rtc));
  CHECK(corre(58) == "");
  CHECK(corre(4) == "R");
}
TEST(playtimer, quitarlo) {
  limpia();
  CHECK(playPinPut("0427"));
  CHECK(playTimerStart(0, 60, ms, rtc));
  corre(3);
  CHECK(playTimerStop());
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  apagada(1);
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
  CHECK(playPinSet());
}
TEST(playtimer, codigo) {
  limpia();
  CHECK(!playPinSet());
  CHECK_EQ((int)playPinTry("0000", ms), (int)PIN_BAD);
  for (const char *m : { "", "123", "12345", "12a4", " 123", "-123", "+123", "12.4" }) CHECK(!playPinPut(m));
  CHECK(!playPinSet());
  CHECK(playPinPut("0427"));
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  for (const char *m : { "427", "00427", "0427 ", "4270", "" }) {
    playPinTry("0427", ms);  // que no se acumulen
    CHECK_EQ((int)playPinTry(m, ms), (int)PIN_BAD);
  }
  apagada(1);
  CHECK(playPinSet());
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  CHECK(playPinPut("0000"));
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_BAD);
  CHECK_EQ((int)playPinTry("0000", ms), (int)PIN_OK);
}
TEST(playtimer, probar_codigos_cansa) {
  limpia();
  CHECK(playPinPut("0427"));
  for (int i = 0; i < PIN_TRIES; i++) CHECK_EQ((int)playPinTry("1111", ms), (int)PIN_BAD);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_WAIT);
  ms += PIN_WAIT_MS - 1000;
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_WAIT);
  ms += 2000;
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  for (int i = 0; i < PIN_TRIES - 1; i++) CHECK_EQ((int)playPinTry("1111", ms), (int)PIN_BAD);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);  // el bueno borra la cuenta
  CHECK_EQ((int)playPinTry("1111", ms), (int)PIN_BAD);
}
TEST(playtimer, nvs_llena_sigue_lo_de_antes) {
  limpia();
  CHECK(playPinPut("0427"));
  CHECK(playTimerStart(30, 20, ms, rtc));
  corre(10);
  mockNvsFull(true);
  CHECK(!playTimerStart(200, 20, ms, rtc));
  mockNvsFull(false);
  mockNvsFailOnce("+pin");
  CHECK(!playPinPut("9999"));
  mockNvsFailOnce(nullptr);
  CHECK(playTimerLeft() <= 1790);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
}
TEST(playtimer, corte_en_cada_escritura) {  // lo de antes o lo nuevo, nunca basura ni mas tiempo
  for (int c = 1; c <= 8; c++) {
    limpia();
    CHECK(playTimerStart(30, 20, ms, rtc));
    mockNvsCutAt(c);
    try { playTimerStart(0, 60, ms, rtc); } catch (MockCut &) {}
    mockNvsCutAt(0);
    apagada(1);
    const bool vieja = playTimerPhase() == PT_PLAY && playTimerLeft() <= 1800;
    const bool nueva = playTimerPhase() == PT_REST && playTimerLeft() <= 3600 && playTimerLeft() > 3500;
    CHECK(vieja || nueva);
  }
}
TEST(playtimer, guardado_estropeado) {
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  Preferences p;
  p.begin("ptimer", false);
  uint8_t b[64];
  memset(b, 0xFF, sizeof(b));
  p.putBytes("st", b, sizeof(b));
  p.end();
  apagada(1);
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);  // no se queda encerrada
}
TEST(playtimer, olvidado) {
  limpia();
  CHECK(playPinPut("0427"));
  CHECK(playTimerStart(0, 60, ms, rtc));
  corre(2);
  CHECK(playTimerClear());
  apagada(1);
  CHECK(!playPinSet());
  CHECK_EQ((int)playTimerPhase(), (int)PT_OFF);
}

// ---- segunda vuelta: lo que encontro la revision ----
TEST(playtimer, cambiar_la_hora_y_apagar_enseguida) {
  for (int32_t salto : { 13 * 3600, -13 * 3600, 3600, -3600, 700000000, -700000000 })
    for (int descansando = 0; descansando < 2; descansando++)
      for (int seg = 0; seg < 4; seg++) {  // apagada antes de que la cuenta note el cambio, y despues
        limpia();
        CHECK(playTimerStart(descansando ? 0 : 30, 20, ms, rtc));
        corre(600);
        const PlayPhase f = playTimerPhase();
        const uint32_t q = playTimerLeft();
        playTimerClockMoves();
        rtc += salto;
        corre(seg);
        apagada(1);
        CHECK_EQ((int)playTimerPhase(), (int)f);
        CHECK(playTimerLeft() <= q && playTimerLeft() + 10 >= q);
        corre(10);
        apagada(100);  // y ya vuelve a contar lo que pasa apagada
        CHECK(playTimerLeft() + 100 <= q && playTimerLeft() + 130 >= q);
      }
}
TEST(playtimer, corte_al_cambiar_la_hora) {
  for (int c = 1; c <= 10; c++) {
    limpia();
    CHECK(playTimerStart(30, 20, ms, rtc));
    corre(600);
    mockNvsCutAt(c);
    try { playTimerClockMoves(); rtc += 13 * 3600; corre(5); } catch (MockCut &) {}
    mockNvsCutAt(0);
    apagada(1);
    CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
    CHECK(playTimerLeft() <= 1200 && playTimerLeft() >= 1180);
  }
}
TEST(playtimer, sin_cuenta_el_reloj_no_escribe) {
  limpia();
  mockNvsCutAt(0);
  playTimerClockMoves();
  rtc += 7200;
  corre(5);
  CHECK_EQ(mockNvsWrites(), 0);
}
TEST(playtimer, un_ms_mas_viejo_no_acaba_nada) {  // la vuelta del bucle tomo la hora antes que el toque
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  corre(5);
  CHECK(playTimerStart(60, 20, ms + 40, rtc));
  CHECK_EQ((int)playTimerTick(ms, rtc, false), (int)PTE_NONE);
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK(playTimerLeft() >= 3599);
  corre(10);
  CHECK(playTimerLeft() >= 3588 && playTimerLeft() <= 3591);
  CHECK(playPinPut("0427"));
  for (int i = 0; i < PIN_TRIES; i++) playPinTry("1111", ms);
  CHECK_EQ((int)playPinTry("0427", ms - 30), (int)PIN_WAIT);  // la otra tarea
}
TEST(playtimer, una_lectura_fallida_no_la_abre) {
  for (const char *que : { "ptimer", "st", "pin" }) {
    limpia();
    CHECK(playPinPut("0427"));
    CHECK(playTimerStart(0, 60, ms, rtc));
    corre(10);
    mockNvsFailOnce(que);
    apagada(1);
    mockNvsFailOnce(nullptr);
    CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
    CHECK(playPinSet());
    CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  }
}
TEST(playtimer, codigo_ilegible_no_deja_poner_otro) {  // no se puede leer nunca: hay codigo, y ninguno vale
  limpia();
  CHECK(playPinPut("0427"));
  mockNvsFail("pin", 1000);
  apagada(1);
  CHECK(playPinSet());
  CHECK_EQ((int)playPinTry("0000", ms), (int)PIN_BAD);
  mockNvsFailOnce(nullptr);
  apagada(1);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
}
TEST(playtimer, guardado_fallido_se_repite) {
  limpia();
  CHECK(playTimerStart(30, 20, ms, rtc));
  corre(600);
  mockNvsFull(true);
  rtc += 13 * 3600;  // sin aviso
  corre(5);
  mockNvsFull(false);
  corre(90);
  apagada(10);
  CHECK_EQ((int)playTimerPhase(), (int)PT_PLAY);
  CHECK(playTimerLeft() >= 1090 && playTimerLeft() <= 1110);
  // sin sitio mucho rato: no se machaca la flash cada segundo
  mockNvsFull(true);
  rtc -= 13 * 3600;
  const int antes = mockNvsRefused();
  corre(300);
  CHECK(mockNvsRefused() - antes >= 1 && mockNvsRefused() - antes <= 24);
  mockNvsFull(false);
}
TEST(playtimer, olvidar_a_medias) {  // si no se puede quitar el descanso, el codigo que lo abre se queda
  limpia();
  CHECK(playPinPut("0427"));
  CHECK(playTimerStart(0, 60, ms, rtc));
  corre(2);
  mockNvsFailOnce("-st");
  CHECK(!playTimerClear());
  mockNvsFailOnce(nullptr);
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  apagada(1);
  CHECK_EQ((int)playTimerPhase(), (int)PT_REST);
  CHECK_EQ((int)playPinTry("0427", ms), (int)PIN_OK);
  CHECK(playTimerClear());
}
TEST(playtimer, quitar_con_una_lectura_fallida) {  // isKey dice "no esta" tambien cuando no puede leer
  for (const char *que : { "st", "~st", "pin" }) {
    limpia();
    CHECK(playPinPut("0427"));
    CHECK(playTimerStart(0, 60, ms, rtc));
    corre(2);
    mockNvsFailOnce(que);
    const bool ok = playTimerClear();
    mockNvsFailOnce(nullptr);
    apagada(1);
    CHECK_EQ((int)playTimerPhase(), (int)(ok ? PT_OFF : PT_REST));
    CHECK_EQ(playPinSet(), !ok);
  }
}
