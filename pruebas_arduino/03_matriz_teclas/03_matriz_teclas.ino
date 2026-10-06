/*
  Prueba 3 - Matriz de teclas 4x4 con diodos
  Teclado custom: Arduino Uno

  Conexion:
      Filas    F0, F1, F2, F3 -> A0, A1, A3, A2   (entradas con pull-up)
      Columnas C0-C3 -> D2-D5   (catodo de los diodos)
      Cada tecla: FILA -- switch -- anodo|diodo|catodo -- COLUMNA

  Como escanea:
      Pone UNA columna en LOW y lee las 4 filas. Fila en LOW = tecla
      presionada. Las columnas inactivas quedan como entrada con pull-up
      debil; nunca se ponen como salida en HIGH.

  Que probar (monitor serie a 115200 baudios):
      1. Cada tecla sola: debe aparecer en su fila y columna, una sola vez
         al presionar y una sola vez al soltar.
      2. Tres teclas en "L" (por ejemplo F0C0 + F0C1 + F1C0): el mapa NO
         debe marcar F1C1. Si la marca, falta un diodo o esta puenteado.

  No necesita librerias externas.
*/

const uint8_t N_FILAS = 4;
const uint8_t N_COLS  = 4;

// En la placa, la tercera fila fisica quedo cableada a A3 y la cuarta a A2.
// El orden de este arreglo lo corrige: F2 y F3 son las filas fisicas reales.
const uint8_t PIN_FILA[N_FILAS] = {A0, A1, A3, A2};
const uint8_t PIN_COL[N_COLS]   = {2, 3, 4, 5};

const uint8_t  REBOTE_MS       = 10;  // ventana antirrebote
const uint16_t ASENTAMIENTO_US = 50;  // espera tras conmutar una columna

bool     estado[N_FILAS][N_COLS];         // estado ya filtrado
bool     ultimaLectura[N_FILAS][N_COLS];  // ultima lectura sin filtrar
uint32_t tCambio[N_FILAS][N_COLS];        // instante del ultimo cambio

void columnaActiva(uint8_t c) {
  digitalWrite(PIN_COL[c], LOW);   // primero el nivel, despues la direccion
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

void imprimirMapa() {
  uint8_t activas = 0;
  Serial.println(F("      C0 C1 C2 C3"));
  for (uint8_t f = 0; f < N_FILAS; f++) {
    Serial.print(F("  F"));
    Serial.print(f);
    Serial.print(F("  "));
    for (uint8_t c = 0; c < N_COLS; c++) {
      if (estado[f][c]) {
        Serial.print(F("[X]"));
        activas++;
      } else {
        Serial.print(F("[ ]"));
      }
    }
    Serial.println();
  }
  Serial.print(F("  Teclas activas: "));
  Serial.println(activas);
  Serial.println();
}

void setup() {
  Serial.begin(115200);

  for (uint8_t f = 0; f < N_FILAS; f++) pinMode(PIN_FILA[f], INPUT_PULLUP);
  for (uint8_t c = 0; c < N_COLS; c++) columnaReposo(c);
  delay(10);

  Serial.println();
  Serial.println(F("Prueba de matriz 4x4 - teclado custom"));

  // Diagnostico 1: sin ninguna columna activa, toda fila debe leer HIGH.
  for (uint8_t f = 0; f < N_FILAS; f++) {
    if (digitalRead(PIN_FILA[f]) == LOW) {
      Serial.print(F("ERROR: la fila F"));
      Serial.print(f);
      Serial.println(F(" lee LOW sin columnas activas. Posible corto a GND."));
    }
  }

  // Diagnostico 2: ninguna tecla deberia leerse presionada al arrancar.
  bool crudo[N_FILAS][N_COLS];
  escanear(crudo);
  for (uint8_t f = 0; f < N_FILAS; f++) {
    for (uint8_t c = 0; c < N_COLS; c++) {
      if (crudo[f][c]) {
        Serial.print(F("AVISO: F"));
        Serial.print(f);
        Serial.print(F(" C"));
        Serial.print(c);
        Serial.println(F(" se lee presionada al arrancar. Tecla pegada o corto fila-columna."));
      }
      estado[f][c] = false;
      ultimaLectura[f][c] = false;
      tCambio[f][c] = 0;
    }
  }

  Serial.println(F("Presiona teclas. Esc es F0 C0."));
  Serial.println();
}

void loop() {
  bool crudo[N_FILAS][N_COLS];
  escanear(crudo);

  uint32_t ahora = millis();
  bool huboCambio = false;

  for (uint8_t f = 0; f < N_FILAS; f++) {
    for (uint8_t c = 0; c < N_COLS; c++) {
      if (crudo[f][c] != ultimaLectura[f][c]) {
        ultimaLectura[f][c] = crudo[f][c];
        tCambio[f][c] = ahora;
      } else if (crudo[f][c] != estado[f][c] && (ahora - tCambio[f][c]) >= REBOTE_MS) {
        estado[f][c] = crudo[f][c];
        huboCambio = true;

        Serial.print(estado[f][c] ? F("PRESIONADA  ") : F("SUELTA      "));
        Serial.print(F("F"));
        Serial.print(f);
        Serial.print(F(" C"));
        Serial.print(c);
        Serial.print(F("  (tecla "));
        Serial.print(f * N_COLS + c);
        Serial.println(F(")"));
      }
    }
  }

  if (huboCambio) imprimirMapa();
}
