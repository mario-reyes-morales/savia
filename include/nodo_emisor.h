// Parte común de los nodos que envían alertas (pasillo y cocina).
#pragma once
#include "Radio.h"
#include "config.h"

class NodoEmisor {
 public:
  explicit NodoEmisor(Nodo nodo) : emisor(nodo, Radio::aleatorio(), radio_, CANAL_INICIAL) {}

  void iniciar() {
    pinMode(PIN_LED, OUTPUT);
    led(false);
    if (!radio_.iniciar(CANAL_INICIAL)) {
      Serial.println("ERROR: ESP-NOW no arranca. Reinicio en 3 s");
      delay(3000);
      ESP.restart();
    }
    Serial.println("Buscando avisador...");
  }

  void tick(uint32_t ahora) {
    Recibido r;
    Trama t;
    while (radio_.leer(r)) {
      if (!decodificar(r.datos, TAM_TRAMA, t) || !emisor.recibir(t, ahora)) continue;
      radio_.recordarDestino(r.mac);
      Serial.printf("ACK sec=%lu latencia_ms=%lu intentos=%u canal=%u\n",
                    (unsigned long)t.secuencia, (unsigned long)emisor.ultimaLatenciaMs(),
                    emisor.intentos(), emisor.canal());
    }
    emisor.tick(ahora);
    if (emisor.conectado() != conectado_) {
      conectado_ = emisor.conectado();
      Serial.println(conectado_ ? "Conectado al avisador" : "Avisador perdido, buscando...");
    }
    led(conectado_);  // encendido: hay avisador al otro lado
  }

 private:
  Radio radio_;
  bool conectado_ = false;

 public:
  Emisor emisor;
};
