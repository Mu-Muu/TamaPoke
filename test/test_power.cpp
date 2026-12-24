// Politica de consumo (power.h).
#include "fuzz.h"
#include "../flushswap.h"
#include "../power.h"
#include "../audio.h"

static PowerCtx ctx(uint32_t idle) {
  PowerCtx c = {};
  c.idleMs = idle;
  c.usb = false;
  c.batPct = 80;
  return c;
}

TEST(power, idleSince_no_desborda_si_el_toque_es_posterior_al_reloj_leido) {
  CHECK_EQ((int)idleSince(1000, 400), 600);
  CHECK_EQ((int)idleSince(1000, 1000), 0);
  CHECK_EQ((int)idleSince(1000, 1002), 0);               // el toque se atendio 2 ms despues de leer el reloj
  CHECK_EQ((int)dimStageFor(idleSince(1000, 1002)), (int)DIM_AWAKE);
  CHECK_EQ((int)idleSince(1000, 2500), 0);               // la vuelta se paro 1,5 s (NVS) y luego llego el toque
  CHECK_EQ((int)dimStageFor(idleSince(1000, 2500)), (int)DIM_AWAKE);
  CHECK_EQ((int)idleSince(5, 0xFFFFFFF0u), 21);
  CHECK(idleSince(0x90000000u, 0) == 0x90000000u);       // 28 dias sin tocar: no se confunde con un toque futuro          // vuelta del reloj de 49 dias
}

TEST(power, los_escalones_de_atenuacion_son_los_de_siempre) {
  CHECK_EQ((int)dimStageFor(0), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90000), (int)DIM_AWAKE);
  CHECK_EQ((int)dimStageFor(90001), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300000), (int)DIM_LOW);
  CHECK_EQ((int)dimStageFor(300001), (int)DIM_OFF);
}

TEST(power, el_brillo_no_cambia_con_bateria_normal) {
  PowerCtx c = ctx(0);
  CHECK_EQ((int)brightnessFor(c), 145);       // bateria
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 180);       // USB
  c = ctx(100000);
  CHECK_EQ((int)brightnessFor(c), 60);        // atenuada
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 10);
  c = ctx(400000);
  CHECK_EQ((int)brightnessFor(c), 8);
  c = ctx(0);
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);
}

TEST(power, con_poca_bateria_el_brillo_tiene_tope_y_no_sube_nunca) {
  PowerCtx c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)brightnessFor(c), 100);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);
  c.charging = true;                           // cargando: sin restricciones
  CHECK_EQ((int)brightnessFor(c), 145);
  c = ctx(100000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 60);         // el tope no sube un brillo ya menor
  c = ctx(400000);
  c.batPct = 5;
  CHECK_EQ((int)brightnessFor(c), 8);
}

TEST(power, el_periodo_de_frame_crece_con_la_inactividad_y_nunca_es_cero_con_pantalla_encendida) {
  uint32_t prev = 0;
  for (uint32_t idle = 0; idle <= 600000; idle += 1000) {
    PowerCtx c = ctx(idle);
    uint32_t ms = frameIntervalMs(c);
    CHECK(ms >= 100);
    CHECK(ms >= prev);
    prev = ms;
  }
  CHECK_EQ((int)frameIntervalMs(ctx(0)), 100);        // activo: 10 fps como siempre
  CHECK_EQ((int)frameIntervalMs(ctx(70000)), 150);
  CHECK_EQ((int)frameIntervalMs(ctx(100000)), 250);
  CHECK_EQ((int)frameIntervalMs(ctx(400000)), 1000);
}

TEST(power, la_pantalla_apagada_manda_sobre_el_resto) {
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)frameIntervalMs(off), 0);
}

