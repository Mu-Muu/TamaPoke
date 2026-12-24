// Encender, empezar una partida, apagar y volver
TEST(arranque, partida_nueva_y_vuelta_a_encender) {
  Placa p;
  CHECK_EQ((int)p.enciendeYMira([] {
    CHECK(pet.awaitingStarter());
    empieza();
    CHECK(!pet.isEgg());
    CHECK(!pet.awaitingStarter());
    apunta(0) = pet.speciesId;
    CHECK(gPanel.volcados > 20);
    foto("whole/build/patio.ppm");
    pet.flushSave();
  }), (int)F_BIEN);
  CHECK(!p.nvs.empty());
  p.hora += 3600;
  p.enciende([] {
    pasa(3000);
    CHECK(!pet.awaitingStarter());
    CHECK_EQ((uint32_t)pet.speciesId, apunta(0));
  });
}

// ordenes de la consola con lo que no puede ser: ni ficha sin compañero ni una luz que no existe (leian fuera de sus tablas)
TEST(arranque, la_consola_no_abre_lo_que_no_hay) {
  Placa p;
  p.enciende([] {
    conCompa();
    consola("PHASE 3");
    CHECK(gPhaseForce <= PH_NIGHT);
    // un gesto, a uno que no tiene ninguno
    for (int a : { PMD_POSE, PMD_NOD, PMD_BREATH }) pmd.acts[a].frames = 0;
    consola("ACT 3");
    CHECK(pasaHasta(1000, [] { return forceAct < 0; }));
    CHECK(beh.activity != ACT_GESTURE);
    pet.vacant = true, pet.speciesId = -1;  // el nido vacio
    consola("CARD 0");
    CHECK(!cardOpen);
    desliza(233, 380, 233, 120);  // y con el dedo tampoco
    CHECK(!cardOpen);
    pasa(500);
  });
}
