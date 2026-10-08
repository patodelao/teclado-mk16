/*
  MK-16 - Teclado de 16 teclas con OLED y Bluetooth
  Arduino Uno + matriz 4x4 con diodos + SSD1306 128x64 + HC-06

  Le habla directo al servidor del home-lab (el Mac mini) por Bluetooth, en
  los dos sentidos: manda las teclas y recibe el mapa de teclas, la hora, el
  estado de lo que controla cada tecla, avisos y alertas. Ver README.md.

  Archivos:
      config.h     identidad, pines y tiempos
      teclas.h     mapa de teclas: etiquetas y banderas, en EEPROM
      matriz.h     escaneo y antirrebote
      enlace.h     lineas del servidor con checksum
      infrarrojo.h receptor y LED IR (IRremote, Samsung y NEC)
      mascota.h    comportamiento de la mascota
      pantalla.h   interfaz de la OLED
      graficos.h   mascota e iconos (generado desde graficos/)

  Del teclado al servidor (USB a 115200 y Bluetooth a 9600, una linea cada uno):
      I,<nombre>,<version>,<crc>    al arrancar
      K,<id>,<1|0>,<etiqueta>       tecla presionada (1) o soltada (0)
      M,<id>                        tecla mantenida (solo si tiene accion)
      F,<id>                        ESC + otra tecla mantenidas 1 s (combinacion)
      X,<S|N>,<direccion>,<comando> codigo infrarrojo recibido (hex)
      S,<pulsaciones>,<errores>     estadisticas, cada minuto
      ?                             el mapa no coincide: pide que lo reenvie
  id = fila * 4 + columna, de 00 a 15. La tecla 00 (ESC) no se envia: es del
  teclado, y con ella apretada las demas forman combinaciones (F) en vez de
  mandarse como teclas.

  Del servidor al teclado, cada una terminada en *<XOR en hex>:
      H,<HH:MM>,<crc>,<activas>     latido cada 5 s
      L,<id>,<banderas>,<etiqueta>  una tecla del mapa
      T,<texto>                     aviso breve en la linea inferior
      A,<texto>                     alerta: despierta la pantalla y se queda
      B,<contraste>                 contraste de la pantalla activa
      N,<nombre>                    modo de teclas, en la barra (8 letras)
      C,<segundos>,<texto>          cuenta regresiva en la linea inferior
      P,                            "estas ahi?": el teclado contesta con S
      R,<S|N>,<direccion>,<comando>,<repeticiones>   emitir un codigo infrarrojo

  Librerias: U8g2 (de oliver) e IRremote (Armin Joachimsmeyer, 4.x). Wire,
  EEPROM y SoftwareSerial vienen con el nucleo AVR.
*/

#include <Wire.h>
#include <EEPROM.h>
#include <SoftwareSerial.h>
#include <U8x8lib.h>

#include "config.h"
#include "teclas.h"
#include "graficos.h"
#include "matriz.h"
#include "enlace.h"
#include "infrarrojo.h"
#include "mascota.h"
#include "pantalla.h"

SoftwareSerial bt(cfg::PIN_BT_RX, cfg::PIN_BT_TX);
Matriz   matriz;
Mapa     mapa;
Mascota  mascota;
Pantalla pantalla;
Receptor rxBt, rxUsb;

// Todo lo que el teclado envia sale por los dos lados: el servidor escucha
// por Bluetooth, y por USB se puede mirar (o enchufarlo por cable al Mac).
Print *const SALIDAS[] = {&Serial, &bt};

// ---------- Estado de la aplicacion ----------

enum : uint8_t { PANTALLA_ACTIVA, PANTALLA_ATENUADA, PANTALLA_APAGADA };
enum : uint8_t { VISTA_PRINCIPAL, VISTA_MAPA, VISTA_INFO };
enum : uint8_t { LINEA_CONTADOR, LINEA_CUENTA, LINEA_AVISO, LINEA_ALERTA };

const uint8_t NINGUNA = 255;

