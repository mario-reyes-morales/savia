#pragma once
#include "protocolo.h"

// Entrega fiable de los nodos sensores: numera los mensajes, espera el ACK, reintenta
// y busca al avisador por los canales Wi-Fi si deja de responder.

typedef struct {
    void (*enviar)(const uint8_t *datos, size_t len);
    void (*buscar_en_canal)(uint8_t canal);
} enlace_radio_t;

typedef struct {
    tipo_mensaje_t tipo;
    uint32_t secuencia;
    bool     entregado;     // false: era una llamada y ha caducado
    uint32_t latencia_ms;   // desde que se crea hasta que llega el ACK
    uint16_t intentos;
    uint8_t  canal;
} resultado_t;

void enlace_init(nodo_t nodo, uint32_t arranque, const enlace_radio_t *radio,
                 void (*on_resultado)(const resultado_t *r));
// Timbre u otra llamada
void enlace_llamada(alerta_t alerta, uint32_t ahora);
// Se puede llamar siempre: solo envía cuando el estado cambia
void enlace_estado(alerta_t alerta, bool activa, uint32_t ahora);
void enlace_update(uint32_t ahora);
// true si el ACK confirma el mensaje en curso
bool enlace_recibir_ack(const mensaje_t *ack, uint32_t ahora);
bool enlace_conectado(void);
// true si no queda nada por entregar
bool enlace_libre(void);
