#include <Arduino.h>
#include "nodo_sensor.h"
#include "enlace.h"
#include "sensor_agua.h"
#include "sensor_gas.h"
#include "sensor_llama.h"

// Alertas simuladas desde el monitor serie, para probar sin sensores
static bool sim_fuego = false;
static bool sim_agua = false;
static bool sim_gas = false;

static void leer_consola(void)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'f') sim_fuego = !sim_fuego;
        if (c == 'a') sim_agua = !sim_agua;
        if (c == 'g') sim_gas = !sim_gas;
    }
}

void setup()
{
    Serial.begin(115200);
    Serial.println("\nCOCINA. f, a, g: poner o quitar fuego, agua y gas simulados");
    sensor_llama_init();
    sensor_agua_init();
    sensor_gas_init();
    nodo_sensor_init(NODO_COCINA);
}

void loop()
{
    uint32_t ahora = millis();
    leer_consola();
    enlace_estado(ALERTA_FUEGO, sensor_llama_activo(ahora) || sim_fuego, ahora);
    enlace_estado(ALERTA_AGUA, sensor_agua_activo(ahora) || sim_agua, ahora);
    enlace_estado(ALERTA_GAS, sensor_gas_activo(ahora) || sim_gas, ahora);
    nodo_sensor_update(ahora);
    delay(1);
}