uint8_t  estadoPantalla = PANTALLA_ACTIVA;
uint8_t  vista = VISTA_PRINCIPAL;
uint8_t  vistaAntesInfo = VISTA_PRINCIPAL;
uint8_t  lineaMostrada = LINEA_CONTADOR;
uint8_t  cuadroMostrado = NINGUNA;   // la mascota aun no se dibujo
uint32_t tActividad = 0;             // ultima tecla, aviso o alerta
uint32_t tInfo = 0;                  // ultimo refresco de la vista info
uint32_t tEstadisticas = 0;          // ultimo S enviado

uint32_t pulsaciones = 0;            // total historico de teclas presionadas
uint32_t pulsacionesGuardadas = 0;   // valor que hay en la EEPROM

uint16_t mantenidas = 0;             // ya pasaron a "mantener" en esta pulsacion
uint8_t  teclaProgreso = NINGUNA;    // la que llena la barra de progreso
uint16_t duracionProgreso = cfg::T_MANTENER;   // lo que tarda en llenarse
uint16_t enCombinacion = 0;          // apretadas con ESC: no se envian como teclas
uint16_t combinadas = 0;             // combinaciones ya enviadas en esta pulsacion
bool     escModificadora = false;    // en esta pulsacion, ESC armo una combinacion

// Lo que cuenta el servidor
bool     enlazado = false;
bool     huboLatido = false;
uint32_t tLatido = 0;                // ultima linea valida del servidor
uint32_t tPedidoMapa = 0;
char     hora[6] = "--:--";
uint16_t activas = 0;                // teclas cuyo objetivo esta encendido
char     aviso[LARGO_TEXTO + 1] = "";
bool     hayAviso = false;
uint32_t tAviso = 0;
char     alerta[LARGO_TEXTO + 1] = "";
char     modo[9] = NOMBRE_DISPOSITIVO;   // lo que va en la barra
// Cuenta regresiva: la lleva el teclado con su propio reloj, asi el
// servidor manda una sola linea y no una por segundo.
bool     hayCuenta = false;
uint32_t tFinCuenta = 0;
uint32_t segundosDibujados = 0;
char     textoCuenta[5] = "";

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

// ---------- Hacia el servidor ----------

void imprimirId(Print &salida, uint8_t id) {
  if (id < 10) salida.print('0');
  salida.print(id);
}

void imprimirHex2(Print &salida, uint8_t valor) {
  if (valor < 0x10) salida.print('0');
  salida.print(valor, HEX);
}

void enviarIdentidad() {
  for (Print *s : SALIDAS) {
    s->print(F("I," NOMBRE_DISPOSITIVO "," VERSION_FIRMWARE ","));
    imprimirHex2(*s, mapa.crc());
    s->println();
  }
}

void enviarTecla(uint8_t id, bool presionada) {
  for (Print *s : SALIDAS) {
    s->print(F("K,"));
    imprimirId(*s, id);
    s->print(presionada ? F(",1,") : F(",0,"));
    s->println(mapa.etiqueta(id));
  }
  pantalla.destellarEnlace(millis());
}

void enviarMantener(uint8_t id) {
  for (Print *s : SALIDAS) {
    s->print(F("M,"));
    imprimirId(*s, id);
    s->println();
  }
  pantalla.destellarEnlace(millis());
}

void enviarEstadisticas(uint32_t ahora) {
  tEstadisticas = ahora;
  for (Print *s : SALIDAS) {
    s->print(F("S,"));
    s->print(pulsaciones);
    s->print(',');
    s->println(rxBt.errores() + rxUsb.errores());
  }
}

void enviarCombinacion(uint8_t id) {
  for (Print *s : SALIDAS) {
    s->print(F("F,"));
    imprimirId(*s, id);
    s->println();
  }
  pantalla.destellarEnlace(millis());
}

