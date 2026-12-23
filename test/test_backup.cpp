// backup.cpp de verdad, con la SD de mentira: restaurar la copia del mismo buzon deja el correo como esta ahora, tambien
// lo que un corte dejo solo en su copia ("~clave", ver blobsafe.h)
#include "framework.h"
#include "shim/Arduino.h"
#include "shim/Preferences.h"
#include "shim/WiFi.h"
#include "shim/FS.h"
#include "shim/SD_MMC.h"
#include "shim/nvs_flash.h"
#include "../backup.h"
#include "../blobsafe.h"
#include "../mailbox.h"
#include "../pet.h"
#include "../sdmon.h"

namespace copiasd {
static bool sdReady = true;
static void *ps_malloc(size_t n) { return malloc(n); }
static esp_err_t entrada(nvs_iterator_t it, nvs_entry_info_t *o) {  // la NVS de mentira no guarda el tipo
  nvs_entry_info(it, o);
  o->type = strcmp(o->key, "box") ? NVS_TYPE_BLOB : NVS_TYPE_STR;
  return ESP_OK;
}
#define nvs_entry_info entrada
#include "../backup.cpp"
#undef nvs_entry_info
}  // namespace copiasd

static const uint8_t TAMAPOKE = 0, MAIL = 4;  // su puesto en NS
static const char *const COLAS[] = { "in", "out", "seen", "gst" };

struct Fichero {  // /backup.bin a mano
  std::string s = std::string("TPBK\1\0\0\0\0", 9);
  uint16_t n = 0;
  void pon(uint8_t ns, nvs_type_t t, const std::string &k, const std::string &v) {
    s += (char)ns;
    s += (char)t;
    s += (char)k.size();
    s += k;
    s += (char)v.size();
    s += '\0';
    s += v;
    n++;
  }
  void graba() {
    mockSdPut("/backup.bin", s.substr(0, 9) + (char)n + '\0' + s.substr(9));
  }
};
static void escribe(const char *ns, const std::string &k, const std::string &v) {
  Preferences p;
  p.begin(ns);
  p.putBytes(k.c_str(), v.data(), v.size());
}
static std::string lee(const char *ns, const std::string &k) {
  Preferences p;
  p.begin(ns, true);
  char b[64];
  return std::string(b, p.getBytes(k.c_str(), b, sizeof(b)));
}
static void empieza(const char *buzon) {
  mockNvsReset();
  mockNvsFull(false);
  mockNvsCap(0);
  mockNvsCutAt(0);
  mockNvsFailOnce(nullptr);
  Preferences p;
  p.begin("mail");
  p.putString("box", buzon);
}

TEST(backup, restaurar_no_pierde_el_correo_que_solo_esta_en_su_copia) {
  for (const char *sola : COLAS)
    for (int vieja = 0; vieja < 2; vieja++) {  // en el fichero, con su nombre o tambien solo en su copia
      empieza("tpbuzon");
      Fichero f;
      f.pon(TAMAPOKE, NVS_TYPE_BLOB, "bag", "mochila de la copia");
      f.pon(MAIL, NVS_TYPE_STR, "box", std::string("tpbuzon", 8));
      for (const char *k : COLAS) {
        const bool es = !strcmp(k, sola);
        escribe("mail", std::string(es ? "~" : "") + k, std::string("ahora ") + k);
        f.pon(MAIL, NVS_TYPE_BLOB, std::string(es && vieja ? "~" : "") + k, std::string("de antes ") + k);
      }
      f.graba();
      CHECK(copiasd::backupRestore());
      for (int k = 0; k < 2; k++) {  // y despues de encender
        for (const char *c : COLAS) {
          CHECK_MSG(lee("mail", c) == std::string("ahora ") + c, c);
          CHECK_MSG(lee("mail", std::string("~") + c).empty(), c);
        }
        CHECK(lee("tamapoke", "bag") == "mochila de la copia");
        blobRepair();
      }
    }
}

// con las dos, vale la clave, como al arrancar
TEST(backup, con_la_clave_y_su_copia_se_queda_la_clave) {
  empieza("tpbuzon");
  escribe("mail", "in", "la buena");
  escribe("mail", "~in", "la olvidada");
  Fichero f;
  f.pon(MAIL, NVS_TYPE_STR, "box", std::string("tpbuzon", 8));
  f.graba();
  CHECK(copiasd::backupRestore());
  CHECK(lee("mail", "in") == "la buena" && lee("mail", "~in").empty());
}

// la cola vieja del fichero no vuelve por su copia: ahora no hay ninguna
TEST(backup, una_copia_a_medias_del_fichero_no_trae_el_correo_de_antes) {
  for (const char *k : COLAS) {
    empieza("tpbuzon");
    Fichero f;
    f.pon(MAIL, NVS_TYPE_STR, "box", std::string("tpbuzon", 8));
    f.pon(MAIL, NVS_TYPE_BLOB, std::string("~") + k, "de antes");
    f.graba();
    CHECK(copiasd::backupRestore());
    blobRepair();
    CHECK_MSG(lee("mail", k).empty() && lee("mail", std::string("~") + k).empty(), k);
  }
}

// de otro buzon: todo lo de la copia, tambien lo que estaba a medias, y nada de lo de ahora
TEST(backup, de_otro_buzon_vale_todo_lo_del_fichero) {
  empieza("tpotro");
  escribe("mail", "~in", "ahora");
  Fichero f;
  f.pon(MAIL, NVS_TYPE_STR, "box", std::string("tpbuzon", 8));
  f.pon(MAIL, NVS_TYPE_BLOB, "~out", "de antes");
  f.graba();
  CHECK(copiasd::backupRestore());
  blobRepair();
  CHECK(lee("mail", "out") == "de antes" && lee("mail", "in").empty());
}
