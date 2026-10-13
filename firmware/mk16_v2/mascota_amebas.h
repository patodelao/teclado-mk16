// mascota_amebas.h
// Simulación de población de amebas basada en el Juego de la Vida de Conway.
// Es la mascota con MASCOTA_AMEBAS en config.h (ver mascota.h).
//
// Reacciona a la casa, segun lo que cuenta el servidor:
//   agitar   se prendio una luz: nace un planeador y un punado de jovenes, y
//            por unos segundos las generaciones se aceleran
//   asustar  llego una alerta: todas se encogen y vuelven a ser jovenes
//   dormir   la tele esta apagada o es de noche: generaciones lentas, casi no
//            nacen nuevas y las maduras dejan de palpitar
//
// Lo que cualquier mascota le ofrece a mk16_v2.ino y a pantalla.h:
//   iniciar(ahora), alPresionarTecla(ahora), actualizar(ahora)
//   agitar(ahora), asustar(ahora), dormir(si)    las reacciones a la casa
//   huboCambio()          hay que volver a dibujarla
//   tile(x, y, completa, destino)
//                         los 8 bytes del tile (x, y): en la ventana de 6x6 de
//                         la vista principal, o en la pantalla entera (16x8)
//                         del salvapantallas si completa es true
//   tilePresentacion(x, y, destino)   la pose de 6x6 de la pantalla de arranque
//
// Cada celda ocupa 2 bits, cuatro por byte: la grilla son 32 bytes y no 128,
// y la de la generacion siguiente vive en la pila solo mientras se calcula.
// Esa RAM es la que usa el snake.
#pragma once
#include <avr/pgmspace.h>
#include "config.h"

enum {
  AMEBA_VACIA = 0,
  AMEBA_JOVEN = 1,
  AMEBA_ADULTA = 2,
  AMEBA_MADURA = 3
};

