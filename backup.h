#pragma once
#include <stdint.h>

// Copia de seguridad de la partida en la SD (/backup.bin): los espacios de la
// NVS "tamapoke" (mascota, pokedex, puntos, mochila, idioma...), "chess" y
// "fest". La red y su contraseña ("wifi") NO se copian. Solo hay una: cada copia
// sustituye a la anterior.
bool backupSave(uint32_t wallEpoch);   // hora local de la copia
bool backupInfo(uint32_t &wallEpoch);  // ¿hay copia? y de cuando
// vuelca la copia en la NVS, clave a clave. Despues hay que
// reiniciar sin guardar nada mas (la mascota en RAM es la de antes).
bool backupRestore();
// al arrancar, con la SD: acaba la restauracion que dejo a medias un corte. true: hay que reiniciar. Si no se puede, no
// se vuelve a probar sola: se sigue jugando, y mas tarde borraria lo jugado
bool backupResume();
bool backupPending();  // quedo a medias: que la copia del dia no pise la buena (hasta que se guarde o restaure a mano)

// el compañero que habia cuando se hizo la copia, como ficha de la granja (sin tocar la
// partida actual): para recuperar a uno que se fue (despedida sin querer). now: hora local
struct PetRec;
bool backupPetRec(PetRec &r, uint32_t now);
