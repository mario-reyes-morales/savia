#pragma once
#include <stdint.h>

// Página para configurar el Wi-Fi y Telegram desde el móvil.
// Mientras está abierta el avisador sigue recibiendo alertas
void portal_abrir(void);
void portal_update(void);
bool portal_abierto(void);
// true si lleva demasiado tiempo abierto
bool portal_caducado(uint32_t ahora);
