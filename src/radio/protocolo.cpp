#include "protocolo.h"

static void poner_u32(uint8_t *p, uint32_t v)
{
    for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i));
}

static uint32_t leer_u32(const uint8_t *p)
{
    uint32_t v = 0;
    for (int i = 0; i < 4; i++) v |= (uint32_t)p[i] << (8 * i);
    return v;
}

void protocolo_codificar(const mensaje_t *m, uint8_t datos[TAM_MENSAJE])
{
    datos[0] = PROTOCOLO_MAGIA & 0xFF;
    datos[1] = PROTOCOLO_MAGIA >> 8;
    datos[2] = PROTOCOLO_VERSION;
    datos[3] = m->tipo;
    datos[4] = m->nodo;
    datos[5] = m->alerta;
    datos[6] = m->activa ? 1 : 0;
    datos[7] = m->activas;
    poner_u32(datos + 8, m->arranque);
    poner_u32(datos + 12, m->secuencia);
}

bool protocolo_decodificar(const uint8_t *datos, size_t len, mensaje_t *m)
{
    if (len != TAM_MENSAJE) return false;
    if (datos[0] != (PROTOCOLO_MAGIA & 0xFF) || datos[1] != (PROTOCOLO_MAGIA >> 8)) return false;
    if (datos[2] != PROTOCOLO_VERSION) return false;
    if (datos[3] < MSG_LATIDO || datos[3] > MSG_ACK) return false;
    if (datos[4] >= NUM_NODOS || datos[5] >= NUM_ALERTAS || datos[6] > 1) return false;

    m->tipo = (tipo_mensaje_t)datos[3];
    m->nodo = (nodo_t)datos[4];
    m->alerta = (alerta_t)datos[5];
    m->activa = datos[6] == 1;
    m->activas = datos[7];
    m->arranque = leer_u32(datos + 8);
    m->secuencia = leer_u32(datos + 12);
    return true;
}
