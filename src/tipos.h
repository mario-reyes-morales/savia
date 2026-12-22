#pragma once
#include <stdint.h>

typedef enum {
    NODO_AVISADOR,
    NODO_PASILLO,
    NODO_COCINA,
    NUM_NODOS
} nodo_t;

// De menor a mayor prioridad
typedef enum {
    ALERTA_NODO_PERDIDO,
    ALERTA_TIMBRE,
    ALERTA_AGUA,
    ALERTA_GAS,
    ALERTA_FUEGO,
    NUM_ALERTAS
} alerta_t;

// Las llamadas avisan unos segundos y caducan. El resto son peligros o averías.
// Para añadir otra, como el telefonillo: docs/arquitectura.md
#define ES_LLAMADA(alerta)  ((alerta) == ALERTA_TIMBRE)

// Varias alertas caben en un byte: un bit por cada una
#define MASCARA(alerta)  ((uint8_t)(1u << (alerta)))

typedef enum {
    AVISO_REPOSO,
    AVISO_FIJO,       // alarma apagada, pero la causa sigue
    AVISO_PARPADEO    // nadie ha pulsado "Apagar alarma" todavía
} modo_aviso_t;

typedef struct {
    modo_aviso_t modo;
    alerta_t     alerta;
    uint32_t     desde;   // cambia cada vez que vuelve a saltar, para empezar de nuevo
} aviso_t;
