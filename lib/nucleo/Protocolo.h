// Formato de los mensajes que viajan por ESP-NOW. Ver docs/protocolo.md.
#pragma once
#include <stddef.h>
#include <stdint.h>

constexpr uint16_t MAGIA = 0xA1E7;
constexpr uint8_t VERSION_PROTOCOLO = 1;
constexpr size_t TAM_TRAMA = 16;

enum class Tipo : uint8_t { Latido = 1, Evento = 2, Ack = 3 };
enum class Nodo : uint8_t { Avisador = 0, Pasillo = 1, Cocina = 2 };
constexpr uint8_t NUM_NODOS = 3;

// De menor a mayor prioridad.
enum class Alerta : uint8_t { NodoPerdido = 0, Timbre = 1, Agua = 2, Gas = 3, Fuego = 4 };
constexpr uint8_t NUM_ALERTAS = 5;

constexpr uint8_t mascara(Alerta a) { return uint8_t(1u << uint8_t(a)); }
constexpr uint8_t mascara(Nodo n) { return uint8_t(1u << uint8_t(n)); }

const char* nombre(Alerta a);
const char* nombre(Nodo n);

struct Trama {
  Tipo tipo = Tipo::Latido;
  Nodo nodo = Nodo::Avisador;       // emisor; en un ACK, el nodo al que se responde
  Alerta alerta = Alerta::Timbre;   // solo tiene sentido en un Evento
  bool activa = false;              // true: empieza la alerta; false: termina
  uint8_t activas = 0;              // todas las alertas activas ahora mismo en el nodo
  uint32_t arranque = 0;            // número aleatorio de cada encendido
  uint32_t secuencia = 0;           // crece en cada mensaje nuevo, no en los reintentos
};

void codificar(const Trama& t, uint8_t (&salida)[TAM_TRAMA]);
bool decodificar(const uint8_t* datos, size_t longitud, Trama& t);
