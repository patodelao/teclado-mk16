// Infrarrojo: receptor de 38 kHz en PIN_IR_RX y LED IR en PIN_IR_TX.
//
// Usa IRremote solo con los protocolos que hacen falta: SAMSUNG (la tele de
// la pieza) y NEC (la mayoria de los controles baratos). Cada protocolo de mas
// cuesta flash, y al Uno le queda poca.
//
// El LED se maneja directo desde el pin, con una resistencia en serie (220 ohm:
// unos 17 mA, dentro de lo que aguanta un pin del Uno). Alcanza para una tele
// a un par de metros; para mas distancia va un transistor.
//
// La portadora de 38 kHz se genera por software y cualquier interrupcion larga
// la deforma: SoftwareSerial bloquea ~1 ms por cada byte que llega del HC-06.
// Por eso el servidor se queda callado mientras el teclado emite.
#pragma once
#include "config.h"

#define DECODE_SAMSUNG
#define DECODE_NEC
#define EXCLUDE_EXOTIC_PROTOCOLS
#define EXCLUDE_UNIVERSAL_PROTOCOLS
#define NO_LED_FEEDBACK_CODE          // sin parpadeo del LED 13: ahorra flash
#define RAW_BUFFER_LENGTH 80          // Samsung y NEC son de 32 bits: 68 tramos
#define IR_SEND_PIN 12                // tiene que coincidir con cfg::PIN_IR_TX
#include <IRremote.hpp>

static_assert(IR_SEND_PIN == cfg::PIN_IR_TX, "IR_SEND_PIN y cfg::PIN_IR_TX no coinciden");

// Letra del protocolo en las lineas X y R: S = Samsung, N = NEC. 0 si no es
// uno de los dos (el resto no se manda al servidor).
inline char letraProtocolo(decode_type_t protocolo) {
  switch (protocolo) {
    case SAMSUNG: case SAMSUNG48: case SAMSUNGLG: return 'S';
    case NEC: case NEC2: case ONKYO: case APPLE:  return 'N';
    default:                                      return 0;
  }
}
