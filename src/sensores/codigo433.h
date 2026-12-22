#pragma once
#include <stddef.h>
#include <stdint.h>

// Reconoce el botón de un timbre inalámbrico sin conocer su protocolo: resume cada
// trama en una huella y da por buena la que llega repetida. No depende de la placa.
// Un pulso es su duración en microsegundos, con el nivel de la señal en el bit 0

#define PULSO(us, nivel)  ((uint16_t)(((us) & ~1u) | ((nivel) ? 1u : 0u)))

typedef struct {
    uint16_t pulsos;    // 0: no hay código
    uint32_t huella;
} codigo_t;

void codigo433_init(void);
// Se le pasan los pulsos según llegan. true cuando un código se ha repetido lo suficiente
bool codigo433_pulso(uint16_t pulso, uint32_t ahora, codigo_t *codigo);
bool codigo433_iguales(const codigo_t *a, const codigo_t *b);
// Última trama completa, para enseñarla por el monitor
const uint16_t *codigo433_trama(size_t *n);
