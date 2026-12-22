# Tests

Bateria de tests que corre **en el PC, sin placa**: compila la logica pura del
firmware (`pet.cpp`, `i18n.cpp`, `dex.h`) contra unos shims de Arduino y la
ejecuta con un reloj y un `random()` falsos, asi que los resultados son
deterministas y tardan menos de un segundo.

```bash
./test/run_tests.sh           # todo
./test/run_tests.sh --asan    # ademas con AddressSanitizer + UBSan
```

O por partes:

```bash
cd test && make               # solo la logica del firmware
cd test && make FILTER=evolve # solo los tests con "evolve" en el nombre
cd test && make asan          # con sanitizers
python3 test/test_tools.py    # solo las herramientas de tools/
```

## Que se cubre

| Fichero | Que comprueba |
|---|---|
| `test_pet.cpp` | huevo y eleccion de inicial, comida, tick de estadisticas, sueno, descuidos, niveles, evolucion (incluida la rama de Eevee), stats de combate, entrenamiento y minijuego, racha y vinculo, medallas, ceremonias, progresion offline y guardado en NVS |
| `test_dex.cpp` | integridad de la Pokedex: nombres ASCII, cadenas evolutivas sin bucles, toda especie alcanzable, ninguna linea imposible de completar, limites de los buffers de la UI |
| `test_linksave.cpp` | `link.cpp`: la lista de amigos cuando la NVS no deja guardarla (con la radio de mentira) |
| `test_backup.cpp` | `backup.cpp`: restaurar la copia no pierde el correo que esta a medio guardar (con la SD de mentira) |
| `test_i18n.cpp` | los 6 idiomas completos, sin acentos (la fuente GFX es ASCII), y con los mismos `%u`/`%s` que le pasa el sketch en cada llamada |
| `test_sdmon.cpp` | recibir ficheros por USB (`PUT`, `SDCRC`): respuestas, rutas, comprobaciones y, con un corte de luz o un fallo en cada operacion con la tarjeta, que siempre quede entero el fichero de antes o el nuevo |
| `test_tripfile.cpp` | la comprobacion de los ficheros de los viajes (`trips.bin`, `tripNN.bin`): cortados, con bits cambiados o con campos imposibles |
| `test_tripdata.cpp` | `tripdata.cpp`: los sitios, los nombres y los mapas de la tarjeta. Que fichero se usa, y que nada cortado, cambiado, ilegible o sin memoria estropea lo que habia; con los de verdad (`build/trips/`), los 201 |
| `test_tripwait.cpp` | la tarjeta que se cae en marcha: `cardwait.cpp` solo (plazos, trozos malos, avisos) y, con `travel_ui.ino`, `mapbook_ui.ino`, `text.ino`, `tripdata.cpp` y `sdmon.cpp` de verdad, sacarla, devolverla, poner otra, releer al recibir un fichero, las postales y la linea de los ajustes |
| `test_mapbookui.cpp` | `mapbook_ui.ino` y `text.ino`: el mapa de viajes con 10 zonas y mas de 100 postales en una, y con que letras sale cada nombre |
| `test_send_sd.py` | `tools/send_sd.py` con una placa y un reloj de mentira: firmware viejo y nuevo, esperas, repeticiones y orden |
| `test_tools.py` | los scripts de `tools/` compilan, los datos de la Pokedex son coherentes y `dex.h` sigue coincidiendo con lo que genera `tools/gen_dex.py` |

## Como esta montado

- `shim/Arduino.h` + `shim/Preferences.h` + `shim/shim.cpp`: lo minimo de Arduino
  que usan `pet.cpp` e `i18n.cpp`. El reloj (`millis()`) y `random()` son falsos
  y controlables; `Preferences` es un mapa en memoria que imita la NVS, asi que
  se puede simular un reinicio creando otro `Pet` y llamando a `begin()`.
- `shim/FS.h` + `shim/SD_MMC.h` + `shim/ff.h` + `shim/sd.cpp`: una tarjeta FAT en memoria que puede fallar o quedarse sin
  luz en la operacion que se le diga (`mockSdFaultAt`), sacarse o cambiarse por otra (`mockSdCard`). Con `SDF_CUT_SHARED` se corta a mitad de un renombrado:
  quedan dos nombres con los mismos datos, y al borrar uno se estropea el otro.
- `framework.h` + `main.cpp`: micro framework propio, sin dependencias.
- Los tests marcados con `TEST_KNOWN_ISSUE` describen el comportamiento
  **correcto** de algo que hoy falla: no rompen la bateria, salen listados
  aparte, y avisan si algun dia empiezan a pasar (para poder quitar la marca).

## Que NO se cubre

Todo lo que necesita la placa: pantalla y tactil (`TamaPoke.ino` y sus pestañas `.ino`), audio
(`audio.cpp`), la carga de sprites de la SD (el resto de `sdmon.cpp`) y RTC/bateria (`rtcbat.cpp`). El
sketch (`.ino`) tampoco se compila aqui: hace falta `arduino-cli` con el core de ESP32.
Las excepciones, con la pantalla de mentira: `travel_ui.ino` (`test_tripui.cpp` y `test_tripwait.cpp`), y `mapbook_ui.ino` y `text.ino` (`test_mapbookui.cpp`).