// Sprites de 8x8 píxeles: [etapa][columna de píxeles]
const uint8_t GRAFICO_AMEBA[4][8] PROGMEM = {
  {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, // Vacía
  {0x00, 0x00, 0x00, 0x18, 0x18, 0x00, 0x00, 0x00}, // Joven (Punto)
  {0x00, 0x18, 0x3C, 0x7E, 0x7E, 0x3C, 0x18, 0x00}, // Adulta (Rombo)
  {0x3C, 0x7E, 0xFF, 0xDB, 0xDB, 0xFF, 0x7E, 0x3C}  // Madura (Ameba con núcleo)
};

class Mascota {
public:
  // --- MUNDO A PANTALLA COMPLETA ---
  static const uint8_t ANCHO = 16;
  static const uint8_t ALTO = 8;

  void iniciar(uint32_t ahora) {
    tUltimaTecla_ = ahora;
    tGeneracion_ = ahora;
    tUltimoSpawnAut_ = ahora;
    tPulso_ = ahora;
    tAgitada_ = ahora - T_AGITADA;
    semillaLista_ = false;
    estancada_ = false;
    dormida_ = false;
    pendiente_ = true;
    memset(grilla_, 0, sizeof(grilla_));
  }

  void alPresionarTecla(uint32_t ahora) {
    sembrar();
    tUltimaTecla_ = ahora;

    if (poblacion() == 0 || estancada_) {
      inyectarGlider();
      estancada_ = false;
    } else {
      nacerAlAzar(AMEBA_JOVEN);
    }
    pendiente_ = true;
  }

  void agitar(uint32_t ahora) {
    sembrar();
    tAgitada_ = ahora;
    inyectarGlider();
    for (uint8_t i = 0; i < 6; i++) nacerAlAzar(AMEBA_JOVEN);
    estancada_ = false;
    pendiente_ = true;
  }

  void asustar(uint32_t ahora) {
    (void)ahora;
    for (uint8_t y = 0; y < ALTO; y++) {
      for (uint8_t x = 0; x < ANCHO; x++) {
        if (celda(grilla_, x, y) != AMEBA_VACIA) poner(grilla_, x, y, AMEBA_JOVEN);
      }
    }
    estancada_ = false;
    pendiente_ = true;
  }

  void dormir(bool si) {
    if (si != dormida_) pendiente_ = true;   // las maduras dejan de palpitar
    dormida_ = si;
  }

  void actualizar(uint32_t ahora) {
    // Lo que cambio fuera de aqui (una tecla, la casa) tambien se dibuja.
    cambioGeneracional_ = pendiente_;
    pendiente_ = false;

    uint16_t intervalo;
    if (ahora - tAgitada_ < T_AGITADA)       intervalo = 100;
    else if (ahora - tUltimaTecla_ < 2000)   intervalo = 150;
    else if (dormida_)                       intervalo = 2500;
    else                                     intervalo = 500;

    if (ahora - tGeneracion_ >= intervalo) {
      siguienteGeneracion();
      tGeneracion_ = ahora;
      cambioGeneracional_ = true;

      if (poblacion() == 0) {
        inyectarGlider();
      }
    }

    // Dormidas, nace una sola cada tanto: la colonia no se apaga del todo.
    if (ahora - tUltimoSpawnAut_ >= (dormida_ ? 10000U : 1200U)) {
      sembrar();
      nacerAlAzar(AMEBA_JOVEN);
      if (!dormida_) nacerAlAzar(AMEBA_ADULTA);

      tUltimoSpawnAut_ = ahora;
      cambioGeneracional_ = true;
      estancada_ = false;
    }

    if (!dormida_ && ahora - tPulso_ >= 250) {
      tPulso_ = ahora;
      cambioGeneracional_ = true;
    }
  }

  bool huboCambio() const { return cambioGeneracional_; }

  uint8_t estadoCelda(uint8_t x, uint8_t y) const {
    if (x >= ANCHO || y >= ALTO) return 0;
    return celda(grilla_, x, y);
  }

  // La ventana de 6x6 muestra el rincon (0,0) del mundo; el salvapantallas,
  // el mundo entero. Las maduras palpitan, salvo dormidas.
  void tile(uint8_t x, uint8_t y, bool completa, uint8_t *destino) const {
    (void)completa;
    const uint8_t estado = estadoCelda(x, y);
    memcpy_P(destino, GRAFICO_AMEBA[estado], 8);
    if (estado == AMEBA_MADURA && !dormida_ && ((millis() / 250) % 2 == 0)) {
      for (uint8_t i = 0; i < 8; i++) destino[i] = ~destino[i];
    }
  }

  // En el arranque, una sola ameba madura en la esquina.
  static void tilePresentacion(uint8_t x, uint8_t y, uint8_t *destino) {
    memcpy_P(destino, GRAFICO_AMEBA[(x == 0 && y == 0) ? AMEBA_MADURA : AMEBA_VACIA], 8);
  }

private:
  static const uint8_t  BYTES_FILA = ANCHO / 4;
  static const uint16_t T_AGITADA  = 4000;   // generaciones rapidas tras una luz

  uint8_t grilla_[ALTO][BYTES_FILA];
  uint32_t tUltimaTecla_;
  uint32_t tGeneracion_;
  uint32_t tUltimoSpawnAut_;
  uint32_t tPulso_;
  uint32_t tAgitada_;
  bool semillaLista_;
  bool cambioGeneracional_;
  bool estancada_;
  bool dormida_;
  bool pendiente_;

  static uint8_t celda(const uint8_t g[][BYTES_FILA], uint8_t x, uint8_t y) {
    return (g[y][x >> 2] >> ((x & 3) * 2)) & 3;
  }

  static void poner(uint8_t g[][BYTES_FILA], uint8_t x, uint8_t y, uint8_t estado) {
    const uint8_t s = (x & 3) * 2;
    g[y][x >> 2] = (g[y][x >> 2] & (uint8_t)~(3 << s)) | (uint8_t)(estado << s);
  }

  void sembrar() {
    if (!semillaLista_) {
      randomSeed(micros());
      semillaLista_ = true;
    }
  }

  void nacerAlAzar(uint8_t estado) {
    const uint8_t y = random(0, ALTO);
    poner(grilla_, random(0, ANCHO), y, estado);
  }

  void inyectarGlider() {
    uint8_t ox = random(0, ANCHO - 2);
    uint8_t oy = random(0, ALTO - 2);

    poner(grilla_, ox + 1, oy,     AMEBA_MADURA);
    poner(grilla_, ox + 2, oy + 1, AMEBA_ADULTA);
    poner(grilla_, ox,     oy + 2, AMEBA_JOVEN);
    poner(grilla_, ox + 1, oy + 2, AMEBA_MADURA);
    poner(grilla_, ox + 2, oy + 2, AMEBA_ADULTA);
  }

  uint8_t contarVecinosVivos(uint8_t x, uint8_t y) const {
    uint8_t vivos = 0;
    for (int8_t dy = -1; dy <= 1; dy++) {
      for (int8_t dx = -1; dx <= 1; dx++) {
        if (dx == 0 && dy == 0) continue;
        uint8_t nx = (x + dx + ANCHO) % ANCHO;
        uint8_t ny = (y + dy + ALTO) % ALTO;
        if (celda(grilla_, nx, ny) != AMEBA_VACIA) vivos++;
      }
    }
    return vivos;
  }

  void siguienteGeneracion() {
    uint8_t siguiente[ALTO][BYTES_FILA];
    for (uint8_t y = 0; y < ALTO; y++) {
      for (uint8_t x = 0; x < ANCHO; x++) {
        const uint8_t vecinos = contarVecinosVivos(x, y);
        const uint8_t estado = celda(grilla_, x, y);
        uint8_t nuevo = AMEBA_VACIA;

        if (estado == AMEBA_VACIA) {
          if (vecinos == 3) nuevo = AMEBA_JOVEN;
        } else if (vecinos == 2 || vecinos == 3) {
          nuevo = (estado < AMEBA_MADURA) ? estado + 1 : AMEBA_MADURA;
        }
        poner(siguiente, x, y, nuevo);
      }
    }

    estancada_ = memcmp(grilla_, siguiente, sizeof(grilla_)) == 0;
    memcpy(grilla_, siguiente, sizeof(grilla_));
  }

  uint8_t poblacion() const {
    uint8_t pop = 0;
    for (uint8_t y = 0; y < ALTO; y++) {
      for (uint8_t x = 0; x < ANCHO; x++) {
        if (celda(grilla_, x, y) != AMEBA_VACIA) pop++;
      }
    }
    return pop;
  }
};
