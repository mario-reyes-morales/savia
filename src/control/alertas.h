#pragma once
#include "protocolo.h"

// Decide qué se muestra en el avisador: descarta mensajes repetidos, vigila que los
// nodos sigan vivos y ordena las alertas por prioridad

void alertas_init(void);
// Procesa un mensaje de un nodo. true si hay que responder con "ack"
bool alertas_recibir(const mensaje_t *m, uint32_t ahora, mensaje_t *ack);
void alertas_update(uint32_t ahora);
// Botón "enterado": confirma la alerta que se está mostrando
void alertas_confirmar(uint32_t ahora);
aviso_t alertas_aviso(void);
// Máscara de las alertas que han saltado desde la última llamada
uint8_t alertas_nuevas(void);
bool alertas_nodo_perdido(nodo_t nodo);
const char *alertas_nombre(alerta_t alerta);
