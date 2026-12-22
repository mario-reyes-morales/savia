#include "Protocolo.h"

const char* nombre(Alerta a) {
  switch (a) {
    case Alerta::NodoPerdido: return "NODO PERDIDO";
    case Alerta::Timbre: return "TIMBRE";
    case Alerta::Agua: return "AGUA";
    case Alerta::Gas: return "GAS";
    case Alerta::Fuego: return "FUEGO";
  }
  return "?";
}

const char* nombre(Nodo n) {
  switch (n) {
    case Nodo::Avisador: return "avisador";
    case Nodo::Pasillo: return "pasillo";
    case Nodo::Cocina: return "cocina";
  }
  return "?";
}

static void poner32(uint8_t* p, uint32_t v) {
  for (int i = 0; i < 4; i++) p[i] = uint8_t(v >> (8 * i));
}

static uint32_t leer32(const uint8_t* p) {
  uint32_t v = 0;
  for (int i = 0; i < 4; i++) v |= uint32_t(p[i]) << (8 * i);
  return v;
}

void codificar(const Trama& t, uint8_t (&s)[TAM_TRAMA]) {
  s[0] = uint8_t(MAGIA & 0xFF);
  s[1] = uint8_t(MAGIA >> 8);
  s[2] = VERSION_PROTOCOLO;
  s[3] = uint8_t(t.tipo);
  s[4] = uint8_t(t.nodo);
  s[5] = uint8_t(t.alerta);
  s[6] = t.activa ? 1 : 0;
  s[7] = t.activas;
  poner32(s + 8, t.arranque);
  poner32(s + 12, t.secuencia);
}

bool decodificar(const uint8_t* d, size_t longitud, Trama& t) {
  if (longitud != TAM_TRAMA) return false;
  if ((uint16_t(d[0]) | uint16_t(d[1]) << 8) != MAGIA) return false;
  if (d[2] != VERSION_PROTOCOLO) return false;
  if (d[3] < uint8_t(Tipo::Latido) || d[3] > uint8_t(Tipo::Ack)) return false;
  if (d[4] >= NUM_NODOS || d[5] >= NUM_ALERTAS || d[6] > 1) return false;
  t.tipo = Tipo(d[3]);
  t.nodo = Nodo(d[4]);
  t.alerta = Alerta(d[5]);
  t.activa = d[6] == 1;
  t.activas = d[7];
  t.arranque = leer32(d + 8);
  t.secuencia = leer32(d + 12);
  return true;
}
