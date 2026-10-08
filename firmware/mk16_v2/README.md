# MK-16: firmware del teclado custom

> **`mk16_v2` es el firmware principal.** La carpeta `mk16`, con el capibara
> como única mascota, quedó en la historia de git: etiqueta `mascota-capibara`
> (2.4.0). El capibara sigue disponible acá como mascota elegible.

Firmware para el teclado de 16 teclas: Arduino Uno, matriz 4×4 con diodos,
OLED SSD1306 128×64 y Bluetooth HC-06.

Desde la **v2.0.0** el teclado es parte del home-lab: le habla **directo al
servidor** (el Mac mini, en la misma pieza) por Bluetooth y en los dos
sentidos. Manda las teclas, y recibe qué hace cada una, la hora, qué está
encendido y el resultado de cada acción. El lado del servidor está en el repo
`homelab`, carpeta `teclado/` (puente `teclado_mk16.py` y mapa `teclado.toml`).

## Qué hace

- **Pantalla principal:** barra con el **modo de teclas** que manda el servidor
  (*Casa*, *Media*; sin servidor, el nombre del equipo), la **hora del
  servidor** y el estado del enlace (cruz si no hay servidor). Abajo, la última tecla en grande,
  la mascota y una línea que muestra el contador histórico o, por 3 s, el
  **resultado de la última acción** que manda el servidor (*Pieza ON*).
- **Cuenta regresiva** (v2.1): el servidor manda los segundos una vez y el
  teclado cuenta con su propio reloj en la línea inferior (*PC 0:19*). La usa
  el apagado del PC.
- **Mantener:** las teclas con acción al mantener muestran una barra de
  progreso bajo la caja; a los 0,6 s se dispara y la caja se llena.
- **ESC es del teclado** y no se envía. Tocarla alterna con el **mapa**: la
  pantalla entera como grilla 4×4 con la etiqueta de cada tecla en su lugar,
  en video inverso las que tienen su luz encendida. Mantenerla sola muestra
  los **datos del equipo**: pulsaciones, tiempo encendido, enlace, hora, crc
  del mapa y líneas descartadas.
- **Combinaciones** (v2.2, en cualquier orden desde la v2.3): con ESC
  apretada, las demás teclas no se envían como teclas. Si ESC y otra quedan
  apretadas juntas 1 s (una barra muestra el avance), se manda `F,<id>` y el
  servidor decide qué hace. ESC + Bloq Num alterna entre Casa y Media. Si la
  otra tecla llegó antes que la ESC, se le manda su "soltada" para que el
  servidor corte cualquier repetición.
- **Mapa de teclas en EEPROM:** lo decide el servidor y queda guardado, así el
  mapa se ve aunque el teclado arranque sin enlace.
- **Infrarrojo** (v2.4): receptor de 38 kHz en D11 y LED IR en D12, con
  IRremote limitado a Samsung y NEC. Emite lo que pide el servidor (`R`) y le
  avisa cada código que recibe (`X`); las repeticiones de un botón mantenido
  no se mandan.
- **Alertas** del servidor: despiertan la pantalla y quedan en video inverso
  hasta la próxima tecla.
- Contador histórico de pulsaciones, guardado en la EEPROM.
- **Mascota elegible** al compilar (ver abajo): una colonia de amebas que
  vive el Juego de la Vida de Conway, o el capibara.
- **Salvapantallas:** al entrar en reposo, la mascota pasa a pantalla
  completa; cualquier tecla, aviso o alerta vuelve a la vista principal.
- Ahorro de pantalla: atenúa a los 30 s sin actividad y apaga a los 5 min.
  Cualquier tecla, aviso o alerta la despierta. El contraste lo ajusta el
  servidor (de noche lo baja).

## La mascota

Se elige con **una línea de `config.h`**:

```cpp
#define MASCOTA_AMEBAS      // o MASCOTA_CAPIBARA
```

