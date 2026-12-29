#pragma once
#include <Arduino.h>

// RTC PCF85063: hora persistente mientras la placa tenga alimentacion
bool rtcBegin();
uint32_t rtcEpoch();             // segundos unix; 0 si el RTC no es valido
void rtcSetEpoch(uint32_t e);    // solo al arrancar; con todo en marcha, rtcMoveTo
void rtcMoveTo(uint32_t e);      // poner en hora: antes avisa al descanso de los padres (playtimer.h)

// PMU AXP2101: estado de la bateria
bool batBegin();
void pmuEnablePanel();           // enciende BLDO1 (OLED VDD 3.3V); llamar antes de gfx->begin()
void batSetPollMs(uint32_t ms);   // cada cuanto se lee el PMU por I2C (se alarga con la pantalla apagada)
int batPercent();                // 0-100, -1 si no hay bateria conectada
bool batCharging();
int batMillivolts();               // tension de la bateria en mV, 0 si no hay lectura
bool batShouldShutdown();          // descargada hasta el limite seguro (batcurve.h): guardar y apagar
void batPowerOff();                // apagado fisico del PMU
bool usbPresent();
bool usbPresentNow();             // sin cache (una lectura I2C): para decidir si se puede dormir

// boton PWR del AXP2101: pulsacion larga 4s = apagado fisico (RTC sigue vivo);
// la pulsacion corta la captura el firmware (pantalla on/off)
void pwrSetup();
bool pwrShortPressed();  // sondear en el loop

// diagnostico (consola POWER): por que arranco y se apago la placa, y como va la carga
void powerBootLog(uint32_t epoch);  // al arrancar: apunta este arranque (los ultimos 8, en la NVS)
void powerReport();                 // estado de la carga ahora y los ultimos arranques
