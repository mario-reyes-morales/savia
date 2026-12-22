#include <Arduino.h>
#include "sensor_agua.h"
#include "filtro.h"
#include "config.h"

static filtro_t filtro = { AGUA_ESTABLE_MS, false, false, 0 };
static bool mojado = false;
static uint32_t t_lectura = 0;

void sensor_agua_init(void)
{
    // La entrada analógica no necesita configuración
}

int sensor_agua_milesimas(void)
{
    return (int)((long)analogRead(PIN_AGUA) * 1000 / ADC_MAXIMO);
}

bool sensor_agua_activo(uint32_t ahora)
{
    if (!HAY_AGUA) return false;
    if (ahora - t_lectura >= AGUA_PERIODO_MS) {
        t_lectura = ahora;
        mojado = filtro_histeresis(mojado, sensor_agua_milesimas(), AGUA_ENCIENDE, AGUA_APAGA);
    }
    filtro_update(&filtro, mojado, ahora);
    return filtro.valor;
}
