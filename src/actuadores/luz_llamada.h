#pragma once
#include <stdint.h>

// LED junto al pulsador de la puerta, para que quien llama sepa si ha llegado el aviso:
// parpadea mientras se envía y queda fijo unos segundos cuando la lámpara lo recibe
void luz_llamada_init(void);
void luz_llamada_enviando(void);
void luz_llamada_resultado(bool entregado, uint32_t ahora);
void luz_llamada_update(uint32_t ahora);
