#include "enlace.h"
#include "config.h"

#define TAM_COLA 8

typedef struct {
    tipo_mensaje_t tipo;
    alerta_t alerta;
    bool     activa;
    uint32_t creado;
} pendiente_t;

static nodo_t nodo;
static uint32_t arranque;
static enlace_radio_t radio;
static void (*cb_resultado)(const resultado_t *r);

static pendiente_t cola[TAM_COLA];
static int en_cola;
static uint8_t activas;

// Mensaje en curso: hasta que no se confirma no se pasa al siguiente
static bool en_vuelo;
static pendiente_t actual;
static uint32_t secuencia;
static uint32_t t_envio;
static uint16_t intentos;
static int intentos_canal;

static uint8_t canal;
static bool conectado;
static uint32_t t_ultimo_ack;

void enlace_init(nodo_t n, uint32_t arr, const enlace_radio_t *r, void (*on_resultado)(const resultado_t *))
{
    nodo = n;
    arranque = arr;
    radio = *r;
    cb_resultado = on_resultado;
    en_cola = 0;
    activas = 0;
    en_vuelo = false;
    secuencia = 0;
    canal = CANAL_INICIAL;
    conectado = false;
    t_ultimo_ack = 0;
}

static void sacar_de_cola(void)
{
    for (int i = 1; i < en_cola; i++) cola[i - 1] = cola[i];
    en_cola--;
}

static void encolar(alerta_t alerta, bool activa, uint32_t ahora)
{
    // Si se llena se pierde el más antiguo. El estado de fuego, gas y agua no se pierde,
    // porque va completo en el campo "activas" de cada mensaje
    if (en_cola == TAM_COLA) sacar_de_cola();
    cola[en_cola++] = { MSG_EVENTO, alerta, activa, ahora };
}

void enlace_llamada(alerta_t alerta, uint32_t ahora)
{
    encolar(alerta, true, ahora);
}

void enlace_estado(alerta_t alerta, bool activa, uint32_t ahora)
{
    bool antes = (activas & MASCARA(alerta)) != 0;
    if (antes == activa) return;
    if (activa) activas |= MASCARA(alerta);
    else activas &= (uint8_t)~MASCARA(alerta);
    encolar(alerta, activa, ahora);
}

static void transmitir(uint32_t ahora)
{
    mensaje_t m = { actual.tipo, nodo, actual.alerta, actual.activa, activas, arranque, secuencia };
    uint8_t datos[TAM_MENSAJE];
    protocolo_codificar(&m, datos);
    radio.enviar(datos, TAM_MENSAJE);
    t_envio = ahora;
    intentos++;
    intentos_canal++;
}

static void terminar(bool entregado, uint32_t ahora)
{
    en_vuelo = false;
    if (cb_resultado == nullptr) return;
    resultado_t r = { actual.tipo, secuencia, entregado, ahora - actual.creado, intentos, canal };
    cb_resultado(&r);
}

// Avisar de una llamada de hace rato confunde más que ayuda
static bool caducado(const pendiente_t *p, uint32_t ahora)
{
    return p->tipo == MSG_EVENTO && ES_LLAMADA(p->alerta) && ahora - p->creado > CADUCIDAD_LLAMADA_MS;
}

static bool elegir_siguiente(uint32_t ahora)
{
    if (en_cola > 0) {
        actual = cola[0];
        sacar_de_cola();
        return true;
    }
    if (!conectado || ahora - t_ultimo_ack >= LATIDO_MS) {
        actual = { MSG_LATIDO, ALERTA_TIMBRE, false, ahora };
        return true;
    }
    return false;
}

static void cambiar_de_canal(void)
{
    conectado = false;
    canal = canal % NUM_CANALES + 1;
    intentos_canal = 0;
    radio.buscar_en_canal(canal);
}

void enlace_update(uint32_t ahora)
{
    if (en_vuelo && caducado(&actual, ahora)) terminar(false, ahora);
    // Un evento real no espera a que se confirme un latido
    if (en_vuelo && actual.tipo == MSG_LATIDO && en_cola > 0) en_vuelo = false;

    if (!en_vuelo) {
        if (!elegir_siguiente(ahora)) return;
        en_vuelo = true;
        secuencia++;
        intentos = 0;
        intentos_canal = 0;
        transmitir(ahora);
        return;
    }

    if (ahora - t_envio < ESPERA_ACK_MS) return;
    if (intentos_canal >= (conectado ? INTENTOS_POR_CANAL : INTENTOS_BUSCANDO)) cambiar_de_canal();
    transmitir(ahora);
}

bool enlace_recibir_ack(const mensaje_t *ack, uint32_t ahora)
{
    if (ack->tipo != MSG_ACK || ack->nodo != nodo) return false;
    if (!en_vuelo || ack->arranque != arranque || ack->secuencia != secuencia) return false;
    conectado = true;
    t_ultimo_ack = ahora;
    terminar(true, ahora);
    return true;
}

bool enlace_conectado(void)
{
    return conectado;
}

bool enlace_libre(void)
{
    return en_cola == 0 && !(en_vuelo && actual.tipo == MSG_EVENTO);
}