void enviarInfrarrojo(char protocolo, uint16_t direccion, uint16_t comando) {
  for (Print *s : SALIDAS) {
    s->print(F("X,"));
    s->print(protocolo);
    s->print(',');
    imprimirHex2(*s, direccion >> 8);
    imprimirHex2(*s, direccion & 0xFF);
    s->print(',');
    if (comando > 0xFF) imprimirHex2(*s, comando >> 8);
    imprimirHex2(*s, comando & 0xFF);
    s->println();
  }
  pantalla.destellarEnlace(millis());
}

void pedirMapa(uint32_t ahora) {
  tPedidoMapa = ahora;
  for (Print *s : SALIDAS) s->println('?');
}

// ---------- Vistas ----------

uint32_t segundosCuenta(uint32_t ahora) {
  const int32_t ms = (int32_t)(tFinCuenta - ahora);
  return ms > 0 ? (ms + 999) / 1000 : 0;
}

// "PC 12:34", o "PC 1:00:00" desde una hora.
void dibujarCuenta(uint32_t ahora) {
  const uint32_t s = segundosCuenta(ahora);
  char texto[LARGO_TEXTO + 1];
  if (s >= 3600) {
    snprintf_P(texto, sizeof(texto), PSTR("%s %u:%02u:%02u"), textoCuenta,
               (unsigned)(s / 3600), (unsigned)((s / 60) % 60), (unsigned)(s % 60));
  } else {
    snprintf_P(texto, sizeof(texto), PSTR("%s %u:%02u"), textoCuenta,
               (unsigned)(s / 60), (unsigned)(s % 60));
  }
  segundosDibujados = s;
  pantalla.mostrarLinea(texto, false);
}

void dibujarLineaInferior();

void revisarCuenta(uint32_t ahora) {
  if (!hayCuenta) return;
  const uint32_t s = segundosCuenta(ahora);
  if (s == 0) hayCuenta = false;
  if (vista != VISTA_PRINCIPAL) return;
  if (!hayCuenta && lineaMostrada == LINEA_CUENTA) dibujarLineaInferior();
  else if (hayCuenta && lineaMostrada == LINEA_CUENTA && s != segundosDibujados) dibujarCuenta(ahora);
}

void dibujarLineaInferior() {
  if (alerta[0]) {
    lineaMostrada = LINEA_ALERTA;
    pantalla.mostrarLinea(alerta, true);
  } else if (hayAviso) {
    lineaMostrada = LINEA_AVISO;
    pantalla.mostrarLinea(aviso, false);
  } else if (hayCuenta) {
    lineaMostrada = LINEA_CUENTA;
    dibujarCuenta(millis());
  } else {
    lineaMostrada = LINEA_CONTADOR;
    pantalla.mostrarContador(pulsaciones);
  }
}

// En el mapa, la tecla apretada se ve al reves de como esta.
void dibujarCelda(uint8_t id) {
  const bool inversa = ((activas ^ matriz.presionadas()) >> id) & 1;
  pantalla.mostrarCelda(id, mapa.etiqueta(id), inversa);
}

void dibujarInfo(uint32_t ahora) {
  char texto[17];
  const uint32_t s = ahora / 1000;
  tInfo = ahora;

  pantalla.mostrarRenglon(0, " " NOMBRE_DISPOSITIVO "  v" VERSION_FIRMWARE, true);
  snprintf_P(texto, sizeof(texto), PSTR("Teclas  %lu"), (unsigned long)pulsaciones);
  pantalla.mostrarRenglon(2, texto, false);
  snprintf_P(texto, sizeof(texto), PSTR("Encend. %luh %02um"),
             (unsigned long)(s / 3600), (unsigned)((s / 60) % 60));
  pantalla.mostrarRenglon(3, texto, false);
  if (huboLatido) {
    snprintf_P(texto, sizeof(texto), PSTR("Enlace  %s %lus"),
               enlazado ? "ok" : "no", (unsigned long)((ahora - tLatido) / 1000));
  } else {
    strcpy_P(texto, PSTR("Enlace  nunca"));
  }
  pantalla.mostrarRenglon(4, texto, false);
  snprintf_P(texto, sizeof(texto), PSTR("Hora    %s"), hora);
  pantalla.mostrarRenglon(5, texto, false);
  snprintf_P(texto, sizeof(texto), PSTR("Mapa    crc %02X"), mapa.crc());
  pantalla.mostrarRenglon(6, texto, false);
  snprintf_P(texto, sizeof(texto), PSTR("Errores %u"), rxBt.errores() + rxUsb.errores());
  pantalla.mostrarRenglon(7, texto, false);
}

