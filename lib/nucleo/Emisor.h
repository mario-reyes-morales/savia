// Entrega fiable desde un nodo sensor: numera, reintenta y busca el canal del avisador.
#pragma once
#include "Protocolo.h"

class Transporte {
 public:
  virtual ~Transporte() = default;
  virtual void enviar(const uint8_t* datos, size_t longitud) = 0;
  // Cambia de canal y vuelve a enviar a todos, porque el avisador puede ser otro.
  virtual void buscarEnCanal(uint8_t canal) = 0;
};

class Emisor {
 public:
  static constexpr uint32_t ESPERA_ACK_MS = 80;
  static constexpr uint32_t LATIDO_MS = 10000;
  static constexpr uint32_t CADUCIDAD_TIMBRE_MS = 30000;
  static constexpr uint8_t INTENTOS_POR_CANAL = 4;
  static constexpr uint8_t INTENTOS_BUSCANDO = 2;
  static constexpr uint8_t NUM_CANALES = 13;

  Emisor(Nodo nodo, uint32_t arranque, Transporte& transporte, uint8_t canal = 1)
      : nodo_(nodo), arranque_(arranque), transporte_(transporte), canal_(canal) {}

  void timbre(uint32_t ahora);                              // aviso puntual
  void estado(Alerta alerta, bool activa, uint32_t ahora);  // solo envía si cambia
  void tick(uint32_t ahora);
  // Devuelve true si el ACK confirma el mensaje en curso.
  bool recibir(const Trama& ack, uint32_t ahora);

  bool conectado() const { return conectado_; }
  uint8_t canal() const { return canal_; }
  uint8_t activas() const { return activas_; }
  uint32_t ultimaLatenciaMs() const { return latenciaMs_; }
  uint8_t intentos() const { return intentos_; }

 private:
  struct Pendiente {
    Tipo tipo;
    Alerta alerta;
    bool activa;
    uint32_t creado;
  };
  static constexpr uint8_t TAM_COLA = 8;

  void encolar(const Pendiente& p);
  void sacar();
  void transmitir(uint32_t ahora);

  Nodo nodo_;
  uint32_t arranque_;
  Transporte& transporte_;
  uint8_t canal_;

  Pendiente cola_[TAM_COLA] = {};
  uint8_t enCola_ = 0;

  bool enVuelo_ = false;
  Pendiente actual_ = {};
  uint32_t secuencia_ = 0;
  uint32_t ultimoEnvio_ = 0;
  uint8_t intentos_ = 0;
  uint8_t intentosCanal_ = 0;

  bool conectado_ = false;
  bool primerLatido_ = true;
  uint32_t ultimoAck_ = 0;
  uint32_t latenciaMs_ = 0;
  uint8_t activas_ = 0;
};