TEST(power, dormido_y_con_poca_bateria_se_dibuja_menos) {
  PowerCtx c = ctx(0);
  c.sleeping = true;
  CHECK_EQ((int)frameIntervalMs(c), 100);              // dormido pero usandolo: fluido
  c.idleMs = 70000;
  CHECK_EQ((int)frameIntervalMs(c), 500);              // dormido y sin tocar: casi nada se mueve
  c = ctx(0);
  c.batPct = 15;
  CHECK_EQ((int)frameIntervalMs(c), 200);
  c.usb = true;                                        // con USB no hay ahorro por bateria
  CHECK_EQ((int)frameIntervalMs(c), 100);
}

TEST(power, el_amplificador_solo_esta_encendido_con_el_bicho_despierto_y_activo) {
  PowerCtx c = ctx(1000);
  CHECK(amplifierWanted(c));
  c.sleeping = true;
  CHECK(!amplifierWanted(c));
  c = ctx(100000);
  CHECK(!amplifierWanted(c));
  c = ctx(0);
  c.screenOff = true;
  CHECK(!amplifierWanted(c));
}

TEST(power, light_sleep_con_la_pantalla_apagada_o_casi_apagada_y_sin_usb) {
  PowerCtx c = ctx(0);
  CHECK(!lightSleepAllowed(c));                        // en uso: no
  c.idleMs = 100000;
  CHECK(!lightSleepAllowed(c));                        // atenuada: aun no
  c.idleMs = 400000;
  CHECK(lightSleepAllowed(c));                         // casi apagada: si
  c.usb = true;
  CHECK(!lightSleepAllowed(c));                        // con USB nunca
  c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  c.usb = true;
  CHECK(!lightSleepAllowed(c));
  CHECK_EQ((int)idleDelayMs(c), 20);
  c.screenOff = false;
  CHECK_EQ((int)idleDelayMs(c), 1);
}

TEST(power, apagada_con_pwr_el_toque_no_la_enciende) {
  PowerCtx c = ctx(0);
  CHECK(touchWakes(c));      // encendida: el toque cuenta
  c.idleMs = 400000;
  CHECK(touchWakes(c));      // casi apagada por inactividad: un toque la despierta
  c.usb = true;
  CHECK(touchWakes(c));      // reloj de espera: tambien
  c = ctx(0);
  c.screenOff = true;
  CHECK(!touchWakes(c));     // apagada con PWR: solo el boton
  c.usb = true;
  CHECK(!touchWakes(c));
}

TEST(power, la_bateria_se_lee_menos_veces_con_la_pantalla_apagada) {
  CHECK_EQ((int)powerCacheMs(ctx(0)), 2000);
  CHECK_EQ((int)powerCacheMs(ctx(400000)), 10000);
  PowerCtx off = ctx(0);
  off.screenOff = true;
  CHECK_EQ((int)powerCacheMs(off), 10000);
}

// Escenario: se toca el bicho y se deja 10 minutos. Se cuentan los frames volcados (cada uno
// son 466*466*2 bytes por QSPI) y los despertares del bucle con la politica de antes
// (10 fps siempre, 1 ms de pausa) y con la nueva.
TEST(power, diez_minutos_sin_tocar_vuelcan_mucho_menos_que_antes) {
  const uint32_t frameBytes = 466u * 466u * 2u;
  uint64_t before = 0, after = 0;
  uint32_t lastAfter = 0;
  for (uint32_t t = 0; t < 600000; t += 10) {
    if (t % 100 == 0) before += frameBytes;           // antes: un frame cada 100 ms
    uint32_t iv = frameIntervalMs(ctx(t));
    if (iv && t - lastAfter >= iv) { after += frameBytes; lastAfter = t; }
  }
  double ratio = (double)after / (double)before;
  CHECK(ratio < 0.35);                                 // al menos un 65 % menos de datos por QSPI (sale ~0,32)
}

TEST(power, con_la_pantalla_apagada_y_sin_usb_el_bucle_despierta_cinco_veces_por_segundo) {
  PowerCtx c = ctx(0);
  c.screenOff = true;
  CHECK(lightSleepAllowed(c));
  CHECK_EQ(1000 / POWER_SLEEP_MS, 5);                  // antes: 1000 despertares por segundo
}