void irA(uint8_t nueva, uint32_t ahora) {
  vista = nueva;
  teclaProgreso = NINGUNA;
  pantalla.limpiar();
  switch (vista) {
    case VISTA_PRINCIPAL:
      pantalla.mostrarBarra(modo);
      pantalla.mostrarHora(hora);
      pantalla.mostrarEnlace(enlazado);
      dibujarLineaInferior();
      cuadroMostrado = NINGUNA;   // el loop vuelve a pintar la mascota
      break;
    case VISTA_MAPA:
      for (uint8_t id = 0; id < cfg::N_TECLAS; id++) dibujarCelda(id);
      break;
    case VISTA_INFO:
      dibujarInfo(ahora);
      break;
  }
}

// ---------- Reposo de la pantalla ----------

void despertarPantalla(uint32_t ahora) {
  tActividad = ahora;
  if (estadoPantalla == PANTALLA_APAGADA) pantalla.apagar(false);
  if (estadoPantalla != PANTALLA_ACTIVA) pantalla.atenuar(false);
  estadoPantalla = PANTALLA_ACTIVA;
}

void gestionarReposo(uint32_t ahora) {
  const uint32_t quieto = ahora - tActividad;
  if (estadoPantalla == PANTALLA_ACTIVA && quieto >= cfg::T_DORMIR) {
    if (vista == VISTA_PRINCIPAL) pantalla.borrarTecla();
    else irA(VISTA_PRINCIPAL, ahora);
    pantalla.atenuar(true);
    guardarContador();
    estadoPantalla = PANTALLA_ATENUADA;
  } else if (estadoPantalla == PANTALLA_ATENUADA && quieto >= cfg::T_APAGAR) {
    pantalla.apagar(true);
    estadoPantalla = PANTALLA_APAGADA;
  }
}

// ---------- Mensajes del servidor ----------

// Corta el campo actual en la proxima coma. Devuelve el siguiente campo, o
// nullptr si no hay mas.
char *siguienteCampo(char *campo) {
  char *coma = strchr(campo, ',');
  if (!coma) return nullptr;
  *coma = '\0';
  return coma + 1;
}

// Numero en hexadecimal, sin el peso de strtoul. Corta en el primer caracter
// que no sea un digito hex.
uint16_t leerHex(const char *texto) {
  uint16_t valor = 0;
  for (;; texto++) {
    const char c = *texto;
    uint8_t digito;
    if (c >= '0' && c <= '9')      digito = c - '0';
    else if (c >= 'A' && c <= 'F') digito = c - 'A' + 10;
    else if (c >= 'a' && c <= 'f') digito = c - 'a' + 10;
    else return valor;
    valor = (valor << 4) | digito;
  }
}

// Numero decimal sin signo, sin el peso de strtol (medio KB de flash).
uint32_t leerDecimal(const char *texto) {
  uint32_t valor = 0;
  for (; *texto >= '0' && *texto <= '9'; texto++) valor = valor * 10 + (*texto - '0');
  return valor;
}

// Texto para la linea inferior: solo ASCII imprimible, que es lo que traen
// las fuentes de la OLED. El servidor ya quita las tildes.
void copiarTexto(char *destino, const char *texto) {
  uint8_t i = 0;
  for (; i < LARGO_TEXTO && texto[i]; i++) {
    destino[i] = (texto[i] >= ' ' && texto[i] <= '~') ? texto[i] : '?';
  }
  destino[i] = '\0';
}

void fijarActivas(uint16_t nuevas) {
  const uint16_t cambiadas = nuevas ^ activas;
  activas = nuevas;
  if (vista != VISTA_MAPA) return;
  for (uint8_t id = 0; id < cfg::N_TECLAS; id++) {
    if ((cambiadas >> id) & 1) dibujarCelda(id);
  }
}

