// ESP-NOW con la misma interfaz en ESP32 y en ESP8266.
#pragma once
#include <Arduino.h>

#include "Emisor.h"

struct Recibido {
  uint8_t mac[6];
  uint8_t datos[TAM_TRAMA];
};

class Radio : public Transporte {
 public:
  bool iniciar(uint8_t canal);
  bool leer(Recibido& r);  // false si no hay nada pendiente
  void enviarA(const uint8_t* mac, const uint8_t* datos, size_t longitud);

  // Transporte: envía al avisador si ya se conoce; si no, a todos.
  void enviar(const uint8_t* datos, size_t longitud) override;
  void buscarEnCanal(uint8_t canal) override;
  void recordarDestino(const uint8_t* mac);

  static uint32_t aleatorio();

 private:
  uint8_t destino_[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
};
