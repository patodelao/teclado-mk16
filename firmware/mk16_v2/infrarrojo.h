// Infrarrojo: receptor de 38 kHz en PIN_IR_RX y LED IR en PIN_IR_TX.
//
// Usa IRremote solo con los protocolos que hacen falta: SAMSUNG (el monitor de
// abajo), SONY (el de arriba, SIRC de 12, 15 o 20 bits) y NEC (la mayoria de
// los controles baratos). Cada protocolo de mas cuesta flash, y al Uno le
// queda poca.
//
// El LED va por un transistor S9018 alimentado desde Vin (ver config.h): desde
// el pin, con 220 ohm, habia que pegarlo al receptor de la tele.
//
// La portadora de 38 kHz se genera por software y cualquier interrupcion larga
// la deforma: SoftwareSerial bloquea ~1 ms por cada byte que llega del HC-06.
// Por eso el servidor se queda callado mientras el teclado emite. Por USB no
// pasa: el puerto serie del Uno es de hardware.
#pragma once
#include "config.h"

#define DECODE_SAMSUNG
#define DECODE_SONY
#define DECODE_NEC
#define EXCLUDE_EXOTIC_PROTOCOLS
#define EXCLUDE_UNIVERSAL_PROTOCOLS
#define NO_LED_FEEDBACK_CODE          // sin parpadeo del LED 13: ahorra flash
#define RAW_BUFFER_LENGTH 80          // Samsung y NEC son de 32 bits: 68 tramos
#define IR_SEND_PIN 12                // tiene que coincidir con cfg::PIN_IR_TX
#include <IRremote.hpp>

static_assert(IR_SEND_PIN == cfg::PIN_IR_TX, "IR_SEND_PIN y cfg::PIN_IR_TX no coinciden");

// Letra del protocolo en las lineas X y R: S = Samsung, N = NEC, Y = Sony (la
// S ya estaba tomada). 0 si no es uno de esos (el resto no se manda al
// servidor).
// Con if y no switch: el switch salia como una tabla de 21 bytes en la RAM.
inline char letraProtocolo(decode_type_t p) {
  if (p == SAMSUNG || p == SAMSUNG48 || p == SAMSUNGLG)    return 'S';
  if (p == NEC || p == NEC2 || p == ONKYO || p == APPLE)   return 'N';
  if (p == SONY)                                           return 'Y';
  return 0;
}
