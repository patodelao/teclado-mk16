/*
  Prueba 4 - Bluetooth HC-06
  Teclado custom: Arduino Uno + HC-06 por SoftwareSerial

  Conexion:
      HC-06 TXD -> D6 (RX del Uno), directo
      HC-06 RXD <- D7 (TX del Uno), con divisor 1 k en serie / 2 k a GND

  Paso A - sin emparejar (LED del modulo parpadeando):
      Al arrancar, el sketch envia "AT". Si el modulo responde "OK",
      quedan validados TX, RX, el divisor y los baudios.

  Paso B - emparejado:
      Empareja el HC-06 desde el celular o el PC (PIN 1234 o 0000) y abre
      una terminal serie Bluetooth a 9600 baudios. Lo que escribas alli
      aparece en el monitor serie del IDE, y al reves.

  Monitor serie del IDE: 115200 baudios.
  No necesita librerias externas (SoftwareSerial viene con el nucleo AVR).
*/

#include <SoftwareSerial.h>

const uint8_t PIN_BT_RX = 6;   // el Uno recibe aqui    <- TXD del HC-06
const uint8_t PIN_BT_TX = 7;   // el Uno transmite aqui -> divisor -> RXD
const long    BAUDIOS_BT = 9600;  // valor de fabrica del HC-06

SoftwareSerial bt(PIN_BT_RX, PIN_BT_TX);

// Reenvia al USB lo que llegue del modulo durante msMax y avisa si vio "OK".
bool esperarOK(uint16_t msMax) {
  char anterior = 0;
  bool visto = false;
  uint32_t t0 = millis();

  while (millis() - t0 < msMax) {
    while (bt.available()) {
      char ch = bt.read();
      Serial.write(ch);
      if (anterior == 'O' && ch == 'K') visto = true;
      anterior = ch;
    }
  }
  return visto;
}

void setup() {
  Serial.begin(115200);
  bt.begin(BAUDIOS_BT);
  delay(1000);  // tiempo de arranque del modulo

  Serial.println();
  Serial.println(F("Prueba HC-06 - teclado custom"));

  // El firmware clasico del HC-06 espera "AT" sin fin de linea.
  Serial.print(F("Enviando AT sin fin de linea: "));
  bt.print(F("AT"));
  bool ok = esperarOK(1500);
  Serial.println();

  // Las versiones 3.x esperan CR+LF. El "AT" anterior sigue en su buffer,
  // asi que primero se completa con el fin de linea que le faltaba.
  if (!ok) {
    Serial.print(F("Completando con CR+LF: "));
    bt.print(F("\r\n"));
    ok = esperarOK(1000);
    Serial.println();
  }
  if (!ok) {
    Serial.print(F("Enviando AT con CR+LF: "));
    bt.print(F("AT\r\n"));
    ok = esperarOK(1000);
    Serial.println();
  }

  if (ok) {
    Serial.println(F("El HC-06 responde OK: TX, RX, divisor y baudios correctos."));
  } else {
    Serial.println(F("Sin respuesta a AT."));
    Serial.println(F("  - Normal si ya hay un dispositivo conectado (LED fijo)."));
    Serial.println(F("  - Si el LED parpadea: revisa el cruce TXD->D6 / D7->RXD,"));
    Serial.println(F("    el divisor (3,3 V en RXD) y que el modulo siga a 9600."));
  }

  Serial.println(F("Puente activo: USB <-> Bluetooth."));
  Serial.println();
}

void loop() {
  if (bt.available())     Serial.write(bt.read());
  if (Serial.available()) bt.write(Serial.read());
}
