#include <Arduino.h>
#include "luz_llamada.h"
#include "config.h"

typedef enum { LUZ_APAGADA, LUZ_ENVIANDO, LUZ_RECIBIDO } luz_t;

static luz_t luz = LUZ_APAGADA;
static uint32_t t_recibido = 0;

void luz_llamada_init(void)
{
    pinMode(PIN_LUZ_LLAMADA, OUTPUT);
    digitalWrite(PIN_LUZ_LLAMADA, LOW);
}

void luz_llamada_enviando(void)
{
    luz = LUZ_ENVIANDO;
}

void luz_llamada_resultado(bool entregado, uint32_t ahora)
{
    luz = entregado ? LUZ_RECIBIDO : LUZ_APAGADA;
    t_recibido = ahora;
}

void luz_llamada_update(uint32_t ahora)
{
    if (luz == LUZ_RECIBIDO && ahora - t_recibido > LUZ_RECIBIDO_MS) luz = LUZ_APAGADA;
    bool parpadeo = ahora / 250 % 2 == 0;
    digitalWrite(PIN_LUZ_LLAMADA, luz == LUZ_RECIBIDO || (luz == LUZ_ENVIANDO && parpadeo));
}
