// Que hacer cuando la tarjeta deja de leerse en marcha: cuando montarla o releerla otra vez, que trozo es el que esta mal
// y cuando toca avisar. Solo lleva la cuenta: ni toca la tarjeta ni pinta (eso, tripdata.cpp, sdmon.cpp y travel_ui.ino)
#pragma once
#include <stdint.h>
#include "tripfile.h"

enum : uint8_t {
  CARD_OK,
  CARD_WAIT,   // no se lee: ni se toca hasta que toque montarla otra vez
  CARD_MEM,    // al releerla falto memoria: se relee cuando toque, sin montarla
  CARD_OTHER,  // han puesto otra: nada hasta reiniciar
  CARD_ABSENT,   // al arrancar no habia: igual
};
enum CardMount : uint8_t { CM_NO, CM_SAME, CM_OTHER };  // no se deja montar; la misma de antes; otra

// los trozos que pueden fallar: el mapa de cada sitio, y cada fichero en sus dos carpetas
#define CARD_FILE(zone, root) (TRIP_PLACES_MAX + 2 * (zone) + (root))
#define CARD_SPOTS CARD_FILE(TRIP_ZONES_MAX + 1, 0)
#define CARD_ALL CARD_SPOTS  // la tarjeta entera
#define CARD_NOFAIL -1

struct CardWait {
  uint8_t st = CARD_OK;

  void boot(bool mounted);                // al arrancar: se olvida todo
  void lost(uint32_t now, int16_t spot);  // no se ha podido leer ese trozo
  void noMem(uint32_t now);               // se dejo de releer por falta de memoria
  bool due(uint32_t now, bool quiet) const;  // toca intentarlo? quiet: nadie mira (si montar tarda, solo entonces)
  void mounted(uint32_t now, CardMount r, uint32_t ms);  // como fue montarla, y lo que tardo
  void read() { st = CARD_OK, tries = 0; }  // releida entera

  // el que falla, y otra vez con la tarjeta recien montada, es que esta mal: hasta apagar, como si no estuviera
  bool again(int16_t spot) const { return marked(once, spot); }
  void skip(int16_t spot) { set(off, spot, true); }
  bool skipped(int16_t spot) const { return marked(off, spot); }
  void fine(int16_t spot) { set(once, spot, false); }  // ya se lee: borron y cuenta nueva
  void forget();                                       // un fichero nuevo: a lo mejor ya no es el trozo malo
  int skips() const;

  // toca decir ese aviso (id; -1: ninguno)? Nada mas pasar y, mientras siga, cada 5 minutos. seen: la pantalla esta encendida
  bool say(uint32_t now, int id, bool seen);
  void said(uint32_t now, int id) { saying = id, sayAt = now; }

private:
  uint8_t tries = 0;
  bool slow = false;  // montarla tardo tanto que se nota
  uint32_t at = 0, wait = 0;
  int saying = -1;
  uint32_t sayAt = 0;
  uint8_t once[(CARD_SPOTS + 7) / 8] = {}, off[(CARD_SPOTS + 7) / 8] = {};

  void next(uint32_t now);
  static bool marked(const uint8_t *b, int16_t s) { return s >= 0 && s < CARD_SPOTS && (b[s >> 3] >> (s & 7) & 1); }
  static void set(uint8_t *b, int16_t s, bool v);
};
extern CardWait gCard;
