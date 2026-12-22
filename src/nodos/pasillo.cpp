#include <Arduino.h>
#include "nodo_sensor.h"
#include "enlace.h"
#include "luz_llamada.h"
#include "pulsador.h"
#include "timbre433.h"
#include "config.h"

// Envíos que faltan de la prueba de enlace
static int prueba_restantes = 0;
static uint32_t t_prueba = 0;

static void llamar(uint32_t ahora)
{
    luz_llamada_enviando();
    enlace_llamada(ALERTA_TIMBRE, ahora);
}

static void on_evento(bool entregado)
{
    luz_llamada_resultado(entregado, millis());
}

static void leer_consola(uint32_t ahora)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 't') llamar(ahora);
        if (c == 'c') timbre433_aprender(ahora);
        if (c == 'd') timbre433_diagnosticar(ahora);
        if (c == 'p') prueba_restantes = prueba_restantes > 0 ? 0 : PRUEBA_NUM_ENVIOS;
    }
}

// Cada timbre espera a que se resuelva el anterior, para medirlos por separado
static void prueba_update(uint32_t ahora)
{
    if (prueba_restantes == 0 || !enlace_libre() || ahora - t_prueba < PRUEBA_PAUSA_MS) return;
    t_prueba = ahora;
    prueba_restantes--;
    llamar(ahora);
}

void setup()
{
    Serial.begin(115200);
    Serial.println("\nPASILLO. t: simular timbre, p: prueba de enlace, c y d: aprender y diagnosticar el timbre de 433 MHz");
    pulsador_init(PIN_TIMBRE);
    timbre433_init();
    luz_llamada_init();
    nodo_sensor_init(NODO_PASILLO, on_evento);
}

void loop()
{
    uint32_t ahora = millis();
    leer_consola(ahora);
    prueba_update(ahora);
    if (pulsador_pulsado(ahora) || timbre433_pulsado(ahora)) llamar(ahora);
    nodo_sensor_update(ahora);
    // Con la hora actual: el resultado puede ser posterior a "ahora"
    luz_llamada_update(millis());
    delay(1);
}
