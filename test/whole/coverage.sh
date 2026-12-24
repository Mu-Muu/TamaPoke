#!/usr/bin/env bash
# Que parte del juego recorren las pruebas del juego entero, fichero a fichero (hace falta clang con llvm-cov):
#   whole/coverage.sh [filtro] [--lines fichero.ino]     (y las variables WHOLE_* de test_monkey.inc)
set -euo pipefail
cd "$(dirname "$0")/.."
filter="" show=""
while [[ $# -gt 0 ]]; do case $1 in --lines) show=$2; shift 2;; *) filter=$1; shift;; esac; done
B=whole/build/cov
mkdir -p $B
make --no-print-directory -j"${JOBS:-4}" whole-build WOBJ=$B/obj WBIN=$B/bin WB=$B JOINFLAGS=--map CXX="${CXX:-clang++}" \
  CXXFLAGS="-std=c++17 -O1 -w -fprofile-instr-generate -fcoverage-mapping -DWHOLE_COV -DWHOLE_SKETCH='\"build/cov/sketch.cpp\"'" >$B/make.log 2>&1 || { tail -30 $B/make.log; exit 1; }
find $B -name '*.profraw' -delete
export LLVM_PROFILE_FILE=$B/%4m.profraw
if [[ -n $filter ]]; then $B/bin "$filter" | tail -4; else ./run_parts.sh $B/bin | tail -4; fi
T=$(command -v xcrun >/dev/null && echo xcrun || true)
find $B -name '*.profraw' >$B/list
$T llvm-profdata merge -sparse -f $B/list -o $B/all.profdata
$T llvm-cov export -format=lcov -instr-profile=$B/all.profdata $B/bin >$B/all.lcov
python3 - "$B" "$show" <<'P'
import collections, json, os, sys
B, show = sys.argv[1:3]
where = json.load(open(B + "/sketch.cpp.map"))
hit = collections.defaultdict(dict)
for l in open(B + "/all.lcov"):
    if l.startswith("SF:"):
        f = l[3:].strip()
        root = os.path.realpath("..")
        real = os.path.realpath(f)
        mine = "sketch" if f.endswith("cov/sketch.cpp") else os.path.relpath(real, root) if real.startswith(root) else ""
        if mine.startswith("test/"):
            mine = ""
    elif l.startswith("DA:") and mine:
        n, c = l[3:].split(",")[:2]
        n, c = int(n), int(c)
        if mine == "sketch":
            w = where[n - 1] if n <= len(where) else ""
            if not w:
                continue
            name, n = w.split(":")[0], int(w.split(":")[1])
        else:
            name = mine
        hit[name][n] = max(hit[name].get(n, 0), c)
if show:
    src = open("../" + show, encoding="utf-8").read().split("\n")
    for n, c in sorted(hit[show].items()):
        if not c:
            print(f"{n:5} {src[n - 1]}")
    sys.exit()
tot = ino = [0, 0]
for name, h in sorted(hit.items(), key=lambda x: sum(1 for c in x[1].values() if not c)):
    ok, n = sum(1 for c in h.values() if c), len(h)
    tot = [tot[0] + ok, tot[1] + n]
    if name.endswith(".ino"):
        ino = [ino[0] + ok, ino[1] + n]
    if n - ok > 3:
        print(f"{100 * ok / n:5.0f}%  faltan {n - ok:5}  {name}")
print(f"pantallas (.ino): {100 * ino[0] / ino[1]:.1f}% de {ino[1]} lineas; todo: {100 * tot[0] / tot[1]:.1f}% de {tot[1]}")
P
