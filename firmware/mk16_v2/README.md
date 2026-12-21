# MK-16: firmware del teclado custom

> **`mk16_v2` es el firmware principal.** La carpeta `mk16`, con el capibara
> como única mascota, quedó en la historia de git: etiqueta `mascota-capibara`
> (2.4.0). El capibara sigue disponible acá como mascota elegible.

Firmware para el teclado de 16 teclas: Arduino Uno, matriz 4×4 con diodos,
OLED SSD1306 128×64 y Bluetooth HC-06.

Desde la **v2.0.0** el teclado es parte del home-lab: le habla **directo al
servidor** (el Mac mini, en la misma pieza) en los dos sentidos, por el cable
USB o por Bluetooth. Manda las teclas, y recibe qué hace cada una, la hora, qué está
encendido y el resultado de cada acción. El lado del servidor está en el repo
`homelab`, carpeta `teclado/` (puente `teclado_mk16.py` y mapa `teclado.toml`).

## Qué hace

- **Pantalla principal:** barra con el **modo de teclas** que manda el servidor
  (*Casa*, *Media*; sin servidor, el nombre del equipo), la **hora del
  servidor** y el estado del enlace (cruz si no hay servidor). Debajo, desde
  la v2.8, **las 16 teclas del modo actual** siempre a la vista, en letra
  chica con cada etiqueta en su lugar: tres filas de cuatro y, desde la
  v2.8.1, la última fila dibujada como lo que es, una **cruceta** de flechas
  (↑ arriba, ← ↓ → debajo, a la derecha). En video inverso las
  **activas** (lo que manejan está prendido) y la que se está apretando. Así
  se ve en todo momento en qué modo se está y qué hace cada tecla. Abajo, la
  barra de mantener y una línea que muestra el contador histórico o, por 3 s,
  el **resultado de la última acción** que manda el servidor (*Pieza ON*).
  Hasta la v2.7 aquí iban la última tecla en grande y la mascota, que ahora
  vive solo en el salvapantallas.
- **Cuenta regresiva** (v2.1): el servidor manda los segundos una vez y el
  teclado cuenta con su propio reloj en la línea inferior (*PC 0:19*). La usa
  el apagado del PC.
- **Mantener:** las teclas con acción al mantener muestran una barra de
  progreso a la izquierda de la ↑; a los 0,6 s se dispara.
- **ESC es del teclado** y no se envía como tecla. **Tocarla sola** manda
  `F,00` y el servidor decide qué hace (hoy, cambiar de modo). **Mantenerla**
  muestra el **mapa** mientras se sostiene: la pantalla entera como grilla 4×4
  con la etiqueta de cada tecla en su lugar, en video inverso las activas. A
  los 3 s pasa a los **datos del equipo**: pulsaciones, tiempo encendido,
  enlace, hora, crc del mapa y líneas descartadas.
- **Combinaciones** (v2.2, en cualquier orden desde la v2.3, medio segundo
  desde la v2.5): con ESC apretada, las demás teclas no se envían como
  teclas. Si ESC y otra quedan apretadas juntas medio segundo (una barra
  muestra el avance), se manda `F,<id>` y el servidor decide qué hace. Si la
  otra tecla llegó antes que la ESC, se le manda su "soltada" para que el
  servidor corte cualquier repetición.
- **Mapa de teclas en EEPROM:** lo decide el servidor y queda guardado, así el
  mapa se ve aunque el teclado arranque sin enlace.
- **Infrarrojo** (v2.4): receptor de 38 kHz en D11 y LED IR en D12, con
  IRremote limitado a Samsung, NEC y, desde la v2.7, Sony (los dos monitores
  de la pieza). Emite lo que pide el servidor (`R`) y le avisa cada código
  que recibe (`X`); las repeticiones de un botón mantenido no se mandan.
- **Cable USB al Mac mini** (v2.7): el servidor le habla por USB y, mientras
  lo haga, el Bluetooth calla (ver abajo). Por ahí también se flashea, desde
  el servidor.
- **Alertas** del servidor: despiertan la pantalla y quedan en video inverso
  hasta la próxima tecla.
- Contador histórico de pulsaciones, guardado en la EEPROM.
- **Mascota elegible** al compilar (ver abajo): una colonia de amebas que
  vive el Juego de la Vida de Conway, o el capibara. Desde la v2.6 **reacciona
  a la casa**: se agita cuando se prende una luz, se asusta con una alerta y
  duerme con la tele apagada o de noche.
