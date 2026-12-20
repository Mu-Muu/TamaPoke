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
size_t blobPut(Preferences &p, const char *key, const void *d, size_t n);

// al arrancar, antes de leer nada: termina lo que un corte dejo a medias
void blobRepair();
