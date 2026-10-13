// mascota_capibara.h
// El capibara: respira, parpadea, salta al presionar una tecla y se duerme
// tras T_DORMIR sin teclas. Es la mascota con MASCOTA_CAPIBARA en config.h
// (ver mascota.h). Sus cuadros se generan desde graficos/mascota_cuadros.txt.
// De la casa: una luz que se prende o una alerta lo hacen saltar, y si la casa
// duerme (tele apagada o de noche) se duerme a los pocos segundos.
// Lo que cualquier mascota le ofrece a mk16_v2.ino y a pantalla.h:
//   iniciar(ahora), alPresionarTecla(ahora), actualizar(ahora)
//   agitar(ahora), asustar(ahora), dormir(si)    las reacciones a la casa
//   huboCambio()          hay que volver a dibujarla
//   tile(x, y, completa, destino)
//                         los 8 bytes del tile (x, y): en la ventana de 6x6 de
//                         la vista principal, o en la pantalla entera (16x8)
//                         del salvapantallas si completa es true
//   tilePresentacion(x, y, destino)   la pose de 6x6 de la pantalla de arranque
#pragma once
#include "config.h"
#include "graficos_capibara.h"

class Mascota {
public:
  enum Animo : uint8_t { DESPIERTA, CONTENTA, DORMIDA };

  void iniciar(uint32_t ahora) {
    animo_ = DESPIERTA;
    ojosCerrados_ = false;
    ronquidoAlto_ = false;
    respiroBajo_ = false;
    semillaLista_ = false;
    casaDuerme_ = false;
    esperaParpadeo_ = cfg::T_PARPADEO_MIN;
    tUltimaTecla_ = tParpadeo_ = tAnimo_ = tRonquido_ = tRespiro_ = ahora;
    cuadroAnterior_ = 255;
    cambio_ = true;
  }

  void alPresionarTecla(uint32_t ahora) {
    if (!semillaLista_) {
      randomSeed(micros());   // el instante de la primera tecla es impredecible
      semillaLista_ = true;
    }
    saltar(ahora);
    tUltimaTecla_ = ahora;
  }

  // No cuentan como tecla: si estaba dormido, salta y se vuelve a dormir.
  void agitar(uint32_t ahora) { saltar(ahora); }
  void asustar(uint32_t ahora) { saltar(ahora); }
  void dormir(bool si) { casaDuerme_ = si; }

  void actualizar(uint32_t ahora) {
    switch (animo_) {
      case CONTENTA:
        if (ahora - tAnimo_ >= cfg::T_CONTENTA) {
          animo_ = DESPIERTA;
          ojosCerrados_ = false;
          tParpadeo_ = ahora;
        }
        break;

      case DESPIERTA:
        if (ahora - tRespiro_ >= cfg::T_RESPIRO) {   // sube y baja al respirar
          respiroBajo_ = !respiroBajo_;
          tRespiro_ = ahora;
        }
        if (ahora - tUltimaTecla_ >= (casaDuerme_ ? T_DORMIR_CASA : cfg::T_DORMIR)) {
          animo_ = DORMIDA;
          ronquidoAlto_ = false;
          tRonquido_ = ahora;
        } else if (ojosCerrados_) {
          if (ahora - tParpadeo_ >= cfg::T_PARPADEO) {
            ojosCerrados_ = false;
            tParpadeo_ = ahora;
            esperaParpadeo_ = random(cfg::T_PARPADEO_MIN, cfg::T_PARPADEO_MAX);
          }
        } else if (ahora - tParpadeo_ >= esperaParpadeo_) {
          ojosCerrados_ = true;
          tParpadeo_ = ahora;
        }
        break;

      case DORMIDA:
        if (ahora - tRonquido_ >= cfg::T_RONQUIDO) {
          ronquidoAlto_ = !ronquidoAlto_;
          tRonquido_ = ahora;
        }
        break;
    }
    cambio_ = cuadro() != cuadroAnterior_;
    cuadroAnterior_ = cuadro();
  }

  bool huboCambio() const { return cambio_; }

  // En la ventana, el cuadro entero; en el salvapantallas, centrado.
  void tile(uint8_t x, uint8_t y, bool completa, uint8_t *destino) const {
    if (completa) {
      const uint8_t col = (16 - MASCOTA_TILES_ANCHO) / 2, fila = (8 - MASCOTA_TILES_ALTO) / 2;
      if (x < col || y < fila || x >= col + MASCOTA_TILES_ANCHO || y >= fila + MASCOTA_TILES_ALTO) {
        memset(destino, 0, 8);
        return;
      }
      x -= col;
      y -= fila;
    }
    memcpy_P(destino, &MASCOTA[cuadro()][y][x * 8], 8);
  }

  static void tilePresentacion(uint8_t x, uint8_t y, uint8_t *destino) {
    memcpy_P(destino, &MASCOTA[MASCOTA_NORMAL][y][x * 8], 8);
  }

  uint8_t cuadro() const {
    if (animo_ == CONTENTA) return MASCOTA_CONTENTA;
    if (animo_ == DORMIDA)  return ronquidoAlto_ ? MASCOTA_DORMIDA_2 : MASCOTA_DORMIDA_1;
    if (ojosCerrados_)      return MASCOTA_PARPADEO;
    return respiroBajo_ ? MASCOTA_RESPIRA : MASCOTA_NORMAL;
  }

private:
  static const uint16_t T_DORMIR_CASA = 3000;   // sin teclas, con la casa dormida

  Animo    animo_;
  bool     ojosCerrados_;
  bool     ronquidoAlto_;
  bool     respiroBajo_;
  bool     semillaLista_;
  bool     casaDuerme_;
  uint16_t esperaParpadeo_;   // tiempo hasta el proximo parpadeo
  uint32_t tUltimaTecla_;
  uint32_t tAnimo_;
  uint32_t tParpadeo_;
  uint32_t tRonquido_;
  uint32_t tRespiro_;
  uint8_t  cuadroAnterior_;   // para saber si hay que redibujar
  bool     cambio_;

  void saltar(uint32_t ahora) {
    animo_ = CONTENTA;
    tAnimo_ = ahora;
  }
};