- **Snake** (v2.6): un juego a pantalla completa que corre entero en el
  teclado. Lo abre el servidor con `J,snake` (hoy, ESC + → en Media); ver
  abajo.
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
| Una luz que se prende (`V,L`) | nace un *glider* y seis jóvenes, y 4 s de generaciones rápidas | salta |
| Una alerta (`A`) | todas se encogen a jóvenes | salta |
| La casa duerme (`H`, último campo) | generaciones cada 2,5 s, una sola nueva cada 10 s, las maduras no palpitan | se duerme a los 3 s sin teclas, no a los 30 |
| Vista principal | no aparece desde la v2.8: ahí va la grilla de teclas | no aparece desde la v2.8 |
| Salvapantallas | el mundo entero | el dibujo, centrado |
| Flash / RAM (v2.7.0) | 29,4 KB / 1513 B | 30,5 KB / 1486 B |

Todo lo demás —pantalla, vistas, protocolo, infrarrojo— es igual con las dos,
porque las dos le ofrecen lo mismo a la pantalla: el dibujo de cualquier tile
de 8×8 (`tile()`), si cambió desde la última vez (`huboCambio()`) y la pose de
la presentación; y al programa, las reacciones a la casa (`agitar()`,
`asustar()`, `dormir()`). Por eso una mascota nueva es un `mascota_<nombre>.h`
con esas funciones y una línea más en `mascota.h`.

La casa duerme cuando el servidor sabe que la tele está apagada o es la hora
de dormir de `[pantalla] noche` en `teclado.toml`. Una luz cuenta solo si está
en `[luces]` y si el cambio es en vivo: los estados retenidos que llegan al
reconectar al broker no agitan a nadie.

## El snake

Cancha de 32 × 16 celdas de 4 × 4 px: la pantalla entera. Se maneja con las
flechas (teclas 12 a 15: ↑ ← ↓ →, `TECLA_ARRIBA`... en `config.h`), la
viborita atraviesa los bordes y se pierde al chocar con el propio cuerpo. Cada
manzana suma un punto y le quita 3 ms al paso (de 220 ms a 90 ms como
máximo). Al perder muestra los puntos y el récord, guardado en la EEPROM
(direcciones 100–103); una flecha empieza otra partida, pero recién a los
0,8 s, para que la flecha que se venía apretando no se salte los puntos.
**ESC sale.**

Mientras se juega:

- **Ninguna tecla sale del teclado**: ni `K`, ni `M`, ni combinaciones. Las
  flechas de Media mandan flechas al PC; jugando, no.
- La ESC con que se sale no manda `F,00` al soltarla (no cambia de modo) ni
  muestra el mapa si se mantiene.
- La pantalla no se atenúa; con el juego terminado, sí.
- Una **alerta** o la **cuenta del apagado del PC** cierran el juego: la tecla
  que cancela el apagado en Media es ↓.

El cuerpo no se guarda como lista de posiciones (512 celdas × 2 bytes no
caben en 2 KB de RAM): cada celda tiene 1 bit de ocupada y 2 bits con la
dirección hacia el segmento siguiente, y la cola sigue esas direcciones. Son
192 bytes. Como la OLED va sin framebuffer, cada celda que cambia redibuja el
tile de 8 × 8 que la contiene, armado desde la cancha. Para hacerle lugar, la
grilla de las amebas pasó a 2 bits por celda (de 256 B a 32 B).

## Protocolo

Texto, una línea por mensaje. Entra por Bluetooth (9600 baudios) **y** por
USB (115200); por USB se puede probar todo con un monitor serie, y es como
habla con el servidor desde el 13-10-2026.

**Con el USB hablando, el Bluetooth calla.** Lo que el teclado manda va
siempre por USB, y por Bluetooth solo si por USB no llegó ninguna línea
válida en `T_SIN_ENLACE` (15 s). No es ahorro: cada byte que `SoftwareSerial`
transmite apaga las interrupciones ~1 ms, y en ese rato el puerto USB, que a
115200 recibe 11 bytes por milisegundo, pierde lo que llega. La pantalla de
datos dice por cuál está: `Enlace usb` o `bt`.

Del teclado al servidor:

| Línea | Significado |
|---|---|
| `I,<nombre>,<versión>,<crc>` | Al arrancar, con el crc del mapa que tiene |
| `K,<id>,<1 o 0>,<etiqueta>` | Tecla presionada (1) o soltada (0) |
| `M,<id>` | Tecla mantenida 0,6 s (solo si el mapa le da acción al mantener o repetir) |
| `F,<id>` | ESC + tecla mantenidas medio segundo: combinación (esa tecla no se mandó como `K`). `F,00`: ESC sola, tocada |
| `X,<S\|N\|Y>,<dirección>,<comando>[,<bits>]` | Código infrarrojo recibido, en hex. Y = Sony (la S ya era Samsung), con los bits de su trama: 12, 15 o 20 |
| `S,<pulsaciones>,<errores>` | Estadísticas: al arrancar y cada minuto (HA las muestra como sensores) |
| `?` | El crc del mapa no coincide con el del servidor: que lo reenvíe |

