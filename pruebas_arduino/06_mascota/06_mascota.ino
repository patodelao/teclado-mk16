/*
  06 - Teclado con mascota en la OLED
  Teclado custom: Arduino Uno + matriz 4x4 + OLED SSD1306 + HC-06

  Es la prueba integrada (05) mas una mascota de 48x48 pixeles a la derecha
  de la pantalla:
      - Parpadea sola cada pocos segundos.
      - Salta contenta cuando presionas una tecla.
      - Se duerme tras 30 s sin teclas y despierta con la siguiente.

  Por que tiles y no un framebuffer:
      El ATmega328P tiene 2 KB de RAM y un framebuffer de 128x64 ocupa 1 KB.
      El modo U8x8 escribe bloques de 8x8 directo a la pantalla. La mascota
      son 6x6 bloques guardados en flash (PROGMEM); en RAM solo vive una
      fila de 48 bytes mientras se envia.

  Para cambiar el dibujo: edita mascota_cuadros.txt y corre
  generar_mascota.py, que regenera mascota.h.

  Conexion:
      Filas    F0, F1, F2, F3 -> A0, A1, A3, A2
      Columnas C0-C3 -> D2-D5
      OLED SDA -> A4, SCL -> A5
      HC-06 TXD -> D6, HC-06 RXD <- D7 (con divisor)

  Libreria: "U8g2" de oliver. Monitor serie: 115200 baudios.
*/

#include <Wire.h>
#include <U8x8lib.h>
#include <SoftwareSerial.h>
#include "mascota.h"

// ---------- Pines ----------
const uint8_t N_FILAS = 4;
const uint8_t N_COLS  = 4;

// En la placa, la tercera fila fisica quedo cableada a A3 y la cuarta a A2.
const uint8_t PIN_FILA[N_FILAS] = {A0, A1, A3, A2};
const uint8_t PIN_COL[N_COLS]   = {2, 3, 4, 5};
const uint8_t PIN_BT_RX = 6;   // <- TXD del HC-06
const uint8_t PIN_BT_TX = 7;   // -> divisor -> RXD del HC-06

// ---------- Ajustes ----------
const uint8_t  DIR_OLED        = 0x3C;
const uint8_t  REBOTE_MS       = 10;
const uint16_t ASENTAMIENTO_US = 50;

const uint8_t  MASCOTA_COL  = 10;      // tile de la esquina superior izquierda
const uint8_t  MASCOTA_FILA = 2;
const uint16_t T_CONTENTA_MS  = 700;   // cuanto dura el salto
const uint16_t T_PARPADEO_MS  = 150;   // cuanto dura un parpadeo
const uint32_t T_DORMIR_MS    = 30000; // inactividad antes de dormirse
const uint16_t T_RONQUIDO_MS  = 900;   // alternancia de las "z"

U8X8_SSD1306_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);
SoftwareSerial bt(PIN_BT_RX, PIN_BT_TX);

// ---------- Estado de la matriz ----------
bool     estado[N_FILAS][N_COLS];
bool     ultimaLectura[N_FILAS][N_COLS];
uint32_t tCambio[N_FILAS][N_COLS];

// ---------- Estado de la mascota ----------
enum Animo : uint8_t { DESPIERTA, CONTENTA, DORMIDA };

Animo    animo = DESPIERTA;
uint8_t  cuadroMostrado = 255;      // 255 = todavia no se dibujo nada
bool     ojosCerrados = false;
bool     ronquidoAlto = false;
bool     semillaLista = false;
uint32_t tUltimaTecla = 0;
uint32_t tAnimo = 0;                // inicio del estado CONTENTA
uint32_t tParpadeo = 0;             // ultimo cambio de ojos
uint16_t esperaParpadeo = 3000;     // tiempo hasta el proximo parpadeo
uint32_t tRonquido = 0;

// ================= Matriz =================

void columnaActiva(uint8_t c) {
  digitalWrite(PIN_COL[c], LOW);
  pinMode(PIN_COL[c], OUTPUT);
}

void columnaReposo(uint8_t c) {
  pinMode(PIN_COL[c], INPUT_PULLUP);
}

void escanear(bool crudo[N_FILAS][N_COLS]) {
  for (uint8_t c = 0; c < N_COLS; c++) {
    columnaActiva(c);
    delayMicroseconds(ASENTAMIENTO_US);
    for (uint8_t f = 0; f < N_FILAS; f++) {
      crudo[f][c] = (digitalRead(PIN_FILA[f]) == LOW);
    }
    columnaReposo(c);
    delayMicroseconds(ASENTAMIENTO_US);
  }
}

// ================= Mascota =================

void dibujarMascota(uint8_t cuadro) {
  if (cuadro == cuadroMostrado) return;   // solo se redibuja si cambia

  uint8_t fila[MASCOTA_TILES_ANCHO * 8];
  for (uint8_t r = 0; r < MASCOTA_TILES_ALTO; r++) {
    memcpy_P(fila, MASCOTA[cuadro][r], sizeof(fila));
    oled.drawTile(MASCOTA_COL, MASCOTA_FILA + r, MASCOTA_TILES_ANCHO, fila);
  }
  cuadroMostrado = cuadro;
}

