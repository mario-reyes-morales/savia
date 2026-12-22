#include <Arduino.h>
#include "sensor_gas.h"
#include "filtro.h"
#include "config.h"

static filtro_t filtro = { GAS_ESTABLE_MS, false, false, 0 };
static bool caliente = false;

void sensor_gas_init(void)
{
    // Sin pull-up: con el divisor, el nivel bajo no llegaría a bajar lo suficiente
    if (HAY_GAS) pinMode(PIN_GAS, INPUT);
}

bool sensor_gas_activo(uint32_t ahora)
{
    if (!HAY_GAS) return false;
    // Se recuerda, porque millis() vuelve a cero a los 49 días
    if (ahora >= GAS_CALENTAMIENTO_MS) caliente = true;
    if (!caliente) return false;
    filtro_update(&filtro, digitalRead(PIN_GAS) == GAS_NIVEL_ON, ahora);
    return filtro.valor;
}
