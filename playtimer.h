#pragma once
#include <stdint.h>

// Descanso que pone un padre: se juega un rato y luego la placa descansa (no deja tocar nada) hasta que acaba el
// descanso o alguien pone el codigo. Aqui, solo las cuentas y lo guardado (NVS "ptimer": "st", un bloque con la cuenta; "pin"): sin pantalla ni red.
// La cuenta sigue con la placa apagada (reloj RTC). Un cambio de hora (NTP, otra ciudad, el reloj parado sin corriente)
// ni la alarga ni la acorta: con la placa encendida manda millis(); al arrancar nunca queda mas de lo que se puso.
// Todo esto es del bucle principal, menos playPinTry (tambien la tarea de red).
enum PlayPhase : uint8_t { PT_OFF, PT_PLAY, PT_REST };
enum PlayEvent : uint8_t { PTE_NONE, PTE_WARN5, PTE_WARN1, PTE_REST, PTE_FREE };  // quedan 5 min, queda 1, a descansar, ya se puede
#define PT_PLAY_MAX 240   // min; 0 = descansar ya
#define PT_REST_MIN 5     // min
#define PT_REST_MAX 720   // min
#define PT_GRACE_S 180    // lo mas que se espera, al acabar el rato, si esta a medias de algo (busy)

void playTimerBegin(uint32_t ms, uint32_t rtc);  // al arrancar. rtc: segundos del reloj, 0 si no se sabe
bool playTimerStart(uint16_t play, uint16_t rest, uint32_t ms, uint32_t rtc);  // false: fuera de limites o no se pudo guardar, y sigue lo de antes
bool playTimerStop();                            // quita la cuenta y el descanso (el codigo sigue)
PlayEvent playTimerTick(uint32_t ms, uint32_t rtc, bool busy);  // una vez por segundo, mas o menos. Un ms algo mas viejo que el anterior cuenta como 0
void playTimerClockMoves();                        // JUSTO ANTES de cambiar la hora del reloj: guarda lo que queda sin fiarse de ella (apagada, lo que pase no cuenta)
PlayPhase playTimerPhase();
uint32_t playTimerLeft();                        // segundos que quedan de esta fase

// el codigo del padre: 4 cifras justas. Nunca se escribe en el puerto serie ni sale en ninguna pantalla
enum PinResult : uint8_t { PIN_OK, PIN_BAD, PIN_WAIT };
#define PIN_TRIES 5             // fallos seguidos (pantalla y movil juntos)...
#define PIN_WAIT_MS 60000UL     // ...y a esperar; en la espera ni el bueno vale
bool playPinSet();                                 // ya hay codigo
bool playPinPut(const char *pin);                  // false: no son 4 cifras o no se pudo guardar, y sigue el de antes
PinResult playPinTry(const char *pin, uint32_t ms);  // sin codigo puesto: PIN_BAD
bool playTimerClear();                             // consola: fuera la cuenta y el codigo (se olvido)
