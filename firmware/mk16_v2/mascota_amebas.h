// mascota_amebas.h
// Simulación de población de amebas basada en el Juego de la Vida de Conway.
// Es la mascota con MASCOTA_AMEBAS en config.h (ver mascota.h).
// Lo que cualquier mascota le ofrece a mk16_v2.ino y a pantalla.h:
//   iniciar(ahora), alPresionarTecla(ahora), actualizar(ahora)
//   huboCambio()          hay que volver a dibujarla
//   tile(x, y, completa, destino)
//                         los 8 bytes del tile (x, y): en la ventana de 6x6 de
//                         la vista principal, o en la pantalla entera (16x8)
//                         del salvapantallas si completa es true
//   tilePresentacion(x, y, destino)   la pose de 6x6 de la pantalla de arranque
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
    semillaLista_ = false;
    estancada_ = false;
    memset(grilla_, 0, sizeof(grilla_));
    memset(grillaSig_, 0, sizeof(grillaSig_));
  }

  void alPresionarTecla(uint32_t ahora) {
    if (!semillaLista_) {
      randomSeed(micros());
      semillaLista_ = true;
    }
    tUltimaTecla_ = ahora;
    
    if (poblacion() == 0 || estancada_) {
      inyectarGlider();
      estancada_ = false;
    } else {
      grilla_[random(0, ALTO)][random(0, ANCHO)] = AMEBA_JOVEN;
    }
  }

  void actualizar(uint32_t ahora) {
    cambioGeneracional_ = false; 

    uint16_t intervalo = (ahora - tUltimaTecla_ < 2000) ? 150 : 500;

    if (ahora - tGeneracion_ >= intervalo) {
      siguienteGeneracion();
      tGeneracion_ = ahora;
      cambioGeneracional_ = true; 

      if (poblacion() == 0) {
        inyectarGlider();
      }
    }

    if (ahora - tUltimoSpawnAut_ >= 1200) {
      if (!semillaLista_) {
        randomSeed(micros());
        semillaLista_ = true;
      }
      
      grilla_[random(0, ALTO)][random(0, ANCHO)] = AMEBA_JOVEN;
      grilla_[random(0, ALTO)][random(0, ANCHO)] = AMEBA_ADULTA;
      
      tUltimoSpawnAut_ = ahora;
      cambioGeneracional_ = true;
      estancada_ = false;
    }

    if (ahora - tPulso_ >= 250) {
      tPulso_ = ahora;
      cambioGeneracional_ = true;
    }
  }

  bool huboCambio() const { return cambioGeneracional_; }
  
  uint8_t estadoCelda(uint8_t x, uint8_t y) const {
    if (x >= ANCHO || y >= ALTO) return 0;
    return grilla_[y][x];
  }

  // La ventana de 6x6 muestra el rincon (0,0) del mundo; el salvapantallas,
  // el mundo entero. Las maduras palpitan.
  void tile(uint8_t x, uint8_t y, bool completa, uint8_t *destino) const {
    (void)completa;
    const uint8_t estado = estadoCelda(x, y);
    memcpy_P(destino, GRAFICO_AMEBA[estado], 8);
    if (estado == AMEBA_MADURA && ((millis() / 250) % 2 == 0)) {
      for (uint8_t i = 0; i < 8; i++) destino[i] = ~destino[i];
    }
  }

  // En el arranque, una sola ameba madura en la esquina.
  static void tilePresentacion(uint8_t x, uint8_t y, uint8_t *destino) {
    memcpy_P(destino, GRAFICO_AMEBA[(x == 0 && y == 0) ? AMEBA_MADURA : AMEBA_VACIA], 8);
  }

private:
  uint8_t grilla_[ALTO][ANCHO];
  uint8_t grillaSig_[ALTO][ANCHO];
  uint32_t tUltimaTecla_;
  uint32_t tGeneracion_;
  uint32_t tUltimoSpawnAut_;
  uint32_t tPulso_;
  bool semillaLista_;
  bool cambioGeneracional_;
  bool estancada_;

  void inyectarGlider() {
    uint8_t ox = random(0, ANCHO - 2); 
    uint8_t oy = random(0, ALTO - 2);

    grilla_[oy][ox + 1] = AMEBA_MADURA;
    grilla_[oy + 1][ox + 2] = AMEBA_ADULTA;
    grilla_[oy + 2][ox] = AMEBA_JOVEN;
    grilla_[oy + 2][ox + 1] = AMEBA_MADURA;
    grilla_[oy + 2][ox + 2] = AMEBA_ADULTA;
  }

  uint8_t contarVecinosVivos(uint8_t x, uint8_t y) {
    uint8_t vivos = 0;
    for (int8_t dy = -1; dy <= 1; dy++) {
      for (int8_t dx = -1; dx <= 1; dx++) {
        if (dx == 0 && dy == 0) continue;
        uint8_t nx = (x + dx + ANCHO) % ANCHO;
        uint8_t ny = (y + dy + ALTO) % ALTO;
        if (grilla_[ny][nx] > 0) vivos++;
      }
    }
    return vivos;
  }

  void siguienteGeneracion() {
    for (uint8_t y = 0; y < ALTO; y++) {
      for (uint8_t x = 0; x < ANCHO; x++) {
        uint8_t vecinos = contarVecinosVivos(x, y);
        uint8_t estado = grilla_[y][x];

        if (estado == AMEBA_VACIA) {
          if (vecinos == 3) grillaSig_[y][x] = AMEBA_JOVEN;
          else grillaSig_[y][x] = AMEBA_VACIA;
        } else {
          if (vecinos == 2 || vecinos == 3) {
             grillaSig_[y][x] = min(estado + 1, (int)AMEBA_MADURA);
          } else {
             grillaSig_[y][x] = AMEBA_VACIA;
          }
        }
      }
    }
    
    if (memcmp(grilla_, grillaSig_, sizeof(grilla_)) == 0) {
      estancada_ = true;
    } else {
      estancada_ = false;
    }

    memcpy(grilla_, grillaSig_, sizeof(grilla_));
  }

  uint8_t poblacion() const {
    uint8_t pop = 0;
    for(uint8_t y = 0; y < ALTO; y++) {
      for(uint8_t x = 0; x < ANCHO; x++) {
         if(grilla_[y][x] > 0) pop++;
      }
    }
    return pop;
  }
};
