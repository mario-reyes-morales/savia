#pragma once
#include <stdint.h>
#include "ajustes.h"

// Conexión a la red de casa. Es opcional: sin ella las alertas locales funcionan igual
void wifi_manager_init(const ajustes_t *a);
// "pausa" retrasa los reintentos, porque al buscar la red se cambia de canal un momento
void wifi_manager_update(bool pausa, uint32_t ahora);
bool wifi_manager_conectado(void);
