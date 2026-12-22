// Lado del avisador: descarta repetidos, vigila los nodos y decide qué se muestra.
#pragma once
#include "Protocolo.h"

struct Aviso {
  enum class Modo : uint8_t { Reposo, Fijo, Parpadeo };
  Modo modo = Modo::Reposo;  // Parpadeo: sin confirmar; Fijo: confirmada, pero sigue activa
  Alerta alerta = Alerta::NodoPerdido;
};

class GestorAlertas {
 public:
  static constexpr uint32_t DURACION_TIMBRE_MS = 15000;
  static constexpr uint32_t NODO_PERDIDO_MS = 35000;  // tres latidos y un margen
  static constexpr uint32_t REPETIR_AVISO_MS = 300000;

  // nodosEsperados: máscara de nodos que deben existir aunque nunca hayan hablado.
  GestorAlertas(uint8_t nodosEsperados, uint32_t ahora);

  // Procesa un mensaje. Devuelve true si hay que responder con "ack".
  bool recibir(const Trama& t, uint32_t ahora, Trama& ack);
  void tick(uint32_t ahora);
  void confirmar(uint32_t ahora);  // botón "enterado"
  Aviso aviso() const;

  bool perdido(Nodo n) const { return nodos_[uint8_t(n)].perdido; }
  uint32_t repetidos() const { return repetidos_; }

 private:
  struct EstadoNodo {
    bool vigilado = false, visto = false, perdido = false;
    uint32_t ultimo = 0, arranque = 0, secuencia = 0;
    uint8_t activas = 0;
  };
  struct EstadoAlerta {
    bool activa = false;     // la causa sigue presente
    bool pendiente = false;  // nadie la ha confirmado
    uint32_t desde = 0;      // inicio, o momento de la confirmación
  };

  void poner(Alerta a, bool activa, uint32_t ahora);
  void recalcular(uint32_t ahora);

  EstadoNodo nodos_[NUM_NODOS];
  EstadoAlerta alertas_[NUM_ALERTAS];
  uint32_t repetidos_ = 0;
};
