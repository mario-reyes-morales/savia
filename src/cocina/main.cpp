// Nodo de la cocina: llama, agua y gas.
// Sin sensores también se puede probar: "f", "a" y "g" activan o quitan cada alerta.
#include "Filtros.h"
#include "nodo_emisor.h"

static NodoEmisor* nodo;
static Antirrebote llama(300), agua(500), gas(1000);
static Histeresis nivelAgua(AGUA_ENCIENDE, AGUA_APAGA);
static bool simLlama = false, simAgua = false, simGas = false;
static bool hayAgua = false;
static uint32_t ultimaLecturaAgua = 0;
static bool gasListo = false;  // se recuerda porque millis() vuelve a 0 a los 49 días

static void leerConsola() {
  while (Serial.available()) {
    switch (Serial.read()) {
      case 'f': simLlama = !simLlama; Serial.printf("Simular fuego: %d\n", simLlama); break;
      case 'a': simAgua = !simAgua; Serial.printf("Simular agua: %d\n", simAgua); break;
      case 'g': simGas = !simGas; Serial.printf("Simular gas: %d\n", simGas); break;
    }
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nNodo COCINA. Escribe f, a o g para simular fuego, agua o gas");
  if (HAY_LLAMA) pinMode(PIN_LLAMA, INPUT_PULLUP);
  if (HAY_GAS) pinMode(PIN_GAS, INPUT_PULLUP);
  nodo = new NodoEmisor(Nodo::Cocina);
  nodo->iniciar();
}

void loop() {
  const uint32_t ahora = millis();
  leerConsola();

  // En el ESP8266, leer el ADC sin pausa molesta a la radio.
  if (HAY_AGUA && ahora - ultimaLecturaAgua >= 200) {
    ultimaLecturaAgua = ahora;
    const uint16_t milesimas = uint32_t(analogRead(PIN_AGUA)) * 1000 / ADC_MAXIMO;
    hayAgua = nivelAgua.actualizar(milesimas);
  }
  const bool hayLlama = HAY_LLAMA && digitalRead(PIN_LLAMA) == LLAMA_DETECTADA;
  if (ahora >= CALENTAMIENTO_GAS_MS) gasListo = true;
  const bool hayGas = HAY_GAS && gasListo && digitalRead(PIN_GAS) == GAS_DETECTADO;

  llama.actualizar(hayLlama || simLlama, ahora);
  agua.actualizar(hayAgua || simAgua, ahora);
  gas.actualizar(hayGas || simGas, ahora);

  nodo->emisor.estado(Alerta::Fuego, llama.valor(), ahora);
  nodo->emisor.estado(Alerta::Agua, agua.valor(), ahora);
  nodo->emisor.estado(Alerta::Gas, gas.valor(), ahora);
  nodo->tick(ahora);
  delay(1);
}