// H,<HH:MM>,<crc>,<activas>
void alLatido(char *hhmm, uint32_t ahora) {
  char *crc = siguienteCampo(hhmm);
  char *act = crc ? siguienteCampo(crc) : nullptr;
  if (!act || strlen(hhmm) != 5) return;

  if (strcmp(hhmm, hora) != 0) {
    strcpy(hora, hhmm);
    if (vista == VISTA_PRINCIPAL) pantalla.mostrarHora(hora);
  }

  // El mapa se guarda recien cuando coincide entero con el del servidor.
  if (leerHex(crc) == mapa.crc()) {
    mapa.guardar();
  } else if (ahora - tPedidoMapa >= cfg::T_PEDIR_MAPA) {
    pedirMapa(ahora);
  }
  fijarActivas(leerHex(act));
}

// L,<id>,<banderas>,<etiqueta>
void alMapa(char *idTexto) {
  char *banderas = siguienteCampo(idTexto);
  char *etiqueta = banderas ? siguienteCampo(banderas) : nullptr;
  if (!etiqueta) return;

  const uint8_t id = atoi(idTexto);
  mapa.fijar(id, atoi(banderas), etiqueta);
  if (vista == VISTA_MAPA && id < cfg::N_TECLAS) dibujarCelda(id);
}

void alAviso(const char *texto, uint32_t ahora) {
  copiarTexto(aviso, texto);
  hayAviso = true;
  tAviso = ahora;
  despertarPantalla(ahora);
  if (vista == VISTA_PRINCIPAL) dibujarLineaInferior();
}

void alAlerta(const char *texto, uint32_t ahora) {
  copiarTexto(alerta, texto);
  despertarPantalla(ahora);
  if (vista != VISTA_PRINCIPAL) irA(VISTA_PRINCIPAL, ahora);
  else dibujarLineaInferior();
}

void alModo(const char *nombre) {
  uint8_t i = 0;
  for (; i < sizeof(modo) - 1 && nombre[i]; i++) {
    modo[i] = (nombre[i] >= ' ' && nombre[i] <= '~') ? nombre[i] : '?';
  }
  modo[i] = '\0';
  if (vista == VISTA_PRINCIPAL) pantalla.mostrarNombre(modo);
}

// C,<segundos>,<texto>. Cero la cancela.
void alCuenta(char *segundos, uint32_t ahora) {
  char *texto = siguienteCampo(segundos);
  const uint32_t s = leerDecimal(segundos);
  hayCuenta = s > 0;
  if (hayCuenta) {
    tFinCuenta = ahora + s * 1000UL;
    strncpy(textoCuenta, texto ? texto : "", sizeof(textoCuenta) - 1);
    textoCuenta[sizeof(textoCuenta) - 1] = '\0';
    despertarPantalla(ahora);
  }
  if (vista == VISTA_PRINCIPAL) dibujarLineaInferior();
}

// R,<S|N>,<direccion>,<comando>,<repeticiones>. El receptor se para mientras
// tanto: si no, se escucha a si mismo rebotando en la pared.
void alEmitir(char *protocolo) {
  char *direccion = siguienteCampo(protocolo);
  char *comando = direccion ? siguienteCampo(direccion) : nullptr;
  char *repeticiones = comando ? siguienteCampo(comando) : nullptr;
  if (!comando) return;

  const uint16_t d = leerHex(direccion), c = leerHex(comando);
  const int8_t r = repeticiones ? constrain(atoi(repeticiones), 0, 5) : 0;
  IrReceiver.stop();
  if (protocolo[0] == 'S') IrSender.sendSamsung(d, c, r);
  else if (protocolo[0] == 'N') IrSender.sendNEC(d, c, r);
  IrReceiver.start();
  pantalla.destellarEnlace(millis());
}

