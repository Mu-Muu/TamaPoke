// Una placa entera en el ordenador: el sketch de verdad con el hardware de mentira. Cada encendido corre en su propio
// proceso (las variables empiezan de cero, como en la placa) y lo guardado (NVS y tarjeta) pasa al siguiente.
#pragma once
#include <functional>
#include <string>
#include <vector>
#include "../shim/Preferences.h"
#include "../shim/SD_MMC.h"
#include "shim/XPowersLib.h"
#include "shim/net.h"

enum Fin { F_BIEN, F_REINICIO, F_CORTE, F_APAGADA, F_ROTA };  // como acabo el encendido
struct Placa {
  MockNvs nvs;
  MockSdCopy sd;
  bool conTarjeta = true;     // si no, se enciende sin ella en la ranura (lo que lleva escrito sigue en sd)
  int64_t hora = 1797771600;  // 2026-12-20 13:00, hora de pared
  uint8_t id = 1;             // cual es (su MAC, sus numeros al azar)
  uint32_t semilla = 1;
  std::string mapas = MAPS_FILE;  // el paquete de mapas grabado en la particion, el del instalador web ("": ninguno)
  bool reinicio = false;  // el encendido anterior acabo reiniciandose
  Placa();                // nueva, con una tarjeta con los sprites del repo
  void enciende(const std::function<void()> &que);     // setup() y luego eso, hasta el final; si no llega, falla
  Fin enciendeYMira(const std::function<void()> &que);  // lo mismo cuando puede acabar de otra forma: la dice
};
// dos placas a la vez, una al lado de la otra: se oyen por ESP-NOW y comparten el buzon de internet
// finB: si la segunda puede acabar de otra forma, aqui queda como
void enciendeDos(Placa &a, const std::function<void()> &fa, Placa &b, const std::function<void()> &fb, Fin *finB = nullptr);

// ---- dentro de un encendido ----
extern uint32_t gVoces;  // grabaciones de amigos que han sonado
extern std::vector<int16_t> gVozOida;  // lo ultimo que ha sonado
extern bool gVozMensaje;  // y si pidio el volumen de los mensajes
extern bool gMicRoto;  // los microfonos no contestan
extern uint32_t gVueltas;
void vuelta();              // una del loop(), 20 ms o lo que tarde
void pasa(uint32_t ms);     // tiempo, dando vueltas
bool pasaHasta(uint32_t ms, const std::function<bool()> &ya);  // hasta que se cumpla
void horaSalta(int64_t s);  // el reloj de pared da un salto (apagada, o un dia despues)
void dedo(int x, int y);    // apoyado ahi (y sigue)
void levanta();
void toca(int x, int y);
void desliza(int x0, int y0, int x1, int y1, uint32_t ms = 160);
void botonPwr();
void gravedad(float x, float y, float z);  // en g; tumbada boca arriba o abajo, segun el signo (FACE_UP_SIGN)
void agita(uint32_t ms);
std::string consola(const std::string &orden);  // lo que contesta
void perdidas(int porCiento);  // paquetes de ESP-NOW que no llegan
int turnoDe();                 // en una prueba de dos: 0 o 1
uint32_t &apunta(int i);       // 64 numeros que ven la prueba y todos los encendidos

// ---- la pantalla: lo que tiene el panel de verdad en su memoria ----
#define PANEL_W 466
#define PANEL_H 466
struct Panel {
  uint16_t px[PANEL_H][PANEL_W];
  uint8_t brillo;
  uint32_t volcados, pixeles;  // cuantas veces y cuantos se han mandado
};
extern Panel gPanel;
void foto(const char *ppm);

extern void (*gVigila)();  // tras cada vuelta (whole.cpp)
extern int gMockSfx;       // el ultimo sonido
extern uint32_t gCerrojoMax;  // lo mas que ha esperado el bucle por un cerrojo (ms)
