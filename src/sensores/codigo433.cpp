#include "codigo433.h"
#include "config.h"

#define MAX_PULSOS 200
#define MIN_PULSOS 20      // menos que esto suele ser ruido

static uint16_t trama[MAX_PULSOS];
static size_t n_trama;
static bool descartar;      // la trama tiene ruido: se espera a la siguiente

static uint16_t ultima[MAX_PULSOS];
static size_t n_ultima;

static codigo_t anterior;
static uint32_t t_anterior;
static int repetidos;

void codigo433_init(void)
{
    n_trama = n_ultima = 0;
    descartar = true;       // se empieza a mitad de una trama
    anterior = { 0, 0 };
    repetidos = 0;
}

bool codigo433_iguales(const codigo_t *a, const codigo_t *b)
{
    return a->pulsos != 0 && a->pulsos == b->pulsos && a->huella == b->huella;
}

const uint16_t *codigo433_trama(size_t *n)
{
    *n = n_ultima;
    return ultima;
}

// Cada pulso es corto o largo comparado con el más corto de su mismo nivel: los
// receptores alargan un nivel y acortan el otro
static codigo_t resumir(void)
{
    uint16_t minimo[2] = { 0xFFFF, 0xFFFF };
    for (size_t i = 0; i < n_trama; i++) {
        uint16_t &m = minimo[trama[i] & 1];
        if (trama[i] < m) m = trama[i];
    }
    uint32_t h = 2166136261u;   // FNV-1a
    for (size_t i = 0; i < n_trama; i++) {
        int nivel = trama[i] & 1;
        bool largo = trama[i] > minimo[nivel] * 3u / 2;
        h = (h ^ (uint32_t)(nivel * 2 + largo)) * 16777619u;
    }
    return { (uint16_t)n_trama, h };
}

static bool cerrar_trama(uint32_t ahora, codigo_t *codigo)
{
    bool valida = !descartar && n_trama >= MIN_PULSOS;
    if (valida) {
        *codigo = resumir();
        for (size_t i = 0; i < n_trama; i++) ultima[i] = trama[i];
        n_ultima = n_trama;
    }
    n_trama = 0;
    descartar = false;
    if (!valida) return false;

    bool seguido = codigo433_iguales(codigo, &anterior) && ahora - t_anterior < RF_REPETICION_MS;
    repetidos = seguido ? repetidos + 1 : 1;
    anterior = *codigo;
    t_anterior = ahora;
    return repetidos >= RF_REPETICIONES;
}

bool codigo433_pulso(uint16_t pulso, uint32_t ahora, codigo_t *codigo)
{
    if (pulso >= RF_SEPARACION_US) return cerrar_trama(ahora, codigo);
    if (pulso < RF_RUIDO_US || n_trama == MAX_PULSOS) descartar = true;
    else trama[n_trama++] = pulso;
    return false;
}