// Un codigo que llego al receptor. Las repeticiones (tecla del control
// mantenida) no se mandan: serian nueve lineas por segundo por un enlace que
// ya pierde alguna.
void atenderInfrarrojo() {
  if (!IrReceiver.decode()) return;
  const IRData &datos = IrReceiver.decodedIRData;
  const char letra = letraProtocolo(datos.protocol);
  if (letra && !(datos.flags & IRDATA_FLAGS_IS_REPEAT)) {
    enviarInfrarrojo(letra, datos.address, datos.command);
  }
  IrReceiver.resume();
}

void procesarLinea(char *linea, uint32_t ahora) {
  tLatido = ahora;      // cualquier linea valida prueba que el enlace vive
  huboLatido = true;
  if (linea[1] != ',') return;

  char *dato = linea + 2;
  switch (linea[0]) {
    case 'H': alLatido(dato, ahora); break;
    case 'L': alMapa(dato); break;
    case 'T': alAviso(dato, ahora); break;
    case 'A': alAlerta(dato, ahora); break;
    case 'B': pantalla.fijarContraste(constrain(atoi(dato), 0, 255)); break;
    case 'N': alModo(dato); break;
    case 'C': alCuenta(dato, ahora); break;
    case 'P': enviarEstadisticas(ahora); break;
    case 'R': alEmitir(dato); break;
  }
}

void atenderServidor(uint32_t ahora) {
  while (bt.available()) {
    char *linea = rxBt.alimentar(bt.read());
    if (linea) procesarLinea(linea, ahora);
  }
  while (Serial.available()) {
    char *linea = rxUsb.alimentar(Serial.read());
    if (linea) procesarLinea(linea, ahora);
  }
}

// Sin latidos el teclado no miente: la hora vuelve a "--:--" y el mapa deja
// de marcar teclas activas, porque ya no sabe como estan.
void revisarEnlace(uint32_t ahora) {
  const bool vivo = huboLatido && (ahora - tLatido) < cfg::T_SIN_ENLACE;
  if (vivo == enlazado) return;
  enlazado = vivo;
  if (!enlazado) {
    strcpy_P(hora, PSTR("--:--"));
    strcpy_P(modo, PSTR(NOMBRE_DISPOSITIVO));
    fijarActivas(0);
    hayCuenta = false;
  }
  if (vista == VISTA_PRINCIPAL) {
    pantalla.mostrarNombre(modo);
    pantalla.mostrarHora(hora);
    pantalla.mostrarEnlace(enlazado);
    if (!enlazado) dibujarLineaInferior();
  }
}

// ---------- Teclas ----------

// La ESC es del teclado: tocarla alterna entre la vista principal y el mapa,
// mantenerla muestra los datos del equipo hasta soltarla. Si en el medio se
// apreto otra tecla, fue una combinacion y al soltarla no pasa nada mas.
void alSoltarEsc(bool fueMantenida, uint32_t ahora) {
  if (escModificadora) {
    escModificadora = false;
    return;
  }
  if (fueMantenida) irA(vistaAntesInfo, ahora);
  else irA(vista == VISTA_PRINCIPAL ? VISTA_MAPA : VISTA_PRINCIPAL, ahora);
}

// Una tecla apretada con la ESC abajo: no se envia como tecla (en Casa, Bloq
// Num bajaria la ampolleta). La barra muestra el segundo que hay que
// sostener las dos; al cumplirlo, revisarMantener() manda F,<id>.
void alCombinacion(uint8_t id, bool presionada, uint32_t ahora) {
  const uint16_t mascara = (uint16_t)1 << id;
  if (!presionada) {
    enCombinacion &= ~mascara;
    combinadas &= ~mascara;
    if (teclaProgreso == id) {
      teclaProgreso = NINGUNA;
      pantalla.mostrarProgreso(0);
    }
    return;
  }
  enCombinacion |= mascara;
  escModificadora = true;
  mostrarCombinacion(id, ahora);
}

