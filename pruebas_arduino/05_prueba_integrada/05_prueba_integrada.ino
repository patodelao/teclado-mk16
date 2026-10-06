/*
  Prueba 5 - Todo junto: matriz + OLED + Bluetooth
  Teclado custom: Arduino Uno

  Corre esta prueba solo cuando las pruebas 1 a 4 hayan pasado.

  Conexion:
      Filas    F0, F1, F2, F3 -> A0, A1, A3, A2
      Columnas C0-C3 -> D2-D5
      OLED SDA -> A4, SCL -> A5
      HC-06 TXD -> D6, HC-06 RXD <- D7 (con divisor)

  Que hace: cada pulsacion o liberacion de tecla
      - se muestra en la OLED,
      - se envia por USB (monitor serie a 115200 baudios),
      - se envia por Bluetooth (9600 baudios).

  Libreria: "U8g2" de oliver (Gestor de librerias del IDE de Arduino).
*/

#include <Wire.h>
#include <U8x8lib.h>
#include <SoftwareSerial.h>

const uint8_t N_FILAS = 4;
const uint8_t N_COLS  = 4;

// En la placa, la tercera fila fisica quedo cableada a A3 y la cuarta a A2.
// El orden de este arreglo lo corrige: F2 y F3 son las filas fisicas reales.
const uint8_t PIN_FILA[N_FILAS] = {A0, A1, A3, A2};
const uint8_t PIN_COL[N_COLS]   = {2, 3, 4, 5};
const uint8_t PIN_BT_RX = 6;   // <- TXD del HC-06
const uint8_t PIN_BT_TX = 7;   // -> divisor -> RXD del HC-06

const uint8_t  DIR_OLED        = 0x3C;  // 0x3D si eso mostro la prueba 1
const uint8_t  REBOTE_MS       = 10;
const uint16_t ASENTAMIENTO_US = 50;

U8X8_SSD1306_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);
SoftwareSerial bt(PIN_BT_RX, PIN_BT_TX);

bool     estado[N_FILAS][N_COLS];
bool     ultimaLectura[N_FILAS][N_COLS];
uint32_t tCambio[N_FILAS][N_COLS];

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

uint8_t contarActivas() {
  uint8_t n = 0;
  for (uint8_t f = 0; f < N_FILAS; f++) {
    for (uint8_t c = 0; c < N_COLS; c++) {
      if (estado[f][c]) n++;
    }
  }
  return n;
}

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

void mostrarEvento(uint8_t f, uint8_t c, bool presionada) {
  char linea[17];  // 16 columnas + terminador

  snprintf(linea, sizeof(linea), "Tecla %02u", (unsigned)(f * N_COLS + c));
  oled.draw2x2String(0, 2, linea);

  snprintf(linea, sizeof(linea), "F%u C%u %-10s", (unsigned)f, (unsigned)c,
           presionada ? "PRESIONADA" : "SUELTA");
  oled.drawString(0, 5, linea);

  snprintf(linea, sizeof(linea), "Activas: %-7u", (unsigned)contarActivas());
  oled.drawString(0, 7, linea);
}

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
  oled.draw2x2String(0, 2, "Listo   ");
  oled.drawString(0, 5, "Presiona teclas ");
  oled.drawString(0, 7, "Activas: 0      ");

  Serial.println();
  Serial.println(F("Prueba integrada - teclado custom"));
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
        escribirEvento(Serial, f, c, estado[f][c]);
        escribirEvento(bt, f, c, estado[f][c]);
        mostrarEvento(f, c, estado[f][c]);
      }
    }
  }

  // Lo que llegue por Bluetooth se muestra en el monitor serie.
  while (bt.available()) Serial.write(bt.read());
}
