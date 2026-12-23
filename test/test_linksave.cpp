// link.cpp de verdad, con la radio de mentira: los amigos cuando la NVS no deja guardarlos. Un hueco que no se pudo
// escribir no se lleva por delante a los demas
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/WiFi.h"
#include "shim/esp_now.h"
#include "../blobsafe.h"
#include "../config.h"
#include "../friendmsg.h"
#include "../link.h"
#include "../mailbox.h"
#include "../rtcbat.h"
#include "../wifisync.h"

namespace enlace {
static uint32_t rtcEpoch() { return 1800000000u; }
static void netRadioTake() {}
static void netRadioGive() {}
static void mailForget(uint64_t) {}
#include "../link.cpp"
}  // namespace enlace
using enlace::frN;
using enlace::frSeen;

static LinkFriend amigo(char c) {
  LinkFriend f;
  memset(&f, 0, sizeof(f));
  f.ver = LINK_REC_VER;
  f.pid = 0x1000 + c;
  f.name[0] = c;
  return f;
}
static void clave(int i, bool copia, char c) {  // el amigo c en su hueco, o en la copia de su hueco
  Preferences p;
  p.begin("link");
  const LinkFriend f = amigo(c);
  p.putBytes((std::string(copia ? "~f" : "f") + std::to_string(i)).c_str(), &f, sizeof(f));
}
static void enciende() {  // solo queda lo que hay en la NVS
  blobRepair();
  enlace::active = enlace::frPend = false;
  enlace::frBad = (1 << LINK_FRIENDS) - 1;
  enlace::self = 0;
  frN = 0;
  enlace::linkFriendsLoad();
}
static void limpia() {
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockNvsFailOnce(nullptr);
}
static std::string ram() {
  std::string s;
  for (int i = 0; i < frN; i++) s += enlace::linkFriendAt(i).name[0];
  return s;
}
static std::string nvs() {  // los huecos, en orden; '-': vacio
  std::string s;
  Preferences p;
  p.begin("link", true);
  for (int i = 0; i < LINK_FRIENDS; i++) {
    LinkFriend f;
    s += p.getBytes(("f" + std::to_string(i)).c_str(), &f, sizeof(f)) == sizeof(f) ? f.name[0] : '-';
  }
  return s;
}
static void entraYsale() {  // "见面": ve a todos y sale
  CHECK(enlace::linkStart(LINK_IDLE_MS));
  for (int i = 0; i < frN; i++) frSeen[i] = true;
  enlace::linkStop();
}

// al primero solo le queda la copia y al arrancar no se deja leer: guardar los demas no puede pisar a nadie
TEST(linksave, un_hueco_que_no_se_deja_escribir_no_borra_a_los_demas) {
  for (int n = 2; n <= 4; n++) {
    limpia();
    clave(0, true, 'A');
    for (int i = 1; i < n; i++) clave(i, false, (char)('A' + i));
    const std::string todos = std::string("ABCD").substr(0, n), huecos = nvs();
    mockNvsFail("~f0", 1000);
    enciende();
    CHECK(ram() == todos.substr(1));
    for (int k = 0; k < 2; k++) {
      entraYsale();
      CHECK_MSG(nvs() == huecos, nvs());
      CHECK(ram() == todos.substr(1));  // en la RAM siguen los que habia
    }
    mockNvsFailOnce(nullptr);
    enciende();
    CHECK_MSG(ram() == todos, ram());
  }
  limpia();
}

// no se pudo guardar: lo de la RAM es lo bueno. No se relee lo viejo, y se guarda en cuanto se puede
TEST(linksave, lo_que_no_se_guardo_se_guarda_la_proxima_vez) {
  for (int como = 0; como < 2; como++) {  // al volver a cargar la lista; al salir de "见面"
    limpia();
    for (int i = 0; i < 3; i++) clave(i, false, (char)('A' + i));
    enciende();
    if (como) CHECK(enlace::linkStart(LINK_IDLE_MS));
    mockNvsFull(true);
    CHECK(enlace::linkForget(0));
    CHECK(nvs() == "ABC-");  // ni se escribe ni se quita nada
    if (!como) enlace::linkFriendsLoad();
    CHECK(ram() == "BC");  // el olvidado no vuelve
    mockNvsFull(false);
    if (como) enlace::linkStop();
    else enlace::linkFriendsLoad();
    CHECK(ram() == "BC");
    CHECK_MSG(nvs() == "BC--", nvs());
    enciende();
    CHECK(ram() == "BC");
  }
  limpia();
}

// falla uno de en medio: los de detras no se tocan, y al encender nadie falta ni sale dos veces
TEST(linksave, si_se_para_a_medias_no_falta_nadie_ni_sale_dos_veces) {
  limpia();
  for (int i = 0; i < 4; i++) clave(i, false, (char)('A' + i));
  enciende();
  mockNvsFail("f1", 1000);  // lo escrito no se lee igual
  CHECK(enlace::linkForget(0));
  mockNvsFailOnce(nullptr);
  CHECK_MSG(nvs() == "B-CD", nvs());  // el segundo, en su copia
  enciende();
  CHECK_MSG(ram() == "BCD", ram());
  entraYsale();
  CHECK_MSG(nvs() == "BCD-", nvs());
  limpia();
}

// uno no se deja leer: al guardar los demas, su hueco se quedaba con otro o se borraba
TEST(linksave, el_amigo_que_no_se_deja_leer_sigue_en_su_hueco) {
  limpia();
  for (int i = 0; i < 3; i++) clave(i, false, (char)('A' + i));
  mockNvsFail("f1", 1000);
  enciende();
  CHECK(ram() == "AC");
  CHECK(enlace::linkForget(0));
  mockNvsFailOnce(nullptr);
  CHECK_MSG(nvs() == "CB--", nvs());
  enciende();
  CHECK_MSG(ram() == "CB", ram());

  // ni la lista: no se borra a nadie, y "见面" no se abre con otro numero
  CHECK(enlace::linkStart(LINK_IDLE_MS));
  const uint64_t yo = enlace::self;
  enlace::linkStop();
  mockNvsFail("link", 1000);
  enciende();
  CHECK(!enlace::linkStart(LINK_IDLE_MS));
  mockNvsFailOnce(nullptr);
  CHECK(enlace::linkStart(LINK_IDLE_MS));
  CHECK(enlace::self == yo && ram() == "CB");
  enlace::linkStop();
  CHECK_MSG(nvs() == "CB--", nvs());
  limpia();
}

// con un hueco que no se deja leer, la lista esta llena antes: el nuevo se veia en la RAM y al reiniciar ya no estaba
TEST(linksave, el_hueco_que_no_se_deja_leer_cuenta_como_ocupado) {
  limpia();
  for (int i = 0; i < 4; i++) clave(i, false, (char)('A' + i));
  mockNvsFail("f1", 1000);
  enciende();
  CHECK(ram() == "ACD" && enlace::frFull());
  mockNvsFailOnce(nullptr);
  enciende();
  CHECK(ram() == "ABCD" && enlace::frFull());
  CHECK(enlace::linkForget(0));
  CHECK(!enlace::frFull());
  limpia();
}
