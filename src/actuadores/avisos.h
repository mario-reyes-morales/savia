#pragma once
#include <stdint.h>
#include "tipos.h"

// Anillo LED, vibración, zumbador y LED de la placa
void avisos_init(void);
void avisos_mostrar(const aviso_t *aviso, uint32_t ahora);
