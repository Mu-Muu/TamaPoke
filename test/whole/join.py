#!/usr/bin/env python3
"""Une los .ino como hace arduino-cli (el principal, los demas por orden y los prototipos), para compilar el juego
entero en el ordenador: join.py <carpeta del sketch> <salida.cpp>. Con --map deja ademas de que fichero sale cada linea."""
import json
import re
import sys
from pathlib import Path

# una funcion definida en la primera columna: tipo nombre(argumentos) {
FUNC = re.compile(
    r"^(?!(?:if|for|while|switch|else|return|typedef|struct|enum|union|class|namespace|template|extern)\b)"
    r"((?:[A-Za-z_][\w:<>]*[\s*&]+)+)([A-Za-z_]\w*)\s*\(([^;{}]*)\)\s*(?:const\s*)?\{", re.M)


def blank(text: str) -> str:
    """El texto con comentarios y cadenas en blanco, del mismo largo."""
    def sp(m: re.Match) -> str:
        return re.sub(r"[^\n]", " ", m[0])
    return re.sub(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', sp, text, flags=re.S)


def prototypes(text: str) -> list[tuple[int, str]]:
    """(donde empieza, prototipo) de cada funcion."""
    clean, out = blank(text), []
    for m in FUNC.finditer(clean):
        args = re.sub(r"\s*=\s*[^,)]+", "", m[3])  # los valores por defecto se quedan solo en la definicion
        out.append((m.start(), f"{' '.join(m[1].split())} {m[2]}({' '.join(args.split())});"))
    return out


def join(folder: Path) -> tuple[str, list[str]]:
    main = folder / "TamaPoke.ino"
    files = [main] + sorted(p for p in folder.glob("*.ino") if p != main)
    texts = [p.read_text(encoding="utf-8") for p in files]
    protos = [prototypes(t) for t in texts]
    first = texts[0].count("\n", 0, protos[0][0][0])  # delante de la primera funcion, como arduino-cli
    has_default = {re.sub(r"\W", "", m[2]) for t in texts for m in FUNC.finditer(blank(t)) if "=" in m[3]}
    seen, decl = set(), []
    for group in protos:
        for _, p in group:
            name = p.split("(")[0].split()[-1].lstrip("*&")
            if p not in seen and name not in has_default:
                seen.add(p)
                decl.append(p)
    lines, where = ["#include <Arduino.h>"], [""]
    for path, text in zip(files, texts):
        rows = text.split("\n")
        for i, row in enumerate(rows):
            if path == main and i == first:
                lines += decl + [f'#line {i + 1} "{path}"']
                where += [""] * (len(decl) + 1)
            elif i == 0:
                lines.append(f'#line 1 "{path}"')
                where.append("")
            lines.append(row)
            where.append(f"{path.name}:{i + 1}")
    return "\n".join(lines) + "\n", where


if __name__ == "__main__":
    args = [a for a in sys.argv[1:] if a != "--map"]
    code, origin = join(Path(args[0]).resolve())
    if "--map" in sys.argv:  # sin #line: la cobertura de clang cuenta por la linea de verdad
        code = re.sub(r"^#line .*$", "", code, flags=re.M)
        Path(args[1] + ".map").write_text(json.dumps(origin))
    out = Path(args[1])
    if not out.exists() or out.read_text(encoding="utf-8") != code:  # si no cambia, make no recompila
        out.write_text(code, encoding="utf-8")
