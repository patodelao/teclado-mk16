// Etiquetas de las teclas, en orden fisico: de izquierda a derecha y de
// arriba hacia abajo. Es el texto que se ve en la pantalla y el ultimo campo
// de cada evento que se envia por USB y Bluetooth.
#pragma once
#include <avr/pgmspace.h>
#include "config.h"

const uint8_t LARGO_ETIQUETA = 3;   // maximo que cabe en la caja de la pantalla

const char ETIQUETAS[cfg::N_TECLAS][LARGO_ETIQUETA + 1] PROGMEM = {
  "ESC", "M1",  "M2",  "M3",
  "M4",  "M5",  "M6",  "M7",
  "M8",  "M9",  "M10", "M11",
  "M12", "M13", "M14", "M15",
};

// Copia la etiqueta de una tecla a RAM. destino debe tener LARGO_ETIQUETA + 1.
inline void leerEtiqueta(uint8_t id, char *destino) {
  strncpy_P(destino, ETIQUETAS[id], LARGO_ETIQUETA);
  destino[LARGO_ETIQUETA] = '\0';
}
