#include <Arduino.h>
#include "config.h"
#include "nodo_sensor.h"
#include "enlace.h"
#include "sensor_agua.h"
#include "sensor_gas.h"
#include "sensor_llama.h"

// Alertas simuladas desde el monitor serie, para probar sin sensores
static bool sim_fuego = false;
static bool sim_agua = false;
static bool sim_gas = false;

// Para calibrar: agua en tantos por mil; llama y gas ya filtrados
static void escribir_lecturas(uint32_t ahora)
{
    if (HAY_AGUA) Serial.printf("agua=%d ", sensor_agua_milesimas());
    else Serial.print("agua=no ");
    if (HAY_LLAMA) Serial.printf("llama=%d ", sensor_llama_activo(ahora));
    else Serial.print("llama=no ");
    if (HAY_GAS) Serial.printf("gas=%d\n", sensor_gas_activo(ahora));
    else Serial.println("gas=no");
}

static void leer_consola(uint32_t ahora)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'f') sim_fuego = !sim_fuego;
        if (c == 'a') sim_agua = !sim_agua;
        if (c == 'g') sim_gas = !sim_gas;
        if (c == 'l') escribir_lecturas(ahora);
    }
}

void setup()
{
    Serial.begin(115200);
    Serial.println("\nCOCINA. f, a, g: poner o quitar fuego, agua y gas simulados. l: lecturas");
    sensor_llama_init();
    sensor_agua_init();
    sensor_gas_init();
    nodo_sensor_init(NODO_COCINA, nullptr);
}

void loop()
{
    uint32_t ahora = millis();
    leer_consola(ahora);
    enlace_estado(ALERTA_FUEGO, sensor_llama_activo(ahora) || sim_fuego, ahora);
    enlace_estado(ALERTA_AGUA, sensor_agua_activo(ahora) || sim_agua, ahora);
    enlace_estado(ALERTA_GAS, sensor_gas_activo(ahora) || sim_gas, ahora);
    nodo_sensor_update(ahora);
    delay(1);
}
