#pragma once
#include <stdint.h>
#include "ajustes.h"

// Avisos al móvil. Se envían desde otra tarea para no frenar las alertas locales
void telegram_init(const ajustes_t *a);
// Máscara de alertas de las que hay que avisar
void telegram_avisar(uint8_t alertas);