TEST(power, enchufado_y_sin_tocar_es_reloj_de_espera) {
  PowerCtx c = ctx(100000);  // 100 s sin tocar
  CHECK(!standbyClock(c));    // con bateria: se atenua como siempre
  c.usb = true;
  CHECK(standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 45);
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 12);
  c.idleMs = 400000;  // tampoco se apaga del todo
  CHECK_EQ((int)brightnessFor(c), 12);
  c.screenOff = true;
  CHECK(!standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 0);
  PowerCtx a = ctx(10000);
  a.usb = true;
  CHECK(!standbyClock(a));  // recien tocado: la pantalla normal
}

// ---- nivel de brillo de los ajustes (portado de socquique#34) ----

TEST(power, el_nivel_alto_deja_los_brillos_de_siempre) {
  PowerCtx c = ctx(0);
  CHECK_EQ((int)c.userDim, 0);
  CHECK_EQ((int)brightnessFor(c), 145);
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 180);
  c.idleMs = 100000;  // reloj de espera (enchufado y quieto)
  CHECK(standbyClock(c));
  CHECK_EQ((int)brightnessFor(c), 45);
  CHECK_EQ((int)userBrightPct(0), 100);
}

TEST(power, el_nivel_de_ajustes_escala_todos_los_brillos) {
  PowerCtx c = ctx(0);
  c.userDim = 1;
  CHECK_EQ((int)brightnessFor(c), 87);  // 145 al 60 %
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 43);  // 145 al 30 %
  c.usb = true;
  CHECK_EQ((int)brightnessFor(c), 54);  // 180 al 30 %
  c.idleMs = 100000;                    // el reloj de espera tambien baja
  CHECK_EQ((int)brightnessFor(c), 13);
  c.sleeping = true;
  CHECK_EQ((int)brightnessFor(c), 3);
}

TEST(power, en_bajo_cada_escalon_sigue_por_debajo_del_anterior_y_nunca_se_apaga) {
  PowerCtx c = ctx(0);
  c.userDim = 2;
  uint8_t awake = brightnessFor(c);
  c.idleMs = 100000;
  uint8_t low = brightnessFor(c);
  c.sleeping = true;
  uint8_t lowSleep = brightnessFor(c);
  c.idleMs = 400000;
  uint8_t off = brightnessFor(c);
  CHECK(awake > low);
  CHECK(low > lowSleep);
  CHECK(lowSleep >= 2);
  CHECK(off >= 2);  // nunca 0: eso seria la pantalla apagada
  c.screenOff = true;
  CHECK_EQ((int)brightnessFor(c), 0);  // apagada con PWR sigue siendo 0
}

TEST(power, el_tope_de_bateria_manda_y_luego_se_aplica_el_nivel) {
  PowerCtx c = ctx(0);
  c.batPct = 5;  // critica: tope 60
  c.userDim = 2;
  CHECK_EQ((int)brightnessFor(c), 18);
  c.batPct = 15;  // baja: tope 100
  CHECK_EQ((int)brightnessFor(c), 30);
}

TEST(power, una_lectura_fallida_del_pmu_no_es_una_pulsacion_del_boton) {
  CHECK(pwrShortFromIrq(0x08, 0x08));    // el aviso de pulsacion corta
  CHECK(!pwrShortFromIrq(0x00, 0x08));   // nada
  CHECK(!pwrShortFromIrq(0xF7, 0x08));   // otros avisos, ese no
  CHECK(!pwrShortFromIrq(-1, 0x08));     // fallo de I2C: la libreria lo guardaba como 0xFF (todos los avisos)
}

