#!/usr/bin/env python3
"""
Genera ../graficos.h (los iconos) a partir de iconos.txt.

Uso (desde esta carpeta):
    python generar_graficos.py

Formato de salida: tiles de 8x8 de U8x8. Cada byte es una columna vertical de
8 pixeles con el bit menos significativo arriba, el mismo orden en que el
SSD1306 guarda su memoria de video.
"""
from pathlib import Path

AQUI = Path(__file__).resolve().parent


def leer_bloques(archivo, ancho):
    """Devuelve [(nombre, [filas])] validando ancho y caracteres."""
    bloques, nombre, filas = [], None, []
    for n, linea in enumerate((AQUI / archivo).read_text(encoding="utf-8").splitlines(), 1):
        linea = linea.rstrip()
        if not linea or linea == "#" or linea.startswith("# "):
            continue
        if linea.startswith("@"):
            if nombre is not None:
                bloques.append((nombre, filas))
            nombre, filas = linea[1:].strip().upper(), []
            continue
        if nombre is None or len(linea) != ancho or set(linea) - {"#", "."}:
            raise SystemExit(f"{archivo}, linea {n}: se esperaban {ancho} caracteres '#' o '.'")
        filas.append(linea)
    if nombre is not None:
        bloques.append((nombre, filas))
    for nombre, filas in bloques:
        if not filas or len(filas) % 8:
            raise SystemExit(f"{archivo}, {nombre}: el alto ({len(filas)}) debe ser multiplo de 8")
    return bloques


def fila_de_tiles(filas, fila_tile, ancho):
    """Bytes de una fila de tiles: un byte por columna de pixeles."""
    salida = []
    for x in range(ancho):
        byte = 0
        for bit in range(8):
            if filas[fila_tile * 8 + bit][x] == "#":
                byte |= 1 << bit
        salida.append(f"0x{byte:02X}")
    return "{" + ",".join(salida) + "}"


iconos = leer_bloques("iconos.txt", 8)

CABECERA = [
    "// Generado por graficos/generar_graficos.py. No editar a mano:",
    "// cambia los dibujos en graficos/*.txt y vuelve a generar.",
    "#pragma once",
    "#include <avr/pgmspace.h>",
]

h = list(CABECERA)
for nombre, filas in iconos:
    tiles = len(filas) // 8
    h += ["", f"// Icono de 8 x {len(filas)} pixeles: [tile de arriba a abajo][columna de pixeles]",
          f"const uint8_t ICONO_{nombre}[{tiles}][8] PROGMEM = {{"]
    h += [f"  {fila_de_tiles(filas, t, 8)}," for t in range(tiles)]
    h.append("};")

(AQUI.parent / "graficos.h").write_text("\n".join(h) + "\n", encoding="utf-8", newline="\n")
print(f"graficos.h: {len(iconos)} iconos")
