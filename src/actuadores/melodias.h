#pragma once
#include <stdint.h>
#include "tipos.h"

// Tono en Hz que toca a los "t" milisegundos de empezar la alerta. 0 es silencio.
// No depende de la placa, para poder probarlo en el ordenador
uint16_t melodias_tono(alerta_t alerta, uint32_t t);
