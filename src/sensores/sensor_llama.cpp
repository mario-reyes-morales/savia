#include <Arduino.h>
#include "sensor_llama.h"
#include "filtro.h"
#include "config.h"

static filtro_t filtro = { LLAMA_ESTABLE_MS, false, false, 0 };

void sensor_llama_init(void)
{
    if (HAY_LLAMA) pinMode(PIN_LLAMA, INPUT_PULLUP);
}

bool sensor_llama_activo(uint32_t ahora)
{
    if (!HAY_LLAMA) return false;
    filtro_update(&filtro, digitalRead(PIN_LLAMA) == LLAMA_NIVEL_ON, ahora);
    return filtro.valor;
}
