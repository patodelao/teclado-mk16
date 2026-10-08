#!/usr/bin/env python3
"""
Genera, a partir de iconos.txt y mascota_cuadros.txt:
  ../graficos.h          los iconos, que usan todas las mascotas
  ../graficos_capibara.h los cuadros del capibara (MASCOTA_CAPIBARA en config.h)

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


ANCHO_MASCOTA = 48
cuadros = leer_bloques("mascota_cuadros.txt", ANCHO_MASCOTA)
alto = len(cuadros[0][1])
if any(len(f) != alto for _, f in cuadros):
    raise SystemExit("mascota_cuadros.txt: todos los cuadros deben tener el mismo alto")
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

c = CABECERA + [
    "",
    f"#define MASCOTA_TILES_ANCHO {ANCHO_MASCOTA // 8}",
    f"#define MASCOTA_TILES_ALTO  {alto // 8}",
    "",
    "enum {",
]
c += [f"  MASCOTA_{nombre}," for nombre, _ in cuadros]
c += [
    "  MASCOTA_N_CUADROS",
    "};",
    "",
    "// [cuadro][fila de tiles][columna de pixeles]",
    "const uint8_t MASCOTA[MASCOTA_N_CUADROS][MASCOTA_TILES_ALTO][MASCOTA_TILES_ANCHO * 8] PROGMEM = {",
]
for nombre, filas in cuadros:
    c.append(f"  {{ // {nombre}")
    c += [f"    {fila_de_tiles(filas, t, ANCHO_MASCOTA)}," for t in range(alto // 8)]
    c.append("  },")
c.append("};")

(AQUI.parent / "graficos.h").write_text("\n".join(h) + "\n", encoding="utf-8", newline="\n")
(AQUI.parent / "graficos_capibara.h").write_text("\n".join(c) + "\n", encoding="utf-8", newline="\n")
total = len(cuadros) * ANCHO_MASCOTA * alto // 8
print(f"graficos.h: {len(iconos)} iconos | graficos_capibara.h: {len(cuadros)} cuadros, {total} bytes de flash")
