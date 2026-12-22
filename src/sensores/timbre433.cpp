#include <Arduino.h>
#include <EEPROM.h>
#include "timbre433.h"
#include "codigo433.h"
#include "config.h"

#define TAM_BUFER 512       // potencia de 2
#define MARCA     0x5A71A433
#define TAM_MUESTRA 200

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

// Diagnóstico: de todo lo que llega se guarda el tramo más limpio
static bool diagnosticando = false;
static uint32_t t_diagnostico = 0;
static uint16_t muestra[TAM_MUESTRA], mejor[TAM_MUESTRA];
static size_t n_muestra = 0, n_mejor = 0;
static int ruido_muestra = 0, ruido_mejor = 0;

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

static bool activado(void)
{
    if (!HAY_TIMBRE_433) Serial.println("Timbre 433 desactivado: pon HAY_TIMBRE_433 a 1 en config.h");
    return HAY_TIMBRE_433;
}

void timbre433_aprender(uint32_t ahora)
{
    if (!activado()) return;
    aprendiendo = true;
    t_aprender = ahora;
    Serial.println("Timbre 433: llama ahora con el boton de la puerta");
}

// Duraciones en microsegundos: positivas a nivel alto y negativas a nivel bajo
static void escribir_pulsos(const uint16_t *trama, size_t n)
{
    Serial.printf("RF,%u", (unsigned)n);
    for (size_t i = 0; i < n; i++) Serial.printf(",%d", (trama[i] & 1) ? trama[i] : -(int)trama[i]);
    Serial.println();
}

static void escribir_trama(void)
{
    size_t n;
    const uint16_t *trama = codigo433_trama(&n);
    escribir_pulsos(trama, n);
}

void timbre433_diagnosticar(uint32_t ahora)
{
    if (!activado()) return;
    diagnosticando = true;
    t_diagnostico = ahora;
    n_muestra = n_mejor = 0;
    ruido_muestra = 0;
    Serial.println("Timbre 433: escuchando 5 s. Llama varias veces");
}

static void apuntar_muestra(uint16_t pulso)
{
    muestra[n_muestra++] = pulso;
    if (pulso < 2 * RF_RUIDO_US) ruido_muestra++;
    if (n_muestra < TAM_MUESTRA) return;
    if (n_mejor == 0 || ruido_muestra < ruido_mejor) {
        memcpy(mejor, muestra, sizeof(mejor));
        n_mejor = TAM_MUESTRA;
        ruido_mejor = ruido_muestra;
    }
    n_muestra = 0;
    ruido_muestra = 0;
}

static void terminar_diagnostico(void)
{
    diagnosticando = false;
    // Con muy poca señal no se llega a llenar ninguna muestra
    if (n_mejor > 0) escribir_pulsos(mejor, n_mejor);
    else escribir_pulsos(muestra, n_muestra);
}

static void guardar(const codigo_t *codigo)
{
    bool habia = aprendido.pulsos != 0;
    bool igual = codigo433_iguales(codigo, &aprendido);
    aprendido = *codigo;
    aprendiendo = false;
    guardado_t g = { MARCA, *codigo };
    EEPROM.put(0, g);
    bool ok = EEPROM.commit();
    Serial.printf("Timbre 433: %s, %u pulsos, huella %08lX\n", ok ? "aprendido" : "ERROR al guardar",
                  codigo->pulsos, (unsigned long)codigo->huella);
    if (habia) Serial.println(igual ? "  igual que el anterior" : "  distinto del anterior");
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
        if (diagnosticando) apuntar_muestra(pulso);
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
    if (diagnosticando && ahora - t_diagnostico > RF_DIAGNOSTICO_MS) terminar_diagnostico();
    return llamada;
}
