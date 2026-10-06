/*
  Prueba 1 - Escaner I2C
  Teclado custom: Arduino Uno + OLED SSD1306 (SDA = A4, SCL = A5)

  Que valida: alimentacion de la OLED, SDA, SCL y sus pull-ups.
  Resultado esperado en el monitor serie (115200 baudios):
      Dispositivo en 0x3C      (algunas OLED usan 0x3D)

  No necesita librerias externas.
*/

#include <Wire.h>

void setup() {
  Serial.begin(115200);
  Wire.begin();
#if defined(WIRE_HAS_TIMEOUT)
  // Si SDA o SCL estan en corto, evita que el escaneo se quede colgado.
  Wire.setWireTimeout(25000, true);
#endif
  Serial.println();
  Serial.println(F("Escaner I2C - teclado custom"));
}

void loop() {
  uint8_t encontrados = 0;

  for (uint8_t dir = 0x08; dir <= 0x77; dir++) {
    Wire.beginTransmission(dir);
    if (Wire.endTransmission() == 0) {
      Serial.print(F("Dispositivo en 0x"));
      if (dir < 0x10) Serial.print('0');
      Serial.println(dir, HEX);
      encontrados++;
    }
  }

  if (encontrados == 0) {
    Serial.println(F("Ningun dispositivo. Revisa VCC, GND, SDA = A4 y SCL = A5."));
  } else {
    Serial.println(F("Listo. Anota la direccion para la prueba 2."));
  }
  Serial.println();
  delay(3000);
}
