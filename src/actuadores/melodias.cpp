#include "melodias.h"

#define MAX_NOTAS 15

typedef struct {
    uint16_t hz;    // 0: silencio
    uint16_t ms;    // 0: hueco sin usar de la tabla
} nota_t;

// Cada pitido de fuego mezcla grave y agudo: el grave lo oye mejor quien ha perdido
// audición, y el agudo es el que más fuerte suena en un zumbador pequeño
#define PITIDO_FUEGO  { 520, 125 }, { 2600, 125 }, { 520, 125 }, { 2600, 125 }

// Provisionales: hay que oírlas en el zumbador real
static const nota_t MELODIAS[NUM_ALERTAS][MAX_NOTAS] = {
    // NODO_PERDIDO: dos notas que bajan, cada 20 s
    { { 800, 150 }, { 600, 250 }, { 0, 19600 } },
    // TIMBRE: ding-dong
    { { 1319, 400 }, { 1047, 600 }, { 0, 1000 } },
    // AGUA: dos gotas
    { { 900, 40 }, { 1300, 40 }, { 1900, 40 }, { 0, 200 },
      { 900, 40 }, { 1300, 40 }, { 1900, 40 }, { 0, 800 } },
    // GAS: cuatro pitidos cortos y pausa, parecido a un detector de monóxido
    { { 2600, 100 }, { 0, 100 }, { 2600, 100 }, { 0, 100 },
      { 2600, 100 }, { 0, 100 }, { 2600, 100 }, { 0, 1500 } },
    // FUEGO: tres pitidos largos y pausa, el ritmo de las alarmas de evacuación
    { PITIDO_FUEGO, { 0, 500 }, PITIDO_FUEGO, { 0, 500 }, PITIDO_FUEGO, { 0, 1500 } },
};

uint16_t melodias_tono(alerta_t alerta, uint32_t t)
{
    const nota_t *notas = MELODIAS[alerta];
    uint32_t duracion = 0;
    for (int i = 0; i < MAX_NOTAS; i++) duracion += notas[i].ms;

    t %= duracion;
    for (int i = 0; i < MAX_NOTAS; i++) {
        if (t < notas[i].ms) return notas[i].hz;
        t -= notas[i].ms;
    }
    return 0;
}
