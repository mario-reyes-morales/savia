#include "GestorAlertas.h"

#include <initializer_list>

GestorAlertas::GestorAlertas(uint8_t nodosEsperados, uint32_t ahora) {
  for (uint8_t i = 1; i < NUM_NODOS; i++) {
    nodos_[i].vigilado = (nodosEsperados & mascara(Nodo(i))) != 0;
    nodos_[i].ultimo = ahora;
  }
}

void GestorAlertas::poner(Alerta a, bool activa, uint32_t ahora) {
  EstadoAlerta& e = alertas_[uint8_t(a)];
  if (activa && !e.activa) {
    e.pendiente = true;
    e.desde = ahora;
  }
  e.activa = activa;
  // Que el fuego se apague solo no borra el aviso: hay que confirmarlo.
  // La pérdida de un nodo sí se borra sola cuando el nodo vuelve.
  if (!activa && a == Alerta::NodoPerdido) e.pendiente = false;
}

void GestorAlertas::recalcular(uint32_t ahora) {
  uint8_t activas = 0;
  bool algunoPerdido = false;
  for (const EstadoNodo& n : nodos_) {
    activas |= n.activas;
    algunoPerdido |= n.perdido;
  }
  for (Alerta a : {Alerta::Agua, Alerta::Gas, Alerta::Fuego}) poner(a, activas & mascara(a), ahora);
  poner(Alerta::NodoPerdido, algunoPerdido, ahora);
}

bool GestorAlertas::recibir(const Trama& t, uint32_t ahora, Trama& ack) {
  if (t.tipo == Tipo::Ack || t.nodo == Nodo::Avisador) return false;

  EstadoNodo& n = nodos_[uint8_t(t.nodo)];
  // Se responde también a los repetidos: si llegan, es que se perdió el ACK anterior.
  ack = Trama();
  ack.tipo = Tipo::Ack;
  ack.nodo = t.nodo;
  ack.arranque = t.arranque;
  ack.secuencia = t.secuencia;

  const bool repetido = n.visto && t.arranque == n.arranque && t.secuencia <= n.secuencia;
  n.vigilado = n.visto = true;
  n.ultimo = ahora;
  n.perdido = false;
  if (repetido) {
    repetidos_++;
    // Un reintento puede traer un estado más reciente que el primer envío.
    if (t.secuencia == n.secuencia) n.activas = t.activas;
    recalcular(ahora);
    return true;
  }
  n.arranque = t.arranque;
  n.secuencia = t.secuencia;
  n.activas = t.activas;

  if (t.tipo == Tipo::Evento && t.activa) {
    // Se avisa aunque la causa ya haya terminado cuando llega el mensaje.
    EstadoAlerta& e = alertas_[uint8_t(t.alerta)];
    if (t.alerta == Alerta::Timbre || !e.activa) {
      e.pendiente = true;
      e.desde = ahora;
    }
  }
  recalcular(ahora);
  return true;
}

void GestorAlertas::tick(uint32_t ahora) {
  for (EstadoNodo& n : nodos_) {
    if (n.vigilado && ahora - n.ultimo > NODO_PERDIDO_MS) n.perdido = true;
  }
  recalcular(ahora);

  EstadoAlerta& timbre = alertas_[uint8_t(Alerta::Timbre)];
  if (timbre.pendiente && ahora - timbre.desde > DURACION_TIMBRE_MS) timbre.pendiente = false;

  // Un peligro confirmado que sigue activo vuelve a avisar pasado un tiempo.
  for (Alerta a : {Alerta::Agua, Alerta::Gas, Alerta::Fuego}) {
    EstadoAlerta& e = alertas_[uint8_t(a)];
    if (e.activa && !e.pendiente && ahora - e.desde > REPETIR_AVISO_MS) e.pendiente = true;
  }
}

void GestorAlertas::confirmar(uint32_t ahora) {
  for (EstadoAlerta& e : alertas_) {
    if (!e.pendiente) continue;
    e.pendiente = false;
    e.desde = ahora;
  }
}

Aviso GestorAlertas::aviso() const {
  Aviso a;
  for (int i = NUM_ALERTAS - 1; i >= 0; i--) {
    if (alertas_[i].pendiente) {
      a.modo = Aviso::Modo::Parpadeo;
      a.alerta = Alerta(i);
      return a;
    }
  }
  for (int i = NUM_ALERTAS - 1; i >= 0; i--) {
    if (alertas_[i].activa) {
      a.modo = Aviso::Modo::Fijo;
      a.alerta = Alerta(i);
      return a;
    }
  }
  return a;
}
