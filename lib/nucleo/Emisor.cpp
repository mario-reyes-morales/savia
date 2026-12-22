#include "Emisor.h"

void Emisor::encolar(const Pendiente& p) {
  // Si se llena, se pierde el más antiguo. El estado de fuego, gas y agua no se pierde,
  // porque viaja completo en el campo "activas" de cada mensaje.
  if (enCola_ == TAM_COLA) sacar();
  cola_[enCola_++] = p;
}

void Emisor::sacar() {
  for (uint8_t i = 1; i < enCola_; i++) cola_[i - 1] = cola_[i];
  enCola_--;
}

void Emisor::timbre(uint32_t ahora) { encolar({Tipo::Evento, Alerta::Timbre, true, ahora}); }

void Emisor::estado(Alerta alerta, bool activa, uint32_t ahora) {
  if (((activas_ & mascara(alerta)) != 0) == activa) return;
  activas_ = activa ? activas_ | mascara(alerta) : activas_ & uint8_t(~mascara(alerta));
  encolar({Tipo::Evento, alerta, activa, ahora});
}

void Emisor::transmitir(uint32_t ahora) {
  Trama t;
  t.tipo = actual_.tipo;
  t.nodo = nodo_;
  t.alerta = actual_.alerta;
  t.activa = actual_.activa;
  t.activas = activas_;
  t.arranque = arranque_;
  t.secuencia = secuencia_;
  uint8_t datos[TAM_TRAMA];
  codificar(t, datos);
  transporte_.enviar(datos, TAM_TRAMA);
  ultimoEnvio_ = ahora;
  if (intentos_ < 255) intentos_++;
  intentosCanal_++;
}

void Emisor::tick(uint32_t ahora) {
  auto caducado = [ahora](const Pendiente& p) {
    return p.tipo == Tipo::Evento && p.alerta == Alerta::Timbre &&
           ahora - p.creado > CADUCIDAD_TIMBRE_MS;
  };
  // Avisar de un timbre de hace rato confunde más que ayuda.
  while (enCola_ > 0 && caducado(cola_[0])) sacar();
  if (enVuelo_ && caducado(actual_)) enVuelo_ = false;

  // Un evento real no espera a que se confirme un latido.
  if (enVuelo_ && actual_.tipo == Tipo::Latido && enCola_ > 0) enVuelo_ = false;

  if (!enVuelo_) {
    if (enCola_ > 0) {
      actual_ = cola_[0];
      sacar();
    } else if (primerLatido_ || !conectado_ || ahora - ultimoAck_ >= LATIDO_MS) {
      actual_ = {Tipo::Latido, Alerta::Timbre, false, ahora};
      primerLatido_ = false;
    } else {
      return;
    }
    secuencia_++;
    enVuelo_ = true;
    intentos_ = 0;
    intentosCanal_ = 0;
    transmitir(ahora);
    return;
  }

  if (ahora - ultimoEnvio_ < ESPERA_ACK_MS) return;

  if (intentosCanal_ >= (conectado_ ? INTENTOS_POR_CANAL : INTENTOS_BUSCANDO)) {
    conectado_ = false;
    canal_ = canal_ % NUM_CANALES + 1;
    transporte_.buscarEnCanal(canal_);
    intentosCanal_ = 0;
  }
  transmitir(ahora);
}

bool Emisor::recibir(const Trama& ack, uint32_t ahora) {
  if (ack.tipo != Tipo::Ack || ack.nodo != nodo_) return false;
  if (!enVuelo_ || ack.arranque != arranque_ || ack.secuencia != secuencia_) return false;
  enVuelo_ = false;
  conectado_ = true;
  ultimoAck_ = ahora;
  latenciaMs_ = ahora - actual_.creado;
  return true;
}
