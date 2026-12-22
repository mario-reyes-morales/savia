#include <Arduino.h>
#include "nodo_sensor.h"
#include "enlace.h"
#include "pulsador.h"
#include "config.h"

// Envíos que faltan de la prueba de enlace
static int prueba_restantes = 0;
static uint32_t t_prueba = 0;

static void leer_consola(uint32_t ahora)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 't') enlace_timbre(ahora);
        if (c == 'p') prueba_restantes = prueba_restantes > 0 ? 0 : PRUEBA_NUM_ENVIOS;
    }
}

// Cada timbre espera a que se resuelva el anterior, para medirlos por separado
static void prueba_update(uint32_t ahora)
{
    if (prueba_restantes == 0 || !enlace_libre() || ahora - t_prueba < PRUEBA_PAUSA_MS) return;
    t_prueba = ahora;
    prueba_restantes--;
    enlace_timbre(ahora);
}

void setup()
{
    Serial.begin(115200);
    Serial.println("\nPASILLO. t: simular timbre, p: empezar o parar la prueba de enlace");
    pulsador_init(PIN_TIMBRE);
    nodo_sensor_init(NODO_PASILLO);
}

void loop()
{
    uint32_t ahora = millis();
    leer_consola(ahora);
    prueba_update(ahora);
    if (pulsador_pulsado(ahora)) enlace_timbre(ahora);
    nodo_sensor_update(ahora);
    delay(1);
}
