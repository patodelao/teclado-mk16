# MK-16 — teclado de macros custom

*[Read in English](README.md)*

Teclado mecánico de 16 teclas que diseñé, cableé y programé desde cero: un
**Arduino Uno** (ATmega328P, 2 KB de RAM) que escanea una **matriz 4×4 con
diodos**, una **OLED SSD1306 de 128×64**, un módulo **Bluetooth HC-06** y un
emisor y receptor **infrarrojo**. Es el panel físico de mi
[servidor de domótica](https://github.com/patodelao/homelab): manda las teclas
por USB o Bluetooth y el servidor decide qué hace cada una (luces, tele, PC),
y le devuelve el mapa de teclas, la hora, las alertas y el resultado de cada
acción.

## Lo destacado

- **Protocolo de texto bidireccional** con checksum XOR estilo NMEA en cada
  línea del servidor; el estado se repite cada 5 s, así que una línea
  corrupta se arregla sola. Mapa de teclas en EEPROM verificado con CRC-8.
- **USB primero, Bluetooth de respaldo**: mientras el USB habla, el Bluetooth
  calla, porque cada byte que transmite `SoftwareSerial` apaga las
  interrupciones ~1 ms y se perderían datos del USB.
- **Memoria al límite**: un **Snake** a pantalla completa corre en el
  teclado, con el cuerpo empaquetado en 3 bits por celda (192 bytes en vez de
  1 KB), y la OLED se dibuja por tiles sin framebuffer.
- **Una mascota que reacciona a la casa**: una colonia de amebas que vive el
  Juego de la Vida de Conway (o un capibara), elegible al compilar, que se
  agita cuando se prende una luz, se encoge con las alertas y duerme con la
  tele apagada.
- **Infrarrojo** (Samsung, NEC y Sony) para los monitores, además de
  combinaciones, acciones al mantener, cuenta regresiva, atenuación de
  pantalla y estadísticas de pulsaciones.
- **Método para poner en marcha el hardware**: siete sketches de prueba, uno
  por subsistema (I²C, OLED, matriz, Bluetooth, IR...), cada uno con su tabla
  de fallas.

## Carpetas

| Carpeta | Contenido |
|---|---|
| [`firmware/mk16_v2/`](firmware/mk16_v2) | Firmware principal: protocolo, pantallas, mascota, snake. Documentación completa en su README |
| [`pruebas_arduino/`](pruebas_arduino) | Sketches de prueba y tabla de conexionado, en orden |

## Compilar

IDE de Arduino o `arduino-cli`, placa **Arduino Uno**, librerías **U8g2** e
**IRremote**. Abrir `firmware/mk16_v2/mk16_v2.ino`, elegir la mascota en
`config.h` y subir.

## Licencia

[MIT](LICENSE)
