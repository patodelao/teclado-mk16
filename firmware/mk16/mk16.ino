/*
  MK-16 - Teclado de 16 teclas con OLED y Bluetooth
  Arduino Uno + matriz 4x4 con diodos + SSD1306 128x64 + HC-06

  Archivos:
      config.h     identidad, pines y tiempos
      teclas.h     etiquetas de las teclas
      matriz.h     escaneo y antirrebote
      mascota.h    comportamiento de la mascota
      pantalla.h   interfaz de la OLED
      graficos.h   mascota e iconos (generado desde graficos/)

  Eventos (USB a 115200 baudios y Bluetooth a 9600, una linea por evento):
      I,<nombre>,<version>          al arrancar
      K,<id>,<1|0>,<etiqueta>       tecla presionada (1) o soltada (0)
  id = fila * 4 + columna, de 00 a 15.

  Librerias: U8g2 (de oliver). Wire, EEPROM y SoftwareSerial vienen con el
  nucleo AVR.
*/

#include <Wire.h>
#include <EEPROM.h>
#include <SoftwareSerial.h>
#include <U8x8lib.h>

#include "config.h"
#include "teclas.h"
#include "graficos.h"
#include "matriz.h"
#include "mascota.h"
#include "pantalla.h"

SoftwareSerial bt(cfg::PIN_BT_RX, cfg::PIN_BT_TX);
Matriz   matriz;
Mascota  mascota;
Pantalla pantalla;

// ---------- Estado de la aplicacion ----------

const uint8_t PANTALLA_ACTIVA   = 0;
const uint8_t PANTALLA_ATENUADA = 1;
const uint8_t PANTALLA_APAGADA  = 2;

uint8_t  estadoPantalla = PANTALLA_ACTIVA;
uint8_t  cuadroMostrado = 255;       // 255 = la mascota aun no se dibujo
uint32_t pulsaciones = 0;            // total historico de teclas presionadas
uint32_t pulsacionesGuardadas = 0;   // valor que hay en la EEPROM

// ---------- Contador persistente ----------
// Se guarda al entrar en reposo y solo si cambio: como mucho una escritura
// por periodo de inactividad, lejos del limite de 100 000 ciclos de la EEPROM.

const int      DIR_EEPROM   = 0;
const uint16_t FIRMA_EEPROM = 0x4B16;

struct RegistroContador {
  uint16_t firma;
  uint32_t pulsaciones;
};

void cargarContador() {
  RegistroContador registro;
  EEPROM.get(DIR_EEPROM, registro);
  pulsaciones = (registro.firma == FIRMA_EEPROM) ? registro.pulsaciones : 0;
  pulsacionesGuardadas = pulsaciones;
}

void guardarContador() {
  if (pulsaciones == pulsacionesGuardadas) return;
  RegistroContador registro = {FIRMA_EEPROM, pulsaciones};
  EEPROM.put(DIR_EEPROM, registro);
  pulsacionesGuardadas = pulsaciones;
}

// ---------- Eventos hacia el host ----------

void enviarIdentidad(Print &salida) {
  salida.println(F("I," NOMBRE_DISPOSITIVO "," VERSION_FIRMWARE));
}

void enviarTecla(Print &salida, uint8_t id, bool presionada) {
  char etiqueta[LARGO_ETIQUETA + 1];
  leerEtiqueta(id, etiqueta);

  salida.print(F("K,"));
  if (id < 10) salida.print('0');
  salida.print(id);
  salida.print(presionada ? F(",1,") : F(",0,"));
  salida.println(etiqueta);
}

// ---------- Reposo de la pantalla ----------

void despertarPantalla() {
  if (estadoPantalla == PANTALLA_APAGADA) pantalla.apagar(false);
  if (estadoPantalla != PANTALLA_ACTIVA) pantalla.atenuar(false);
  estadoPantalla = PANTALLA_ACTIVA;
}

void gestionarReposo(uint32_t ahora) {
  if (estadoPantalla == PANTALLA_ACTIVA && mascota.dormida()) {
    pantalla.borrarTecla();
    pantalla.atenuar(true);
    guardarContador();
    estadoPantalla = PANTALLA_ATENUADA;
  } else if (estadoPantalla == PANTALLA_ATENUADA && mascota.msSinTeclas(ahora) >= cfg::T_APAGAR) {
    pantalla.apagar(true);
    estadoPantalla = PANTALLA_APAGADA;
  }
}

// ---------- Teclas ----------

void alCambiarTecla(uint8_t id, bool presionada) {
  const uint32_t ahora = millis();

  despertarPantalla();
  if (presionada) {
    pulsaciones++;
    mascota.alPresionarTecla(ahora);
    pantalla.mostrarContador(pulsaciones);
  }
  pantalla.mostrarTecla(id, presionada);
  pantalla.destellarEnlace(ahora);

  enviarTecla(Serial, id, presionada);
  enviarTecla(bt, id, presionada);
}

// ---------- Programa ----------

void setup() {
  Serial.begin(cfg::BAUDIOS_USB);
  bt.begin(cfg::BAUDIOS_BT);

  matriz.iniciar();
  cargarContador();

  pantalla.iniciar();
  pantalla.mostrarPresentacion();
  delay(cfg::T_PRESENTACION);
  pantalla.mostrarPrincipal(pulsaciones);

  mascota.iniciar(millis());

  enviarIdentidad(Serial);
  enviarIdentidad(bt);
}

void loop() {
  matriz.actualizar(millis(), alCambiarTecla);

  const uint32_t ahora = millis();
  mascota.actualizar(ahora);
  if (mascota.cuadro() != cuadroMostrado && estadoPantalla != PANTALLA_APAGADA) {
    cuadroMostrado = mascota.cuadro();
    pantalla.mostrarMascota(cuadroMostrado);
  }

  gestionarReposo(ahora);
  pantalla.actualizar(ahora);
}
