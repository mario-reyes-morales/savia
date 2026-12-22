#pragma once
#include <stdint.h>

void sensor_agua_init(void);
int sensor_agua_milesimas(void);
bool sensor_agua_activo(uint32_t ahora);