void mascotaTeclaPresionada(uint32_t ahora) {
  if (!semillaLista) {
    // El instante de la primera tecla es impredecible: sirve de semilla.
    randomSeed(micros());
    semillaLista = true;
  }
  animo = CONTENTA;
  tAnimo = ahora;
  tUltimaTecla = ahora;
}

void actualizarMascota(uint32_t ahora) {
  switch (animo) {
    case CONTENTA:
      if (ahora - tAnimo >= T_CONTENTA_MS) {
        animo = DESPIERTA;
        ojosCerrados = false;
        tParpadeo = ahora;
      }
      break;

    case DESPIERTA:
      if (ahora - tUltimaTecla >= T_DORMIR_MS) {
        animo = DORMIDA;
        ronquidoAlto = false;
        tRonquido = ahora;
      } else if (ojosCerrados) {
        if (ahora - tParpadeo >= T_PARPADEO_MS) {
          ojosCerrados = false;
          tParpadeo = ahora;
          esperaParpadeo = random(2000, 5000);
        }
      } else if (ahora - tParpadeo >= esperaParpadeo) {
        ojosCerrados = true;
        tParpadeo = ahora;
      }
      break;

    case DORMIDA:
      if (ahora - tRonquido >= T_RONQUIDO_MS) {
        ronquidoAlto = !ronquidoAlto;
        tRonquido = ahora;
      }
      break;
  }

  uint8_t cuadro;
  if (animo == CONTENTA)      cuadro = MASCOTA_CONTENTA;
  else if (animo == DORMIDA)  cuadro = ronquidoAlto ? MASCOTA_DORMIDA_2 : MASCOTA_DORMIDA_1;
  else                        cuadro = ojosCerrados ? MASCOTA_PARPADEO : MASCOTA_NORMAL;

  dibujarMascota(cuadro);
}

// ================= Texto y salidas =================

void escribirEvento(Print &salida, uint8_t f, uint8_t c, bool presionada) {
  uint8_t numero = f * N_COLS + c;
  salida.print(F("Tecla "));
  if (numero < 10) salida.print('0');
  salida.print(numero);
  salida.print(F(" F"));
  salida.print(f);
  salida.print(F("C"));
  salida.print(c);
  salida.println(presionada ? F(" presionada") : F(" suelta"));
}

// El texto usa las columnas 0 a 9; la mascota, las columnas 10 a 15.
void mostrarEvento(uint8_t f, uint8_t c, bool presionada) {
  char linea[11];  // 10 columnas + terminador

  oled.drawString(0, 2, "Tecla     ");

  snprintf(linea, sizeof(linea), "%02u", (unsigned)(f * N_COLS + c));
  oled.draw2x2String(0, 3, linea);

  snprintf(linea, sizeof(linea), "F%u C%u     ", (unsigned)f, (unsigned)c);
  oled.drawString(0, 6, linea);

  oled.drawString(0, 7, presionada ? "Pulsada   " : "Suelta    ");
}

// ================= Programa =================

void setup() {
  Serial.begin(115200);
  bt.begin(9600);

  for (uint8_t f = 0; f < N_FILAS; f++) {
    pinMode(PIN_FILA[f], INPUT_PULLUP);
    for (uint8_t c = 0; c < N_COLS; c++) {
      estado[f][c] = false;
      ultimaLectura[f][c] = false;
      tCambio[f][c] = 0;
    }
  }
  for (uint8_t c = 0; c < N_COLS; c++) columnaReposo(c);

  oled.setI2CAddress(DIR_OLED << 1);
  oled.begin();
  oled.setFont(u8x8_font_chroma48medium8_r);
  oled.drawString(0, 0, "Teclado custom");
  oled.drawString(0, 2, "Listo");
  oled.drawString(0, 6, "Presiona");
  oled.drawString(0, 7, "una tecla");

  uint32_t ahora = millis();
  tUltimaTecla = ahora;
  tParpadeo = ahora;
  actualizarMascota(ahora);

  Serial.println();
  Serial.println(F("Teclado custom con mascota"));
  bt.println(F("Teclado custom listo"));
}

void loop() {
  bool crudo[N_FILAS][N_COLS];
  escanear(crudo);

  uint32_t ahora = millis();

  for (uint8_t f = 0; f < N_FILAS; f++) {
    for (uint8_t c = 0; c < N_COLS; c++) {
      if (crudo[f][c] != ultimaLectura[f][c]) {
        ultimaLectura[f][c] = crudo[f][c];
        tCambio[f][c] = ahora;
      } else if (crudo[f][c] != estado[f][c] && (ahora - tCambio[f][c]) >= REBOTE_MS) {
        estado[f][c] = crudo[f][c];

        if (estado[f][c]) mascotaTeclaPresionada(ahora);
        escribirEvento(Serial, f, c, estado[f][c]);
        escribirEvento(bt, f, c, estado[f][c]);
        mostrarEvento(f, c, estado[f][c]);
      }
    }
  }

  actualizarMascota(millis());

  // Lo que llegue por Bluetooth se muestra en el monitor serie.
  while (bt.available()) Serial.write(bt.read());
}
