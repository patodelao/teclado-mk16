// Mapa de teclas: la etiqueta de cada una y si tiene accion al mantenerla.
//
// Lo decide el servidor (teclado.toml en el home-lab) y lo manda al conectar;
// el teclado lo guarda en la EEPROM para mostrarlo aunque arranque sin enlace.
// Las etiquetas de abajo son solo las de fabrica, antes del primer mapa.
#pragma once
#include <EEPROM.h>
#include <avr/pgmspace.h>
#include "config.h"

const uint8_t LARGO_ETIQUETA = 3;   // maximo que cabe en la caja y en el mapa

// Banderas de cada tecla, tal como llegan en la linea L del servidor.
const uint8_t MAPA_MANTENER = 0x01;   // accion al mantener: barra de progreso
const uint8_t MAPA_REPETIR  = 0x02;   // se repite mientras siga apretada

const char ETIQUETAS_FABRICA[cfg::N_TECLAS][LARGO_ETIQUETA + 1] PROGMEM = {
  "ESC", "M1",  "M2",  "M3",
  "M4",  "M5",  "M6",  "M7",
  "M8",  "M9",  "M10", "M11",
  "M12", "M13", "M14", "M15",
};

class Mapa {
public:
  void cargar() {
    for (uint8_t id = 0; id < cfg::N_TECLAS; id++) {
      memset(etiquetas_[id], 0, sizeof(etiquetas_[id]));
      strncpy_P(etiquetas_[id], ETIQUETAS_FABRICA[id], LARGO_ETIQUETA);
    }
    mantener_ = repetir_ = 0;
    sucio_ = false;

    uint16_t firma;
    EEPROM.get(DIR_EEPROM, firma);
    if (firma != FIRMA) return;

    int dir = DIR_EEPROM + sizeof(firma);
    EEPROM.get(dir, mantener_);  dir += sizeof(mantener_);
    EEPROM.get(dir, repetir_);   dir += sizeof(repetir_);
    for (uint8_t id = 1; id < cfg::N_TECLAS; id++) {
      for (uint8_t k = 0; k < LARGO_ETIQUETA; k++) etiquetas_[id][k] = EEPROM.read(dir++);
    }
  }

  // Aplica una linea L del servidor. La ESC no se toca: es del teclado.
  void fijar(uint8_t id, uint8_t banderas, const char *texto) {
    if (id == cfg::TECLA_ESC || id >= cfg::N_TECLAS) return;

    char nueva[LARGO_ETIQUETA + 1];
    memset(nueva, 0, sizeof(nueva));
    for (uint8_t k = 0; k < LARGO_ETIQUETA && texto[k]; k++) {
      nueva[k] = (texto[k] >= ' ' && texto[k] <= '~') ? texto[k] : '?';
    }

    const uint16_t mascara = (uint16_t)1 << id;
    const uint16_t mantener = (banderas & MAPA_MANTENER) ? (mantener_ | mascara) : (mantener_ & ~mascara);
    const uint16_t repetir  = (banderas & MAPA_REPETIR)  ? (repetir_ | mascara)  : (repetir_ & ~mascara);

    if (mantener != mantener_ || repetir != repetir_ || memcmp(nueva, etiquetas_[id], sizeof(nueva))) {
      memcpy(etiquetas_[id], nueva, sizeof(nueva));
      mantener_ = mantener;
      repetir_ = repetir;
      sucio_ = true;
    }
  }

  // Escribe en la EEPROM solo los bytes que cambiaron. Se llama cuando el
  // mapa ya coincide con el del servidor, asi un mapa a medio llegar nunca
  // gasta ciclos de escritura.
  void guardar() {
    if (!sucio_) return;
    const uint16_t firma = FIRMA;   // put() toma una referencia
    int dir = DIR_EEPROM;
    EEPROM.put(dir, firma);      dir += sizeof(firma);
    EEPROM.put(dir, mantener_);  dir += sizeof(mantener_);
    EEPROM.put(dir, repetir_);   dir += sizeof(repetir_);
    for (uint8_t id = 1; id < cfg::N_TECLAS; id++) {
      for (uint8_t k = 0; k < LARGO_ETIQUETA; k++) EEPROM.update(dir++, etiquetas_[id][k]);
    }
    sucio_ = false;
  }

  const char *etiqueta(uint8_t id) const { return etiquetas_[id]; }

  bool mantiene(uint8_t id) const { return id == cfg::TECLA_ESC || (mantener_ >> id) & 1; }
  bool repite(uint8_t id) const { return (repetir_ >> id) & 1; }

  // CRC-8 (polinomio 0x07) de las teclas 1 a 15: banderas y etiqueta rellena
  // con ceros. El servidor calcula lo mismo y lo manda en cada latido; si no
  // coinciden, el teclado pide el mapa de nuevo.
  uint8_t crc() const {
    uint8_t c = 0;
    for (uint8_t id = 1; id < cfg::N_TECLAS; id++) {
      c = crc8(c, ((mantener_ >> id) & 1) | (((repetir_ >> id) & 1) << 1));
      for (uint8_t k = 0; k < LARGO_ETIQUETA; k++) c = crc8(c, etiquetas_[id][k]);
    }
    return c;
  }

private:
  static const int      DIR_EEPROM = 16;      // el contador ocupa 0..5
  static const uint16_t FIRMA      = 0x4D32;

  char     etiquetas_[cfg::N_TECLAS][LARGO_ETIQUETA + 1];
  uint16_t mantener_;   // una mascara por tecla
  uint16_t repetir_;
  bool     sucio_;      // hay cambios sin guardar en la EEPROM

  static uint8_t crc8(uint8_t c, uint8_t b) {
    c ^= b;
    for (uint8_t i = 0; i < 8; i++) c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x07) : (uint8_t)(c << 1);
    return c;
  }
};
