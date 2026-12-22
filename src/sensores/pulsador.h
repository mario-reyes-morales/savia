#pragma once
#include <stdint.h>

// El timbre del pasillo o el botón "enterado" del avisador: hay uno por nodo
void pulsador_init(uint8_t pin);
// true una sola vez por pulsación
bool pulsador_pulsado(uint32_t ahora);
// Lectura directa, sin filtrar
bool pulsador_apretado(void);
