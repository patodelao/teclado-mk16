// Configuracion del teclado: identidad, pines y tiempos.
// Todo lo que se ajusta sin tocar la logica esta en este archivo.
#pragma once
#include <Arduino.h>

#define NOMBRE_DISPOSITIVO "MK-16"   // maximo 8 caracteres
#define VERSION_FIRMWARE   "1.0.0"

namespace cfg {

// ---- Matriz de teclas ----
const uint8_t N_FILAS  = 4;
const uint8_t N_COLS   = 4;
const uint8_t N_TECLAS = N_FILAS * N_COLS;

// En la placa, la tercera fila fisica quedo cableada a A3 y la cuarta a A2.
const uint8_t PIN_FILA[N_FILAS] = {A0, A1, A3, A2};
const uint8_t PIN_COL[N_COLS]   = {2, 3, 4, 5};

const uint8_t  REBOTE_MS       = 10;   // ventana antirrebote
const uint16_t ASENTAMIENTO_US = 50;   // espera tras conmutar una columna

// ---- Enlaces serie ----
const uint8_t PIN_BT_RX   = 6;         // <- TXD del HC-06
const uint8_t PIN_BT_TX   = 7;         // -> divisor -> RXD del HC-06
const long    BAUDIOS_BT  = 9600;
const long    BAUDIOS_USB = 115200;

// ---- Pantalla ----
const uint8_t DIR_OLED         = 0x3C;
const uint8_t CONTRASTE_NORMAL = 0xCF;
const uint8_t CONTRASTE_REPOSO = 0x01;

// ---- Tiempos (ms) ----
const uint16_t T_PRESENTACION  = 1500;     // pantalla de arranque
const uint16_t T_CONTENTA      = 700;      // salto de la mascota
const uint16_t T_PARPADEO      = 150;      // ojos cerrados
const uint16_t T_PARPADEO_MIN  = 2000;     // espera minima entre parpadeos
const uint16_t T_PARPADEO_MAX  = 5000;     // espera maxima entre parpadeos
const uint16_t T_RESPIRO       = 650;      // sube y baja al respirar, despierta
const uint16_t T_RONQUIDO      = 900;      // respiracion y "z" al dormir
const uint16_t T_DESTELLO      = 120;      // icono de enlace al transmitir
const uint32_t T_DORMIR        = 30000UL;  // sin teclas: atenua y duerme
const uint32_t T_APAGAR        = 300000UL; // sin teclas: apaga la pantalla

}  // namespace cfg
