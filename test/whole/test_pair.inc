// Dos placas una al lado de la otra
TEST(pareja, se_hacen_amigas_y_lo_siguen_siendo) {
  Placa a, b;
  b.id = 2;
  auto vive = [] {
    conCompa(turnoDe() ? 4 : 25);
    CHECK(seVen());
    CHECK_EQ((int)linkFriendCount(), 1);
    closeLink();
    pasa(500);
  };
  enciendeDos(a, vive, b, vive);
  auto otra = [] {
    pasa(1000);
    CHECK(seVen());  // sin preguntar nada
    CHECK_EQ((int)linkFriendCount(), 1);
  };
  enciendeDos(a, otra, b, otra);
}