Del servidor al teclado, cada línea terminada en `*` y el XOR de sus bytes en
hexadecimal (como NMEA). Las que no cierran se descartan:

| Línea | Significado |
|---|---|
| `H,<HH:MM>,<crc>,<activas>[,<duerme>]` | Latido cada 5 s: hora, crc del mapa, máscara de teclas activas (hex) y, desde la v2.6, si la casa duerme (`1`). Sin el último campo, despierta |
| `L,<id>,<banderas>,<etiqueta>` | Una tecla del mapa. Banderas: 1 = mantener, 2 = repetir |
| `T,<texto>` | Aviso breve (10 caracteres) en la línea inferior |
| `A,<texto>` | Alerta: despierta la pantalla y se queda hasta la próxima tecla |
| `B,<contraste>` | Contraste de la pantalla activa, 0 a 255 |
| `N,<nombre>` | Modo de teclas, para la barra (hasta 8 caracteres) |
| `C,<segundos>,<texto>` | Cuenta regresiva en la línea inferior; `C,0,` la corta |
| `P,` | "¿Estás ahí?": el teclado contesta con `S` en el acto (v2.3) |
| `R,<S\|N\|Y>,<dirección>,<comando>,<repeticiones>[,<bits>]` | Emitir un código infrarrojo (v2.4). Sony desde la v2.7, con sus bits (12 si no van) |
| `J,<juego>` | Abrir un juego; hoy solo `snake` (v2.6) |
| `V,L` | Se prendió una luz: la mascota se agita (v2.6) |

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
| `mk16_v2.ino` | Programa principal: teclas, mensajes del servidor, vistas y reposo |
| `config.h` | Nombre, versión, pines y tiempos |
| `teclas.h` | Mapa de teclas: etiquetas y banderas, crc y EEPROM |
| `matriz.h` | Escaneo y antirrebote de la matriz |
| `enlace.h` | Recepción de líneas con checksum |
| `infrarrojo.h` | Configuración de IRremote: pines y protocolos |
| `mascota.h` | Elige la mascota según `config.h` |
| `mascota_amebas.h` | La colonia de amebas (Juego de la Vida) y sus dibujos |
| `mascota_capibara.h` | El capibara |
| `juego_snake.h` | El snake |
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

**Desde el servidor**, que es donde está enchufado: se compila en el PC y se
carga con `flashear_mk16.sh` (repo `homelab`, carpeta `teclado/`), que para
el puente mientras avrdude usa el puerto:

```bash
arduino-cli compile -b arduino:avr:uno --output-dir build mk16_v2
scp build/mk16_v2.ino.hex homelab:/tmp/
ssh homelab homelab/flashear_mk16.sh /tmp/mk16_v2.ino.hex
```

Enchufado a un PC, compilar y subir de una (el puerto cambia según dónde se
enchufe):

```bash
arduino-cli compile -b arduino:avr:uno -u -p /dev/ttyACM0 mk16_v2
# Uno original: /dev/ttyACM0 · clon con CH340: /dev/ttyUSB0 (mira con: ls /dev/tty{ACM,USB}*)
```

La v2.7.0 con amebas ocupa 29,4 KB de 31,5 KB de flash (93 %) y 1513 B de
2048 B de RAM; quedan ~535 B para la pila, que alcanzan. Sony costó 620 B de
flash. El snake (192 B de RAM) entró en la 2.6.0 sin subir la RAM porque la
grilla de las amebas pasó a 2 bits por celda y la de la generación siguiente
vive en la pila solo mientras se calcula. Los textos fijos del snake van desde
la flash por lo mismo (como literales, eran 42 B de RAM), y `letraProtocolo`
usa `if` y no `switch`, que salía como una tabla de 21 B en la RAM.

La mascota que no se elige no ocupa nada: solo se compila la de `config.h`.
Sacar el capibara del código no libera memoria.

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
| LED IR, por un transistor S9018 (base con 1 kΩ; LED y 180 Ω ½ W desde Vin al colector) | D12 |

El HC-06 está emparejado con el servidor (PIN 1234). Mientras el servidor lo
tiene tomado, no acepta otra conexión: para probarlo desde el celular hay que
parar el servicio `homelab-teclado`.
