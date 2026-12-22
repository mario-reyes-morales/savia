#include <Arduino.h>
#include "nodo_sensor.h"
#include "enlace.h"
#include "radio.h"
#include "config.h"

static void (*cb_evento)(bool entregado);

// Una línea por mensaje, en CSV, para poder analizarla con herramientas/resumen.py
static void on_resultado(const resultado_t *r)
{
    Serial.printf("RES,%s,%lu,%d,%lu,%u,%u\n", r->tipo == MSG_EVENTO ? "evento" : "latido",
                  (unsigned long)r->secuencia, r->entregado, (unsigned long)r->latencia_ms,
                  r->intentos, r->canal);
    if (r->tipo == MSG_EVENTO && cb_evento != nullptr) cb_evento(r->entregado);
}

void nodo_sensor_init(nodo_t nodo, void (*on_evento)(bool entregado))
{
    cb_evento = on_evento;
    pinMode(PIN_LED, OUTPUT);
    digitalWrite(PIN_LED, !LED_NIVEL_ON);
    if (!radio_init(CANAL_INICIAL)) {
        Serial.println("ERROR: no arranca ESP-NOW. Reinicio en 3 s");
        delay(3000);
        ESP.restart();
    }
    const enlace_radio_t radio = { radio_enviar, radio_buscar_en_canal };
    enlace_init(nodo, radio_aleatorio(), &radio, on_resultado);
    Serial.println("RES,tipo,secuencia,entregado,latencia_ms,intentos,canal");
}

void nodo_sensor_update(uint32_t ahora)
{
    mensaje_t m;
    uint8_t mac[6];
    while (radio_recibir(&m, mac)) {
        if (enlace_recibir_ack(&m, ahora)) radio_recordar_destino(mac);
    }
    enlace_update(ahora);
    // Encendido: hay avisador al otro lado
    digitalWrite(PIN_LED, enlace_conectado() ? LED_NIVEL_ON : !LED_NIVEL_ON);
}
