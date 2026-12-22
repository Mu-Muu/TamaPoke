#!/bin/bash
# Regenera el instalador web: web/firmware/*.bin (menos los mapas, que ya no cambian), la version de web/manifest.json,
# web/maps/maps.json (los mapas de la SD) y build/tamapoke-sd.zip y build/tamapoke-maps.zip (para subirlos a la
# Release de GitHub con la etiqueta de maps.json).
#
# Compila HEAD en un worktree limpio, asi el firmware publico no lleva
# config_private.h (nombre, usuario de chess.com, ubicacion: sale con los
# valores neutros de config.h) ni cambios sin confirmar.
# Uso: bash tools/build_web.sh [etiqueta]    (la de la Release; sin nada, v<version>)
# pipefail: si falla arduino-cli (con su salida filtrada por grep), que pare aqui y no siga
set -eo pipefail
cd "$(dirname "$0")/.."
MAPS_RELEASE=3  # que actualizacion de los mapas se publica (RELEASES en tools/make_trips.py)
ROOT=$PWD
FQBN="esp32:esp32:esp32s3:CDCOnBoot=cdc,FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"
TMP=$(mktemp -d)
trap 'git -C "$ROOT" worktree remove --force "$TMP/TamaPoke" >/dev/null 2>&1; rm -rf "$TMP"' EXIT

git worktree add --detach "$TMP/TamaPoke" HEAD >/dev/null
REV=$(git rev-parse --short HEAD)
# la version del codigo que se compila (HEAD), no la del directorio de trabajo, que puede llevar cambios
VER=$(sed -n 's/^#define FW_VERSION "\(.*\)"/\1/p' "$TMP/TamaPoke/TamaPoke.ino")
echo "Compilando $REV (v$VER) sin ajustes personales..."
# rutas sin el nombre de usuario: __FILE__ de asserts y bibliotecas acaban en el firmware
MAP="-ffile-prefix-map=$HOME=/home/builder -ffile-prefix-map=/$HOME=/home/builder -ffile-prefix-map=$TMP=/src"
arduino-cli compile --fqbn "$FQBN" --build-path "$TMP/build" \
  --build-property "compiler.c.extra_flags=$MAP" --build-property "compiler.cpp.extra_flags=$MAP -DFW_BUILD=\"$REV\"" \
  --build-property "compiler.S.extra_flags=$MAP" "$TMP/TamaPoke" | grep -E 'Sketch uses'
if LC_ALL=C grep -q -a -e "$HOME" -e "$TMP" "$TMP/build/TamaPoke.ino.bin"; then
  echo "ERROR: el firmware aun lleva rutas locales"; exit 1
fi

# Por partes y no el .merged.bin: este ocupa los 16 MB enteros y borraria la
# NVS (0x9000: partida, puntos, wi-fi) en cada actualizacion.
B="$TMP/build"
cp "$B/TamaPoke.ino.bootloader.bin" web/firmware/bootloader.bin   # 0x0
cp "$B/TamaPoke.ino.partitions.bin" web/firmware/partitions.bin   # 0x8000
cp "$B/boot_app0.bin"               web/firmware/boot_app0.bin    # 0xe000
cp "$B/TamaPoke.ino.bin"            web/firmware/tamapoke.bin     # 0x10000
sed -i '' "s/\"version\": \".*\"/\"version\": \"$VER ($REV)\"/" web/manifest.json
echo "OK -> web/firmware/ ($(du -h web/firmware/tamapoke.bin | cut -f1)), manifest $VER ($REV)"

# Los mapas que van en la placa (particion "ffat", 0x610000) ya no cambian: aqui solo se comprueba que
# el paquete sigue siendo el de siempre. Los nuevos van en la SD (tools/make_trips.py)
PLACES_SHA=4fa55a9b22fcf18747fec38ede29090b285785a4301bc2d56cc032269751a7b7
[ -f web/firmware/places.bin ] || { echo "ERROR: falta web/firmware/places.bin"; exit 1; }
[ "$(shasum -a 256 web/firmware/places.bin | cut -d' ' -f1)" = "$PLACES_SHA" ] || { echo "ERROR: web/firmware/places.bin ha cambiado"; exit 1; }

echo "Empaquetando los mapas y la SD..."
python3 tools/make_trips.py --release "$MAPS_RELEASE"
python3 tools/web_maps.py pack "${1:-v$VER}"
echo "Sube build/tamapoke-sd.zip y build/tamapoke-maps.zip a la Release ${1:-v$VER}"
