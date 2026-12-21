// Interfaz de la OLED SSD1306 de 128x64, vista como 16 x 8 tiles de 8x8.
#pragma once
#include <U8x8lib.h>
#include "config.h"
#include "graficos.h"
#include "mascota.h"
#include "teclas.h"

const uint8_t LARGO_TEXTO = 10;

class Pantalla {
public:
  Pantalla()
    : oled_(U8X8_PIN_NONE), contraste_(cfg::CONTRASTE_NORMAL), atenuada_(false),
      enlazado_(false), barraVisible_(false), destello_(false), tDestello_(0), barraPx_(0) {}

  void iniciar() {
    oled_.setI2CAddress(cfg::DIR_OLED << 1);
    oled_.begin();
    oled_.setContrast(contraste_);
  }

  void limpiar() {
    oled_.clearDisplay();
    barraVisible_ = false;
    barraPx_ = 0;
  }

  void mostrarPresentacion() {
    limpiar();
    uint8_t tile[8];
    for (uint8_t y = 0; y < MASCOTA_LADO; y++) {
      for (uint8_t x = 0; x < MASCOTA_LADO; x++) {
        Mascota::tilePresentacion(x, y, tile);
        oled_.drawTile(1 + x, 2 + y, 1, tile);
      }
    }

    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(8, 3, NOMBRE_DISPOSITIVO);
    oled_.setFont(FUENTE_CHICA);
    oled_.drawString(8, 6, "v" VERSION_FIRMWARE);
  }

  void mostrarBarra(const char *nombre) {
    char texto[17];
    rellenar(texto, nombre, 16, 1);
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(1);
    oled_.drawString(0, 0, texto);
    oled_.setInverseFont(0);
    barraVisible_ = true;
    destello_ = false;
    dibujarIconoEnlace(false);
  }

  void mostrarNombre(const char *nombre) {
    if (!barraVisible_) return;
    char texto[HORA_COL + 1];
    rellenar(texto, nombre, HORA_COL, 1);
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(1);
    oled_.drawString(0, 0, texto);
    oled_.setInverseFont(0);
  }

  void mostrarHora(const char *hhmm) {
    if (!barraVisible_) return;
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(1);
    oled_.drawString(HORA_COL, 0, hhmm);
    oled_.setInverseFont(0);
  }

  void mostrarEnlace(bool enlazado) {
    enlazado_ = enlazado;
    if (barraVisible_) dibujarIconoEnlace(destello_);
  }

  // Ventana de 6x6 en la interfaz principal
  void mostrarMascota(const Mascota &mascota) {
    uint8_t tile[8];
    for (uint8_t y = 0; y < MASCOTA_LADO; y++) {
      for (uint8_t x = 0; x < MASCOTA_LADO; x++) {
        mascota.tile(x, y, false, tile);
        oled_.drawTile(MASCOTA_COL + x, MASCOTA_FILA + y, 1, tile);
      }
    }
  }

  // Salvapantallas a pantalla completa 16x8
  void mostrarSalvapantallas(const Mascota &mascota) {
    uint8_t tile[8];
    for (uint8_t y = 0; y < 8; y++) {
      for (uint8_t x = 0; x < 16; x++) {
        mascota.tile(x, y, true, tile);
        oled_.drawTile(x, y, 1, tile);
      }
    }
  }

  void mostrarTecla(const char *etiqueta, bool llena) {
    const uint8_t largo = strlen(etiqueta);
    rellenarCaja(llena);
    oled_.setFont(FUENTE_CHICA);   // dibujada al doble: la courB18 costaba 4,5 KB
    oled_.setInverseFont(llena ? 1 : 0);
    oled_.draw2x2String(CAJA_COL + (CAJA_ANCHO - 2 * largo) / 2, CAJA_FILA, etiqueta);
    oled_.setInverseFont(0);
  }

  void borrarTecla() {
    rellenarCaja(false);
    mostrarProgreso(0);
  }

  void mostrarProgreso(uint8_t px) {
    if (px > PROGRESO_MAX) px = PROGRESO_MAX;
    if (px == barraPx_) return;

    uint8_t desde = 0, hasta = CAJA_ANCHO;
    if (px && barraPx_) {
      desde = min(px, barraPx_) / 8;
      hasta = min((uint8_t)((max(px, barraPx_) + 7) / 8), CAJA_ANCHO);
    }
    for (uint8_t t = desde; t < hasta; t++) {
      uint8_t tile[8];
      for (uint8_t i = 0; i < 8; i++) {
        const uint8_t x = t * 8 + i;
        if (!px)                                       tile[i] = 0x00;
        else if (x < px || x == 0 || x == PROGRESO_MAX - 1) tile[i] = 0x3C;
        else                                           tile[i] = 0x24;
      }
      oled_.drawTile(CAJA_COL + t, PROGRESO_FILA, 1, tile);
    }
    barraPx_ = px;
  }

  void mostrarContador(uint32_t pulsaciones) {
    uint8_t tile[8];
    for (uint8_t i = 0; i < 2; i++) {
      memcpy_P(tile, ICONO_TECLA[i], sizeof(tile));
      oled_.drawTile(LINEA_COL, LINEA_FILA + i, 1, tile);
    }
    char texto[LARGO_TEXTO];
    snprintf_P(texto, sizeof(texto), PSTR(" %-8lu"), (unsigned long)(pulsaciones % 1000000UL));
    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(LINEA_COL + 1, LINEA_FILA, texto);
  }