| | Amebas | Capibara |
|---|---|---|
| Qué hace | Juego de la Vida en un mundo de 16×8: cada tecla siembra una ameba, y si la colonia se extingue o se estanca, llega un *glider*. Las maduras palpitan | Respira, parpadea, salta al presionar una tecla y se duerme tras 30 s sin teclas |
| Vista principal | el rincón 6×6 del mundo | su dibujo de 48×48 |
| Salvapantallas | el mundo entero | el dibujo, centrado |
| Flash / RAM | 26,9 KB / 1486 B | 28,2 KB / 1240 B |

Todo lo demás —pantalla, vistas, protocolo, infrarrojo— es igual con las dos,
porque las dos le ofrecen lo mismo a la pantalla: el dibujo de cualquier tile
de 8×8 (`tile()`), si cambió desde la última vez (`huboCambio()`) y la pose de
la presentación. Por eso una mascota nueva es un `mascota_<nombre>.h` con esas
funciones y una línea más en `mascota.h`.

## Protocolo

Texto, una línea por mensaje. Sale y entra por Bluetooth (9600 baudios) **y**
por USB (115200): por USB se puede probar todo con un monitor serie, o
enchufarlo por cable al servidor.

Del teclado al servidor:

| Línea | Significado |
|---|---|
| `I,<nombre>,<versión>,<crc>` | Al arrancar, con el crc del mapa que tiene |
| `K,<id>,<1 o 0>,<etiqueta>` | Tecla presionada (1) o soltada (0) |
| `M,<id>` | Tecla mantenida 0,6 s (solo si el mapa le da acción al mantener o repetir) |
| `F,<id>` | ESC + tecla mantenidas 1 s: combinación. Esa tecla no se mandó como `K` |
| `X,<S\|N>,<dirección>,<comando>` | Código infrarrojo recibido, en hex |
| `S,<pulsaciones>,<errores>` | Estadísticas: al arrancar y cada minuto (HA las muestra como sensores) |
| `?` | El crc del mapa no coincide con el del servidor: que lo reenvíe |

Del servidor al teclado, cada línea terminada en `*` y el XOR de sus bytes en
hexadecimal (como NMEA). Las que no cierran se descartan:

| Línea | Significado |
|---|---|
| `H,<HH:MM>,<crc>,<activas>` | Latido cada 5 s: hora, crc del mapa y máscara de teclas activas (hex) |
| `L,<id>,<banderas>,<etiqueta>` | Una tecla del mapa. Banderas: 1 = mantener, 2 = repetir |
| `T,<texto>` | Aviso breve (10 caracteres) en la línea inferior |
| `A,<texto>` | Alerta: despierta la pantalla y se queda hasta la próxima tecla |
| `B,<contraste>` | Contraste de la pantalla activa, 0 a 255 |
| `N,<nombre>` | Modo de teclas, para la barra (hasta 8 caracteres) |
| `C,<segundos>,<texto>` | Cuenta regresiva en la línea inferior; `C,0,` la corta |
| `P,` | "¿Estás ahí?": el teclado contesta con `S` en el acto (v2.3) |
| `R,<S\|N>,<dirección>,<comando>,<repeticiones>` | Emitir un código infrarrojo (v2.4) |

`id` va de `00` a `15` y vale `fila × 4 + columna`, contando desde la esquina
superior izquierda. Ejemplo: `K,05,1,PEL`. Sin latidos durante 15 s el
teclado se da por desconectado.

El **checksum** existe porque `SoftwareSerial` apaga las interrupciones
mientras transmite: un byte que llega justo cuando se envía una tecla se
corrompe. Todo lo que manda el servidor es estado y se repite en el próximo
latido, así que una línea perdida se arregla sola.

El **crc del mapa** es un CRC-8 (polinomio 0x07) de las teclas 1 a 15: la
bandera y la etiqueta rellena con ceros a 3 bytes. El servidor calcula lo
mismo (`crc_mapa()` en `teclado_mk16.py`).

## Archivos