TEST(power, con_bateria_y_5_min_sin_tocarla_se_apaga_sola_como_con_pwr) {
  PowerCtx c = ctx(400000);                    // bateria, 5 min largos sin tocarla
  CHECK(autoScreenOff(c, 60000));
  CHECK(!autoScreenOff(c, 10000));             // "sin USB" desde hace nada: puede ser una lectura fallida del PMU
  c.usb = true;
  CHECK(!autoScreenOff(c, 0));                 // enchufada: se queda el reloj de espera
  c = ctx(200000);
  CHECK(!autoScreenOff(c, 60000));             // solo atenuada: aun no
  c = ctx(400000);
  c.screenOff = true;
  CHECK(!autoScreenOff(c, 60000));             // ya apagada
  CHECK(!touchWakes(c));                       // y apagada asi tampoco la enciende un toque: solo el boton
}

// issue #9: volumen en tres niveles. El alto es el de siempre; los otros bajan
TEST(power, los_niveles_de_volumen_bajan_y_el_alto_es_el_de_siempre) {
  CHECK_EQ((int)sfxAmp(0), 5000);
  CHECK(sfxAmp(1) < sfxAmp(0));
  CHECK(sfxAmp(2) < sfxAmp(1));
  CHECK(sfxAmp(2) > 0);
  CHECK_EQ((int)sfxAmp(7), (int)sfxAmp(2));  // un valor raro guardado no sube el volumen
  CHECK_EQ((int)sfxAmp(1), 2000);
  CHECK_EQ((int)sfxAmp(2), 700);
  // un mensaje de voz: entero en el alto, y baja a cada paso, pero siempre mas alto que los efectos
  CHECK_EQ((int)msgAmp(0), 5000);
  CHECK(msgAmp(1) < msgAmp(0) && msgAmp(2) < msgAmp(1));
  CHECK(msgAmp(1) >= 2 * sfxAmp(1) && msgAmp(2) >= 3 * sfxAmp(2));
  CHECK_EQ((int)msgAmp(7), (int)msgAmp(2));
}

// el boton de sonido cicla alto, medio, bajo y apagado (VOL_LEVELS = apagado)
TEST(power, el_boton_de_sonido_cicla_alto_medio_bajo_apagado) {
  CHECK_EQ((int)volCycle(0), 1);
  CHECK_EQ((int)volCycle(1), 2);
  CHECK_EQ((int)volCycle(2), VOL_LEVELS);
  CHECK_EQ((int)volCycle(VOL_LEVELS), 0);  // de apagado, al alto
}

TEST(power, con_bateria_la_red_sigue_mientras_la_placa_esta_despierta) {
  PowerCtx c = ctx(0);
  CHECK(netStayOnline(c));   // en uso: el movil (puntos, pasos) y Stack-chan llegan
  c.idleMs = 100000;
  CHECK(netStayOnline(c));   // atenuada: aun despierta
  c.idleMs = 400000;
  CHECK(!netStayOnline(c));  // casi apagada: va a dormir, la radio se apaga
  c = ctx(0);
  c.screenOff = true;
  CHECK(!netStayOnline(c));  // apagada con PWR
  c.usb = true;
  CHECK(netStayOnline(c));   // con USB, siempre
  // nunca a la vez: con la radio encendida la CPU no se duerme (y al reves)
  for (uint32_t idle : { 0u, 100000u, 400000u })
    for (int off = 0; off < 2; off++)
      for (int usb = 0; usb < 2; usb++) {
        PowerCtx k = ctx(idle);
        k.screenOff = off;
        k.usb = usb;
        CHECK(netStayOnline(k) != lightSleepAllowed(k));
      }
}

// el panel quiere el byte alto de cada pixel primero
TEST(power, el_cambio_de_bytes_vale_para_todos_los_colores) {
  uint16_t px[1024];
  uint32_t out[512];
  for (uint32_t i = 0; i < 65536; i += 1024) {  // todos los colores
    for (uint32_t k = 0; k < 1024; k++) px[k] = (uint16_t)(i + k);
    for (uint32_t n : { 1024u, 68u }) {  // un trozo entero y el ultimo (466 * 466 = 212 * 1024 + 68)
      memset(out, 0xEE, sizeof(out));
      flushSwap(out, px, n);
      const uint8_t *b = (const uint8_t *)out;
      for (uint32_t k = 0; k < n; k++) CHECK(b[2 * k] == px[k] >> 8 && b[2 * k + 1] == (px[k] & 0xFF));
      if (n < 1024) CHECK_EQ(b[2 * n], 0xEE);
    }
  }
}

