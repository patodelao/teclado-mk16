// Comportamiento de la mascota: decide que cuadro mostrar segun la actividad.
// No dibuja nada; la pantalla consulta cuadro() y lo pinta si cambio.
#pragma once
#include "config.h"
#include "graficos.h"

class Mascota {
public:
  enum Animo : uint8_t { DESPIERTA, CONTENTA, DORMIDA };

  void iniciar(uint32_t ahora) {
    animo_ = DESPIERTA;
    ojosCerrados_ = false;
    ronquidoAlto_ = false;
    respiroBajo_ = false;
    semillaLista_ = false;
    esperaParpadeo_ = cfg::T_PARPADEO_MIN;
    tUltimaTecla_ = tParpadeo_ = tAnimo_ = tRonquido_ = tRespiro_ = ahora;
  }

  void alPresionarTecla(uint32_t ahora) {
    if (!semillaLista_) {
      randomSeed(micros());   // el instante de la primera tecla es impredecible
      semillaLista_ = true;
    }
    animo_ = CONTENTA;
    tAnimo_ = ahora;
    tUltimaTecla_ = ahora;
  }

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
        if (ahora - tUltimaTecla_ >= cfg::T_DORMIR) {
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
  }

  uint8_t cuadro() const {
    if (animo_ == CONTENTA) return MASCOTA_CONTENTA;
    if (animo_ == DORMIDA)  return ronquidoAlto_ ? MASCOTA_DORMIDA_2 : MASCOTA_DORMIDA_1;
    if (ojosCerrados_)      return MASCOTA_PARPADEO;
    return respiroBajo_ ? MASCOTA_RESPIRA : MASCOTA_NORMAL;
  }

  bool dormida() const { return animo_ == DORMIDA; }
  uint32_t msSinTeclas(uint32_t ahora) const { return ahora - tUltimaTecla_; }

private:
  Animo    animo_;
  bool     ojosCerrados_;
  bool     ronquidoAlto_;
  bool     respiroBajo_;
  bool     semillaLista_;
  uint16_t esperaParpadeo_;   // tiempo hasta el proximo parpadeo
  uint32_t tUltimaTecla_;
  uint32_t tAnimo_;
  uint32_t tParpadeo_;
  uint32_t tRonquido_;
  uint32_t tRespiro_;
};
