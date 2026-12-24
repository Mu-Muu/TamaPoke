#!/usr/bin/env bash
# Ejecuta toda la bateria de tests (logica del firmware + herramientas).
#   ./test/run_tests.sh          normal
#   ./test/run_tests.sh --asan   ademas con AddressSanitizer + UBSan
set -uo pipefail
cd "$(dirname "$0")"

fail=0

# los de los viajes tardan: en tres partes, a la vez que lo demas (aqui van todas las clases de test_trips.py)
mkdir -p build
python3 test_trips.py TestReales >build/trips_1.log 2>&1 & trips1=$!
python3 test_trips.py TestLista >build/trips_2.log 2>&1 & trips2=$!
python3 test_trips.py TestSuelto TestCongelado >build/trips_3.log 2>&1 & trips3=$!

echo "== logica del firmware (pet.cpp / i18n.cpp / dex.h) =="
make --no-print-directory run || fail=1

if [[ "${1:-}" == "--asan" ]]; then
  echo
  echo "== la misma bateria con AddressSanitizer + UBSan =="
  make --no-print-directory asan || fail=1
fi

libs="${ARDUINO_LIBS:-$HOME/Documents/Arduino/libraries}"
[[ -d "$libs" ]] || libs="$HOME/Arduino/libraries"
echo
echo "== el juego entero en una placa de mentira (whole/) =="
if [[ -d "$libs/GFX_Library_for_Arduino" && -d "$libs/U8g2" ]]; then
  make --no-print-directory whole ARDUINO_LIBS="$libs" || fail=1
  [[ "${1:-}" != "--asan" ]] || make --no-print-directory whole-asan ARDUINO_LIBS="$libs" || fail=1
else
  echo "NO SE HA CORRIDO: faltan GFX_Library_for_Arduino o U8g2 en $libs"
  [[ -z "${CI:-}" ]] || fail=1
fi

echo
echo "== herramientas y ficheros generados (tools/) =="
python3 test_tools.py || fail=1
python3 test_places_pack.py || fail=1
python3 test_send_sd.py || fail=1
python3 test_rules.py || fail=1
if command -v node >/dev/null; then
  node --test test_sendmaps.mjs || fail=1
  node --test test_mailbox_worker.mjs || fail=1
else
  echo "NO SE HAN CORRIDO test_sendmaps.mjs ni test_mailbox_worker.mjs: no hay node"
fi
wait $trips1 || fail=1
wait $trips2 || fail=1
wait $trips3 || fail=1
cat build/trips_1.log build/trips_2.log build/trips_3.log

echo
if [[ $fail -eq 0 ]]; then
  echo "TODO OK"
else
  echo "HAY FALLOS"
fi
exit $fail
