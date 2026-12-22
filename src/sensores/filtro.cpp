#include "filtro.h"

bool filtro_update(filtro_t *f, bool lectura, uint32_t ahora)
{
    if (lectura != f->candidato) {
        f->candidato = lectura;
        f->t_candidato = ahora;
    }
    if (f->candidato == f->valor || ahora - f->t_candidato < f->estable_ms) return false;
    f->valor = f->candidato;
    return true;
}

bool filtro_histeresis(bool antes, int lectura, int enciende, int apaga)
{
    if (lectura >= enciende) return true;
    if (lectura <= apaga) return false;
    return antes;
}
