#pragma once
// Guardar bloques en la NVS sin que un corte de luz los borre.
// La libreria NVS pierde un bloque entero si se va la luz justo al CAMBIARLO: ya estan los datos nuevos y aun no su
// indice, y al arrancar toma los viejos por repetidos y los borra (Page::mLoadEntryTable). Y si al cambiarlo no cabe,
// la del aparato (IDF 5.5.4) borra un trozo del viejo en vez del nuevo (Storage::writeMultiPageBlob).
// Por eso aqui no se cambia ninguno: se escribe lo nuevo en "~clave", se quita la vieja, se escribe la clave, que ya
// no existe, y se quita la copia. Siempre hay uno entero. Los numeros y los textos no tienen este problema.
// La excepcion: un bloque mas largo que el guardado (el primer guardado tras una actualizacion) va directo, como antes.
#include <Preferences.h>

// en lugar de p.putBytes(key, d, n); key, de 14 letras como mucho. 0: no cabe, y sigue lo que habia (si no era mas corto)
// o lo nuevo en su copia, que se pone al arrancar; o solo hay una copia de antes de arrancar, y no se pisa hasta que
// blobRepair la ponga (otro arranque), salvo con lo mismo que hay en ella. Con cerrojo propio (dos tareas): se puede
// llamar con el del correo cogido
size_t blobPut(Preferences &p, const char *key, const void *d, size_t n);

// al arrancar, antes de leer nada y de que haya otra tarea: termina lo que un corte dejo a medias
void blobRepair();
