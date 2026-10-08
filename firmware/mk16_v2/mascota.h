// mascota.h
// La mascota se elige al compilar, con una linea de config.h:
//   MASCOTA_AMEBAS    la colonia del Juego de la Vida (mascota_amebas.h)
//   MASCOTA_CAPIBARA  el capibara (mascota_capibara.h)
// Las dos ofrecen lo mismo (ver el comienzo de cada archivo), asi que todo lo
// demas -pantalla, vistas, salvapantallas- no cambia al cambiar de mascota.
#pragma once
#include "config.h"

#if defined(MASCOTA_AMEBAS)
#include "mascota_amebas.h"
#elif defined(MASCOTA_CAPIBARA)
#include "mascota_capibara.h"
#else
#error "Elegir la mascota en config.h: MASCOTA_AMEBAS o MASCOTA_CAPIBARA"
#endif
