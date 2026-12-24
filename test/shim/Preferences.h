// Shim de la API Preferences (NVS de ESP32) en memoria.
// Comparte un unico almacen global entre instancias, igual que la NVS real,
// para poder testear guardado/carga y persistencia entre "arranques".
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <map>
#include <string>
#include <vector>
#include "Arduino.h"

class Preferences {
public:
  bool begin(const char *name, bool readOnly = false);
  void end();
  bool clear();
  bool isKey(const char *key);
  bool remove(const char *key);

  size_t putBool(const char *k, bool v);
  size_t putUChar(const char *k, uint8_t v);
  size_t putChar(const char *k, int8_t v);
  size_t putShort(const char *k, int16_t v);
  size_t putUShort(const char *k, uint16_t v);
  size_t putInt(const char *k, int32_t v);
  size_t putUInt(const char *k, uint32_t v);
  size_t putULong64(const char *k, uint64_t v);
  size_t putBytes(const char *k, const void *v, size_t len);
  size_t putString(const char *k, const char *v);
  size_t putString(const char *k, const String &v) { return putString(k, v.c_str()); }

  bool getBool(const char *k, bool def = false);
  uint8_t getUChar(const char *k, uint8_t def = 0);
  int8_t getChar(const char *k, int8_t def = 0);
  int16_t getShort(const char *k, int16_t def = 0);
  uint16_t getUShort(const char *k, uint16_t def = 0);
  int32_t getInt(const char *k, int32_t def = 0);
  uint32_t getUInt(const char *k, uint32_t def = 0);
  uint64_t getULong64(const char *k, uint64_t def = 0);
  size_t getBytesLength(const char *k);
  size_t getBytes(const char *k, void *buf, size_t maxLen);
  size_t getString(const char *k, char *buf, size_t maxLen);
  String getString(const char *k, const char *def = "");

private:
  std::string ns_;
  bool open_ = false;
  bool ro_ = false;
};

// helpers de test: borra toda la "NVS" simulada
void mockNvsReset();
typedef std::map<std::string, std::map<std::string, std::vector<uint8_t> > > MockNvs;  // espacio -> clave -> lo guardado
MockNvs mockNvsCopy();
void mockNvsPaste(const MockNvs &n);
size_t mockNvsKeyCount(const char *ns);
// corte de luz en la n-esima escritura que cambia algo (0: ninguno): lanza MockCut. Como la NVS de verdad,
// un bloque (putBytes) que se estaba cambiando puede perderse entero; lo demas se queda como estaba
struct MockCut {};
void mockNvsCutAt(int n);
void mockNvsFull(bool si);  // ya no cabe ningun bloque mas
// lo que ocupa, en entradas de 32 bytes: cada dato, 2 y su contenido. Un bloque se escribe antes de soltar el viejo
void mockNvsCap(int n);  // no cabe el bloque que pase de n (0: sin limite); pone a cero lo de abajo
int mockNvsUsed();
int mockNvsPeak();     // lo mas que ha llegado a ocupar, o que ha pedido
int mockNvsRefused();  // bloques que no han cabido
void mockNvsFailOnce(const char *que);  // falla una vez: leer (get..., isKey) esa clave o, si es un espacio, abrirlo. Con "-" delante: quitarla; con "+", escribirla (o su copia)
// Tambien "nvs_entry_find" y "nvs_entry_next"; con "?clave", ella y su copia. nullptr: nada
void mockNvsFail(const char *que, int veces, bool largo = false);  // lo mismo, esas veces. largo: al preguntar cuanto ocupa
int mockNvsFails();  // las que ha fallado desde entonces
void mockNvsOther(void (*f)());  // otra tarea: se llama justo antes de cada escritura (nullptr: ninguna)
int mockNvsWrites();  // escrituras que han cambiado algo desde mockNvsCutAt
