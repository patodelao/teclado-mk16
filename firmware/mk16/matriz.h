// Escaneo y antirrebote de la matriz de teclas 4x4 con diodos.
//
// Celda: FILA -- switch -- anodo|diodo|catodo -- COLUMNA.
// Se pone una columna en LOW a la vez y se leen las filas, que tienen pull-up
// interno: fila en LOW = tecla presionada. Las columnas inactivas quedan como
// entrada con pull-up debil; nunca como salida en HIGH.
#pragma once
#include "config.h"

typedef void (*ManejadorTecla)(uint8_t id, bool presionada);

class Matriz {
public:
  void iniciar() {
    for (uint8_t f = 0; f < cfg::N_FILAS; f++) pinMode(cfg::PIN_FILA[f], INPUT_PULLUP);
    for (uint8_t c = 0; c < cfg::N_COLS; c++) columnaReposo(c);
    ultima_ = 0;
    estable_ = 0;
    for (uint8_t i = 0; i < cfg::N_TECLAS; i++) tCambio_[i] = 0;
  }

  // Escanea una vez y llama a alCambiar por cada tecla cuyo estado filtrado
  // cambio. id = fila * N_COLS + columna.
  void actualizar(uint32_t ahora, ManejadorTecla alCambiar) {
    const uint16_t crudo = escanear();
    const uint16_t movidas = crudo ^ ultima_;
    ultima_ = crudo;

    for (uint8_t id = 0; id < cfg::N_TECLAS; id++) {
      const uint16_t mascara = (uint16_t)1 << id;
      if (movidas & mascara) {
        tCambio_[id] = ahora;                       // sigue rebotando
      } else if (((crudo ^ estable_) & mascara) && (ahora - tCambio_[id]) >= cfg::REBOTE_MS) {
        estable_ ^= mascara;                            // cambio confirmado
        if (alCambiar) alCambiar(id, (estable_ & mascara) != 0);
      }
    }
  }

  // Teclas apretadas ahora, ya filtradas: una mascara por tecla.
  uint16_t presionadas() const { return estable_; }

  // Cuanto lleva la tecla sin cambiar. Si esta apretada, es cuanto lleva
  // apretada (desde el ultimo rebote, unos pocos ms de diferencia).
  uint32_t msSinCambio(uint8_t id, uint32_t ahora) const { return ahora - tCambio_[id]; }

private:
  uint16_t ultima_;                    // ultima lectura sin filtrar, 1 mascara por tecla
  uint16_t estable_;                   // estado filtrado, 1 mascara por tecla
  uint32_t tCambio_[cfg::N_TECLAS];    // instante del ultimo cambio sin filtrar

  static void columnaActiva(uint8_t c) {
    digitalWrite(cfg::PIN_COL[c], LOW);   // primero el nivel, despues la direccion
    pinMode(cfg::PIN_COL[c], OUTPUT);
  }

  static void columnaReposo(uint8_t c) {
    pinMode(cfg::PIN_COL[c], INPUT_PULLUP);
  }

  static uint16_t escanear() {
    uint16_t mapa = 0;
    for (uint8_t c = 0; c < cfg::N_COLS; c++) {
      columnaActiva(c);
      delayMicroseconds(cfg::ASENTAMIENTO_US);
      for (uint8_t f = 0; f < cfg::N_FILAS; f++) {
        if (digitalRead(cfg::PIN_FILA[f]) == LOW) {
          mapa |= (uint16_t)1 << (f * cfg::N_COLS + c);
        }
      }
      columnaReposo(c);
      delayMicroseconds(cfg::ASENTAMIENTO_US);
    }
    return mapa;
  }
};
