// Jugar al azar con el juego entero: toques, gestos, ordenes de prueba, pilas, dias que pasan, cortes de luz.
// WHOLE_N partidas (WHOLE_STEPS cosas en cada encendido) desde la semilla WHOLE_SEED; el fallo dice con cual repetirlo

static uint32_t envN(const char *k, uint32_t def) { const char *v = getenv(k); return v ? strtoul(v, nullptr, 0) : def; }
struct Dado {
  uint32_t s;
  explicit Dado(uint32_t x) : s(x * 2654435761u ^ 2463534242u) { if (!s) s = 1; }
  uint32_t operator()(uint32_t n) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s % n; }
};

// ordenes de la consola que abren paso a lo que a base de toques casi no sale. %: numero al azar hasta ese
static const struct { const char *orden; int a = 0, b = 0; } MONO_ORDENES[] = {
  { "SPEC %", 1025 }, { "LVL %", 100 }, { "PTS %", 900 }, { "GAL" }, { "SICK" }, { "HEAL" }, { "SHOP" }, { "SHOPPG %", 8 },
  { "CLOCK" }, { "STATSPG" }, { "WXSET %", 9 }, { "YARD %", 2 }, { "TRIP" }, { "TRIPTEST %", 201 }, { "PHASE %", 5 },
  { "SEASON %", 5 }, { "HOLI %", 12 }, { "BDAY %", 13 }, { "SPORT %", 12 }, { "FUN %", 20 }, { "GYM %", 100 }, { "MEGA %", 60 },
  { "BAG % %", 30, 9 }, { "GRASSFX %", 3 }, { "GUEST %", 8 }, { "DUO %", 40 }, { "REL" }, { "BATHFX" }, { "SAY" }, { "ALBUM" },
  { "CARD %", 6 }, { "ACT %", 11 }, { "HABIT %", 20 }, { "BATH" }, { "REACT %", 12 }, { "FXTEST %", 12 }, { "LIGHT" }, { "FARM" },
  { "DEXSHOW %", 1025 }, { "REGPAGE %", 10 }, { "EGGS" }, { "SHINY" }, { "CAREDAY" }, { "BYE" }, { "RUN" }, { "NEEDS %", 100 },
  { "BOND %", 100 }, { "MISTAKES %", 9 }, { "LANG %", 11 }, { "MAIL FAKE %", 6 }, { "VISIT" }, { "WEEKFX" }, { "AWAY %", 9 },
  { "STATS" }, { "HEALTH" }, { "BKINFO" }, { "POWER" }, { "STEPS" }, { "LUCK %", 5 }, { "FAV %", 5 }, { "REG" }, { "WAKE" },
};
static std::string monoOrden(Dado &d) {
  const auto &o = MONO_ORDENES[d(sizeof(MONO_ORDENES) / sizeof(MONO_ORDENES[0]))];
  std::string s;
  int k = 0;
  for (const char *p = o.orden; *p; p++) {
    if (*p == '%') s += std::to_string(d((k++ ? o.b : o.a) + 1));
    else s += *p;
  }
  return s;
}

static bool monoTraza = false;
static void monoPaso(Dado &d) {
  const uint32_t k = d(100);
  const int x = d(466), y = d(466);
  if (monoTraza) { fprintf(stderr, "%u ms k=%u %d,%d\n", millis(), k, x, y); }
  if (k < 55) toca(x, y), pasa(d(500));
  else if (k < 70) desliza(x, y, d(466), d(466));
  else if (k < 73) { dedo(x, y); pasa(1500 + d(2500)); levanta(); pasa(100); }
  else if (k < 88) { const std::string o = monoOrden(d); if (monoTraza) fprintf(stderr, "  %s\n", o.c_str()); consola(o); pasa(300 + d(1500)); }
  else if (k < 91) pasa(3000 + d(20000));
  else if (k < 92) botonPwr();
  else if (k < 93) agita(400 + d(900));
  else if (k < 94) { gravedad(0, 0, -FACE_UP_SIGN); pasa(2500); gravedad(0, d(3) - 1.f, FACE_UP_SIGN); pasa(1500); gravedad(0, 0, FACE_UP_SIGN); pasa(500); }
  else if (k < 96) { gPmu.usb = d(2); gPmu.chg = gPmu.usb && d(2); gPmu.pct = 5 + d(96); gPmu.mv = 3600 + d(600); }
  else if (k < 98) desliza(233, 233, d(2) ? 40 : 430, 233);
  else horaSalta(d(2) ? d(4 * 3600) : 86400);
}

TEST(mono, juega_sin_romper_nada) {
  const uint32_t n = envN("WHOLE_N", 6), pasos = envN("WHOLE_STEPS", 150), s0 = envN("WHOLE_SEED", 1);
  monoTraza = getenv("WHOLE_TRACE");
  for (uint32_t i = 0; i < n; i++) {
    const size_t antes = testFailures().size();
    Placa p;
    p.semilla = s0 + i;
    Dado d(p.semilla);
    p.enciende([&] { empieza(d(3)); pet.flushSave(); });
    for (int vez = 0; vez < 3 && testFailures().size() == antes; vez++) {
      const uint32_t corte = d(3) ? 0 : 1 + d(60), sem = d(1u << 30);
      p.hora += d(20 * 3600);
      const Fin fin = p.enciendeYMira([&] {
        pasa(1000);
        CHECK(!pet.awaitingStarter());  // la partida sigue ahi, tambien despues de un corte
        CHECK(!pet.frozen);
        mockNvsCutAt(corte);
        Dado e(sem);
        for (uint32_t k = 0; k < pasos; k++) monoPaso(e);
      });
      CHECK(fin == F_BIEN || (corte && fin == F_CORTE));
    }
    if (testFailures().size() != antes) {
      testFail("mono", 0, "se repite con WHOLE_N=1 WHOLE_SEED=" + std::to_string(p.semilla) + " WHOLE_STEPS=" + std::to_string(pasos));
      break;
    }
  }
}
