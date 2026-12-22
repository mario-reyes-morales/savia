#include <string.h>
#include "alertas.h"
#include "config.h"

typedef struct {
    bool     visto;       // solo se vigilan los nodos que han hablado alguna vez
    bool     perdido;
    uint32_t t_ultimo;
    uint32_t arranque;
    uint32_t secuencia;
    uint8_t  activas;
} estado_nodo_t;

typedef struct {
    bool     activa;      // la causa sigue presente
    bool     pendiente;   // nadie la ha confirmado
    uint32_t desde;       // cuándo saltó o cuándo se confirmó
} estado_alerta_t;

static estado_nodo_t nodos[NUM_NODOS];
static estado_alerta_t alertas[NUM_ALERTAS];
static uint8_t nuevas;

void alertas_init(void)
{
    memset(nodos, 0, sizeof(nodos));
    memset(alertas, 0, sizeof(alertas));
    nuevas = 0;
}

static void saltar(alerta_t a, uint32_t ahora)
{
    alertas[a].pendiente = true;
    alertas[a].desde = ahora;
    nuevas |= MASCARA(a);
}

// Que el fuego se apague solo no borra el aviso: hay que confirmarlo
static void poner(alerta_t a, bool activa, uint32_t ahora)
{
    if (activa && !alertas[a].activa) saltar(a, ahora);
    alertas[a].activa = activa;
}

static void actualizar_alertas(uint32_t ahora)
{
    uint8_t activas = 0;
    bool perdido = false;
    for (int i = 0; i < NUM_NODOS; i++) {
        activas |= nodos[i].activas;
        perdido = perdido || nodos[i].perdido;
    }
    for (int a = ALERTA_AGUA; a <= ALERTA_FUEGO; a++) poner((alerta_t)a, activas & MASCARA(a), ahora);

    // La pérdida de un nodo sí se borra sola cuando vuelve
    poner(ALERTA_NODO_PERDIDO, perdido, ahora);
    if (!perdido) alertas[ALERTA_NODO_PERDIDO].pendiente = false;
}

bool alertas_recibir(const mensaje_t *m, uint32_t ahora, mensaje_t *ack)
{
    if (m->tipo == MSG_ACK || m->nodo == NODO_AVISADOR) return false;
    estado_nodo_t *n = &nodos[m->nodo];

    // También se responde a los repetidos: si llegan es que se perdió el ACK anterior
    *ack = { MSG_ACK, m->nodo, ALERTA_TIMBRE, false, 0, m->arranque, m->secuencia };

    bool mismo_arranque = n->visto && m->arranque == n->arranque;
    bool atrasado = mismo_arranque && m->secuencia < n->secuencia;
    bool repetido = mismo_arranque && m->secuencia == n->secuencia;

    n->visto = true;
    n->perdido = false;
    n->t_ultimo = ahora;
    if (!atrasado) {
        n->arranque = m->arranque;
        n->secuencia = m->secuencia;
        n->activas = m->activas;
    }

    bool evento = m->tipo == MSG_EVENTO && m->activa && !repetido && !atrasado;
    // Se avisa aunque la causa haya terminado antes de que llegue el mensaje
    if (evento && !alertas[m->alerta].activa) {
        saltar(m->alerta, ahora);
        // Así actualizar_alertas() no la cuenta otra vez como nueva
        alertas[m->alerta].activa = (m->activas & MASCARA(m->alerta)) != 0;
    }
    actualizar_alertas(ahora);
    return true;
}

void alertas_update(uint32_t ahora)
{
    for (int i = 0; i < NUM_NODOS; i++) {
        if (nodos[i].visto && ahora - nodos[i].t_ultimo > NODO_PERDIDO_MS) nodos[i].perdido = true;
    }
    actualizar_alertas(ahora);

    for (int a = 0; a < NUM_ALERTAS; a++) {
        if (ES_LLAMADA(a) && ahora - alertas[a].desde > DURACION_LLAMADA_MS) alertas[a].pendiente = false;
    }

    // Un peligro confirmado que sigue activo vuelve a avisar pasado un tiempo
    for (int a = ALERTA_AGUA; a <= ALERTA_FUEGO; a++) {
        const estado_alerta_t *e = &alertas[a];
        if (e->activa && !e->pendiente && ahora - e->desde > REPETIR_AVISO_MS) saltar((alerta_t)a, ahora);
    }
}

// Solo se confirma la que se está mostrando: si hay más, aparece la siguiente
void alertas_confirmar(uint32_t ahora)
{
    aviso_t aviso = alertas_aviso();
    if (aviso.modo != AVISO_PARPADEO) return;
    alertas[aviso.alerta].pendiente = false;
    alertas[aviso.alerta].desde = ahora;
}

aviso_t alertas_aviso(void)
{
    for (int a = NUM_ALERTAS - 1; a >= 0; a--) {
        if (alertas[a].pendiente) return { AVISO_PARPADEO, (alerta_t)a, alertas[a].desde };
    }
    for (int a = NUM_ALERTAS - 1; a >= 0; a--) {
        if (alertas[a].activa) return { AVISO_FIJO, (alerta_t)a, alertas[a].desde };
    }
    return { AVISO_REPOSO, ALERTA_NODO_PERDIDO, 0 };
}

uint8_t alertas_nuevas(void)
{
    uint8_t n = nuevas;
    nuevas = 0;
    return n;
}

bool alertas_nodo_perdido(nodo_t nodo)
{
    return nodos[nodo].perdido;
}

const char *alertas_nombre(alerta_t alerta)
{
    static const char *NOMBRES[NUM_ALERTAS] = { "NODO PERDIDO", "TIMBRE", "AGUA", "GAS", "FUEGO" };
    return NOMBRES[alerta];
}