void mostrarCombinacion(uint8_t id, uint32_t ahora) {
  if (vista != VISTA_PRINCIPAL) irA(VISTA_PRINCIPAL, ahora);   // la barra va ahi
  pantalla.mostrarProgreso(0);
  pantalla.mostrarTecla(mapa.etiqueta(cfg::TECLA_ESC), false);
  teclaProgreso = id;
  duracionProgreso = cfg::T_COMBINACION;
  dibujarLineaInferior();
}

// La ESC llego DESPUES que otra tecla: esa tecla pasa a la combinacion. Ya se
// mando como tecla, asi que se le manda tambien el "soltada": el servidor
// corta cualquier repeticion (en Casa, Bloq Num repite el brillo) y su suelta
// de verdad ya no se envia. Lo que haya hecho al presionarse, queda hecho.
void sumarACombinacion(uint16_t teclas, uint32_t ahora) {
  escModificadora = true;
  for (uint8_t id = 1; teclas >> id; id++) {
    const uint16_t mascara = (uint16_t)1 << id;
    if (!(teclas & mascara)) continue;
    enviarTecla(id, false);
    enCombinacion |= mascara;
    mantenidas &= ~mascara;
    mostrarCombinacion(id, ahora);
  }
}

void alCambiarTecla(uint8_t id, bool presionada) {
  const uint32_t ahora = millis();
  const uint16_t mascara = (uint16_t)1 << id;
  const bool esEsc = (id == cfg::TECLA_ESC);
  const bool fueMantenida = mantenidas & mascara;
  // Presionada con la ESC abajo, o soltada despues de haberlo sido.
  const bool esCombinacion = !esEsc &&
      (presionada ? (matriz.presionadas() >> cfg::TECLA_ESC) & 1 : (enCombinacion & mascara));

  despertarPantalla(ahora);
  if (presionada) {
    pulsaciones++;
    mascota.alPresionarTecla(ahora);
    alerta[0] = '\0';     // una tecla da por vista la alerta y el aviso viejo
    hayAviso = false;
  } else {
    mantenidas &= ~mascara;
  }
  if (esCombinacion) {
    alCombinacion(id, presionada, ahora);
    return;
  }
  if (esEsc && presionada) {
    escModificadora = false;
    const uint16_t otras = matriz.presionadas() & ~mascara & ~enCombinacion;
    if (otras) {
      sumarACombinacion(otras, ahora);
      return;
    }
  }
  if (!esEsc) enviarTecla(id, presionada);

  if (esEsc && !presionada) {
    alSoltarEsc(fueMantenida, ahora);
    return;
  }

  switch (vista) {
    case VISTA_PRINCIPAL: {
      // Con accion al mantener, la caja espera vacia mientras corre la barra.
      const bool conBarra = presionada && mapa.mantiene(id);
      if (presionada || teclaProgreso == id) {
        teclaProgreso = NINGUNA;
        pantalla.mostrarProgreso(0);
      }
      if (conBarra) {
        teclaProgreso = id;
        duracionProgreso = cfg::T_MANTENER;
      }
      pantalla.mostrarTecla(mapa.etiqueta(id), presionada && !conBarra);
      if (presionada) dibujarLineaInferior();
      break;
    }
    case VISTA_MAPA:
      dibujarCelda(id);
      break;
  }
}

void alMantener(uint8_t id, uint32_t ahora) {
  if (teclaProgreso == id) {
    teclaProgreso = NINGUNA;
    pantalla.mostrarProgreso(0);
  }
  if (id == cfg::TECLA_ESC) {
    if (escModificadora) return;     // armando una combinacion: nada de datos
    vistaAntesInfo = vista;
    irA(VISTA_INFO, ahora);
    return;
  }
  enviarMantener(id);
  if (vista == VISTA_PRINCIPAL && mapa.mantiene(id)) pantalla.mostrarTecla(mapa.etiqueta(id), true);
}

// Cuanto llevan apretadas a la vez la ESC y la tecla id.
uint32_t msJuntas(uint8_t id, uint32_t ahora) {
  return min(matriz.msSinCambio(id, ahora), matriz.msSinCambio(cfg::TECLA_ESC, ahora));
}

