#pragma once
#include "protocolo.h"

// Decide qué se muestra en el avisador: descarta mensajes repetidos, vigila que los
// nodos sigan vivos y ordena las alertas por prioridad

void alertas_init(void);
// Procesa un mensaje de un nodo. true si hay que responder con "ack"
bool alertas_recibir(const mensaje_t *m, uint32_t ahora, mensaje_t *ack);
void alertas_update(uint32_t ahora);
// Botón "Apagar alarma": apaga la que se está mostrando
void alertas_apagar(uint32_t ahora);
aviso_t alertas_aviso(void);
// Máscara de las alertas que han saltado desde la última llamada
uint8_t alertas_nuevas(void);
bool alertas_nodo_perdido(nodo_t nodo);
// Máscara de los nodos vigilados, para guardarla y seguir vigilándolos tras un reinicio
uint8_t alertas_nodos(void);
void alertas_vigilar(uint8_t mascara, uint32_t ahora);
const char *alertas_nombre(alerta_t alerta);
