#pragma once
#include <stdint.h>
#include "tipos.h"

// Lo que comparten el pasillo y la cocina: radio, enlace y LED de estado
// "on_evento" avisa de si un aviso ha llegado o ha caducado. Puede ser nullptr
void nodo_sensor_init(nodo_t nodo, void (*on_evento)(bool entregado));
void nodo_sensor_update(uint32_t ahora);
