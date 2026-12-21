// Configuracion del teclado: identidad, pines y tiempos.
// Todo lo que se ajusta sin tocar la logica esta en este archivo.
#pragma once
#include <Arduino.h>

#define NOMBRE_DISPOSITIVO "MK-16"   // maximo 8 caracteres
#define VERSION_FIRMWARE   "2.8.0"

// La mascota (ver mascota.h): MASCOTA_AMEBAS o MASCOTA_CAPIBARA.
#define MASCOTA_AMEBAS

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

// La tecla de la esquina superior izquierda es del propio teclado y no se
// envia como tecla. Tocarla sola manda F,00 (el servidor decide que hace: hoy,
// cambiar de modo). Mantenerla muestra el mapa mientras se sostiene, y a los
// T_DATOS_ESC, los datos del equipo. Junto con otra tecla durante
// T_COMBINACION, en cualquier orden, forma una combinacion (F,<id>).
const uint8_t TECLA_ESC = 0;

// Las flechas de la ultima fila, que mueven la viborita (ver juego_snake.h).
const uint8_t TECLA_ARRIBA    = 12;
const uint8_t TECLA_IZQUIERDA = 13;
const uint8_t TECLA_ABAJO     = 14;
const uint8_t TECLA_DERECHA   = 15;

// ---- Enlaces serie ----
const uint8_t PIN_BT_RX   = 6;         // <- TXD del HC-06
const uint8_t PIN_BT_TX   = 7;         // -> divisor -> RXD del HC-06
const long    BAUDIOS_BT  = 9600;
const long    BAUDIOS_USB = 115200;

// ---- Infrarrojo (ver infrarrojo.h) ----
const uint8_t PIN_IR_RX = 11;          // <- salida del receptor de 38 kHz
const uint8_t PIN_IR_TX = 12;          // -> 1 k -> base del S9018 (LED desde Vin)

// ---- Pantalla ----
const uint8_t DIR_OLED         = 0x3C;
const uint8_t CONTRASTE_NORMAL = 0xCF;     // hasta que el servidor mande otro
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
const uint16_t T_MANTENER      = 600;      // tecla apretada: pasa a "mantener"
const uint16_t T_COMBINACION   = 500;      // ESC + otra tecla: hasta que cuenta
const uint16_t T_DATOS_ESC     = 3000;     // ESC mantenida: del mapa a los datos
const uint16_t T_AVISO         = 3000;     // mensaje breve del servidor
const uint16_t T_INFO          = 1000;     // refresco de la pantalla de datos
const uint16_t T_PEDIR_MAPA    = 5000;     // espera minima entre pedidos de mapa
const uint32_t T_ESTADISTICAS  = 60000UL;  // pulsaciones y errores al servidor
const uint32_t T_SIN_ENLACE    = 15000UL;  // sin latidos: "sin servidor"
const uint32_t T_DORMIR        = 30000UL;  // sin actividad: atenua y duerme
const uint32_t T_APAGAR        = 300000UL; // sin actividad: apaga la pantalla
const uint16_t T_SNAKE_INICIAL = 220;      // un paso de la viborita, al empezar
const uint16_t T_SNAKE_MINIMO  = 90;       // ... y lo mas rapido que llega
const uint16_t T_SNAKE_REVANCHA = 800;     // tras perder, hasta aceptar otra flecha

}  // namespace cfg
