/*
  Prueba 7 - LED infrarrojo
  Teclado custom: Arduino Uno

  Conexion:
      D12 -> resistencia 220 ohm -> pata larga del LED IR
      pata corta del LED IR (lado plano) -> GND

  Que hace: prende y apaga el LED IR una vez por segundo. El LED de la placa
  (el "L", en D13) hace lo mismo al mismo tiempo, asi se sabe que el sketch
  esta corriendo aunque el infrarrojo no se vea.

  Como mirarlo: el ojo no ve 940 nm, pero la camara del celular si (la
  frontal suele verlo mejor que la trasera). Apuntarla al LED IR:
      - se ve un punto morado que prende y apaga: el LED y su cableado
        estan bien.
      - el LED de la placa parpadea y en la camara no se ve nada: el LED IR
        esta al reves, mal conectado o no es el emisor (el emisor suele ser
        transparente; el negro de los kits es el receptor o un fotodiodo).
      - tampoco parpadea el LED de la placa: el sketch no se cargo.

  Con 220 ohm el LED lleva unos 17 mA fijos: dentro de lo que aguanta un pin
  del Uno, aunque quede encendido.

  Monitor serie: 115200 baudios. No necesita librerias.
  Despues de la prueba, volver a cargar el firmware del teclado (mk16_v2).
*/

const uint8_t PIN_LED_IR    = 12;
const uint8_t PIN_LED_PLACA = LED_BUILTIN;   // D13
const uint16_t MEDIO_PERIODO_MS = 500;

void setup() {
  Serial.begin(115200);
  pinMode(PIN_LED_IR, OUTPUT);
  pinMode(PIN_LED_PLACA, OUTPUT);

  Serial.println();
  Serial.println(F("Prueba 7 - LED IR en D12: un parpadeo por segundo."));
  Serial.println(F("Mirarlo con la camara del celular."));
}

void loop() {
  digitalWrite(PIN_LED_IR, HIGH);
  digitalWrite(PIN_LED_PLACA, HIGH);
  Serial.println(F("encendido"));
  delay(MEDIO_PERIODO_MS);

  digitalWrite(PIN_LED_IR, LOW);
  digitalWrite(PIN_LED_PLACA, LOW);
  Serial.println(F("apagado"));
  delay(MEDIO_PERIODO_MS);
}
