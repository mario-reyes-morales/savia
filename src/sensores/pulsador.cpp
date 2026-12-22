#include <Arduino.h>
#include "pulsador.h"
#include "filtro.h"
#include "config.h"

static uint8_t pin_pulsador;
static filtro_t filtro = { PULSADOR_ESTABLE_MS, false, false, 0 };

void pulsador_init(uint8_t pin)
{
    pin_pulsador = pin;
    pinMode(pin, INPUT_PULLUP);
}

bool pulsador_apretado(void)
{
    return digitalRead(pin_pulsador) == LOW;
}

bool pulsador_pulsado(uint32_t ahora)
{
    return filtro_update(&filtro, pulsador_apretado(), ahora) && filtro.valor;
}
