# MK-16: firmware del teclado custom

Firmware para el teclado de 16 teclas: Arduino Uno, matriz 4×4 con diodos,
OLED SSD1306 128×64 y Bluetooth HC-06.

## Qué hace

- Pantalla de arranque con nombre y versión.
- Barra de estado con el nombre del dispositivo y un icono de enlace que
  destella cada vez que se transmite una tecla.
- Muestra la última tecla en grande; la caja se llena mientras está presionada.
- Contador histórico de pulsaciones, guardado en la EEPROM.
- Mascota animada: respira, parpadea, salta al presionar y se duerme tras
  30 s sin teclas.
- Ahorro de pantalla: atenúa a los 30 s y apaga a los 5 min. Cualquier tecla
  la despierta.
- Envía cada evento por USB (115200 baudios) y por Bluetooth (9600 baudios).

## Protocolo

Texto, una línea por evento, campos separados por comas.

| Línea | Significado |
|---|---|
| `I,<nombre>,<versión>` | Se envía una vez al arrancar |
| `K,<id>,<1 o 0>,<etiqueta>` | Tecla presionada (1) o soltada (0) |

`id` va de `00` a `15` y vale `fila × 4 + columna`, contando desde la esquina
superior izquierda. Ejemplo: `K,00,1,ESC`.

## Archivos

| Archivo | Contenido |
|---|---|
| `mk16.ino` | Programa principal: une los módulos y maneja reposo y contador |
| `config.h` | Nombre, versión, pines y tiempos |
| `teclas.h` | Etiquetas de las 16 teclas |
| `matriz.h` | Escaneo y antirrebote de la matriz |
| `mascota.h` | Comportamiento de la mascota |
| `pantalla.h` | Todo lo que se dibuja en la OLED |
| `graficos.h` | Mascota e iconos, generado desde `graficos/` |

## Cómo personalizarlo

- **Nombre y versión:** `NOMBRE_DISPOSITIVO` y `VERSION_FIRMWARE` en
  `config.h`. El nombre admite hasta 8 caracteres.
- **Etiquetas de las teclas:** la tabla de `teclas.h`, hasta 3 caracteres
  cada una.
- **Tiempos:** las constantes `T_...` de `config.h`.
- **Dibujos:** edita `graficos/mascota_cuadros.txt` o `graficos/iconos.txt`
  (`#` = píxel encendido, `.` = apagado) y corre
  `python generar_graficos.py` dentro de `graficos/`.

## Compilación

IDE de Arduino, placa Arduino Uno. Requiere la librería **U8g2** (de oliver).
`Wire`, `EEPROM` y `SoftwareSerial` vienen con el núcleo AVR.

## Conexionado

| Señal | Pin del Uno |
|---|---|
| Columnas C0–C3 (cátodos) | D2–D5 |
| Filas F0, F1, F2, F3 | A0, A1, A3, A2 |
| HC-06 TXD | D6 |
| HC-06 RXD (divisor 1 kΩ / 2 kΩ) | D7 |
| OLED SDA / SCL | A4 / A5 |
