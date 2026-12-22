#pragma once
#include <stdint.h>

// Una lectura solo se da por buena si se mantiene un tiempo, para que un rebote
// o un pico de ruido no se conviertan en una alerta
typedef struct {
    uint32_t estable_ms;
    bool     valor;
    bool     candidato;
    uint32_t t_candidato;
} filtro_t;

// true justo cuando cambia el valor filtrado
bool filtro_update(filtro_t *f, bool lectura, uint32_t ahora);
// Se activa al llegar a "enciende" y no se apaga hasta bajar de "apaga"
bool filtro_histeresis(bool antes, int lectura, int enciende, int apaga);
