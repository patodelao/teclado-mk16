# MK-16 — custom macro keyboard

![Arduino](https://img.shields.io/badge/Arduino-Uno-00979D)
![Firmware](https://img.shields.io/badge/firmware-v2.7.0-blue)
[![License: MIT](https://img.shields.io/badge/license-MIT-green)](LICENSE)

*[Leer en español](README.es.md)*

A 16-key mechanical keyboard I designed, wired and programmed from scratch:
an **Arduino Uno** (ATmega328P, 2 KB of RAM) scanning a **4×4 diode matrix**,
a **128×64 SSD1306 OLED**, an **HC-06 Bluetooth** module and an **infrared**
transmitter/receiver. It is the physical control panel of my
[home-automation server](https://github.com/patodelao/homelab): it sends key
events over USB or Bluetooth and the server decides what each key does
(lights, TV, PC), sending back the key map, the time, alerts and the result
of each action.

## Highlights

- **Bidirectional text protocol** with an NMEA-style XOR checksum on every
  server line; the server's state is resent every 5 s, so a corrupted line
  heals itself. Key map stored in EEPROM and verified with a CRC-8.
- **USB-first link with Bluetooth fallback**: while USB is talking, the
  Bluetooth link stays quiet, because every byte `SoftwareSerial` sends
  disables interrupts for ~1 ms and would drop incoming USB data.
- **Tight memory budget**: a full-screen **Snake** game runs on the keyboard
  with the snake's body packed into 3 bits per cell (192 bytes instead of
  1 KB), and the OLED is drawn tile by tile with no frame buffer.
- **A pet that reacts to the house**: a colony of amoebas living Conway's Game
  of Life (or a capybara), selectable at compile time, that gets excited when
  a light turns on, shrinks on alerts and sleeps when the TV is off.
- **Infrared** (Samsung, NEC and Sony) to control the monitors, plus key
  combos, hold actions, countdowns, screen dimming and press statistics.
- **Hardware bring-up method**: seven small test sketches, one per subsystem
  (I²C, OLED, matrix, Bluetooth, IR...), each with a troubleshooting table.

## Repository layout

| Folder | Contents |
|---|---|
| [`firmware/mk16_v2/`](firmware/mk16_v2) | Main firmware: protocol, screens, pet, Snake. Full documentation (in Spanish) in its README |
| [`pruebas_arduino/`](pruebas_arduino) | Bring-up sketches and wiring table, in run order |

## Hardware

| Part | Pins |
|---|---|
| Matrix columns C0–C3 / rows F0–F3 | D2–D5 / A0–A3 |
| HC-06 Bluetooth (RX behind a 1 kΩ / 2 kΩ divider) | D6, D7 |
| SSD1306 OLED (I²C) | A4, A5 |
| IR receiver (38 kHz) / IR LED | D11 / D12 |

## Build

Arduino IDE or `arduino-cli`, board **Arduino Uno**, libraries **U8g2** and
**IRremote**. Open `firmware/mk16_v2/mk16_v2.ino`, pick the pet in `config.h`
and upload.

## License

[MIT](LICENSE)
