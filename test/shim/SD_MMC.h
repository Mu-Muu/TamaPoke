// Shim de la tarjeta: una FAT en memoria. Como la de verdad, no distingue mayusculas ni los puntos o espacios
// del final de un nombre, no renombra encima de otro fichero y no crea carpetas al escribir.
#pragma once
#include "FS.h"
#include <map>
#include <set>

struct MockSd {
  void setPins(int, int, int) {}
  bool begin(const char *, bool, bool);
  void end();
  uint64_t cardSize() { return 0; }
  uint64_t totalBytes() { return 0; }
  uint64_t usedBytes() { return 0; }
  bool mkdir(const String &path);
  bool exists(const String &path);
  bool remove(const String &path);
  bool rename(const String &from, const String &to);
  File open(const String &path, const char *mode = FILE_READ);
};
extern MockSd SD_MMC;

void mockSdReset();  // vacia, con /mons, sin fallos y con luz
// sin pasar por las operaciones (no cuentan ni fallan)
void mockSdPut(const std::string &path, const std::string &bytes);
void mockSdHost(const std::string &path, const std::string &file);  // el contenido es el de ese fichero del ordenador, leido al abrirlo
bool mockSdHas(const std::string &path);
std::string mockSdBytes(const std::string &path);
int mockSdNames(const std::string &path);  // cuantos nombres tienen sus mismos datos (con el)
struct MockSdCopy { struct F { std::string bytes, host; }; std::map<std::string, F> files; std::set<std::string> dirs; };
MockSdCopy mockSdCopy();  // la tarjeta entera, para la placa que venga detras (test/whole)
void mockSdPaste(const MockSdCopy &c);
size_t mockSdCount();       // cuantos ficheros hay
void mockSdRoom(size_t n);  // bytes que caben en total

// Falla la n-esima operacion desde ahora (0: ninguna): mkdir, exists, remove, rename, open, write, read, close.
// Los cortes de luz lanzan MockCut, y nada funciona hasta mockSdPowerOn(). Al cortar, lo que se estaba
// escribiendo pierde lo que aun no habia llegado a la tarjeta (el bufer de stdio)
enum MockSdFault {
  SDF_CUT_BEFORE,  // se va la luz antes de hacerla (un write, a medias)
  SDF_CUT_AFTER,   // recien hecha
  SDF_FAIL,        // no se hace y lo dice (un write, a medias; un close pierde el bufer y no dice nada)
  SDF_FAIL_DONE,   // se hace, pero dice que no
  SDF_COUNT,
  // aparte: se va la luz a mitad de un renombrado (en lo demas, recien hecho). Quedan los dos nombres con los mismos
  // datos: al borrar uno el otro se estropea, y lo siguiente que se escriba cae en ese hueco
  SDF_CUT_SHARED
};
void mockSdFaultAt(int n, MockSdFault f, int times = 1);  // times: cuantas seguidas
int mockSdOps();  // operaciones desde mockSdFaultAt o mockSdReset
void mockSdPowerOn();
int mockSdOpen();    // ficheros sin cerrar
int mockSdMisuse();  // borrar, renombrar o reescribir un fichero abierto: en la FAT de verdad rompe la tarjeta
void mockSdBad(const std::string &path, size_t from, size_t to);  // esos bytes no se dejan leer
// montarla y desmontarla no cuentan como operaciones: van aparte
void mockSdCard(bool puesta, uint32_t serie = 0x1234);  // que tarjeta hay en la ranura (los ficheros son los mismos)
void mockSdNoSerial(bool no);  // el numero de serie no se deja leer
void mockSdMountFails(int n);  // las n siguientes veces no monta
void mockSdMountMs(uint32_t ms);  // lo que tarda en montar
struct MockSdMounts { int begins, ends, labels; };
MockSdMounts mockSdMounts();  // cuantas veces, desde mockSdReset
int mockSdEmptied();  // abiertos con "w" que ya estaban: lo nuevo cae en el mismo hueco
