// Interfaz de la OLED SSD1306 de 128x64, vista como 16 x 8 tiles de 8x8.
//
// Se usa U8x8 (sin framebuffer) porque el ATmega328P tiene 2 KB de RAM y un
// framebuffer de 128x64 ocuparia 1 KB. Cada elemento se redibuja solo cuando
// cambia. Esta clase solo pinta: que vista esta a la vista lo decide mk16.ino.
//
// Vista principal:
//   fila 0      barra en video inverso: nombre, hora del servidor y enlace
//   filas 2-3   caja de la ultima tecla (columnas 0-7), llena mientras se pulsa
//   fila 5      barra de progreso al mantener una tecla (columnas 0-7)
//   filas 6-7   linea inferior (columnas 0-9): contador, aviso o alerta
//   filas 2-7   mascota (columnas 10-15)
//
// Vista mapa: la pantalla entera es una grilla de 4 x 4 con la etiqueta de
// cada tecla en su lugar fisico; las que estan activas van en video inverso.
//
// Vista info: 8 lineas de texto chico con los datos del equipo.
#pragma once
#include <U8x8lib.h>
#include "config.h"
#include "graficos.h"
#include "teclas.h"

const uint8_t LARGO_TEXTO = 10;   // caracteres de la linea inferior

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
    dibujarMascota(MASCOTA_NORMAL, 1, 2);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(8, 3, NOMBRE_DISPOSITIVO);
    oled_.setFont(FUENTE_CHICA);
    oled_.drawString(8, 6, "v" VERSION_FIRMWARE);
  }

  // ---------- Vista principal ----------

  // Fondo de la barra con el nombre. La hora y el enlace van encima.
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

  // Solo el nombre (columnas 0-8), sin tocar la hora ni el enlace. Es el
  // modo de teclas que manda el servidor, o el nombre del equipo sin enlace.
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

  void mostrarMascota(uint8_t cuadro) {
    dibujarMascota(cuadro, MASCOTA_COL, MASCOTA_FILA);
  }

  // Ultima tecla: caja llena con esquinas redondeadas mientras esta
  // presionada, solo el texto cuando se suelta.
  // La etiqueta es la fuente chica dibujada al doble: una fuente grande propia
  // costaba 4,5 KB de flash, y esa flash se fue al infrarrojo.
  void mostrarTecla(const char *etiqueta, bool llena) {
    const uint8_t largo = strlen(etiqueta);
    rellenarCaja(llena);
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(llena ? 1 : 0);
    oled_.draw2x2String(CAJA_COL + (CAJA_ANCHO - 2 * largo) / 2, CAJA_FILA, etiqueta);
    oled_.setInverseFont(0);
  }

  void borrarTecla() {
    rellenarCaja(false);
    mostrarProgreso(0);
  }

  // Barra de progreso bajo la caja, de 0 a 64 pixeles. 0 la borra; mientras
  // corre es un contorno que se va llenando. Solo redibuja los tiles que
  // cambian: se llama en cada vuelta del loop.
  void mostrarProgreso(uint8_t px) {
    if (px > PROGRESO_MAX) px = PROGRESO_MAX;
    if (px == barraPx_) return;

    uint8_t desde = 0, hasta = CAJA_ANCHO;
    if (px && barraPx_) {   // ya hay contorno: basta con el tramo que cambio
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
    char texto[LARGO_TEXTO];   // un espacio, el numero y relleno: columnas 1-9
    snprintf_P(texto, sizeof(texto), PSTR(" %-8lu"), (unsigned long)(pulsaciones % 1000000UL));
    oled_.setFont(FUENTE_MEDIANA);
    oled_.drawString(LINEA_COL + 1, LINEA_FILA, texto);
  }

  // Aviso o alerta en la linea inferior, en lugar del contador.
  void mostrarLinea(const char *texto, bool inversa) {
    char linea[LARGO_TEXTO + 1];
    rellenar(linea, texto, LARGO_TEXTO);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString(LINEA_COL, LINEA_FILA, linea);
    oled_.setInverseFont(0);
  }

  // ---------- Vista mapa ----------

  void mostrarCelda(uint8_t id, const char *etiqueta, bool inversa) {
    const uint8_t ancho = CELDA_ANCHO;
    char celda[ancho + 1];
    rellenar(celda, etiqueta, ancho, (ancho - min((uint8_t)strlen(etiqueta), ancho)) / 2);
    oled_.setFont(FUENTE_MEDIANA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString((id % cfg::N_COLS) * ancho, (id / cfg::N_COLS) * 2, celda);
    oled_.setInverseFont(0);
  }

  // ---------- Vista info ----------

  void mostrarRenglon(uint8_t fila, const char *texto, bool inversa) {
    char renglon[17];
    rellenar(renglon, texto, 16);
    oled_.setFont(FUENTE_CHICA);
    oled_.setInverseFont(inversa ? 1 : 0);
    oled_.drawString(0, fila, renglon);
    oled_.setInverseFont(0);
  }

  // ---------- Enlace y energia ----------

  // El icono de enlace se invierte un instante cada vez que se transmite.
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

  // El contraste de la pantalla activa lo puede cambiar el servidor (de noche
  // lo baja); el de reposo es fijo.
  void fijarContraste(uint8_t contraste) {
    contraste_ = contraste;
    if (!atenuada_) oled_.setContrast(contraste_);
  }

  void atenuar(bool atenuada) {
    atenuada_ = atenuada;
    oled_.setContrast(atenuada ? cfg::CONTRASTE_REPOSO : contraste_);
  }

  // La memoria de video se conserva: al encender reaparece la misma imagen.
  void apagar(bool apagada) { oled_.setPowerSave(apagada ? 1 : 0); }

private:
  static const uint8_t CAJA_COL = 0, CAJA_FILA = 2, CAJA_ANCHO = 8, CAJA_ALTO = 2;
  static const uint8_t PROGRESO_FILA = 5, PROGRESO_MAX = CAJA_ANCHO * 8;
  static const uint8_t LINEA_COL = 0, LINEA_FILA = 6;
  static const uint8_t MASCOTA_COL = 10, MASCOTA_FILA = 2;
  static const uint8_t HORA_COL = 9, ENLACE_COL = 15;
  static const uint8_t CELDA_ANCHO = 16 / cfg::N_COLS;

  // Fuentes de U8x8: 8x8 y 8x16 pixeles por caracter. La grande es la chica
  // dibujada al doble (draw2x2String).
  const uint8_t *const FUENTE_CHICA   = u8x8_font_chroma48medium8_r;
  const uint8_t *const FUENTE_MEDIANA = u8x8_font_7x14B_1x2_r;

  U8X8_SSD1306_128X64_NONAME_HW_I2C oled_;
  uint8_t  contraste_;
  bool     atenuada_;
  bool     enlazado_;
  bool     barraVisible_;   // la vista principal esta en pantalla
  bool     destello_;
  uint32_t tDestello_;
  uint8_t  barraPx_;        // progreso dibujado, en pixeles

  // Copia texto a destino desde la columna desde y rellena con espacios
  // hasta ancho. destino debe tener ancho + 1.
  static void rellenar(char *destino, const char *texto, uint8_t ancho, uint8_t desde = 0) {
    memset(destino, ' ', ancho);
    destino[ancho] = '\0';
    for (uint8_t i = desde; i < ancho && *texto; i++) destino[i] = *texto++;
  }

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
    memcpy_P(tile, enlazado_ ? ICONO_ENLACE[0] : ICONO_SIN_ENLACE[0], sizeof(tile));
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
