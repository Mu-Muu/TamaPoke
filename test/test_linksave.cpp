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
static int dicho;  // veces que hubo que decir mi nombre a los amigos
static void mailTellName() { dicho++; }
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
  memset(enlace::frNick, 0, sizeof(enlace::frNick));
  memset(enlace::frNameV, 0, sizeof(enlace::frNameV));
  enlace::mio = {};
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

// ---- los nombres ----

static LinkTag tag(const char *s, uint32_t v) {
  LinkTag t = { v, "" };
  strncpy(t.s, s, LINK_NAME);
  return t;
}
static void dice(char quien, const char *s, uint32_t v, bool enPersona = false) { enlace::linkSetFriendName(0x1000 + quien, tag(s, v), enPersona); }

static std::string vistos() {  // como se enseñan
  std::string s;
  for (int i = 0; i < frN; i++) s += std::string(i ? "," : "") + enlace::linkFriendShown(i);
  return s;
}
static int claves() {  // entradas de la NVS "link"
  int n = 0;
  nvs_iterator_t it = nullptr;
  for (esp_err_t e = nvs_entry_find("nvs", "link", NVS_TYPE_ANY, &it); e == ESP_OK; e = nvs_entry_next(&it)) n++;
  nvs_release_iterator(it);
  return n;
}

TEST(linksave, una_partida_de_antes_se_ve_igual) {
  limpia();
  for (int i = 0; i < 4; i++) clave(i, false, (char)('A' + i));
  enciende();
  CHECK_STREQ(enlace::linkMyName(), OWNER_NAME);
  CHECK(!enlace::linkMyNameSet());
  CHECK_MSG(vistos() == "A,B,C,D", vistos());
  entraYsale();
  CHECK_EQ(claves(), 5);  // ellos y mi numero: nada nuevo
  limpia();
}

TEST(linksave, nombres_y_apodos_se_guardan_y_se_van_con_el_amigo) {
  limpia();
  for (int i = 0; i < 3; i++) clave(i, false, (char)('A' + i));
  enciende();
  enlace::dicho = 0;
  CHECK(enlace::linkSetMyName("  BOB ") && enlace::dicho == 1);
  CHECK(enlace::linkSetMyName("BOB") && enlace::dicho == 1);  // el mismo: nada que decir
  CHECK(enlace::linkSetFriendNick(1, "PIP"));
  dice('B', "ZED", 5);  // cambia el suyo: sigue el apodo
  dice('C', "CLEO", 5);
  dice('A', "", 9);
  enlace::linkSetFriendName(0x9999, tag("NADIE", 9), true);
  for (int k = 0; k < 2; k++) {
    CHECK_STREQ(enlace::linkMyName(), "BOB");
    CHECK_MSG(vistos() == "A,PIP,CLEO", vistos());
    CHECK_STREQ(enlace::linkFriendAt(1).name, "ZED");
    enciende();
  }
  const int n = claves();
  CHECK(enlace::linkForget(0));
  CHECK_MSG(vistos() == "PIP,CLEO", vistos());  // el apodo se corre con su amigo
  CHECK(enlace::linkForget(0));
  CHECK_MSG(vistos() == "CLEO", vistos());
  CHECK_EQ(claves(), n - 4);  // dos amigos, un apodo y de cuando era su nombre
  clave(1, false, 'B');       // otra vez amigos: sin el apodo de antes
  enciende();
  CHECK_MSG(vistos() == "CLEO,B", vistos());
  CHECK(enlace::linkSetFriendNick(1, "PIP") && enlace::linkSetFriendNick(1, ""));
  CHECK(enlace::linkSetMyName(""));
  CHECK_STREQ(enlace::linkMyName(), OWNER_NAME);
  enciende();
  CHECK_MSG(vistos() == "CLEO,B" && !enlace::linkMyNameSet(), vistos());
  limpia();
}

