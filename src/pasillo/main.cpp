// Nodo del pasillo: detecta el timbre y avisa.
// Sin pulsador también se puede probar: escribe "t" en el monitor serie.
#include "Filtros.h"
#include "nodo_emisor.h"

static NodoEmisor* nodo;
static Antirrebote pulsador(30);

void setup() {
  Serial.begin(115200);
  Serial.println("\nNodo PASILLO. Escribe t para simular el timbre");
  pinMode(PIN_TIMBRE, INPUT_PULLUP);  // pulsador entre el pin y GND
  nodo = new NodoEmisor(Nodo::Pasillo);
  nodo->iniciar();
}

void loop() {
  const uint32_t ahora = millis();
  bool llamada = pulsador.actualizar(digitalRead(PIN_TIMBRE) == LOW, ahora) && pulsador.valor();
  while (Serial.available()) llamada |= Serial.read() == 't';
  if (llamada) {
    Serial.println("TIMBRE");
    nodo->emisor.timbre(ahora);
  }
  nodo->tick(ahora);
  delay(1);
}
