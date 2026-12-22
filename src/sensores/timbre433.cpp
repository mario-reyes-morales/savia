#include <Arduino.h>
#include <EEPROM.h>
#include "timbre433.h"
#include "codigo433.h"
#include "config.h"

#define TAM_BUFER 512       // potencia de 2
#define MARCA     0x5A71A433

typedef struct {
    uint32_t marca;         // para distinguir una memoria sin usar
    codigo_t codigo;
} guardado_t;

static volatile uint16_t bufer[TAM_BUFER];
static volatile uint16_t escritos = 0;
static uint16_t leidos = 0;

static codigo_t aprendido = { 0, 0 };
static bool aprendiendo = false;
static uint32_t t_aprender = 0;
static uint32_t t_senal = 0;
static bool hubo_senal = false;

static void IRAM_ATTR on_cambio(void)
{
    static uint32_t anterior = 0;
    uint32_t t = micros();
    uint32_t us = t - anterior;
    anterior = t;
    if ((uint16_t)(escritos - leidos) >= TAM_BUFER) return;
    // Si ahora está a nivel alto, el pulso que termina era bajo
    bufer[escritos % TAM_BUFER] = PULSO(us > 0xFFFE ? 0xFFFE : us, !digitalRead(PIN_RF));
    escritos = escritos + 1;
}

void timbre433_init(void)
{
    if (!HAY_TIMBRE_433) return;
    EEPROM.begin(sizeof(guardado_t));
    guardado_t g;
    EEPROM.get(0, g);
    if (g.marca == MARCA) aprendido = g.codigo;
    if (aprendido.pulsos == 0) Serial.println("Timbre 433: sin aprender. Escribe c y llama al timbre");

    codigo433_init();
    pinMode(PIN_RF, INPUT);
    attachInterrupt(digitalPinToInterrupt(PIN_RF), on_cambio, CHANGE);
}

void timbre433_aprender(uint32_t ahora)
{
    if (!HAY_TIMBRE_433) {
        Serial.println("Timbre 433 desactivado: pon HAY_TIMBRE_433 a 1 en config.h");
        return;
    }
    aprendiendo = true;
    t_aprender = ahora;
    Serial.println("Timbre 433: llama ahora con el boton de la puerta");
}

// Duraciones en microsegundos: positivas a nivel alto y negativas a nivel bajo
static void escribir_trama(void)
{
    size_t n;
    const uint16_t *trama = codigo433_trama(&n);
    Serial.printf("RF,%u", (unsigned)n);
    for (size_t i = 0; i < n; i++) Serial.printf(",%d", (trama[i] & 1) ? trama[i] : -(int)trama[i]);
    Serial.println();
}

static void guardar(const codigo_t *codigo)
{
    aprendido = *codigo;
    aprendiendo = false;
    guardado_t g = { MARCA, *codigo };
    EEPROM.put(0, g);
    bool ok = EEPROM.commit();
    Serial.printf("Timbre 433: %s, %u pulsos, huella %08lX\n", ok ? "aprendido" : "ERROR al guardar",
                  codigo->pulsos, (unsigned long)codigo->huella);
    escribir_trama();
}

bool timbre433_pulsado(uint32_t ahora)
{
    if (!HAY_TIMBRE_433) return false;

    bool llamada = false;
    codigo_t codigo;
    while (leidos != escritos) {
        uint16_t pulso = bufer[leidos % TAM_BUFER];
        leidos++;
        if (!codigo433_pulso(pulso, ahora, &codigo)) continue;
        if (aprendiendo) guardar(&codigo);
        if (!codigo433_iguales(&codigo, &aprendido)) continue;
        // El botón repite el código muchas veces en cada llamada: solo cuenta la primera
        if (!hubo_senal || ahora - t_senal > RF_FIN_LLAMADA_MS) llamada = true;
        hubo_senal = true;
        t_senal = ahora;
    }

    if (aprendiendo && ahora - t_aprender > RF_APRENDER_MS) {
        aprendiendo = false;
        Serial.println("Timbre 433: no se ha repetido ningun codigo. Ultima trama recibida:");
        escribir_trama();
    }
    return llamada;
}