TEST(linksave, si_no_se_puede_guardar_un_nombre_queda_el_de_antes) {
  limpia();
  clave(0, false, 'A');
  enciende();
  CHECK(enlace::linkSetMyName("BOB") && enlace::linkSetFriendNick(0, "PIP"));
  mockNvsFull(true);
  CHECK(!enlace::linkSetMyName("ANA") && !enlace::linkSetFriendNick(0, "LOLA"));
  CHECK_STREQ(enlace::linkMyName(), "BOB");
  CHECK(vistos() == "PIP");
  mockNvsFull(false);
  char k[16];
  enlace::nickKey(0x1000 + 'A', k);
  mockNvsFail(k, 1000);  // no se deja leer: el que habia
  enlace::linkFriendsLoad();
  CHECK_MSG(vistos() == "PIP", vistos());
  limpia();
}

TEST(linksave, un_corte_al_cambiar_un_nombre_deja_el_viejo_o_el_nuevo) {
  for (int que = 0; que < 3; que++) {
    int cortes = 0;
    for (int n = 1;; n++) {
      limpia();
      for (int i = 0; i < 4; i++) clave(i, false, (char)('A' + i));
      enciende();
      CHECK(enlace::linkSetMyName("BOB") && enlace::linkSetFriendNick(1, "PIP"));
      bool cortado = false;
      enlace::dicho = 0;
      mockNvsCutAt(n);
      try {
        if (que == 0) enlace::linkSetMyName("ANA");
        else if (que == 1) enlace::linkSetFriendNick(1, "LOLA");
        else dice('C', "CLEO", 5);
      } catch (MockCut &) { cortado = true; }
      mockNvsCutAt(0);
      enciende();
      const std::string yo = enlace::linkMyName();
      std::string v = vistos();
      CHECK_MSG(yo == "BOB" || (que == 0 && yo == "ANA"), yo);
      CHECK(que || enlace::dicho);  // antes de guardarlo ya se apunto que hay que decirlo
      CHECK_MSG(v == "A,PIP,C,D" || (que == 1 && v == "A,LOLA,C,D") || (que == 2 && v == "A,PIP,CLEO,D"), v);
      if (que == 2) {  // la misma carta, vuelta a leer, lo termina
        dice('C', "CLEO", 5);
        v = vistos();
        CHECK_MSG(v == "A,PIP,CLEO,D", v);
      }
      if (!cortado) {
        CHECK(que ? v != "A,PIP,C,D" : yo == "ANA");
        break;
      }
      cortes++;
    }
    CHECK(cortes >= 3);  // de verdad hubo cortes
  }
  limpia();
}

TEST(linksave, entre_dos_nombres_de_un_amigo_vale_el_mas_nuevo) {
  limpia();
  clave(0, false, 'A');
  enciende();
  auto es = [](const char *s) {
    for (int k = 0; k < 2; k++) {  // y tras apagar
      CHECK_STREQ(enlace::linkFriendAt(0).name, s);
      enciende();
    }
  };
  dice('A', "BOB", 0);  // sin hora es el de fabrica, que ya se sabe de emparejar
  es("A");
  dice('A', "BOB", 100);
  es("BOB");
  dice('A', "ZED", 200, true);  // al verse
  es("ZED");
  dice('A', "BOB", 100);  // la carta de antes, que llega despues o se vuelve a leer
  es("ZED");
  dice('A', "ANA", 200);
  es("ZED");
  dice('A', "BOB", 201);
  es("BOB");
  dice('A', "YAN", 50, true);  // el amigo volvio a una copia: en persona vale lo que diga
  es("YAN");
  dice('A', "BOB", 201);  // y su carta de antes, releida, no lo deshace
  es("YAN");
  dice('A', "ZED", 202);
  es("ZED");
  limpia();
}

TEST(linksave, cada_nombre_mio_es_mas_nuevo_que_el_anterior) {
  limpia();
  enciende();
  CHECK_EQ(enlace::linkMyTag().v, 0u);
  CHECK_STREQ(enlace::linkMyTag().s, OWNER_NAME);
  uint32_t v = 0;
  for (const char *s : { "BOB", "ANA", "", "BOB" }) {
    CHECK(enlace::linkSetMyName(s));
    CHECK(enlace::linkMyTag().v > v);
    v = enlace::linkMyTag().v;
    enciende();
    CHECK_EQ(enlace::linkMyTag().v, v);
    CHECK_STREQ(enlace::linkMyTag().s, *s ? s : OWNER_NAME);  // el de fabrica tambien se dice
  }
  limpia();
}
