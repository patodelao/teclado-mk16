# Pruebas del teclado custom (Arduino Uno)

Cinco sketches, uno por subsistema. Correrlos en orden: cada uno valida una
sola cosa, así una falla queda aislada.

## Preparación

- IDE de Arduino, placa **Arduino Uno**, puerto del CH340.
- Librería **U8g2** (de oliver), desde el Gestor de librerías. La usan las
  pruebas 2 y 5.
- Monitor serie a **115200 baudios** en todas las pruebas.

## Conexionado que asumen los sketches

| Señal | Pin del Uno |
|---|---|
| Columnas C0–C3 (cátodos) | D2–D5 |
| Filas F0, F1, F2, F3 | A0, A1, A3, A2 (F2 y F3 quedaron cruzadas en el cableado) |
| HC-06 TXD | D6 |
| HC-06 RXD (con divisor 1 kΩ / 2 kΩ) | D7 |
| OLED SDA / SCL | A4 / A5 |

Esc es F0 C0 (tecla 0). Las teclas se numeran `fila × 4 + columna`.

## Orden y resultado esperado

| # | Sketch | Valida | Resultado esperado |
|---|---|---|---|
| 1 | `01_escaner_i2c` | Bus I²C y alimentación de la OLED | `Dispositivo en 0x3C` (o `0x3D`) |
| 2 | `02_oled_texto` | La pantalla | Tres líneas de texto y un contador de segundos |
| 3 | `03_matriz_teclas` | Switches, diodos y cableado | Cada tecla aparece en su fila y columna; tres teclas en "L" no generan una cuarta |
| 4 | `04_hc06_eco` | Bluetooth, divisor y cruce TX/RX | `El HC-06 responde OK`, y luego eco entre el celular y el monitor serie |
| 5 | `05_prueba_integrada` | Todo junto | Cada tecla se ve en la OLED, en el monitor serie y por Bluetooth |

## Si algo falla

| Síntoma | Qué revisar |
|---|---|
| Prueba 1 no encuentra nada | VCC y GND de la OLED (el orden de pines varía entre módulos), SDA en A4, SCL en A5 |
| Prueba 1 encuentra 0x3D | Cambiar `DIR_OLED` a `0x3D` en las pruebas 2 y 5 |
| Prueba 2: pantalla negra | Dirección equivocada, o el módulo es SH1106 y no SSD1306 |
| Prueba 3: una tecla nunca aparece | Diodo al revés, soldadura fría o switch sin continuidad |
| Prueba 3: una fila o columna entera muerta | El cable de esa fila o columna hasta el header |
| Prueba 3: dos teclas aparecen juntas | Puente de soldadura entre filas o entre columnas vecinas |
| Prueba 3: aparece una tecla fantasma en la "L" | Un diodo puenteado o en corto |
| Prueba 4: sin respuesta a AT con el LED parpadeando | TXD y RXD cruzados al revés, divisor mal armado (medir 3,3 V en RXD), o módulo a otros baudios |
| El sketch no sube | Puerto equivocado o falta el driver del CH340 |

## Sketch 06: teclado con mascota

`06_mascota` es la prueba integrada más una mascota de 48×48 píxeles en la
OLED. Parpadea sola, salta al presionar una tecla y se duerme tras 30 s sin
actividad.

Para cambiar el dibujo, edita `mascota_cuadros.txt` (`#` = píxel encendido,
`.` = apagado) y corre `python generar_mascota.py` dentro de la carpeta.
Eso regenera `mascota.h`.

## Sketch 07: LED infrarrojo

`07_led_ir_blink` prende y apaga el LED IR de D12 una vez por segundo, junto
con el LED de la placa (D13). El infrarrojo no se ve a simple vista, pero sí
con la cámara del celular (la frontal suele verlo mejor).

| Lo que se ve | Qué significa |
|---|---|
| Un punto morado que parpadea en la cámara | El LED IR y su cableado están bien |
| Parpadea el LED de la placa, pero en la cámara nada | El LED IR está al revés (la pata larga va hacia la resistencia y D12), mal soldado, o no es el emisor: el emisor suele ser transparente; el negro de los kits es el receptor o un fotodiodo |
| Tampoco parpadea el LED de la placa | El sketch no se cargó |

Después de la prueba hay que volver a cargar el firmware del teclado
(`firmware/mk16_v2`).
