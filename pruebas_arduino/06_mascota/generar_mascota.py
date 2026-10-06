#!/usr/bin/env python3
"""
Convierte mascota_cuadros.txt en mascota.h para el sketch 06_mascota.

Uso (desde esta carpeta):
    python generar_mascota.py

Formato de salida: tiles de 8x8 de la libreria U8x8. Cada byte es una columna
vertical de 8 pixeles con el bit menos significativo arriba, que es el mismo
orden en que el SSD1306 guarda su memoria de video. Por eso se puede enviar a
la pantalla sin framebuffer.
"""
from pathlib import Path

ANCHO = 48   # pixeles, multiplo de 8
ALTO = 48    # pixeles, multiplo de 8

aqui = Path(__file__).resolve().parent
cuadros = []          # lista de (nombre, filas)
nombre, filas = None, []

for n_linea, linea in enumerate((aqui / "mascota_cuadros.txt").read_text(encoding="utf-8").splitlines(), 1):
    linea = linea.rstrip()
    if not linea or linea == "#" or linea.startswith("# "):
        continue          # linea vacia o comentario ("# " con espacio)
    if linea.startswith("@"):
        if nombre is not None:
            cuadros.append((nombre, filas))
        nombre, filas = linea[1:].strip().upper(), []
        continue
    if len(linea) != ANCHO or set(linea) - {"#", "."}:
        raise SystemExit(f"Linea {n_linea}: se esperaban {ANCHO} caracteres '#' o '.'")
    filas.append(linea)
if nombre is not None:
    cuadros.append((nombre, filas))

for nombre, filas in cuadros:
    if len(filas) != ALTO:
        raise SystemExit(f"Cuadro {nombre}: tiene {len(filas)} filas, se esperaban {ALTO}")

salida = [
    "// Generado por generar_mascota.py a partir de mascota_cuadros.txt.",
    "// No editar a mano: cambia el dibujo en el .txt y vuelve a generar.",
    "#pragma once",
    "#include <avr/pgmspace.h>",
    "",
    f"#define MASCOTA_TILES_ANCHO {ANCHO // 8}",
    f"#define MASCOTA_TILES_ALTO  {ALTO // 8}",
    "",
    "enum {",
]
salida += [f"  MASCOTA_{nombre}," for nombre, _ in cuadros]
salida += [
    "  MASCOTA_N_CUADROS",
    "};",
    "",
    "// [cuadro][fila de tiles][columna de pixeles]",
    "const uint8_t MASCOTA[MASCOTA_N_CUADROS][MASCOTA_TILES_ALTO][MASCOTA_TILES_ANCHO * 8] PROGMEM = {",
]
for nombre, filas in cuadros:
    salida.append(f"  {{ // {nombre}")
    for fila_tile in range(ALTO // 8):
        columna = []
        for x in range(ANCHO):
            byte = 0
            for bit in range(8):
                if filas[fila_tile * 8 + bit][x] == "#":
                    byte |= 1 << bit
            columna.append(f"0x{byte:02X}")
        salida.append("    {" + ",".join(columna) + "},")
    salida.append("  },")
salida.append("};")

(aqui / "mascota.h").write_text("\n".join(salida) + "\n", encoding="utf-8", newline="\n")
print(f"mascota.h generado: {len(cuadros)} cuadros, {len(cuadros) * ANCHO * ALTO // 8} bytes de flash")