// Detecta las teclas que cruzan T_MANTENER, las combinaciones que cruzan
// T_COMBINACION, y avanza la barra de progreso.
void revisarMantener(uint32_t ahora) {
  const uint16_t presionadas = matriz.presionadas();
  const uint16_t pendientes = presionadas & ~mantenidas & ~enCombinacion;
  for (uint8_t id = 0; pendientes >> id; id++) {
    const uint16_t mascara = (uint16_t)1 << id;
    if (!(pendientes & mascara) || !(mapa.mantiene(id) || mapa.repite(id))) continue;
    if (matriz.msSinCambio(id, ahora) < cfg::T_MANTENER) continue;
    mantenidas |= mascara;
    alMantener(id, ahora);
  }

  // La combinacion vale si la ESC sigue abajo: soltarla antes la cancela.
  // Cuenta desde que estan las DOS apretadas, la que haya llegado ultima.
  const uint16_t combinaciones = presionadas & enCombinacion & ~combinadas;
  if (combinaciones && ((presionadas >> cfg::TECLA_ESC) & 1)) {
    for (uint8_t id = 1; combinaciones >> id; id++) {
      const uint16_t mascara = (uint16_t)1 << id;
      if (!(combinaciones & mascara) || msJuntas(id, ahora) < cfg::T_COMBINACION) continue;
      combinadas |= mascara;
      if (teclaProgreso == id) {
        teclaProgreso = NINGUNA;
        pantalla.mostrarProgreso(0);
      }
      enviarCombinacion(id);
      if (vista == VISTA_PRINCIPAL) pantalla.mostrarTecla(mapa.etiqueta(cfg::TECLA_ESC), true);
    }
  }

  if (teclaProgreso != NINGUNA) {
    const uint32_t t = ((enCombinacion >> teclaProgreso) & 1)
        ? msJuntas(teclaProgreso, ahora) : matriz.msSinCambio(teclaProgreso, ahora);
    pantalla.mostrarProgreso(t * 64 / duracionProgreso);
  }
}

// ---------- Programa ----------

void setup() {
  Serial.begin(cfg::BAUDIOS_USB);
  bt.begin(cfg::BAUDIOS_BT);

  matriz.iniciar();
  cargarContador();
  mapa.cargar();
  IrReceiver.begin(cfg::PIN_IR_RX);
  IrSender.begin();

  pantalla.iniciar();
  pantalla.mostrarPresentacion();
  delay(cfg::T_PRESENTACION);

  const uint32_t ahora = millis();
  tActividad = ahora;
  tPedidoMapa = ahora - cfg::T_PEDIR_MAPA;   // el primer pedido no espera
  mascota.iniciar(ahora);
  irA(VISTA_PRINCIPAL, ahora);

  enviarIdentidad();
  enviarEstadisticas(ahora);
}

void loop() {
  matriz.actualizar(millis(), alCambiarTecla);

  const uint32_t ahora = millis();
  revisarMantener(ahora);
  atenderServidor(ahora);
  atenderInfrarrojo();
  revisarEnlace(ahora);

  revisarCuenta(ahora);
  if ((ahora - tEstadisticas) >= cfg::T_ESTADISTICAS) enviarEstadisticas(ahora);

  if (hayAviso && (ahora - tAviso) >= cfg::T_AVISO) {
    hayAviso = false;
    if (vista == VISTA_PRINCIPAL && lineaMostrada == LINEA_AVISO) dibujarLineaInferior();
  }

  mascota.actualizar(ahora);
  if (vista == VISTA_PRINCIPAL && mascota.cuadro() != cuadroMostrado &&
      estadoPantalla != PANTALLA_APAGADA) {
    cuadroMostrado = mascota.cuadro();
    pantalla.mostrarMascota(cuadroMostrado);
  }

  if (vista == VISTA_INFO && (ahora - tInfo) >= cfg::T_INFO) dibujarInfo(ahora);

  gestionarReposo(ahora);
  pantalla.actualizar(ahora);
}
