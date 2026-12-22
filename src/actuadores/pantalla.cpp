#include "pantalla.h"
#include "config.h"

// Falta elegir la biblioteca: depende del modelo de la pantalla. Todo lo que cambie
// con el modelo se queda en este archivo
#if HAY_PANTALLA
#error "Falta programar la pantalla: ver docs/conexiones.md"
#endif

void pantalla_init(void)
{
}

void pantalla_mostrar(const aviso_t *aviso)
{
    (void)aviso;
}
