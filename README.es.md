<div align="center">

<img src="docs/banner.png" alt="TamaPoke en la pantalla redonda: reloj en reposo, ficha de la mascota, el patio (pantalla principal), portada de región de la Pokédex y tienda" width="100%">

# TamaPoke with Chess

Una tierna mascota Pokémon que vive de partidas reales de **chess.com**.<br>
Juega al ajedrez, gana puntos y gástalos en caramelos, huevos y pociones para un compañero que crece día a día<br>
en un pequeño patio de píxeles, con amigos de su granja, huevos que eclosionan a su ritmo y un sitio nuevo que visitar cada mañana.

[![chess.com](https://img.shields.io/badge/chess.com-games%20%E2%86%92%20points-81B64C?logo=chessdotcom&logoColor=white)](#por-qué-este-proyecto)
[![Flash in browser](https://img.shields.io/badge/flash-in%20browser-FF6B00?logo=googlechrome&logoColor=white)](https://mu-muu.github.io/TamaPoke/web/?lang=es)
[![Pokémon](https://img.shields.io/badge/Pok%C3%A9mon-1025-FFCB05)](#en-cifras)
[![Fotogramas de animación](https://img.shields.io/badge/animation%20frames-97%2C162-8E6BD8)](#en-cifras)
[![Board](https://img.shields.io/badge/board-ESP32--S3%20AMOLED%201.75-E7352C?logo=espressif&logoColor=white)](#hardware)
[![UI](https://img.shields.io/badge/UI-11%20languages-4C9BE8)](README.zh-CN.md)

**[Puntos de chess.com](#por-qué-este-proyecto)** · **[En cifras](#en-cifras)** · **[Diferencias](#diferencias-con-el-original)** · **[Hardware](#hardware)** · **[Carcasa](#carcasa-impresa-en-3d)** · **[Compilar e instalar](#compilar-y-flashear)** · **[Cómo se juega](#cómo-se-juega)**

[English](README.md) · [简体中文](README.zh-CN.md) · **Español** · [Français](README.fr.md) · [Deutsch](README.de.md) · [Italiano](README.it.md) · [Português](README.pt.md) · [日本語](README.ja.md) · [한국어](README.ko.md) · [Русский](README.ru.md) · [Nederlands](README.nl.md)

<a href="https://mu-muu.github.io/TamaPoke/?lang=es#build"><img src="docs/demo.gif" alt="La placa real en su carcasa sobre un escritorio: una noche de Navidad nevada en el jardín, y la mascota recibe una golosina" width="360"></a>

</div>

**[Web](https://mu-muu.github.io/TamaPoke/?lang=es)**: abre un huevo, prueba un problema de ajedrez y corre una carrera en tu navegador, y mira un [vídeo de la placa real](https://mu-muu.github.io/TamaPoke/?lang=es#build). ¿Nuevo en el juego? Lee la **[guía del jugador](https://mu-muu.github.io/TamaPoke/guide/?lang=es)**.

**[Instálalo desde tu navegador](https://mu-muu.github.io/TamaPoke/web/?lang=es)** (Chrome o Edge en un ordenador, sin necesidad de Arduino).

Una mascota virtual Pokémon para la **Waveshare ESP32-S3-Touch-AMOLED-1.75** (pantalla
AMOLED redonda de 466×466 táctil). Empezó a partir de
[socquique/TamaPoke](https://github.com/socquique/TamaPoke) v1.18 y desde entonces se ha
desarrollado por su cuenta, como un simulador de vida más pausado y tierno: las **1025** especies, una interfaz en **once
idiomas**, sin combates, y una mascota que crece día a día en un patio
propio, donde vienen a jugar amigos de su granja, eclosionan huevos y empiezan viajes.

> [!IMPORTANT]
> **Solo para uso personal.** Puedes montarlo y jugar con él tú mismo. No se permite
> venderlo, vender placas o kits que lo ejecuten, cobrar por instalarlo ni compartir
> versiones modificadas. El código es CC BY-NC-ND 4.0; los sprites vienen
> de PMD SpriteCollab (CC BY-NC 4.0). Pokémon es © Nintendo / Creatures /
> GAME FREAK / The Pokémon Company; este proyecto no está afiliado a ellos ni
> cuenta con su respaldo. Consulta [Créditos](#créditos) y [Licencia](#licencia).

## En cifras

| | |
|---|---|
| **1.025** | Pokémon en la Pokédex, de nueve regiones. 983 están animados y se pueden criar. |
| **97.162** | fotogramas de animación en 16.098 animaciones: caminando, durmiendo, comiendo, dando saltitos… Todos dibujados por los artistas de [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab). |
| **973 + 41** | formas variocolor y formas Mega |
| **201** | lugares a los que viajar, en mapas originales de pixel art. El atardecer, la noche, la lluvia y el invierno les dan 1.275 aspectos distintos. |
| **72** | gimnasios, además de un Alto Mando y un Campeón en cada una de las nueve regiones |
| **11** | pruebas deportivas, 13 festivos y 15 medallas |
| **11** | idiomas, con 696 textos en pantalla en cada uno |
| **1.324** | pruebas automáticas que comprueban las reglas del juego |

Contado con un script a partir de los archivos de la versión 2026.12.29. Los otros 42 Pokémon todavía
no tienen sprites animados: solo tienen número y nombre en la Pokédex.

## Por qué este proyecto

Lo hice para mi hija. Le encanta el ajedrez, pero como cualquier niña a veces
pierde las ganas de practicar. Así que esta mascota vive del ajedrez: las partidas que juega en
chess.com se convierten en puntos, y con los puntos compra caramelos, pociones, huevos y
accesorios para su compañero.

**Juega en chess.com → la placa se sincroniza cada noche → los puntos compran caramelos, huevos y
pociones → a la mañana siguiente la mascota celebra las partidas de ayer.**

- Solo cuentan las partidas de verdad: con 10+ minutos de tiempo base, o partidas diarias.
  Las blitz, las bullet y las partidas contra bots no cuentan. Una victoria da 10 puntos, unas tablas 7
  y una derrota 5 (una partida perdida enseña tanto como una ganada), y los nuevos récords
  personales (puntuación, problemas, Puzzle Rush) dan bonus, así que practicar tiene premio.
- Todo lo demás da solo unos pocos puntos (pasos, una pequeña cosecha de la
  granja), así que el ajedrez sigue siendo la forma principal de ganarlos.
- Los cuidados básicos (comida, juego, baño, sueño) siempre son gratis. No jugar al ajedrez nunca
  perjudica a la mascota; jugar solo hace su vida más rica.
- La placa se sincroniza una vez por noche, y al día siguiente la mascota celebra las
  partidas de ayer ("Ganaste 3 partidas!").
- Solo lee los datos públicos de chess.com de un nombre de usuario (la
  [API de datos publicados](https://www.chess.com/news/view/published-data-api)):
  sin inicio de sesión, sin contraseña, y nunca se publica nada en chess.com.
- El nombre de usuario se pone en la página de configuración Wi-Fi de la placa (ver [Wi-Fi](#wi-fi)),
  así que la versión del instalador web también gana puntos de ajedrez. Si compilas el firmware
  tú mismo, también puedes poner uno por defecto en `config_private.h` (ver
  [Ajustes personales](#ajustes-personales)).

## Diferencias con el original

| | Original v1.18 | TamaPoke with Chess |
|---|---|---|
| Especies | Gen 1 (151) | Gen 1-9 (1025), una página de Pokédex por región |
| Idiomas | 8 | 11: inglés, chino simplificado, español, francés, alemán, italiano, portugués, japonés y coreano, con los nombres oficiales de Pokémon, líderes de gimnasio y medallas en cada uno, más ruso y neerlandés (con los nombres en inglés) |
| Crecimiento | +1 nivel por hora, evolución por nivel, estadísticas de combate, minijuego de la bola | evolución por edad con niveles a juego, un día de Megaevolución, naturalezas, enfermedades, habilidades, sin combates |
| Torneo | — | once pruebas contra dos Pokémon al azar (atletismo, piscina, saltos, pesas, escalada, trampolín, patinaje, antorcha, cross), según estadísticas y tipo, sin peleas |
| Gimnasios | — | 8 gimnasios por región (72), pruebas por equipos 3 contra 3 contra los líderes y sus Pokémon del anime, medallas, Alto Mando y Campeón |
| Juegos | — | huerto, pesca, mina y búsqueda de tesoros según el tipo; cuestan puntos de ajedrez y dan frutas que mejoran el entrenamiento, huevos y megafragmentos |
| Amigos | — | pon dos placas una al lado de la otra para haceros amigos: jugar juntos, regalos, cambios de Pokémon de la granja, fotos, carreras y gimnasios juntos; a distancia, visitas, postales, regalos, mensajes de voz (con buzón propio) e invitaciones para pasar un día entero, una pijamada o un día de trabajo (todo cifrado) |
| Por su cuenta | — | planificador de comportamiento, bocadillos de diálogo, se cuida solo cuando está enchufado |
| Colección | galería Pokédex, racha, vínculo, medallas | añade granja, álbum, página de datos, accesorios |
| Puntos | — | partidas de chess.com, pasos (también desde un iPhone), entrenamiento de hockey, premios de región → tienda y juegos |
| Pantalla principal | fondos de bioma y de hora del día | un patio de píxeles visto desde arriba (la antigua vista de cerca sigue en ajustes) |
| Vida en el patio | — | tres amigos de la granja en casa con 29 escenas juntos, huevos con tiempo de espera, viajes a 201 lugares originales, mapas con sellos y postales |
| Mundo | — | tiempo real, amanecer/atardecer, estaciones, festivos, paisajes de cada región |
| Padres | — | un temporizador de juego: se juega un rato y luego la placa se bloquea para descansar; solo la clave de padres termina antes el descanso |
| Extras | batería, atenuación de brillo, instalador web | añade reloj en reposo, hora NTP, copia de seguridad en la SD (diaria o cuando quieras), control opcional de Stack-chan |

## Hardware

- [ESP32-S3-Touch-AMOLED-1.75](https://www.waveshare.com/wiki/ESP32-S3-Touch-AMOLED-1.75)
  (estándar o -G; el original avisa de que la versión "-B" viene en una carcasa que
  no encaja, y la "1.75C" es una placa distinta).
- Una tarjeta microSD (FAT32) para los sprites, los mapas de viaje, la granja, el álbum y las copias de seguridad.
- Opcional: una batería LiPo de 3.7 V con conector MX1.25 (comprueba la polaridad) y un pequeño
  altavoz en el conector de altavoz MX1.25.
- Opcional: la carcasa Poké Ball impresa en 3D del original
  ([MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi)),
  con 3 tornillos M2×4 mm y 4 imanes de disco (6×2 mm). Ver
  [Carcasa impresa en 3D](#carcasa-impresa-en-3d).

### Carcasa impresa en 3D

La carcasa es la Poké Ball del proyecto original en
[MakerWorld](https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi),
un remix de [“Pokeball” de yoyothechicken](https://makerworld.com/es/models/839922-pokeball).
La placa va en la mitad superior roja, con la pantalla inclinada hacia ti; la
batería y el altavoz opcionales van en la mitad inferior blanca. Los archivos y
ajustes de impresión están en la página de MakerWorld. Sus pasos de firmware son del
proyecto original: para este, usa el [instalador web](#instalador-web).

Además de las piezas impresas (dos mitades, un anillo de bisagra, la tapa del botón de encendido,
el botón y los 4 pines de alineación), necesitas:

- 3 tornillos M2×4 mm y un destornillador de estrella pequeño
- 4 imanes de disco de 6×2 mm
- un poco de pegamento para el botón
- opcional: una LiPo de unos 42 × 25,5 × 11 mm y un altavoz de unos
  30,5 × 20,5 × 6,7 mm (las medidas que da la página de MakerWorld); un cable USB-C
  recto la carga por la ranura del lateral, sin abrir la bola

Cómo montarla:

1. **Flashea la placa y prepara la tarjeta SD primero**, mientras la placa es fácil de alcanzar
   (ver [Compilar y flashear](#compilar-y-flashear)).
2. **Placa:** colócala en la mitad superior con la pantalla mirando hacia fuera por la
   ventana y fíjala con los 3 tornillos M2×4 mm. Aprieta solo hasta que la placa
   deje de moverse. Asiéntala con cuidado: nunca dobles ni tires del cable flexible de la pantalla,
   o el panel puede estropearse.
3. **Botón de encendido** (solo en la versión «botón de encendido externo»): pon la
   tapa impresa sobre el botón PWR de la placa.
4. **Batería y altavoz** (opcional): mételos en sus huecos de la mitad inferior
   y conéctalos a los conectores BAT y SPK de la placa.
5. **Pines de alineación:** mete los 4 pines en los agujeros del borde: los dos de 8 mm
   detrás y los dos de 6 mm delante.
6. **Imanes:** presiona los 4 imanes en sus huecos. Comprueba que las dos
   mitades se atraen antes de pegar nada.
7. **Bisagra:** encaja cada mitad en el anillo de bisagra. El anillo que se imprime ya montado es el
   fácil; si no gira bien, imprime el otro anillo y pasa un trozo corto
   de filamento de 1,75 mm como eje de la bisagra. Ahora la bola se abre
   como una almeja y los imanes la mantienen cerrada.
8. **Botón:** encaja el botón interior en el exterior y pégalo en una de
   las mitades.

## Compilar y flashear

Lo más fácil es el [instalador web](#instalador-web): solo necesitas un
navegador. Para compilar tú el firmware, ve a [Compilar con Arduino](#compilar-con-arduino).

### Instalador web

1. En un ordenador, abre el [instalador web](https://mu-muu.github.io/TamaPoke/web/?lang=es)
   en **Chrome** o **Edge** (otros navegadores no pueden hablar con dispositivos USB).
2. Conecta la placa con un cable USB-C, pulsa **Instalar TamaPoke** y elige el
   puerto de la placa. Tarda más o menos un minuto.
3. **Erase device:** márcalo solo en una placa nueva o que tuviera otro
   firmware. **Al actualizar, déjalo sin marcar:** así el instalador solo
   escribe el programa, y tu mascota, puntos, amigos y Wi-Fi se mantienen. Si lo marcas,
   se borra la placa, mascota incluida.
4. ¿No aparece ningún puerto? Prueba otro cable (algunos solo cargan), o mantén pulsado **BOOT**
   mientras lo conectas.
5. **Tarjeta SD:** pulsa **Descargar los archivos de la SD** en la misma página (o descarga
   `tamapoke-sd.zip` de la
   [última versión](https://github.com/Mu-Muu/TamaPoke/releases/latest)),
   descomprímelo, copia la carpeta `mons` a la raíz de una microSD en FAT32, mete
   la tarjeta en la placa y reiníciala. Ver [Tarjeta SD](#tarjeta-sd).
6. **Wi-Fi:** desliza hacia abajo hasta **AJUSTES** y toca **WI-FI** (ver [Wi-Fi](#wi-fi)).

La versión del instalador trae ajustes neutros: interfaz en inglés (cambia el idioma en
**AJUSTES**), hora y tiempo del lugar de tu conexión a internet (se detecta
una vez que la placa está en línea) o de una ciudad que escribas en la página Wi-Fi, y
puntos de chess.com en cuanto pongas un nombre de usuario en esa misma página.

### Compilar con Arduino

Núcleo de Arduino **esp32 3.3.x** (probado con 3.3.10) y estas bibliotecas
(versiones probadas):

| Biblioteca | Versión | Para qué sirve |
|---|---|---|
| GFX Library for Arduino | 1.6.9 | pantalla CO5300 por QSPI, framebuffer en PSRAM |
| SensorLib | 0.5.1 | táctil CST9217, RTC PCF85063, IMU QMI8658 |
| XPowersLib | 0.3.3 | gestión de energía AXP2101 y botón PWR |
| U8g2 | 2.36.19 | soporte de fuentes |
| ArduinoJson | 7.4.3 | chess.com, Open-Meteo, MCP |
| WebSockets (Markus Sattler) | 2.7.2 | Stack-chan / xiaozhi MCP |

Ajustes de la placa: **ESP32S3 Dev Module**, Flash **16MB**, PSRAM **OPI**,
partición **16M Flash (3MB APP/9.9MB FATFS)**, USB CDC On Boot **Enabled**.

```bash
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
arduino-cli compile --fqbn "$FQBN" --output-dir build .
arduino-cli upload --fqbn "$FQBN" -p /dev/cu.usbmodemXXXX --input-dir build .
```

Los primeros 76 mapas de viaje son un archivo más, [`web/firmware/places.bin`](web/firmware/places.bin), que se escribe una vez en
la partición `ffat` (una actualización del firmware lo deja ahí; el instalador web también lo escribe). Los mapas de los
201 lugares están en la [tarjeta SD](#tarjeta-sd). Para escribir el archivo:

```bash
esptool --chip esp32s3 --port /dev/cu.usbmodemXXXX write-flash 0x610000 places.bin
```

### Ajustes personales

El nombre del dueño, el usuario de chess.com, las coordenadas del tiempo y la zona horaria van en
`config_private.h`, que git ignora (una ciudad o un usuario puestos en la
página Wi-Fi tienen prioridad). Copia
[`config_private.example.h`](config_private.example.h) a `config_private.h`
y rellénalo. Sin él, el firmware se compila con valores de ejemplo neutros de
[`config.h`](config.h) (ubicación detectada por la conexión, usuario de chess.com
solo desde la página Wi-Fi).

| Ajuste | Qué hace |
|---|---|
| `OWNER_NAME` | nombre que se usa en algunas frases («Te quiero, …!», cumpleaños); 16 bytes como máximo |
| `CHESS_USER` | usuario de chess.com por defecto; el que se ponga en la página Wi-Fi tiene prioridad; vacío = solo desde la página Wi-Fi |
| `WX_LAT`, `WX_LON`, `WX_TZ` | ubicación del tiempo y zona horaria IANA (`/` escrito como `%2F`); sin ellos (y sin ciudad en la página Wi-Fi) la placa saca su ubicación de la conexión a internet |
| `LOCAL_TZ` | cadena de zona horaria POSIX para NTP |
| `TZ_STD_OFFSET_H`, `TZ_DST_NA` | diferencia horaria estándar con UTC en horas, y si se aplica la regla de horario de verano de EE. UU./Canadá (no se usa cuando el lugar viene de la página Wi-Fi o de la conexión: entonces el reloj toma la diferencia actual de ese lugar desde Open-Meteo, horario de verano incluido) |
| `MAILBOX_URL`, `MAILBOX_KEY` | buzón para el correo con amigos; ntfy.sh por defecto, no hay que configurar nada. Para tu propio Cloudflare Worker, su dirección y clave (ver «Amigos» más abajo) |

### Tarjeta SD

Descarga `tamapoke-sd.zip` de la
[última versión](https://github.com/Mu-Muu/TamaPoke/releases/latest), descomprímelo y copia su carpeta `mons`
a la raíz de la tarjeta, para que los archivos queden en `/mons/` (unos 320 MB: sprites, sprites shiny,
miniaturas de la Pokédex, los 9 paisajes de las regiones y los mapas de viaje). La carpeta
[`tools/sdcard/mons`](tools/sdcard/mons) de este repositorio tiene las mismas imágenes, pero no los
7 archivos de los mapas de viaje. `python3 tools/send_sd.py` también puede enviar archivos por USB, pero es lento para el conjunto completo.

**¿Ya estás jugando? Añade los nuevos mapas de viaje** sin empezar de cero. Primero actualiza el programa
(paso 3 de arriba, con "Erase device" sin marcar). Después elige una de estas dos formas:

- **Con el cable:** deja la tarjeta en la placa, abre el
  [instalador web](https://mu-muu.github.io/TamaPoke/web/?lang=es) y pulsa **Enviar los mapas nuevos**. Tarda más o menos un minuto y, mientras tanto,
  la pantalla se queda quieta. No hace falta reiniciar. Si se interrumpe, vuelve a pulsar el botón:
  seguirá con lo que falta.
- **Con un lector de tarjetas:** descarga `tamapoke-maps.zip` de la
  [última versión](https://github.com/Mu-Muu/TamaPoke/releases/latest) y descomprímelo. Apaga la placa,
  saca la tarjeta y copia los 7 archivos **dentro** de la carpeta `mons` de la tarjeta. No sustituyas la
  carpeta por otra: dentro están las imágenes de los Pokémon. Vuelve a poner la tarjeta y enciende la placa.

**La tarjeta debe estar en FAT32.** Si la placa no puede leerla, sigue funcionando sin la
tarjeta y no la toca: formatéala en FAT32 en un ordenador (esto borra todo lo que hay en la tarjeta), vuelve a copiar los archivos
y reinicia.

**Si la pantalla dice Revisa la tarjeta SD mientras juegas,** la placa no ha podido leer los mapas de viaje. Mete bien la tarjeta,
hasta el fondo de la ranura: la placa lo vuelve a intentar sola y sigue funcionando. Si dice **Pon la SD y reinicia**, pon
tu tarjeta y reinicia la placa.

### Wi-Fi

En la página de ajustes toca **Wi-Fi**. La placa abre un punto de acceso llamado
`TamaPoke`; conéctate a él con un móvil y abre `192.168.4.1` (la página sale en el
idioma de la placa). Escribe hasta tres redes (por ejemplo casa, colegio y el
punto de acceso del móvil: la placa se conecta a la más fuerte que vea; solo 2.4 GHz, así que
en el punto de acceso de un iPhone activa Maximizar compatibilidad; las Wi-Fi públicas con página de inicio de sesión,
como en aeropuertos y hoteles, no funcionan porque la placa no puede aceptarla, así que allí usa el
punto de acceso del móvil) y, si quieres,
tu ciudad y tu usuario de chess.com. La ciudad fija la zona horaria del reloj
(con horario de verano) y el tiempo; si varios lugares se llaman igual, añade
el estado o el país tras una coma (`Springfield, IL`, `Lyon, France`). La
placa la busca en [Open-Meteo](https://open-meteo.com/en/docs/geocoding-api)
la próxima vez que tenga conexión, muestra "Ciudad guardada" (o "Ciudad no hallada"), y luego la
página muestra qué lugar encontró. Sin ciudad, una placa sin ubicación
propia en `config_private.h` (como la versión del instalador web) la averigua por
su conexión a internet con [ipapi.co](https://ipapi.co/) en cuanto está conectada
(ese servicio ve la dirección IP pública de la placa, como cualquier web con la que
hable). El reloj sigue la zona horaria del móvil que guardó esta página (la
página la lee de los ajustes del móvil), porque la salida del proveedor de internet
puede estar lejos, incluso en otra zona horaria; en ese caso el tiempo es el de
la ciudad que da nombre a la zona horaria del móvil (`America/Chicago` → Chicago). Con
una VPN o algunos puntos de acceso de móvil el lugar puede salir mal, y entonces manda una ciudad escrita
aquí. La casilla **Regiones fáciles** es para jugar más rápido: una región
abre la siguiente al registrar 10 Pokémon cualesquiera de ella, en vez de todos
los comunes y raros (si la desactivas, las regiones ya abiertas siguen abiertas). El último campo, **Control por voz Stack-chan**, es solo
para un Stack-chan u otro asistente de voz xiaozhi (mira
[Stack-chan / xiaozhi](#stack-chan--xiaozhi-opcional)); si no, déjalo
vacío. Todo se guarda solo en la placa y no se vuelve a mostrar (la página
solo marca qué redes están guardadas y enseña la ciudad que encontró). Deja un campo vacío para conservar lo
guardado antes, o escribe `-` para borrar una red (en su nombre), la ciudad (vuelve a
la predeterminada, o al lugar hallado por la conexión), el usuario o el endpoint del control por voz. Tras poner un usuario nuevo, la próxima sincronización
solo registra los datos actuales de esa cuenta.

## Cómo se juega

### Pantallas

La pantalla principal es el **patio**, visto desde arriba: tu compañero lo recorre entero, por delante y por detrás de
las cosas, con los amigos de su granja, los huevos que dejes y un poste indicador para [viajar](#viajes). Sigue
la luz, el tiempo, las estaciones y las fiestas. Si solo quieres cuidar de un
Pokémon, en ajustes cámbiala a **VISTA**: el primer plano de siempre de tu compañero solo ante el paisaje de
su región. Mientras haya huevos en el patio o tu compañero esté de viaje, seguirás viendo el patio o el mapa de viaje,
y la placa te dice cuándo vuelve VISTA. (Las eclosiones, evoluciones y despedidas usan siempre ese primer plano.)

Desde la pantalla principal:

| Gesto | Abre |
|---|---|
| desliza a la **derecha** | Pokédex: una portada por región, sigue deslizando para pasar a la siguiente región, toca una portada para abrir su cuadrícula (arriba/abajo para cambiar de página, toca un Pokémon para ver detalles) |
| desliza a la **izquierda** | actividades: la granja (botón del álbum abajo), el torneo, los líderes de gimnasio, los juegos, los amigos y los mapas |
| desliza hacia **arriba** | la ficha de la mascota: perfil, habilidades, medallas (desliza a izquierda/derecha para cambiar de página) |
| desliza hacia **abajo** | ajustes: reloj (24 horas, o 12 horas con AM/PM), unidad de temperatura (°C/°F), pantalla principal (**PATIO**, o **VISTA** para el primer plano de tu compañero solo), porcentaje de batería siempre visible en el patio (desactivado al principio), sonido (alto, medio, bajo o apagado), Wi-Fi, idioma, copia (guarda una ahora o restáurala), datos, brillo de pantalla (tres niveles), sincronizar ajedrez ahora, y un candado para el [temporizador de juego](#temporizador-de-juego-para-padres) de los padres |
| toca los **puntos** de arriba | tienda (objetos, huevos, accesorios) |
| **mantén pulsada** la mascota | mándala a la granja o suéltala |

Botones de abajo: **Comer** (baya, caramelo, medicina), **Jugar**,
**Luz** (dormir / despertar) y **Baño** (limpia las cacas). El anillo de cada
botón muestra su necesidad. Mientras tu compañero duerme, Comer, Jugar y Baño se ponen en gris.

Toca a tu compañero para ver su nombre, cómo se siente y la **batería**. En el patio, la línea
superior solo muestra la hora y tus puntos; la batería aparece sola mientras carga o por debajo del 20 %.
Para ver el porcentaje todo el tiempo, activa el botón de la batería (**%**) bajo el reloj en los ajustes.
(El modo VISTA siempre muestra la batería.)

Tocar a la mascota: toca para acariciarla, frótala de un lado a otro, toca dos veces para que
salte, dale un toquecito en la cabeza o la barriga, hazle cosquillas (si te pasas, se enfada), arrástrala
para que camine, dibuja un círculo para que gire. Si inclinas la placa, camina cuesta abajo,
si la pones boca abajo, se duerme, y si la agitas fuerte, se marea.

<table><tr><td align="center"><img src="docs/screenshots/en/tap_pet.png" width="220" alt="Toca a tu compañero: nombre, ánimo y batería"><br>Toca a tu compañero: nombre, ánimo y batería</td><td align="center"><img src="docs/screenshots/en/sleep.png" width="220" alt="Pantalla principal (dormido de noche)"><br>Pantalla principal (dormido de noche)</td><td align="center"><img src="docs/screenshots/en/card.png" width="220" alt="Ficha de la mascota"><br>Ficha de la mascota</td><td align="center"><img src="docs/screenshots/en/settings.png" width="220" alt="Ajustes"><br>Ajustes</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/scene_view.png" width="220" alt="El modo VISTA (ajustes)"><br>El modo VISTA (ajustes)</td><td align="center"><img src="docs/screenshots/en/stats.png" width="220" alt="Datos"><br>Datos</td><td align="center"><img src="docs/screenshots/en/standby.png" width="220" alt="Reloj en reposo"><br>Reloj en reposo</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/activities.png" width="220" alt="Actividades (desliza a la izquierda)"><br>Actividades (desliza a la izquierda)</td></tr></table>

### Cuidados

- Cuatro necesidades de 0 a 100: comida, alegría, energía e higiene. Bajan cada
  minuto mientras está despierto y mucho más despacio mientras duerme. Las cacas bajan la higiene.
- Una necesidad en 10 o menos cuenta como **descuido** (como máximo uno por hora).
  Dos o más cacas, tener sobrepeso o una necesidad en 20 o menos pueden ponerlo
  **enfermo**: dale medicina, o cada 2 horas enfermo cuenta como un descuido. Si sigue
  enfermo y despierto 10 minutos, toma él solo una medicina de la bolsa.
  Nunca gasta tus puntos: si no hay medicina en la bolsa, sigue
  enfermo hasta que le des una.
- Si las cuatro necesidades se quedan en 0 durante una hora, aparece un botón para que se escape.
- **Noche:** si la luz sigue encendida, se duerme solo a las 23:00 y
  se despierta a las 07:00. Apagar la pantalla con PWR también lo duerme, y
  solo otra pulsación de PWR la vuelve a encender: mientras tanto se ignoran los toques, así que
  no se despierta en un bolsillo (si lo pusiste boca abajo, darle la vuelta
  también sirve).
- **Con batería:** tras 5 minutos sin que nadie lo toque, la pantalla se apaga
  sola y se duerme, igual que si hubieras pulsado PWR, así que sus
  necesidades apenas bajan mientras no estás. Pulsa PWR para despertarlo. Enchufado, la
  pantalla sigue encendida y muestra el reloj en reposo.
- **Autocuidado:** mientras está enchufado y nadie lo toca durante 10 minutos,
  sube a 50 cualquier necesidad por debajo de 40, una por minuto, y no
  se pone enfermo. Lo hace en silencio: sin animación, sin sonido, y el reloj en reposo
  sigue en pantalla. Esto no cuenta como cuidado tuyo.
- **Naturalezas** (se sortea al eclosionar; una menta de la tienda sortea otra): tranquilo,
  glotón, juguetón, limpio, gandul. Una necesidad baja un poco más rápido y su cuidado
  favorito da más.

<table><tr><td align="center"><img src="docs/screenshots/en/care_feed.png" width="220" alt="Dando de comer"><br>Dando de comer</td><td align="center"><img src="docs/screenshots/en/care_bath.png" width="220" alt="Baño"><br>Baño</td><td align="center"><img src="docs/screenshots/en/care_pat.png" width="220" alt="Caricia en la cabeza"><br>Caricia en la cabeza</td></tr></table>

### Crecer

- La evolución va por **edad**, igual para todas las líneas: la primera a los 3 días, la
  segunda a los 5 días. Cada descuido la retrasa 2 horas y todas las necesidades deben
  estar en 40 o más. Cuando está listo, un botón te deja evolucionar o mantener la
  forma actual.
- El **nivel** sigue a la evolución: en cada etapa sube hasta el nivel al que
  esa especie evoluciona en los juegos (Bulbasaur 16, Ivysaur 32) justo cuando le
  toca evolucionar. En una forma final, o mientras espera para evolucionar, gana un nivel
  cada 4 horas, hasta 100. Medallas de nivel en 10, 20 y 30.
- En su forma final, a los **7 días** pide jubilarse (podéis elegir quedaros
  juntos un tiempo). Entonces se va a la **granja**, donde puedes recuperarlo
  cuando quieras; el álbum guarda la página, y abres un huevo nuevo.
- **Habilidades** (0-100, sin combates): la fuerza (poción de fuerza) frena la pérdida de energía
  hasta un 50%, la velocidad (poción de velocidad) frena la pérdida de alegría hasta un 50%, y
  la resistencia sube 1 por cada 3 horas de buenos cuidados (la pantalla apagada cuenta de
  día; el sueño nocturno y las luces apagadas la pausan) y reduce la probabilidad de
  enfermar hasta un 60%. La poción de resistencia no se vende: aparece en la
  hierba de la pantalla principal y en las búsquedas de tesoros de Juegos, y espera en la página
  de cosecha de la bolsa. En el torneo y los gimnasios cada una ayuda donde
  cuentan sus estadísticas: la fuerza con el Ataque, la velocidad con la Velocidad, la resistencia con los PS y
  la Defensa.

<table><tr><td align="center"><img src="docs/screenshots/en/abilities.png" width="220" alt="Habilidades"><br>Habilidades</td><td align="center"><img src="docs/screenshots/en/medals.png" width="220" alt="Medallas"><br>Medallas</td></tr></table>

### Puntos y tienda

Empiezas con 10 puntos. Los cuidados básicos son gratis.

- **chess.com** (cuando hay un nombre de usuario en la página Wi-Fi o en
  `CHESS_USER`): se sincroniza una vez al día a medianoche, en
  el siguiente arranque, o con **SINCRONIZAR**. Una partida con 10+ minutos de tiempo base o una
  partida diaria da 10 puntos por victoria, 7 por tablas y 5 por derrota; las partidas
  sin reloj (bots) no cuentan. Un nuevo récord de rating rápido o diario da 20, cada nueva centena en rápido
  50, un nuevo récord de táctica o Puzzle Rush 10. La primera sincronización, y la primera tras
  cambiar el nombre de usuario, solo registran tus marcas actuales.
- **Pasos** del acelerómetro, también con la pantalla apagada (no con la
  placa apagada con una pulsación larga): 1 punto por cada 1000 pasos (5 al día como
  máximo), y 10 más el día que llegas a 10.000. Un iPhone puede enviar su propio recuento
  (ver [Pasos desde un iPhone](#pasos-desde-un-iphone)); cuenta el mayor de los dos.
- Completar la Pokédex de una región: 200 puntos, una corona y un huevo legendario shiny
  de esa región.
- Una pequeña cosecha diaria de la granja después de las 07:00.
- **Premios desde casa**: el iPhone de un padre o una madre puede dar puntos por cualquier cosa (tareas,
  leer, un buen día), tantos como quiera (ver [Premios desde el iPhone de un padre](#premios-desde-el-iphone-de-los-padres)).

| Objeto | Puntos |
|---|---|
| Caramelo (alegría y comida, pero engorda) | 2 |
| Medicina | 3 |
| Poción de fuerza / poción de velocidad | 5 cada una |
| Poción huevo (un huevo del patio espera un día menos; una al día por huevo) | 20 |
| Megapiedra (también con un oro en el torneo, una al día) | 150 |
| Menta (da a tu compañero una naturaleza nueva al azar) | 50 |
| Amuleto shiny | 50 |
| Caramelo shiny (vuelve shiny a tu compañero al momento) | 500 |
| Huevo común / raro / legendario (1 / 3 / 7 días para eclosionar) | 10 / 50 / 300 |
| Accesorios (lazo, flor, gorra, gorro bruja, chistera, corona) | 15-80 |

Toca un huevo en la bolsa para ponerlo en el patio, hasta tres a la vez. Las lunas
a su lado son los días que faltan; los días cambian a las 07:00. Un huevo listo da saltitos y nunca
se estropea: tócalo para que eclosione. El bebé pasa a ser tu compañero, y el anterior juega con
él un rato y luego se va a la granja. (Sin compañero y sin nadie en la granja, un huevo
se abre al momento con tres toques.) La primera vez que enciendes la placa cada día
encuentras un huevo común.

<table><tr><td align="center"><img src="docs/screenshots/en/yard_eggs.png" width="220" alt="Huevos en el patio"><br>Huevos en el patio</td><td align="center"><img src="docs/screenshots/en/hatch.png" width="220" alt="Eclosión"><br>Eclosión</td><td align="center"><img src="docs/screenshots/en/hatch_play.png" width="220" alt="El bebé conoce al compañero anterior"><br>El bebé conoce al compañero anterior</td></tr></table>

Desliza a la izquierda en la tienda para ver la bolsa, luego la **cosecha** (lo que consigues en [Juegos](#juegos)), luego los accesorios y luego el libro de puntos.

Al comprar, primero te pregunta (SI / NO), igual que todo lo de [Juegos](#juegos) que cuesta puntos.

El **libro de puntos** es la última página de la tienda (o toca los puntos de arriba en la tienda): esta semana
día a día, puntos ganados (verde) y gastados (naranja), de dónde vinieron (ajedrez, pasos, hockey, premios desde casa, otros) y
a dónde fueron (tienda, juegos), y la semana pasada. Cada lunes la pantalla principal muestra un breve resumen de
la semana pasada.

<table><tr><td align="center"><img src="docs/screenshots/en/shop.png" width="220" alt="Tienda"><br>Tienda</td><td align="center"><img src="docs/screenshots/en/bag.png" width="220" alt="Bolsa"><br>Bolsa</td><td align="center"><img src="docs/screenshots/en/accessories.png" width="220" alt="Accesorios"><br>Accesorios</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/shop_confirm.png" width="220" alt="Confirmar antes de comprar"><br>Confirmar antes de comprar</td><td align="center"><img src="docs/screenshots/en/points_book.png" width="220" alt="Libro de puntos"><br>Libro de puntos</td></tr></table>

### Sorpresas en la hierba

De vez en cuando una mata de hierba se mueve en el suelo de la pantalla principal: tócala para
descubrir lo que esconde. Una al día (dos caramelos, una medicina, una poción o un
huevo común), una a la semana desde el lunes (un huevo raro, un amuleto shiny o dos pociones: resistencia más fuerza o velocidad,
con destellos azules) y una al mes (un huevo legendario, una megapiedra o
cinco pociones huevo, con destellos dorados). La más valiosa sale primero. Nunca
dan puntos.

<table><tr><td align="center"><img src="docs/screenshots/en/grass.png" width="220" alt="Una mata de hierba que se mueve"><br>Una mata de hierba que se mueve</td></tr></table>

### Viajes

Toca el **poste indicador** de abajo a la derecha del patio para salir
de viaje. Cada día a las 07:00 tu compañero llega a otro de 201 lugares: pueblos, playas,
bosques, cuevas, desiertos y cumbres nevadas, cada uno con su propio monumento. Solo
visitas lugares de las regiones que has abierto.

- Una tarjeta te dice adónde has llegado. Toca el **monumento** para conseguir el sello del lugar.
- **Mapas:** la sexta fila en Actividades (desliza a la izquierda) tiene una página para cada región
  de viaje. Un punto rojo es un lugar con su sello, un aro blanco uno que ya has visitado y un punto
  gris uno al que todavía no has ido. Una banderita muestra dónde está tu compañero hoy, y una nube
  cubre las regiones que aún no están abiertas. Toca el mapa para ver las postales de los lugares
  que has visitado. Los sellos son solo para coleccionar: no dan puntos.
- Cada lugar tiene su propio tiempo, y allí también cambian la luz, las estaciones y las fiestas.
  (En una cueva nunca llueve.)
- Tus huevos, las visitas diarias de la granja, la comida, el juego y el correo viajan contigo.
- Un huevo recuerda dónde lo pusiste: los Pokémon que encajan con ese lugar, y en menor
  medida con su tiempo y la hora del día, tienen más probabilidad de salir.
- Para volver a casa, toca el botón de la **casa**. Tarda un día: la placa pregunta antes, y
  llegas a casa a la mañana siguiente a las 07:00. Hasta entonces puedes cambiar de idea.

Los mapas son pixel art original y viven en la [tarjeta SD](#tarjeta-sd). Los 76 primeros también
están guardados en la propia placa, así que con una tarjeta sin los mapas de viaje puedes seguir visitando esos lugares.
La última línea de la página de ajustes te dice si la tarjeta los tiene todos: **Mapas de viaje 6/6**. Si falta un archivo o es antiguo, esa línea dice su nombre:
vuelve a añadir los mapas como se explica en [Tarjeta SD](#tarjeta-sd).

<table><tr><td align="center"><img src="docs/screenshots/en/travel_arrive.png" width="220" alt="Llegando a un sitio nuevo"><br>Llegando a un sitio nuevo</td><td align="center"><img src="docs/screenshots/en/travel_map.png" width="220" alt="Un mapa de viaje y su monumento"><br>Un mapa de viaje y su monumento</td></tr><tr><td align="center"><img src="docs/screenshots/en/map_book.png" width="220" alt="Mapas"><br>Mapas</td><td align="center"><img src="docs/screenshots/en/postcard.png" width="220" alt="Una postal con su sello"><br>Una postal con su sello</td></tr></table>

### Pokédex, granja y álbum

- Las 9 regiones se abren en orden: la siguiente se abre cuando has registrado
  todas las especies comunes y raras de la anterior. Los huevos solo traen especies
  de regiones abiertas. Con **Regiones fáciles** marcado en la página Wi-Fi, 10
  especies registradas cualesquiera de una región abren la siguiente; si luego se desactiva,
  las regiones ya abiertas siguen abiertas.
- La **granja** guarda en la tarjeta SD a los compañeros que envías allí. Siguen
  creciendo despacio (a un tercio de la velocidad hasta que tienen edad para evolucionar,
  luego a una décima parte, y sin evolucionar), vuelven sanos y
  a veces cruzan la pantalla principal. Las especies de la granja no salen de
  huevos ni de evoluciones. La granja guarda uno de cada especie: si ya hay uno
  allí, no puede entrar otro de la misma especie (en su lugar puedes soltarlo).
  Toca el corazón en la página de un Pokémon de la granja para hacerlo favorito: los favoritos
  salen primero en la página de Granja (el resto sigue en orden de la Pokédex) y cuando eliges
  Pokémon para los gimnasios y Juegos.
- **Amigos en casa:** en el patio, tres Pokémon de la granja
  se turnan para hacer compañía a tu compañero. Se eligen cada día a las 07:00.
  Juntos juegan, comparten bayas y cultivan verduras, un paso al día. De vez en
  cuando se pelean, pero siempre hacen las paces en un minuto, antes si tocas
  la nube de lluvia o acaricias a los dos. Cuando ya se conocen un poco, si acaricias al mismo tres veces
  seguidas, el otro puede ponerse celoso: acarícialo también. Cuanto más tiempo pasan juntos, mejores amigos
  se hacen: toca al visitante para ver sus corazones. Los buenos amigos se ponen más cerca, comen
  juntos y duermen uno al lado del otro. Las amistades se guardan en la tarjeta SD.
- El **álbum** guarda una página por cada compañero que se ha ido, con fechas, nivel,
  medallas y cómo terminó.
- Una **copia de seguridad** de la partida se escribe en la SD una vez al día (los datos del Wi-Fi no
  se incluyen). En ajustes, abre **COPIA** y toca **GUARDAR** para guardar una
  copia nueva. **RESTAURAR** devuelve la partida a esa copia, compañero incluido.
  Los dos botones preguntan antes. Si tu compañero actual no es el de la copia
  (otra especie, u otro Pokémon de la misma especie) y en la granja no hay ninguno
  de su especie, primero va a la granja para que no lo pierdas.
- **Pasar a otra placa:** Toca **GUARDAR** en la placa vieja. Instala el firmware en la nueva
  placa y luego pon la tarjeta SD de la vieja (también guarda la granja, el álbum
  y las fotos de amigos). Si la tarjeta tiene una copia, la pantalla de inicial muestra
  **RESTAURAR** con su fecha. Tócalo y confirma sin elegir inicial.
  Después configura el Wi-Fi para que la hora sea correcta. Cuando la nueva placa funcione bien,
  borra la vieja con el instalador web, para que dos placas no compartan una partida.

<table><tr><td align="center"><img src="docs/screenshots/en/dex_cover.png" width="220" alt="Portada de región"><br>Portada de región</td><td align="center"><img src="docs/screenshots/en/dex_locked.png" width="220" alt="Región bloqueada"><br>Región bloqueada</td><td align="center"><img src="docs/screenshots/en/dex_grid.png" width="220" alt="Cuadrícula de la región"><br>Cuadrícula de la región</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/dex_detail.png" width="220" alt="Ficha de la Pokédex"><br>Ficha de la Pokédex</td><td align="center"><img src="docs/screenshots/en/farm.png" width="220" alt="Granja"><br>Granja</td><td align="center"><img src="docs/screenshots/en/album.png" width="220" alt="Álbum"><br>Álbum</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_garden.png" width="220" alt="Amigos en casa: en el huerto"><br>Amigos en casa: en el huerto</td></tr></table>

### Torneo

Desliza a la izquierda desde la pantalla principal y toca **Torneo**, luego elige una de las once pruebas. Tu
compañero compite contra dos Pokémon elegidos al azar, cada prueba en su propia
sede. Nadie toca y nadie lucha: se juega solo.

Quién lo hace bien depende de cómo es cada Pokémon: las estadísticas de su especie (cada prueba
las valora a su manera), sus genes y entrenamiento, su fase evolutiva, la
Megaevolución (+15%) y su tipo. Los rivales tienen genes y entrenamiento al azar, y cada
prueba tiene algo de suerte, así que el más fuerte no siempre gana.

| Prueba | Qué cuenta | Bonus de tipo | Sede |
|---|---|---|---|
| 100m lisos | velocidad | Eléctrico +15%, Lucha +10% (Roca, Acero -10%) | pista de atletismo con gradas |
| Vallas | velocidad y salto | Lucha +15%, Bicho +10% (Roca, Acero -10%) | pista con vallas |
| 50m nado | velocidad y aguante | Agua +25%, Hielo +10% (Fuego, Roca -15%) | piscina con corcheras |
| Salto largo | fuerza y velocidad | Lucha, Volador +15% (Roca, Acero -10%) | carrerilla, tabla y foso de arena |
| Salto alto | fuerza | Volador +25%, Psíquico +15% (Roca, Acero -15%) | listón y colchoneta |
| Pesas | fuerza y estabilidad | Lucha +20%, Acero, Roca +15% (Volador, Hada, Bicho -10%) | escenario con focos |
| Escalada | fuerza y velocidad | Roca +20%, Tierra +15%, Bicho +10% (Agua, Acero -10%) | rocódromo |
| Trampolín | técnica | Agua +20%, Psíquico, Volador, Hada +10% (Fuego, Roca -15%) | plataforma y piscina |
| Patinaje | velocidad | Hielo +25%, Hada +10% (Fuego -15%) | pista de hielo |
| Antorcha | aguante | Fuego +25%, Dragón +10% (Agua, Hielo -10%) | calle de la ciudad |
| Cross | un poco de todo | Siniestro, Fantasma +15%, Veneno, Planta +10% (Acero, Roca -10%) | sendero del bosque con troncos |

Una medalla de oro lo anima y, la primera de cada día, da una **megapiedra**.
Competir lo cansa un poco; no puede participar dormido, enfermo o muy cansado.

<table><tr><td align="center"><img src="docs/screenshots/en/tournament_menu.png" width="220" alt="Torneo"><br>Torneo</td><td align="center"><img src="docs/screenshots/en/tournament_race.png" width="220" alt="Antorcha"><br>Antorcha</td><td align="center"><img src="docs/screenshots/en/tournament_podium.png" width="220" alt="Podio"><br>Podio</td></tr></table>

### Líderes

Desliza a la izquierda desde la pantalla principal y toca **Líderes**. Cada región tiene 8 gimnasios (72 en
total) con los líderes y medallas de los juegos, y tres Pokémon que cada líder
usó en el anime. Sigue siendo deporte, no combates: cada gimnasio elige las tres
pruebas que mejor van con su tipo, y es una competición de equipos 3 contra 3.

- Tu equipo es tu compañero más dos Pokémon que eliges de la granja (necesitas
  al menos dos allí). Antes de empezar puedes cambiar quién hace cada prueba; el
  líder pone a cada uno de los suyos donde mejor lo hace.
- Cada prueba es uno contra uno: gana dos de las tres y la medalla es tuya.
- Los gimnasios se abren con su región y van en orden: necesitas la medalla del
  anterior. Un intento por gimnasio al día.
- Cada gimnasio es más difícil que el anterior: los Pokémon de los líderes tienen mejores genes y
  más entrenamiento. Algunos equipos que eran demasiado fuertes en sus propias pruebas (el de Lionel,
  por ejemplo) se han suavizado, así que una granja bien criada puede ganar todas las ligas.
- Las medallas 2, 4 y 6 de una región también dan un huevo raro; la medalla 8, un huevo legendario.
- Con las 8 medallas se abre la **Liga** de la región: el Alto Mando y después el
  Campeón, uno tras otro (un intento al día). La primera victoria da un
  huevo legendario y un Amuleto Iris.

La lista de gimnasios también es el estuche de medallas: desliza a izquierda/derecha para cambiar de región.

<table><tr><td align="center"><img src="docs/screenshots/en/gyms_list.png" width="220" alt="Gimnasios y medallas"><br>Gimnasios y medallas</td><td align="center"><img src="docs/screenshots/en/gyms_detail.png" width="220" alt="Un gimnasio"><br>Un gimnasio</td><td align="center"><img src="docs/screenshots/en/gyms_lineup.png" width="220" alt="Equipo"><br>Equipo</td></tr></table>

### Juegos

Desliza a la izquierda en la pantalla principal y toca **Juegos**. Hay cuatro actividades y
cada tipo tiene la suya. Tu compañero va si es del tipo adecuado (despierto, sano
y no muy cansado); si no, eliges uno del tipo adecuado en la granja, así que
vale la pena reunir tipos distintos.

| Actividad | Tipos | Coste | Cómo | Qué consigues |
|---|---|---|---|---|
| Huerto | Planta, Bicho, Tierra, Veneno, Hada | 8 por parcela | 3 parcelas en tiempo real: plantar, regar una vez (madura en 12 h, 24 h si no se riega), cosechar | 2-3 frutas |
| Pesca | Agua, Hielo, Dragón | 5 | lanzar y tocar cuando el flotador se hunda | peces, perlas y, de vez en cuando, un huevo de tipo Agua |
| Mina | Roca, Acero, Lucha, Fuego | 10 | tocar la roca hasta romperla | megafragmentos (10 forman una megapiedra), a veces un huevo fósil |
| Tesoro | Normal, Volador, Eléctrico, Psíquico, Fantasma, Siniestro | 8 | sale durante una hora y luego lo recoges | caramelos, medicina, pociones, un accesorio y, muy rara vez, un amuleto shiny |

Los juegos **cuestan puntos y nunca dan puntos**: los puntos siguen viniendo del ajedrez. El ajedrez
además trae suerte ese mismo día: si has jugado, una cosa más en cada
actividad; si has ganado, los hallazgos raros salen el doble de veces.

- **Las frutas** suben el entrenamiento: la fruta de fuerza, la de resistencia y la de velocidad
  dan +3 cada una; la fruta dorada da +3 a las tres y felicidad al máximo. Solo 3 al día por
  Pokémon suben algo (después solo son una merienda). El entrenamiento ayuda en
  el torneo y en los gimnasios, y los Pokémon de la granja también pueden comer frutas (toca una arriba
  de su página en la granja), ya que los compañeros de gimnasio usan su propio entrenamiento.
- **El pez** lo llena y **la perla** lo pone muy feliz. Peces y frutas también están en el
  menú **Dar de comer** (en una segunda fila, cuando tienes alguno).
- Mientras el compañero está buscando tesoros, la pantalla principal muestra un cartel
  con los minutos que faltan.

<table><tr><td align="center"><img src="docs/screenshots/en/fun_list.png" width="220" alt="Juegos"><br>Juegos</td><td align="center"><img src="docs/screenshots/en/fun_orchard.png" width="220" alt="Huerto"><br>Huerto</td><td align="center"><img src="docs/screenshots/en/fun_fishing.png" width="220" alt="Pesca"><br>Pesca</td></tr></table>

### Amigos: quedar y correo

Cuando un amigo también tiene un TamaPoke, los dos pueden hacerse amigos. Desliza a la izquierda en la pantalla principal y toca **AMIGOS**: **QUEDAR** está
arriba y tus amigos aparecen debajo. Las dos placas necesitan este firmware o uno más nuevo.

**Quedar (placas una al lado de la otra)**: las dos abren **QUEDAR** y cada placa encuentra a la otra cuando están cerca.
Toca la otra placa y di que sí en las dos; las dos pantallas muestran el mismo código de 4 cifras y, si coincide,
ya sois amigos. Mientras la página está abierta, las placas hablan directamente por radio (ESP-NOW) y el Wi-Fi de casa se pausa;
vuelve cuando se cierra la página o tras 3 minutos sin uso.

**Nombres**: tus amigos te ven con el nombre de la etiqueta blanca que está arriba en la página **AMIGOS**.
Tócala para elegir el tuyo, de hasta 11 letras. A tus amigos les llega la próxima vez que quedéis o en la
próxima sincronización, cuando su placa también tenga una versión con esta función. ¿Dos amigos con el mismo
nombre? Abre uno y toca el nombre de arriba para ponerle un apodo; solo se ve en tu placa. Para volver al nombre
original, borra todo el texto y toca **OK**.

Con un amigo cerca:

- **Jugar**: los dos Pokémon corren, atrapan y bailan juntos; cuando los dos niños tocan su propio Pokémon a la vez, chocan los cinco.
- **Regalo**: elige algo de la bolsa; solo se envía si el amigo lo acepta; si no, vuelve.
- **Cambiar**: cada niño elige un Pokémon de su granja, los dos ven la pareja y, cuando ambos dicen que sí, se intercambian. Solo Pokémon de la granja (nunca el compañero), dos especies distintas, y nunca una especie que la otra placa ya tenga: en su granja, como compañero, en su huevo o fuera de visita (dice "<amigo> ya tiene uno"). Los Pokémon que están buscando tesoros salen en gris. Un mensaje perdido o un amigo que se aleja nunca hace perder un Pokémon: en el peor caso, los dos se quedan con una copia.
- **Carrera y gimnasios juntos**: una carrera del torneo con un tercer rival al azar; en un gimnasio, quien invita lleva dos y el compañero del amigo es el tercero. Si ganáis juntos, las dos placas reciben un regalo de equipo (un huevo, hasta 3 al día; si ninguno había ganado allí antes, un huevo raro, o uno legendario en la Liga, más una fruta dorada), y cada placa se lleva también la medalla si ese gimnasio está abierto en ella. Los empates comparten puesto en el podio, así que las dos placas muestran el mismo orden.
- **Foto**: una por amigo y día, la primera vez que quedáis, guardada en la tarjeta SD y mostrada en la página del amigo. La Pokédex también marca las especies que ha criado un amigo (no cuentan como criadas por ti).

**Correo (cuando estáis lejos)**: tras quedar una vez, las dos placas conocen el buzón de la otra. En la lista de **AMIGOS**, un
amigo al que puedes escribir dice "Visita/postal/regalo"; uno que dice "Antes quedad una vez" (por ejemplo, un amigo hecho
antes de que existiera el correo) necesita antes otro **QUEDAR**. Toca al amigo y elige:

- **VISITAR**: tu compañero va a su pantalla. Su placa dice de quién es el Pokémon que ha ido a verle, y tu
  compañero se queda allí 3 minutos. Necesitas un compañero (no un huevo) y puedes visitar a cada amigo hasta 3 veces al día.
- **POSTAL**: elige un mensajero (tu compañero o cualquier Pokémon de tu granja; solo lleva la postal y
  no sale de tu granja), luego una de 12 frases y uno de 8 dibujos. Las frases: Hola! · Te extraño! ·
  A jugar! · Hasta mañana! · Buenos días! · Dulces sueños! · Gracias! · Tú puedes! · Feliz
  cumpleaños! · Hoy fue genial! · Hoy gané al ajedrez! · Mi Pokémon evolucionó!
- **REGALO**: elige un mensajero y luego un objeto de la bolsa. Sale de tu bolsa al enviarlo.
- **Invitar a casa**: invita al Pokémon del amigo a quedarse contigo un día entero, una pijamada o un día de trabajo (ver abajo).
- **VOZ**: mantén pulsado el botón y habla, hasta 10 segundos. Al soltarlo, escuchas la grabación: toca **Enviar**, o **Repetir** para grabarla de nuevo. Un mensajero la lleva como si fuera una postal. Esta fila solo aparece si la placa de tu amigo tiene la versión 2026.12.25 o posterior y su propio buzón (ver abajo): el gratuito de ntfy.sh se queda pequeño para las voces. Las dos placas necesitan una tarjeta microSD.

La placa pregunta antes de enviar nada y luego dice "Enviado! Llega en la próxima sincro". Las dos placas necesitan Wi-Fi. El correo
sale y llega en la próxima sincronización: cada 15 minutos con USB, junto con el tiempo si va con batería, o antes con
**SINCRONIZAR** al final de la página de amigos. La fila del amigo muestra cuántas postales y regalos
siguen en camino; si hay demasiados esperando, la placa te pide que esperes un poco.

En la placa del amigo, el mensajero entra en la pantalla principal y espera con un sobre o una caja de regalo hasta
que alguien lo toca ("Toca: abrir"). Muestra la postal o el regalo, se queda 3 minutos y se va; el regalo va
a la bolsa. Las postales y regalos se reenvían cada 4 horas hasta que la placa del amigo los confirma; una visita se
envía una sola vez. Un regalo que no se confirma en 14 días vuelve a tu bolsa ("Un regalo volvió a tu
bolsa"). Puedes tener hasta 4 amigos. Quedar y el correo **no dan puntos**.

**Invitar a casa (una estancia más larga)**: toca **Invitar a casa** en la página del amigo y elige una de tres estancias. Cada una
solo se puede enviar a ciertas horas (fuera de ellas dice "Desde las 7:00"), y su botón muestra cuándo volvería a casa
el invitado. Las horas se redondean a la siguiente hora en punto.

| Estancia | Invitar entre | Plazo para responder | Vuelve a casa |
| --- | --- | --- | --- |
| Un día entero | 7:00 y 20:00 | 12 horas después | 24 horas después de decir que sí |
| Una pijamada | 12:00 y 21:30 | 22:00 | 9:00 de la mañana siguiente |
| Un día de trabajo | 6:00 y 14:00 | 15:00 | 17:00, o 2 horas después de decir que sí si es más tarde |

La invitación viaja como una postal. En la placa del amigo, un mensajero la trae ("¡<amigo> invita a tu
Pokémon!"); el amigo toca **Elegir uno** y elige quién va (su compañero o cualquier Pokémon de la granja), u **Otro día**.
Los Pokémon que están buscando tesoros no pueden ir. Si va el compañero, la placa pide uno nuevo (**Elige otro
compañero**), así que la granja necesita otro Pokémon que ocupe su lugar. Mientras está fuera, sigue en su propia
granja (al tocarlo dice "<Pokémon> está con <amigo>") y no se puede cambiar. Cuando termina la estancia vuelve a la
granja, entra en la pantalla principal y dice "¡Ya volví!" y lo que ha hecho.

En tu casa, el invitado llega en la próxima sincro ("¡De <amigo> viene <Pokémon> de visita!") y pasea por la
pantalla principal con tu compañero. Tócalo para jugar juntos: un juego de pelota en un día entero (toca la pelota para chutarla),
construir un muro en un día de trabajo (toca el montón de ladrillos) y, en una pijamada, desde las 19:00, dos camitas junto a una
lámpara (toca la lámpara); antes, durante el día, juegan a la pelota, y siempre que tu compañero duerme, se acuestan
también. Jugar con un invitado anima a tu compañero una vez al día, pero no da puntos. Cuando se acaba el tiempo dice
"¡Adiós!" y vuelve a casa, y en su propia placa cuenta cómo le fue: los goles marcados, los ladrillos puestos o las
camitas.

Una invitación cada vez: ninguna mientras otra espera respuesta o hay un invitado de visita, y 24 horas entre
invitaciones. Si el amigo dice **Otro día** o no responde a tiempo, puedes volver a invitar enseguida. Para
invitar necesitas un compañero (no un huevo, ni buscando tesoros). Nada cambia de dueño: el invitado solo está
de visita y siempre vuelve a su propia granja. Las dos placas necesitan este firmware (2026.12.04 o más nuevo).

El correo pasa por un buzón de internet, [ntfy.sh](https://ntfy.sh) por defecto (gratis, sin cuenta). Todo va
cifrado y firmado con la clave creada al emparejar las dos placas, así que el buzón solo ve ruido. Para usar tu
propio buzón, despliega el Cloudflare Worker gratuito de [`tools/mailbox-worker`](tools/mailbox-worker/README.md) y
pon `MAILBOX_URL` y `MAILBOX_KEY` en `config_private.h`. Los amigos van con la partida guardada, no con la placa: si pasas una
partida a otra placa, tus amigos la siguen reconociendo.

<table><tr><td align="center"><img src="docs/screenshots/en/friends.png" width="220" alt="Amigos"><br>Amigos</td><td align="center"><img src="docs/screenshots/en/friends_meet.png" width="220" alt="Quedar"><br>Quedar</td><td align="center"><img src="docs/screenshots/en/friends_menu.png" width="220" alt="Un amigo cerca"><br>Un amigo cerca</td></tr></table>

<table><tr><td align="center"><img src="docs/screenshots/en/friends_play.png" width="220" alt="Jugar juntos"><br>Jugar juntos</td><td align="center"><img src="docs/screenshots/en/friends_mail.png" width="220" alt="Llega un mensajero"><br>Llega un mensajero</td><td align="center"><img src="docs/screenshots/en/friends_card.png" width="220" alt="Postal"><br>Postal</td></tr></table>

### Megaevolución

Usa una **Megapiedra** de la bolsa: las 41 especies que tienen sprites Mega en PMD
SpriteCollab (Charizard X, Mewtwo Y, Gengar, Lucario, Rayquaza...) megaevolucionan
durante 24 horas y luego vuelven a la normalidad. Siguen siendo Mega en la granja y cuando las
eliges desde allí para tu equipo de gimnasio. Si tu compañero no tiene forma Mega, la piedra
sale en gris en la bolsa y no se puede tocar. Los sprites son `mons/mNNN.bin` en la SD (`tools/pack_pmd.py mega`).
Algunas Megas de los juegos, como Blastoise o Charizard Y, aún no están porque
no hay sprites para ellas; la guía de la web enumera las que sí están.

### Pasos desde un iPhone

La placa puede tomar los pasos del día de la app Salud del iPhone (útil cuando la
placa se queda en casa). Tiene que estar en el Wi-Fi de casa, enchufada o despierta con batería
(pantalla encendida: pulsa antes PWR; cuando la pantalla se apaga sola, se desconecta para ahorrar
batería); el móvil, en la misma red. El código está en la página de datos (ajustes → datos → "Código
pasos móvil").

En la app **Shortcuts**: Automation → New Automation → **Time of Day** (por
ejemplo, 9:00 PM, a diario) → Run Immediately, con estas acciones:

1. **Find Health Samples** donde Type es **Steps** y Start Date es **Today**.
2. **Calculate Statistics**: **Sum** de las Health Samples.
3. **Get Contents of URL**: `http://tamapoke.local/steps?n=` + la Sum + `&k=` + tu código.

La primera vez, iOS pide permiso para acceder a la red local: acéptalo. Los datos de Salud están
bloqueados mientras el móvil está bloqueado, así que elige una hora en que se suela usar (o
ejecuta el atajo a mano). La placa se queda con la cifra más alta entre la del móvil y
la suya, así que nada se cuenta dos veces.

### Entreno de hockey desde un iPhone

Un segundo atajo envía minutos de entreno de hockey (con un SuperDeker o con cualquier otra
cosa): **1 punto cada 5 minutos, hasta 6 al día**. Varias sesiones en un día se suman,
la pantalla principal muestra los minutos y puntos de hoy, y el libro de puntos tiene una
línea "Hockey". Tenlo en el móvil de los padres para que los puntos sean honestos.

En la app **Shortcuts**, un atajo nuevo con:

1. **Ask for Input**: tipo **Number**, pregunta "¿Minutos de entreno de hockey?".
2. **Get Contents of URL**: `http://tamapoke.local/hockey?min=` + Provided Input + `&k=` + tu código (el mismo que para los pasos).
3. **Show Result** (opcional): la placa responde `{"ok":true,"min":15}`.

Mismas condiciones que con los pasos: placa enchufada o despierta, móvil en el Wi-Fi de casa.

### Premios desde el iPhone de los padres

Un tercer atajo permite a los padres dar puntos por lo que quieran (tareas, lectura,
un buen día): **de 0 a 100 puntos cada vez, sin límite diario**. La placa se despierta y
muestra "PREMIO" con los puntos, y el libro de puntos tiene una línea "Premio". Tenlo en
el móvil de los padres.

En la app **Shortcuts**, un atajo nuevo con:

1. **Ask for Input**: tipo **Number**, pregunta "¿Cuántos puntos? (1-10)".
2. **Get Contents of URL**: `http://tamapoke.local/reward?pts=` + Provided Input + `&k=` + tu código (el mismo que para los pasos).
3. **Show Result** (opcional): la placa responde `{"ok":true,"pts":5}`.

Mismas condiciones que con los pasos: placa enchufada o despierta, móvil en el mismo Wi-Fi que la placa.

### Temporizador de juego para padres

Los padres pueden elegir cuánto tiempo se juega y cuánto descansa la placa después. Desliza hacia abajo para ir a
los ajustes y toca el **candado**:

1. La primera vez, elige una clave de padres de 4 cifras y escríbela dos veces. No puede ser el código de pasos del móvil, porque los niños pueden verlo en la página de datos.
2. Elige **Jugar** (hasta 4 horas, o **Descansar ya**) y **Descanso** (de 5 minutos a 12 horas), y luego toca **EMPEZAR**.

La placa avisa cuando quedan 5 minutos y cuando queda 1 minuto. Después se bloquea: la pantalla muestra a tu
compañero dormido y cuánto falta para volver a jugar, y solo funciona el candado de abajo,
para terminar antes el descanso con la clave. Mientras tanto, tu compañero está bien cuidado. Si hay a medias un intercambio,
una ronda de gimnasio con un amigo u otra cosa, el descanso espera hasta 3 minutos a que termine.

Reiniciar la placa o cambiarle la hora no acorta el descanso. Tras 5 claves incorrectas seguidas
hay que esperar un minuto.

También funciona desde un móvil, una vez elegida la clave en la placa (mismas condiciones que con los pasos):

- `http://tamapoke.local/timer?play=30&rest=60&k=` + la clave de padres: 30 minutos para jugar y luego 60 de descanso. `play=0` empieza el descanso al momento.
- `http://tamapoke.local/timer?off=1&k=` + la clave de padres: lo para.

¿Has olvidado la clave? Conecta la placa a un ordenador, abre una consola serie a 115200 baudios y envía
`TIMER CLEAR`. Borra el temporizador y la clave; tu partida se conserva.

<table><tr><td align="center"><img src="docs/screenshots/en/play_timer.png" width="220" alt="Tiempo de juego"><br>Tiempo de juego</td><td align="center"><img src="docs/screenshots/en/rest_time.png" width="220" alt="Hora de descansar"><br>Hora de descansar</td></tr></table>

### Mundo y energía

- El tiempo, de Open-Meteo: cada hora con la placa enchufada, cada 3 horas con batería
  (no entre las 00:00 y las 06:00). La lluvia, la nieve, la niebla y las tormentas se ven en pantalla y
  afectan al ánimo según el tipo; el amanecer y el atardecer marcan el día y la noche.
- Estaciones, fiestas (Año Nuevo, Año Nuevo Lunar, Fiesta de Faroles, San Valentín,
  Pascua, Día de la Madre y del Padre, Barco Dragón, Día de Canadá, Medio Otoño,
  Acción de Gracias, Halloween, Navidad) y un cumpleaños (se configura por serie con
  `BDAY month day`).
- **Reloj en reposo:** si está enchufada y nadie la toca durante 90 segundos, la pantalla muestra
  un reloj grande con la fecha y el tiempo.
- La hora llega por NTP al arrancar y cada hora.

<table><tr><td align="center"><img src="docs/screenshots/en/scene_snow_night.png" width="220" alt="Noche nevada"><br>Noche nevada</td><td align="center"><img src="docs/screenshots/en/scene_christmas.png" width="220" alt="Navidad"><br>Navidad</td><td align="center"><img src="docs/screenshots/en/scene_halloween.png" width="220" alt="Halloween"><br>Halloween</td></tr></table>

### Stack-chan / xiaozhi (opcional)

La placa no habla directamente con el robot ni con el modelo de lenguaje: un
Stack-chan (o cualquier otro dispositivo xiaozhi) funciona con el servicio de voz xiaozhi,
y xiaozhi da a cada agente un endpoint MCP al que pueden unirse herramientas externas. Cópialo
de la página MCP de la app del asistente (tiene este aspecto:
`wss://api.xiaozhi.me/mcp/?token=...`) en **Control por voz de Stack-chan**, en la
página Wi-Fi. Da igual qué modelo use el agente (Qwen, DeepSeek...).

Con ese endpoint guardado y alimentación por USB, la placa sigue conectada como
servidor MCP. Un agente xiaozhi (por ejemplo, en un Stack-chan) puede entonces ver el
estado de la mascota y darle de comer, jugar con ella, bañarla, acostarla o despertarla,
darle caramelos o medicina, informar de los puntos de ajedrez y del progreso de la Pokédex, comprar
objetos baratos y listar la granja.

## Desarrollo

```bash
./test/run_tests.sh            # host tests (C++)
python3 test/test_tools.py     # sketch and tool checks
python3 tools/test_i18n_formats.py
```

- Fuente para chino, japonés y coreano: `tools/make_zh_font.py` genera `zhfont.h`
  a partir de los archivos BDF de WenQuanYi del repositorio U8g2 (`tools/font/bdf`), con
  solo los caracteres que de verdad se dibujan. Vuelve a ejecutarlo tras añadir texto en chino,
  japonés o coreano.
- Fuente rusa: `tools/make_cyr_font.py` genera `cyrfont.h` a partir de la fuente cirílica 5x8
  de la librería U8g2 para Arduino (`src/clib/u8g2_fonts.c`), con un
  punto cuadrado en lugar del suyo en forma de cruz.
- Imágenes de las regiones: `tools/make_regions.py` genera `regions.h` y los fondos `bgN.bin`
  a partir de `tools/assets/regions_source.png`.
- Datos de la Pokédex: generados a partir de PokéAPI (`tools/gen_dex*.py`).
- Consola serie a 115200 baudios para depurar, por ejemplo `HEALTH`, `STATS`,
  `SHOT` (volcado de pantalla), `WX`, `SYNC`.
- Antes de publicar, `tools/privacy_check.py` revisa lo que se subiría buscando
  los valores de `config_private.h` y de un `.privacy_denylist` local opcional.
  Puede ejecutarse como hook `pre-push`.
- Web: `website/` es un sitio estático de Next.js (`npm ci && npm run build`, salida
  en `website/out`). El workflow Website lo publica en GitHub Pages junto
  con el instalador (`web/`). Su torneo usa una adaptación de `sport.h`: tras
  cambiar `sport.h`, ejecuta `bash website/scripts/check-sport.sh` para comparar ambos.
- La CI no se ejecuta con cambios que solo afectan a `website/`, `web/`, `docs/` o
  archivos Markdown.

## Créditos

- Proyecto original: [socquique/TamaPoke](https://github.com/socquique/TamaPoke)
  de Quique Tortosa y colaboradores.
- Sprites: [PMD SpriteCollab](https://github.com/PMDCollab/SpriteCollab)
  (CC BY-NC 4.0; créditos de cada sprite en su `tracker.json`).
- Datos y nombres de las especies: [PokéAPI](https://pokeapi.co).
- Fuente para chino, japonés y coreano: WenQuanYi Bitmap Song, del
  repositorio [U8g2](https://github.com/olikraus/u8g2).
- Fuente rusa: X11 misc-fixed 5x8 (dominio público), de U8g2.
- Nombres de las medallas en otros idiomas: WikiDex, Poképédia, PokéWiki, Pokémon Central
  Wiki, la Wiki Pokémon coreana (Fandom) y Bulbapedia.
- Datos meteorológicos de [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0).
- Datos de ajedrez de la [API Published-Data de chess.com](https://www.chess.com/news/view/published-data-api).
- Librerías: Arduino_GFX (moononournation), SensorLib y XPowersLib (Lewis
  He), U8g2 (olikraus), ArduinoJson (Benoît Blanchon), WebSockets (Markus
  Sattler).
- Paisajes de las regiones: generados con IA para este proyecto.

## Licencia

- Código: CC BY-NC-ND 4.0 desde el 21 de diciembre de 2026, ver [LICENSE](LICENSE).
  Solo para uso personal: puedes construirlo, jugar con él y regalar copias sin cambios
  gratis, pero no venderlo, ni vender placas o kits que lo lleven, ni cobrar por
  instalarlo, ni compartir versiones modificadas. Las copias publicadas antes mantienen su
  licencia (MIT hasta el 28 de noviembre de 2026, CC BY-NC-SA 4.0 hasta la versión
  2026.12.20), y las líneas que aún vienen del proyecto original v1.18, con licencia MIT, siguen
  siendo MIT.
- Sprites (`tools/sdcard/mons`): CC BY-NC 4.0, de PMD SpriteCollab. No los
  uses con fines comerciales.
- La carcasa 3D del proyecto original en MakerWorld: CC BY-NC-SA. El modelo 3D de la web
  (`website/public/models/tamapoke_case.glb`) está hecho a partir de ella, con la misma
  licencia; ver [website/case3d](website/case3d/README.md).
- Los nombres y personajes de Pokémon pertenecen a sus propietarios.
