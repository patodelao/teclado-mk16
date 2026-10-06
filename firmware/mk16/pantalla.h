// Interfaz de la OLED SSD1306 de 128x64, vista como 16 x 8 tiles de 8x8.
//
// Se usa U8x8 (sin framebuffer) porque el ATmega328P tiene 2 KB de RAM y un
// framebuffer de 128x64 ocuparia 1 KB. Cada elemento se redibuja solo cuando
// cambia.
//
// Distribucion de la pantalla principal:
//   fila 0      barra de estado en video inverso: nombre + icono de enlace
//   filas 2-4   caja de la ultima tecla (columnas 0-7), llena mientras se pulsa
//   filas 6-7   contador de pulsaciones (columnas 0-7)
//   filas 2-7   mascota (columnas 10-15)
#pragma once
#include <U8x8lib.h>
#include "config.h"
#include "graficos.h"
#include "teclas.h"

class Pantalla {
public:
  Pantalla() : oled_(U8X8_PIN_NONE), destello_(false), tDestello_(0) {}

  void iniciar() {
    oled_.setI2CAddress(cfg::DIR_OLED << 1);
    oled_.begin();
    oled_.setContrast(cfg::CONTRASTE_NORMAL);
  }

  void mostrarPresentacion() {
    oled_.clearDisplay();
    dibujarMascota(MASCOTA_NORMAL, 1, 2);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(8, 3, NOMBRE_DISPOSITIVO);
    oled_.setFont(FUENTE_CHICA);
    oled_.drawString(8, 6, "v" VERSION_FIRMWARE);
  }

  void mostrarPrincipal(uint32_t pulsaciones) {
    oled_.clearDisplay();

    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(1);
    oled_.drawString(0, 0, "                ");
    oled_.drawString(1, 0, NOMBRE_DISPOSITIVO);
    oled_.setInverseFont(0);
    dibujarIconoEnlace(false);
    destello_ = false;

    uint8_t tile[8];
    for (uint8_t i = 0; i < 2; i++) {
      memcpy_P(tile, ICONO_TECLA[i], sizeof(tile));
      oled_.drawTile(CONTADOR_COL, CONTADOR_FILA + i, 1, tile);
    }
    mostrarContador(pulsaciones);
  }

  void mostrarMascota(uint8_t cuadro) {
    dibujarMascota(cuadro, MASCOTA_COL, MASCOTA_FILA);
  }

  // Ultima tecla: texto solo al soltar, caja llena con esquinas redondeadas
  // mientras esta presionada.
  void mostrarTecla(uint8_t id, bool presionada) {
    char etiqueta[LARGO_ETIQUETA + 1];
    leerEtiqueta(id, etiqueta);
    const uint8_t largo = strlen(etiqueta);

    rellenarCaja(presionada);
    oled_.setFont(FUENTE_GRANDE);
    oled_.setInverseFont(presionada ? 1 : 0);
    oled_.drawString(CAJA_COL + (CAJA_ANCHO - 2 * largo) / 2, CAJA_FILA, etiqueta);
    oled_.setInverseFont(0);
  }

  void borrarTecla() { rellenarCaja(false); }

  void mostrarContador(uint32_t pulsaciones) {
    char texto[7];
    snprintf(texto, sizeof(texto), "%-6lu", (unsigned long)(pulsaciones % 1000000UL));
    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(CONTADOR_COL + 2, CONTADOR_FILA, texto);
  }

  // El icono de enlace se invierte un instante cada vez que se transmite.
  void destellarEnlace(uint32_t ahora) {
    if (!destello_) dibujarIconoEnlace(true);
    destello_ = true;
    tDestello_ = ahora;
  }

  void actualizar(uint32_t ahora) {
    if (destello_ && (ahora - tDestello_) >= cfg::T_DESTELLO) {
      dibujarIconoEnlace(false);
      destello_ = false;
    }
  }

  void atenuar(bool atenuada) {
    oled_.setContrast(atenuada ? cfg::CONTRASTE_REPOSO : cfg::CONTRASTE_NORMAL);
  }

  // La memoria de video se conserva: al encender reaparece la misma imagen.
  void apagar(bool apagada) { oled_.setPowerSave(apagada ? 1 : 0); }

private:
  static const uint8_t CAJA_COL = 0, CAJA_FILA = 2, CAJA_ANCHO = 8, CAJA_ALTO = 3;
  static const uint8_t CONTADOR_COL = 0, CONTADOR_FILA = 6;
  static const uint8_t MASCOTA_COL = 10, MASCOTA_FILA = 2;
  static const uint8_t ENLACE_COL = 14;

  // Fuentes de U8x8: 8x8, 8x16 y 16x24 pixeles por caracter.
  const uint8_t *const FUENTE_CHICA   = u8x8_font_chroma48medium8_r;
  const uint8_t *const FUENTE_MEDIANA = u8x8_font_7x14B_1x2_r;
  const uint8_t *const FUENTE_GRANDE  = u8x8_font_courB18_2x3_r;

  U8X8_SSD1306_128X64_NONAME_HW_I2C oled_;
  bool     destello_;
  uint32_t tDestello_;

  void dibujarMascota(uint8_t cuadro, uint8_t col, uint8_t fila) {
    uint8_t tiles[MASCOTA_TILES_ANCHO * 8];
    for (uint8_t r = 0; r < MASCOTA_TILES_ALTO; r++) {
      memcpy_P(tiles, MASCOTA[cuadro][r], sizeof(tiles));
      oled_.drawTile(col, fila + r, MASCOTA_TILES_ANCHO, tiles);
    }
  }

  // La barra esta en video inverso, asi que el icono en reposo va invertido.
  void dibujarIconoEnlace(bool transmitiendo) {
    uint8_t tile[8];
    memcpy_P(tile, ICONO_ENLACE[0], sizeof(tile));
    if (!transmitiendo) {
      for (uint8_t i = 0; i < sizeof(tile); i++) tile[i] = ~tile[i];
    }
    oled_.drawTile(ENLACE_COL, 0, 1, tile);
  }

  // Llena o vacia la caja de la tecla. Llena, recorta 3 pixeles en cada
  // esquina para redondearla. Cada byte es una columna, bit 0 arriba.
  void rellenarCaja(bool llena) {
    uint8_t tiles[CAJA_ANCHO * 8];
    const uint8_t ultimo = sizeof(tiles) - 1;

    for (uint8_t r = 0; r < CAJA_ALTO; r++) {
      memset(tiles, llena ? 0xFF : 0x00, sizeof(tiles));
      if (llena && r == 0) {
        tiles[0] = tiles[ultimo] = 0xFC;
        tiles[1] = tiles[ultimo - 1] = 0xFE;
      }
      if (llena && r == CAJA_ALTO - 1) {
        tiles[0] = tiles[ultimo] = 0x3F;
        tiles[1] = tiles[ultimo - 1] = 0x7F;
      }
      oled_.drawTile(CAJA_COL, CAJA_FILA + r, CAJA_ANCHO, tiles);
    }
  }
};
