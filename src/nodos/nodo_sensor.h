#pragma once
#include <stdint.h>
#include "tipos.h"

// Lo que comparten el pasillo y la cocina: radio, enlace y LED de estado
void nodo_sensor_init(nodo_t nodo);
void nodo_sensor_update(uint32_t ahora);
