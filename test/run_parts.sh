#!/usr/bin/env bash
# La bateria de C++ por grupos, varios a la vez (JOBS, 4 si no se dice): run_parts.sh <binario>
# Cada grupo en su proceso; al final las cuentas tienen que sumar las de todos: si falta uno, falla
set -uo pipefail
bin=$1
name=$(basename "$bin")
logs=build/parts_$name
mkdir -p "$logs"
list=$("$bin" --suites) || exit 1
total=$(head -1 <<<"$list")
suites=$(tail -n +2 <<<"$list")
rm -f "$logs"/*.log "$logs"/*.exit
xargs -P "${JOBS:-4}" -n 1 bash -c '"$1" "=$3" >"$2/$3.log" 2>&1; echo $? >"$2/$3.exit"' _ "$bin" "$logs" <<<"$suites"

fail=0 ran=0
for s in $suites; do
  n=$(sed -nE 's/^([0-9]+) tests, .*/\1/p' "$logs/$s.log" | tail -1)
  ran=$((ran + ${n:-0}))
  if [[ "$(cat "$logs/$s.exit" 2>/dev/null)" != 0 || -z "$n" ]]; then
    cat "$logs/$s.log"
    echo "MAL: $s"
    fail=1
  fi
done
echo "$ran de $total tests, $(wc -w <<<"$suites" | tr -d ' ') grupos"
[[ $ran -eq $total ]] || { echo "FALTAN TESTS"; fail=1; }
exit $fail
