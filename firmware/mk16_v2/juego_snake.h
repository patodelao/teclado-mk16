// juego_snake.h
// La viborita, a pantalla completa: 32 x 16 celdas de 4 x 4 px.
//
// Se entra desde el modo Media con ESC + -> (el servidor manda J,snake), se
// juega con las flechas y se sale con ESC. Corre entero en el teclado: las
// teclas no pasan por el servidor. Los bordes no matan: la viborita sale por
// uno y entra por el opuesto (en la OLED no se ve donde termina la cancha).
// Solo se pierde al chocar con el propio cuerpo.
//
// Memoria: el Uno tiene 2 KB de RAM, asi que el cuerpo no se guarda como lista
// de posiciones (512 celdas x 2 bytes). Se guarda en la propia cancha: 1 bit
// por celda (ocupada o no) y 2 bits con la direccion hacia el siguiente
// segmento. La cola sigue esas direcciones. En total, unos 200 bytes.
//
// Sin framebuffer: cada celda que cambia redibuja su tile de 8x8 (2 x 2
// celdas), armado desde la cancha.
#pragma once
#include <EEPROM.h>
#include "config.h"
#include "pantalla.h"

class Snake {
public:
  static const uint8_t ANCHO = 32, ALTO = 16;

  bool jugando() const { return estado_ == JUGANDO; }

  void iniciar(Pantalla &p, uint32_t ahora) {
    memset(ocupada_, 0, sizeof(ocupada_));
    memset(direccion_, 0, sizeof(direccion_));

    // Tres segmentos en el medio, mirando a la derecha.
    colaX_ = ANCHO / 2 - 3;
    colaY_ = cabezaY_ = ALTO / 2;
    for (uint8_t x = colaX_; x < colaX_ + 3; x++) {
      ocupar(x, cabezaY_, true);
      ponerDireccion(x, cabezaY_, DERECHA);
    }
    cabezaX_ = colaX_ + 2;
    rumbo_ = DERECHA;
    nPendientes_ = 0;
    largo_ = 3;
    intervalo_ = cfg::T_SNAKE_INICIAL;
    tPaso_ = ahora;
    estado_ = JUGANDO;
    if (!semillaLista_) {
      randomSeed(micros());
      semillaLista_ = true;
    }

    for (uint8_t x = colaX_; x <= cabezaX_; x += 2) dibujarCelda(p, x, cabezaY_);
    ponerComida(p);
  }

  // Una flecha. Se guardan hasta dos giros por paso, para que una doble
  // vuelta rapida (arriba y derecha, por ejemplo) no se pierda. Con el juego
  // terminado, una flecha empieza otro, pero no enseguida: si no, la misma
  // flecha que se venia apretando se saltaria los puntos.
  void tecla(Pantalla &p, uint8_t id, uint32_t ahora) {
    const uint8_t rumbo = rumboDeTecla(id);
    if (rumbo == NINGUNO) return;
    if (estado_ == TERMINADO) {
      if (ahora - tPaso_ >= cfg::T_SNAKE_REVANCHA) {
        p.limpiar();
        iniciar(p, ahora);
      }
      return;
    }
    const uint8_t ultimo = nPendientes_ ? pendientes_[nPendientes_ - 1] : rumbo_;
    if (nPendientes_ < 2 && rumbo != ultimo && rumbo != opuesto(ultimo)) {
      pendientes_[nPendientes_++] = rumbo;
    }
  }

  void actualizar(Pantalla &p, uint32_t ahora) {
    if (estado_ != JUGANDO || ahora - tPaso_ < intervalo_) return;
    tPaso_ = ahora;

    if (nPendientes_) {
      rumbo_ = pendientes_[0];
      pendientes_[0] = pendientes_[1];
      nPendientes_--;
    }
    const uint8_t nx = avanzarX(cabezaX_, rumbo_);
    const uint8_t ny = avanzarY(cabezaY_, rumbo_);

    const bool come = (nx == comidaX_ && ny == comidaY_);
    if (!come) {
      // La cola se corre primero: la cabeza puede entrar a la celda que deja.
      const uint8_t cx = colaX_, cy = colaY_, d = leerDireccion(cx, cy);
      ocupar(cx, cy, false);
      colaX_ = avanzarX(cx, d);
      colaY_ = avanzarY(cy, d);
      dibujarCelda(p, cx, cy);
    }
    if (ocupada(nx, ny)) {
      terminar(p);
      return;
    }

    ponerDireccion(cabezaX_, cabezaY_, rumbo_);
    cabezaX_ = nx;
    cabezaY_ = ny;
    ocupar(nx, ny, true);
    dibujarCelda(p, nx, ny);

    if (come) {
      largo_++;
      if (intervalo_ > cfg::T_SNAKE_MINIMO + 3) intervalo_ -= 3;
      ponerComida(p);
    }
  }

private:
  enum : uint8_t { ARRIBA, DERECHA, ABAJO, IZQUIERDA, NINGUNO };
  enum : uint8_t { JUGANDO, TERMINADO };
  static constexpr int8_t DX[4] = {0, 1, 0, -1};
  static constexpr int8_t DY[4] = {-1, 0, 1, 0};
  static const int DIR_RECORD = 100;          // EEPROM: firma (2) + record (2)
  static const uint16_t FIRMA_RECORD = 0x534E;

  uint8_t  ocupada_[ANCHO * ALTO / 8];        // 64 bytes
  uint8_t  direccion_[ANCHO * ALTO / 4];      // 128 bytes
  uint8_t  cabezaX_, cabezaY_, colaX_, colaY_, comidaX_, comidaY_;
  uint8_t  rumbo_, pendientes_[2], nPendientes_;
  uint16_t largo_, intervalo_;
  uint32_t tPaso_;
  uint8_t  estado_ = TERMINADO;
  bool     semillaLista_ = false;

