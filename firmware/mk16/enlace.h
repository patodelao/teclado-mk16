// Recepcion de las lineas que manda el servidor, por Bluetooth o por USB.
//
// Cada linea llega como "<cuerpo>*<HH>\n", donde HH es el XOR de todos los
// bytes del cuerpo en hexadecimal (como en NMEA). El checksum no es adorno:
// SoftwareSerial apaga las interrupciones mientras transmite cada byte, asi
// que si llega algo justo cuando el teclado esta enviando una tecla, ese byte
// se corrompe. La linea danada se descarta y el servidor la repone en el
// siguiente latido, porque todo lo que manda es estado y no ordenes.
#pragma once
#include <Arduino.h>

class Receptor {
public:
  Receptor() : largo_(0), desborde_(false), errores_(0) {}

  // Suma un byte. Al completar una linea valida devuelve su cuerpo, ya sin el
  // "*HH"; si no, nullptr. El puntero vale hasta el proximo alimentar().
  char *alimentar(char c) {
    if (c == '\r') return nullptr;
    if (c != '\n') {
      if (largo_ < sizeof(linea_) - 1) linea_[largo_++] = c;
      else desborde_ = true;
      return nullptr;
    }

    const uint8_t largo = largo_;
    const bool desborde = desborde_;
    largo_ = 0;
    desborde_ = false;
    if (largo == 0) return nullptr;

    linea_[largo] = '\0';
    if (desborde || !validar(largo)) {
      errores_++;
      return nullptr;
    }
    return linea_;
  }

  uint16_t errores() const { return errores_; }

private:
  char     linea_[32];
  uint8_t  largo_;
  bool     desborde_;
  uint16_t errores_;    // lineas descartadas por checksum o largo

  bool validar(uint8_t largo) {
    if (largo < 4 || linea_[largo - 3] != '*') return false;
    const int8_t alto = nibble(linea_[largo - 2]);
    const int8_t bajo = nibble(linea_[largo - 1]);
    if (alto < 0 || bajo < 0) return false;

    uint8_t x = 0;
    for (uint8_t i = 0; i < largo - 3; i++) x ^= (uint8_t)linea_[i];
    if (x != (uint8_t)((alto << 4) | bajo)) return false;

    linea_[largo - 3] = '\0';
    return true;
  }

  static int8_t nibble(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
  }
};