  void mostrarLinea(const char *texto, bool inversa) {
    char linea[LARGO_TEXTO + 1];
    rellenar(linea, texto, LARGO_TEXTO);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString(LINEA_COL, LINEA_FILA, linea);
    oled_.setInverseFont(0);
  }

  void mostrarCelda(uint8_t id, const char *etiqueta, bool inversa) {
    const uint8_t ancho = CELDA_ANCHO;
    char celda[ancho + 1];
    rellenar(celda, etiqueta, ancho, (ancho - min((uint8_t)strlen(etiqueta), ancho)) / 2);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString((id % cfg::N_COLS) * ancho, (id / cfg::N_COLS) * 2, celda);
    oled_.setInverseFont(0);
  }

  // La grilla de la vista principal: las 16 teclas en letra chica, debajo de
  // la barra. Las tres primeras filas de teclas van una por fila de tiles
  // (GRILLA_FILA.. +2); la ultima es una cruceta de flechas y se dibuja como
  // tal, en dos filas y a la derecha:
  //                [ ↑ ]
  //          [ ← ] [ ↓ ] [ → ]
  // Invertida: la tecla esta apretada o lo que maneja esta prendido.
  void mostrarCeldaChica(uint8_t id, const char *etiqueta, bool inversa) {
    const uint8_t ancho = CELDA_ANCHO;
    char celda[ancho + 1];
    rellenar(celda, etiqueta, ancho, (ancho - min((uint8_t)strlen(etiqueta), ancho)) / 2);
    uint8_t col = (id % cfg::N_COLS) * ancho, fila = GRILLA_FILA + id / cfg::N_COLS;
    if (id >= cfg::TECLA_ARRIBA) {
      fila = CRUCETA_FILA + (id == cfg::TECLA_ARRIBA ? 0 : 1);
      col = CRUCETA_COL;
      if (id == cfg::TECLA_ARRIBA || id == cfg::TECLA_ABAJO) col += ancho;
      else if (id == cfg::TECLA_DERECHA) col += 2 * ancho;
    }
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString(col, fila, celda);
    oled_.setInverseFont(0);
  }

  void mostrarRenglon(uint8_t fila, const char *texto, bool inversa) {
    char renglon[17];
    rellenar(renglon, texto, 16);
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString(0, fila, renglon);
    oled_.setInverseFont(0);
  }

  // Un tile suelto, armado por quien llama (el snake).
  void dibujarTile(uint8_t x, uint8_t y, uint8_t *tile) { oled_.drawTile(x, y, 1, tile); }

  void destellarEnlace(uint32_t ahora) {
    if (barraVisible_ && !destello_) dibujarIconoEnlace(true);
    destello_ = true;
    tDestello_ = ahora;
  }

  void actualizar(uint32_t ahora) {
    if (destello_ && (ahora - tDestello_) >= cfg::T_DESTELLO) {
      destello_ = false;
      if (barraVisible_) dibujarIconoEnlace(false);
    }
  }

  void fijarContraste(uint8_t contraste) {
    contraste_ = contraste;
    if (!atenuada_) oled_.setContrast(contraste_);
  }

  void atenuar(bool atenuada) {
    atenuada_ = atenuada;
    oled_.setContrast(atenuada ? cfg::CONTRASTE_REPOSO : contraste_);
  }

  void apagar(bool apagada) { oled_.setPowerSave(apagada ? 1 : 0); }

private:
  static const uint8_t CAJA_COL = 0, CAJA_FILA = 2, CAJA_ANCHO = 8, CAJA_ALTO = 2;
  // Filas de la vista principal: 1 a 3 la grilla; 4 y 5 la cruceta, con la
  // barra de mantener a la izquierda de la ↑; 6 y 7 la linea de avisos.
  static const uint8_t GRILLA_FILA = 1, CRUCETA_FILA = 4, CRUCETA_COL = 4;
  static const uint8_t PROGRESO_FILA = 4, PROGRESO_MAX = CAJA_ANCHO * 8;
  static const uint8_t LINEA_COL = 0, LINEA_FILA = 6;
  static const uint8_t MASCOTA_COL = 10, MASCOTA_FILA = 2, MASCOTA_LADO = 6;
  static const uint8_t HORA_COL = 9, ENLACE_COL = 15;
  static const uint8_t CELDA_ANCHO = 16 / cfg::N_COLS;

  const uint8_t *const FUENTE_CHICA   = u8x8_font_chroma48medium8_r;
  const uint8_t *const FUENTE_MEDIANA = u8x8_font_7x14B_1x2_r;

  U8X8_SSD1306_128X64_NONAME_HW_I2C oled_;
  uint8_t  contraste_;
  bool     atenuada_;
  bool     enlazado_;
  bool     barraVisible_;
  bool     destello_;
  uint32_t tDestello_;
  uint8_t  barraPx_;

  static void rellenar(char *destino, const char *texto, uint8_t ancho, uint8_t desde = 0) {
    memset(destino, ' ', ancho);
    destino[ancho] = '\0';
    for (uint8_t i = desde; i < ancho && *texto; i++) destino[i] = *texto++;
  }
  
  void dibujarIconoEnlace(bool transmitiendo) {
    uint8_t tile[8];
    memcpy_P(tile, enlazado_ ? ICONO_ENLACE[0] : ICONO_SIN_ENLACE[0], sizeof(tile));
    if (!transmitiendo) {
      for (uint8_t i = 0; i < sizeof(tile); i++) tile[i] = ~tile[i];
    }
    oled_.drawTile(ENLACE_COL, 0, 1, tile);
  }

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
