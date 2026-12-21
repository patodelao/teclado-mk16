// Interfaz de la OLED SSD1306 de 128x64, vista como 16 x 8 tiles de 8x8.
//
// La vista principal, siempre a la vista:
//   renglon 0       la barra: modo, hora y enlace
//   renglones 1-6   las 16 teclas, como estan en el teclado: 4 filas de 12 px
//   renglon 7       el resultado de la ultima accion, la cuenta regresiva o el
//                   contador; mientras se mantiene una tecla, su barra
#pragma once
#include <U8x8lib.h>
#include "config.h"
#include "graficos.h"
#include "teclas.h"

const uint8_t LARGO_TEXTO = 16;

class Pantalla {
public:
  Pantalla()
    : oled_(U8X8_PIN_NONE), enlazado_(false), barraVisible_(false), destello_(false), tDestello_(0), barraPx_(0) {}

  void iniciar() {
    oled_.setI2CAddress(cfg::DIR_OLED << 1);
    oled_.begin();
    oled_.setContrast(cfg::CONTRASTE_NORMAL);
  }

  void limpiar() {
    oled_.clearDisplay();
    barraVisible_ = false;
    barraPx_ = 0;
  }

  void mostrarPresentacion() {
    limpiar();
    oled_.setFont(FUENTE_CHICA);
    oled_.draw2x2String((16 - 2 * strlen(NOMBRE_DISPOSITIVO)) / 2, 2, NOMBRE_DISPOSITIVO);
    oled_.drawString(5, 5, "v" VERSION_FIRMWARE);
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

  // La barra de "mantener", en el renglon de avisos: px de 0 a PROGRESO_MAX.
  // Devuelve false si no habia nada que cambiar. Con 0 se borra, y quien
  // llama vuelve a escribir el renglon.
  bool mostrarProgreso(uint8_t px) {
    if (px > PROGRESO_MAX) px = PROGRESO_MAX;
    if (px == barraPx_) return false;

    uint8_t desde = 0, hasta = 16;
    if (px && barraPx_) {
      desde = min(px, barraPx_) / 8;
      hasta = min((uint8_t)((max(px, barraPx_) + 7) / 8), (uint8_t)16);
    }
    for (uint8_t t = desde; t < hasta; t++) {
      uint8_t tile[8];
      for (uint8_t i = 0; i < 8; i++) {
        const uint8_t x = t * 8 + i;
        if (!px)                                            tile[i] = 0x00;
        else if (x < px || x == 0 || x == PROGRESO_MAX - 1) tile[i] = 0x7E;
        else                                                tile[i] = 0x42;
      }
      oled_.drawTile(t, LINEA_FILA, 1, tile);
    }
    barraPx_ = px;
    return true;
  }

  void mostrarLinea(const char *texto, bool inversa) {
    if (!barraPx_) mostrarRenglon(LINEA_FILA, texto, inversa);
  }

  // Un boton por tecla, en su lugar: 32 x 12 px, con la etiqueta centrada y
  // lleno si esta encendido. Doce pixeles son tile y medio, asi que se dibuja
  // de a dos filas de teclas (24 px = 3 tiles): la que cambio y su vecina.
  void mostrarTecla(uint8_t id, const Mapa &mapa, uint16_t llenas) {
    const uint8_t col = id % cfg::N_COLS;
    const uint8_t par = id / (2 * cfg::N_COLS);
    const uint8_t arriba = par * 2 * cfg::N_COLS + col, abajo = arriba + cfg::N_COLS;

    oled_.setFont(FUENTE_CHICA);
    for (uint8_t t = 0; t < TECLA_ANCHO; t++) {
      uint8_t tiles[3][8];
      for (uint8_t x = 0; x < 8; x++) {
        const uint32_t bits = columnaTecla(mapa.etiqueta(arriba), (llenas >> arriba) & 1, t * 8 + x) |
            ((uint32_t)columnaTecla(mapa.etiqueta(abajo), (llenas >> abajo) & 1, t * 8 + x) << TECLA_ALTO);
        tiles[0][x] = bits;
        tiles[1][x] = bits >> 8;
        tiles[2][x] = bits >> 16;
      }
      for (uint8_t f = 0; f < 3; f++) {
        oled_.drawTile(col * TECLA_ANCHO + t, TECLAS_FILA + par * 3 + f, 1, tiles[f]);
      }
    }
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

  void fijarContraste(uint8_t contraste) { oled_.setContrast(contraste); }

private:
  static const uint8_t TECLAS_FILA = 1, TECLA_ANCHO = 16 / cfg::N_COLS, TECLA_ALTO = 12;
  static const uint8_t LINEA_FILA = 7, PROGRESO_MAX = 128;
  static const uint8_t HORA_COL = 9, ENLACE_COL = 15;

  const uint8_t *const FUENTE_CHICA = u8x8_font_chroma48medium8_r;

  U8X8_SSD1306_128X64_NONAME_HW_I2C oled_;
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

  // Los 12 px de la columna x (0 a 31) de una tecla, el bit 0 arriba. El
  // borde de arriba y los de la derecha y abajo quedan libres: separan una tecla
  // llena de sus vecinas y de la barra.
  uint16_t columnaTecla(const char *etiqueta, bool llena, uint8_t x) {
    const uint8_t desde = (TECLA_ANCHO * 8 - 8 * strlen(etiqueta)) / 2;
    uint16_t bits = 0;
    if (x >= desde && x < TECLA_ANCHO * 8 - desde) {
      uint8_t letra[8];
      u8x8_get_glyph_data(oled_.getU8x8(), etiqueta[(x - desde) / 8], letra, 0);
      bits = (uint16_t)letra[(x - desde) % 8] << 2;
    }
    if (!llena || x == TECLA_ANCHO * 8 - 1) return bits;
    return bits ^ ((x == 0 || x == TECLA_ANCHO * 8 - 2) ? 0x3FC : 0x7FE);
  }
};