| Archivo | Contenido |
|---|---|
| `mk16.ino` | Programa principal: teclas, mensajes del servidor, vistas y reposo |
| `config.h` | Nombre, versión, pines y tiempos |
| `teclas.h` | Mapa de teclas: etiquetas y banderas, crc y EEPROM |
| `matriz.h` | Escaneo y antirrebote de la matriz |
| `enlace.h` | Recepción de líneas con checksum |
| `infrarrojo.h` | Configuración de IRremote: pines y protocolos |
| `mascota.h` | Elige la mascota según `config.h` |
| `mascota_amebas.h` | La colonia de amebas (Juego de la Vida) y sus dibujos |
| `mascota_capibara.h` | El capibara |
| `pantalla.h` | Todo lo que se dibuja en la OLED |
| `graficos.h` | Iconos, generado desde `graficos/` |
| `graficos_capibara.h` | Cuadros del capibara, generado desde `graficos/` |

## Cómo personalizarlo

- **Qué hace cada tecla y su etiqueta:** en el servidor, `teclado.toml` del
  repo `homelab`. Se recarga solo; no hace falta reflashear.
- **Nombre y versión:** `NOMBRE_DISPOSITIVO` y `VERSION_FIRMWARE` en
  `config.h`. El nombre admite hasta 8 caracteres.
- **Tiempos:** las constantes `T_...` de `config.h` (mantener, combinación,
  aviso, reposo).
- **Etiquetas de fábrica** (antes del primer mapa): `ETIQUETAS_FABRICA` en
  `teclas.h`, hasta 3 caracteres.
- **Mascota:** `MASCOTA_AMEBAS` o `MASCOTA_CAPIBARA` en `config.h`.
- **Dibujos:** los íconos y el capibara se editan en `graficos/iconos.txt` y
  `graficos/mascota_cuadros.txt` (`#` = píxel encendido, `.` = apagado) y se
  regeneran con `python generar_graficos.py` dentro de `graficos/`. Los de las
  amebas son cuatro tiles a mano en `mascota_amebas.h`.

## Compilación

IDE de Arduino, placa Arduino Uno. Requiere las librerías **U8g2** (de oliver)
e **IRremote** 4.x (de Armin Joachimsmeyer).
`Wire`, `EEPROM` y `SoftwareSerial` vienen con el núcleo AVR.

Con `arduino-cli`, desde la carpeta `firmware`:

```bash
arduino-cli compile -b arduino:avr:uno mk16_v2
```

Compilar y subir de una (el puerto cambia según dónde se enchufe):

```bash
arduino-cli compile -b arduino:avr:uno -u -p COM3 mk16_v2
```

La v2.4.0 con amebas ocupa 26,9 KB de 31,5 KB de flash (83 %) y 1486 B de
2048 B de RAM: las dos grillas de la colonia son 256 B. Quedan ~560 B para la
pila, que alcanzan; si la RAM aprieta, las grillas caben en 64 B guardando 2
bits por celda.

Tiene infrarrojo y aun así ocupa menos que la 2.3.0: la etiqueta grande pasó
de una fuente propia (`courB18`, 4,5 KB) a la fuente chica dibujada al doble
con `draw2x2String`, que no cuesta nada. Los dos límites ya importan: las
cadenas fijas van con `F()` / `PSTR()`, la OLED se maneja sin framebuffer, y
los números se leen con parsers propios (`leerHex`, `leerDecimal`) porque
`strtoul` y `strtol` pesaban medio KB cada uno.

## Conexionado

| Señal | Pin del Uno |
|---|---|
| Columnas C0–C3 (cátodos) | D2–D5 |
| Filas F0, F1, F2, F3 | A0, A1, A3, A2 |
| HC-06 TXD | D6 |
| HC-06 RXD (divisor 1 kΩ / 2 kΩ) | D7 |
| OLED SDA / SCL | A4 / A5 |
| Receptor IR (salida) | D11 |
| LED IR (con 220 Ω en serie) | D12 |

El HC-06 está emparejado con el servidor (PIN 1234). Mientras el servidor lo
tiene tomado, no acepta otra conexión: para probarlo desde el celular hay que
parar el servicio `homelab-teclado`.
