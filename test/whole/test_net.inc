// La placa con la wifi de casa
TEST(red, coge_la_hora_y_el_tiempo) {
  Placa p;
  ponWifi(p);
  p.hora = 1767225600;  // el reloj, sin poner
  p.enciende([] {
    hayWifi();
    conCompa();
    CHECK(pasaHasta(60000, [] { return weatherNow().valid; }));
    CHECK_EQ((int)weatherNow().tempC, 3);
    CHECK(pasaHasta(60000, [] { return redPide("GET", "/steps", { { "k", "0" } }).code == 403; }));  // el movil, sin la clave
    const uint32_t antes = pet.stepsToday;
    CHECK_EQ(redPide("GET", "/steps", { { "k", std::to_string(phoneStepsCode()) }, { "n", "4321.4" } }).code, 200);
    pasa(200);
    CHECK_EQ(pet.stepsToday, antes + 4321);
  });
}
