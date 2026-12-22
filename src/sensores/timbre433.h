#pragma once
#include <stdint.h>

// Botón inalámbrico de 433 MHz que ya hay en la puerta, con un receptor RXB6
void timbre433_init(void);
// Durante unos segundos, guarda como timbre el botón que se pulse
void timbre433_aprender(uint32_t ahora);
// true una vez por llamada
bool timbre433_pulsado(uint32_t ahora);