  static uint8_t opuesto(uint8_t r) { return (r + 2) & 3; }
  static uint8_t avanzarX(uint8_t x, uint8_t r) { return (x + ANCHO + DX[r]) & (ANCHO - 1); }
  static uint8_t avanzarY(uint8_t y, uint8_t r) { return (y + ALTO + DY[r]) & (ALTO - 1); }

  static uint8_t rumboDeTecla(uint8_t id) {
    if (id == cfg::TECLA_ARRIBA)    return ARRIBA;
    if (id == cfg::TECLA_DERECHA)   return DERECHA;
    if (id == cfg::TECLA_ABAJO)     return ABAJO;
    if (id == cfg::TECLA_IZQUIERDA) return IZQUIERDA;
    return NINGUNO;
  }

  static uint16_t indice(uint8_t x, uint8_t y) { return (uint16_t)y * ANCHO + x; }

  bool ocupada(uint8_t x, uint8_t y) const {
    const uint16_t i = indice(x, y);
    return (ocupada_[i >> 3] >> (i & 7)) & 1;
  }

  void ocupar(uint8_t x, uint8_t y, bool si) {
    const uint16_t i = indice(x, y);
    if (si) ocupada_[i >> 3] |= (uint8_t)(1 << (i & 7));
    else    ocupada_[i >> 3] &= (uint8_t)~(1 << (i & 7));
  }

  uint8_t leerDireccion(uint8_t x, uint8_t y) const {
    const uint16_t i = indice(x, y);
    return (direccion_[i >> 2] >> ((i & 3) * 2)) & 3;
  }

  void ponerDireccion(uint8_t x, uint8_t y, uint8_t r) {
    const uint16_t i = indice(x, y);
    const uint8_t s = (i & 3) * 2;
    direccion_[i >> 2] = (direccion_[i >> 2] & (uint8_t)~(3 << s)) | (uint8_t)(r << s);
  }

  void ponerComida(Pantalla &p) {
    // Al azar; si ahi esta el cuerpo, la primera libre que siga. Sin ninguna
    // libre, la viborita lleno la cancha: se termino.
    uint16_t i = random(ANCHO * ALTO), n = 0;
    for (; n < ANCHO * ALTO && ocupada(i % ANCHO, i / ANCHO); n++) i = (i + 1) % (ANCHO * ALTO);
    if (n == ANCHO * ALTO) {
      terminar(p);
      return;
    }
    comidaX_ = i % ANCHO;
    comidaY_ = i / ANCHO;
    dibujarCelda(p, comidaX_, comidaY_);
  }

  // El tile de 8x8 que contiene la celda (x, y): 2 x 2 celdas de 4x4. Cada
  // byte es una columna, bit 0 arriba: los bits 0-3 son la celda de arriba y
  // los 4-7 la de abajo. El cuerpo es un cuadrado de 3x3 (con un pixel de
  // aire, asi dos tramos paralelos no se funden) y la comida un punto de 2x2.
  void dibujarCelda(Pantalla &p, uint8_t x, uint8_t y) const {
    const uint8_t tx = x >> 1, ty = y >> 1;
    uint8_t tile[8];
    for (uint8_t c = 0; c < 8; c++) {
      const uint8_t cx = (tx << 1) | (c >> 2), px = c & 3;
      uint8_t columna = 0;
      for (uint8_t k = 0; k < 2; k++) {
        const uint8_t cy = (ty << 1) | k;
        uint8_t bits = 0;
        if (ocupada(cx, cy))                         bits = (px < 3) ? 0x07 : 0x00;
        else if (cx == comidaX_ && cy == comidaY_)   bits = (px == 1 || px == 2) ? 0x06 : 0x00;
        columna |= bits << (k * 4);
      }
      tile[c] = columna;
    }
    p.dibujarTile(tx, ty, tile);
  }

  void terminar(Pantalla &p) {
    estado_ = TERMINADO;
    const uint16_t puntos = largo_ - 3;
    uint16_t firma, record;
    EEPROM.get(DIR_RECORD, firma);
    EEPROM.get(DIR_RECORD + 2, record);
    if (firma != FIRMA_RECORD) record = 0;
    const bool nuevo = puntos > record;
    if (nuevo) {
      const uint16_t f = FIRMA_RECORD;
      EEPROM.put(DIR_RECORD, f);
      EEPROM.put(DIR_RECORD + 2, puntos);
      record = puntos;
    }

    // Los textos fijos pasan por texto[] desde la flash: como literales
    // ocuparian RAM, y el snake ya usa casi toda la que queda.
    char texto[17];
    p.limpiar();
    strcpy_P(texto, PSTR("  Fin del juego"));
    p.mostrarRenglon(1, texto, true);
    snprintf_P(texto, sizeof(texto), PSTR("   Puntos  %u"), puntos);
    p.mostrarRenglon(3, texto, false);
    snprintf_P(texto, sizeof(texto), nuevo ? PSTR("   Record! %u") : PSTR("   Record  %u"), record);
    p.mostrarRenglon(4, texto, false);
    strcpy_P(texto, PSTR(" flecha: otra"));
    p.mostrarRenglon(6, texto, false);
    strcpy_P(texto, PSTR(" ESC: salir"));
    p.mostrarRenglon(7, texto, false);
  }
};

constexpr int8_t Snake::DX[4];
constexpr int8_t Snake::DY[4];
