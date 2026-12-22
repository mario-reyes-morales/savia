#pragma once
#include <stddef.h>
#include <stdint.h>
#include "tipos.h"

// Mensaje de 16 bytes. El formato está en docs/protocolo.md
#define PROTOCOLO_MAGIA    0xA1E7
#define PROTOCOLO_VERSION  1
#define TAM_MENSAJE        16

typedef enum {
    MSG_LATIDO = 1,
    MSG_EVENTO,
    MSG_ACK
} tipo_mensaje_t;

typedef struct {
    tipo_mensaje_t tipo;
    nodo_t   nodo;        // quien envía; en un ACK, a quien se responde
    alerta_t alerta;      // solo se usa en MSG_EVENTO
    bool     activa;      // true: empieza la alerta. false: termina
    uint8_t  activas;     // todas las alertas activas ahora en el nodo
    uint32_t arranque;    // número aleatorio de cada encendido
    uint32_t secuencia;   // sube con cada mensaje nuevo, no con los reintentos
} mensaje_t;

void protocolo_codificar(const mensaje_t *m, uint8_t datos[TAM_MENSAJE]);
// false si no es un mensaje válido de este sistema
bool protocolo_decodificar(const uint8_t *datos, size_t len, mensaje_t *m);
