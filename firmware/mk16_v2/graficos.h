// Generado por graficos/generar_graficos.py. No editar a mano:
// cambia los dibujos en graficos/*.txt y vuelve a generar.
#pragma once
#include <avr/pgmspace.h>

// Icono de 8 x 8 pixeles: [tile de arriba a abajo][columna de pixeles]
const uint8_t ICONO_ENLACE[1][8] PROGMEM = {
  {0x00,0x04,0x12,0xCA,0xCA,0x12,0x04,0x00},
};

// Icono de 8 x 8 pixeles: [tile de arriba a abajo][columna de pixeles]
const uint8_t ICONO_SIN_ENLACE[1][8] PROGMEM = {
  {0x00,0x42,0x24,0x18,0x18,0x24,0x42,0x00},
};

// Icono de 8 x 16 pixeles: [tile de arriba a abajo][columna de pixeles]
const uint8_t ICONO_TECLA[2][8] PROGMEM = {
  {0xF0,0x08,0xE8,0x28,0x28,0xE8,0x08,0xF0},
  {0x07,0x08,0x09,0x09,0x09,0x09,0x08,0x07},
};