// el programa entero alrededor de FaceDown: la pantalla, y una lectura cada 50 ms
struct Mesa {
  FaceDown f;
  bool off = false;
  uint32_t t = 1000;
  void pasa(float z, uint32_t ms) {  // z del sensor, no `up`
    for (uint32_t fin = t + ms; t < fin; t += 50)
      if (int8_t r = f.feed(z * FACE_UP_SIGN, t, off)) off = r < 0;
  }
  void toca() { if (!off) f.used(t + 7); }  // apagada no se lee el tactil; el toque se mira con un reloj algo posterior
  void pwr() { off = !off; f.used(t); }
};

TEST(power, boca_abajo_se_apaga_y_de_cara_se_enciende) {
  Mesa m;
  m.pasa(-0.95f, 5000);
  CHECK(!m.off);
  m.pasa(0.95f, 1400);
  CHECK(!m.off);
  m.pasa(0.95f, 300);
  CHECK(m.off);
  m.pasa(0.1f, 3000);  // de canto: aun no
  CHECK(m.off);
  m.pasa(-0.95f, 100);
  CHECK(!m.off);
  m.toca();  // acaba de jugar de cara y la deja boca abajo: igual de rapido
  m.pasa(0.95f, 1700);
  CHECK(m.off);
}

// lo que paso el 23-12: tocada del reves al ponerle la bateria, y luego de cara en la mesa (z = -0.95)
TEST(power, un_toque_del_reves_no_la_apaga_luego_de_cara) {
  Mesa m;
  m.pasa(0.95f, 500);
  m.toca();
  m.pasa(0.95f, 500);
  m.pasa(-0.95f, 60000);
  CHECK(!m.off);
  m.pwr();
  CHECK(m.off);
  m.pasa(-0.95f, 5000);
  CHECK(m.off);  // apagada a mano se queda apagada
  m.pwr();
  m.pasa(-0.95f, 60000);
  CHECK(!m.off);
}

TEST(power, tumbado_jugando_boca_abajo_no_se_apaga) {
  Mesa m;
  m.pasa(0.9f, 1000);
  for (int i = 0; i < 10; i++) {
    m.toca();
    m.pasa(0.9f, 20000);
    CHECK(!m.off);
  }
  m.pasa(0.9f, 11000);  // 30 s sin tocarla
  CHECK(m.off);
  m.pwr();  // el boton la enciende, y se queda encendida
  m.pasa(0.9f, 20000);
  CHECK(!m.off);
  m.pwr();
  m.pasa(-0.95f, 3000);  // apagada con el boton: darle la vuelta no la enciende
  CHECK(m.off);
}

// al azar: posturas, toques y pulsaciones. De cara nunca se apaga sola, y encendida con el PWR se queda encendida
TEST(power, de_cara_nunca_se_apaga_sola) {
  fuzz("de_cara", 2000, 80, [](const FuzzSteps &s) -> std::string {
    Mesa m;
    float z = -1;
    for (uint32_t x : s) {
      uint32_t v = x >> 3;
      bool antes = m.off;
      if (x % 8 < 2) m.toca();
      else if (x % 8 < 4) {
        m.pwr();
        if (m.off == antes) return "el PWR no cambia la pantalla";
        m.pasa(z, 5000);
        if (antes && m.off) return "encendida con el PWR y se apaga sola";
      } else {
        if (x % 8 < 6) z = (int)(v % 201 - 100) / 100.0f;
        m.pasa(z, 50 * (1 + v / 256 % 1000));
        if (!antes && m.off && z < 0.75f) return "se apaga sin estar boca abajo";
      }
    }
    m.pasa(-1, 100);  // de cara
    if (m.off) m.pwr();
    m.pasa(-1, 600000);
    return m.off ? "de cara se apaga sola" : "";
  });
}
