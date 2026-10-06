/*
  Prueba 2 - Texto en la OLED
  Teclado custom: Arduino Uno + OLED SSD1306 128x64 I2C (SDA = A4, SCL = A5)

  Libreria: "U8g2" de oliver (Gestor de librerias del IDE de Arduino).
  Se usa su modo U8x8 (solo texto, sin framebuffer) porque el ATmega328P
  tiene 2 KB de RAM y un framebuffer de 128x64 ocuparia 1 KB.

  Resultado esperado: tres lineas de texto fijas y un contador de segundos.
*/

#include <Wire.h>
#include <U8x8lib.h>

// Cambia a 0x3D si eso fue lo que mostro la prueba 1.
const uint8_t DIR_OLED = 0x3C;

U8X8_SSD1306_128X64_NONAME_HW_I2C oled(U8X8_PIN_NONE);

void setup() {
  oled.setI2CAddress(DIR_OLED << 1);
  oled.begin();
  oled.setFont(u8x8_font_chroma48medium8_r);

  // La pantalla tiene 16 columnas x 8 filas de caracteres de 8x8.
  oled.drawString(0, 0, "Teclado custom");
  oled.drawString(0, 2, "OLED OK");
  oled.drawString(0, 4, "SSD1306 128x64");
}

void loop() {
  oled.setCursor(0, 6);
  oled.print(F("t = "));
  oled.print(millis() / 1000);
  oled.print(F(" s  "));
  delay(500);
}
