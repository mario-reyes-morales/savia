#include <unity.h>
#include <deque>
#include <random>
#include <vector>
#include "alertas.h"
#include "codigo433.h"
#include "config.h"
#include "enlace.h"
#include "filtro.h"
#include "melodias.h"

// Una casa simulada: un nodo y el avisador unidos por una radio con retardo y pérdidas

struct paquete_t {
    uint32_t llega;
    std::vector<uint8_t> datos;
};

static uint32_t t;
static double perdida;
static bool perder_acks;
static uint8_t canal_nodo, canal_avisador;
static bool sin_router;    // el avisador deja su canal un momento para buscar la red
static std::mt19937 azar;
static std::deque<paquete_t> ida, vuelta;
static int saltos[NUM_ALERTAS];    // veces que ha saltado cada alerta
static int entregados, caducados;
static resultado_t ultimo;

static bool se_pierde() { return std::uniform_real_distribution<>(0, 1)(azar) < perdida; }

static bool buscando_red() { return sin_router && t % (WIFI_PAUSA_MS + WIFI_BUSCAR_MS) < WIFI_BUSCAR_MS; }

static void enviar(const uint8_t *datos, size_t len)
{
    if (buscando_red()) return;
    if (canal_nodo == canal_avisador && !se_pierde()) ida.push_back({ t + 2, { datos, datos + len } });
}

static void buscar_en_canal(uint8_t canal) { canal_nodo = canal; }

static void on_resultado(const resultado_t *r)
{
    ultimo = *r;
    if (r->tipo == MSG_EVENTO) (r->entregado ? entregados : caducados)++;
}

static void empezar(nodo_t nodo, uint32_t inicio = 0)
{
    static const enlace_radio_t radio = { enviar, buscar_en_canal };
    t = inicio;
    perdida = 0;
    perder_acks = false;
    sin_router = false;
    canal_nodo = canal_avisador = CANAL_INICIAL;
    azar.seed(1234);
    ida.clear();
    vuelta.clear();
    for (int &s : saltos) s = 0;
    entregados = caducados = 0;
    alertas_init();
    enlace_init(nodo, 77, &radio, on_resultado);
}

static void avanzar(uint32_t ms)
{
    for (uint32_t i = 0; i < ms; i++, t++) {
        mensaje_t m, ack;
        while (!ida.empty() && (int32_t)(t - ida.front().llega) >= 0) {
            TEST_ASSERT_TRUE(protocolo_decodificar(ida.front().datos.data(), ida.front().datos.size(), &m));
            ida.pop_front();
            if (!alertas_recibir(&m, t, &ack)) continue;
            uint8_t datos[TAM_MENSAJE];
            protocolo_codificar(&ack, datos);
            if (!perder_acks && !se_pierde()) vuelta.push_back({ t + 2, { datos, datos + TAM_MENSAJE } });
        }
        while (!vuelta.empty() && (int32_t)(t - vuelta.front().llega) >= 0) {
            protocolo_decodificar(vuelta.front().datos.data(), TAM_MENSAJE, &m);
            vuelta.pop_front();
            enlace_recibir_ack(&m, t);
        }
        enlace_update(t);
        alertas_update(t);
        uint8_t nuevas = alertas_nuevas();
        for (int a = 0; a < NUM_ALERTAS; a++) saltos[a] += (nuevas & MASCARA(a)) != 0;
    }
}

#define COMPROBAR_AVISO(modo_, alerta_)                \
    do {                                               \
        aviso_t a_ = alertas_aviso();                  \
        TEST_ASSERT_EQUAL(modo_, a_.modo);             \
        TEST_ASSERT_EQUAL(alerta_, a_.alerta);         \
    } while (0)
#define COMPROBAR_REPOSO() TEST_ASSERT_EQUAL(AVISO_REPOSO, alertas_aviso().modo)

void setUp() {}
void tearDown() {}

// ---------- Protocolo y filtros ----------

static void test_mensaje_ida_y_vuelta()
{
    mensaje_t a = { MSG_EVENTO, NODO_COCINA, ALERTA_FUEGO, true, 0x14, 0xDEADBEEF, 0x01020304 }, b;
    uint8_t d[TAM_MENSAJE];
    protocolo_codificar(&a, d);
    TEST_ASSERT_TRUE(protocolo_decodificar(d, TAM_MENSAJE, &b));
    TEST_ASSERT_EQUAL(a.tipo, b.tipo);
    TEST_ASSERT_EQUAL(a.nodo, b.nodo);
    TEST_ASSERT_EQUAL(a.alerta, b.alerta);
    TEST_ASSERT_TRUE(b.activa);
    TEST_ASSERT_EQUAL_HEX8(a.activas, b.activas);
    TEST_ASSERT_EQUAL_HEX32(a.arranque, b.arranque);
    TEST_ASSERT_EQUAL_HEX32(a.secuencia, b.secuencia);
}

static void test_mensaje_invalido()
{
    mensaje_t m = { MSG_LATIDO, NODO_PASILLO, ALERTA_TIMBRE, false, 0, 1, 1 };
    uint8_t d[TAM_MENSAJE];
    protocolo_codificar(&m, d);
    TEST_ASSERT_FALSE(protocolo_decodificar(d, TAM_MENSAJE - 1, &m));
    for (int i = 0; i <= 6; i++) {
        uint8_t x[TAM_MENSAJE];
        for (int j = 0; j < TAM_MENSAJE; j++) x[j] = d[j];
        x[i] = 0xEE;
        TEST_ASSERT_FALSE(protocolo_decodificar(x, TAM_MENSAJE, &m));
    }
}

static void test_filtro_ignora_rebotes()
{
    filtro_t f = { 30, false, false, 0 };
    int cambios = 0;
    for (uint32_t i = 0; i < 20; i++) cambios += filtro_update(&f, i % 2, i);
    TEST_ASSERT_EQUAL(0, cambios);
    for (uint32_t i = 20; i < 100; i++) cambios += filtro_update(&f, true, i);
    TEST_ASSERT_EQUAL(1, cambios);
    TEST_ASSERT_TRUE(f.valor);
}

static void test_histeresis()
{
    TEST_ASSERT_FALSE(filtro_histeresis(false, 399, 400, 250));
    TEST_ASSERT_TRUE(filtro_histeresis(false, 400, 400, 250));
    TEST_ASSERT_TRUE(filtro_histeresis(true, 300, 400, 250));
    TEST_ASSERT_FALSE(filtro_histeresis(true, 250, 400, 250));
}

// ---------- Entrega ----------

static void test_encuentra_el_canal()
{
    empezar(NODO_PASILLO);
    canal_avisador = 11;
    avanzar(NUM_CANALES * INTENTOS_BUSCANDO * ESPERA_ACK_MS + 100);
    TEST_ASSERT_TRUE(enlace_conectado());
    TEST_ASSERT_EQUAL(11, canal_nodo);
    canal_avisador = 6;    // el router cambia de canal
    avanzar(15000);
    TEST_ASSERT_EQUAL(6, canal_nodo);
}

static void test_router_caido_no_retrasa_los_avisos()
{
    empezar(NODO_PASILLO);
    avanzar(1000);
    sin_router = true;
    uint32_t peor = 0;
    for (int i = 0; i < 500; i++) {
        enlace_llamada(ALERTA_TIMBRE, t);
        avanzar(1500 + i * 7 % 1000);    // cada aviso cae en un momento distinto de la búsqueda
        TEST_ASSERT_EQUAL(i + 1, entregados);
        TEST_ASSERT_TRUE(enlace_conectado());
        if (ultimo.tipo == MSG_EVENTO && ultimo.latencia_ms > peor) peor = ultimo.latencia_ms;
    }
    TEST_ASSERT_GREATER_THAN(ESPERA_ACK_MS, peor);    // alguno ha coincidido con la búsqueda
    TEST_ASSERT_LESS_THAN(300, peor);
}

static void test_con_perdidas_no_falta_ni_se_repite_ninguno()
{
    empezar(NODO_PASILLO);
    perdida = 0.4;
    for (int i = 0; i < 200; i++) {
        enlace_llamada(ALERTA_TIMBRE, t);
        avanzar(5000);
    }
    avanzar(20000);
    TEST_ASSERT_EQUAL(200, entregados);
    TEST_ASSERT_EQUAL(200, saltos[ALERTA_TIMBRE]);
}

static void test_ack_perdido_no_duplica()
{
    empezar(NODO_PASILLO);
    avanzar(100);
    perder_acks = true;
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(200);
    perder_acks = false;
    avanzar(5000);
    TEST_ASSERT_EQUAL(1, saltos[ALERTA_TIMBRE]);
    TEST_ASSERT_EQUAL(1, entregados);
}

static void test_timbre_viejo_no_se_entrega()
{
    empezar(NODO_PASILLO);
    avanzar(100);
    perdida = 1;
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(CADUCIDAD_LLAMADA_MS + 1000);
    perdida = 0;
    avanzar(5000);
    TEST_ASSERT_EQUAL(0, saltos[ALERTA_TIMBRE]);
    TEST_ASSERT_EQUAL(1, caducados);
    TEST_ASSERT_TRUE(enlace_conectado());
}

static void test_latencia()
{
    empezar(NODO_PASILLO);
    avanzar(100);
    TEST_ASSERT_TRUE(enlace_libre());
    enlace_llamada(ALERTA_TIMBRE, t);
    TEST_ASSERT_FALSE(enlace_libre());
    avanzar(20);
    TEST_ASSERT_TRUE(enlace_libre());
    TEST_ASSERT_EQUAL(4, ultimo.latencia_ms);    // 2 ms de ida y 2 de vuelta
    TEST_ASSERT_EQUAL(1, ultimo.intentos);
}

// ---------- Alertas ----------

static void test_timbre_se_apaga_solo()
{
    empezar(NODO_PASILLO);
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(20);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_TIMBRE);
    avanzar(DURACION_LLAMADA_MS + 10);
    COMPROBAR_REPOSO();
}

static void test_timbre_repetido_vuelve_a_sonar()
{
    empezar(NODO_PASILLO);
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(10000);
    uint32_t primera = alertas_aviso().desde;
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(10000);
    // Sigue avisando, porque los 15 s cuentan desde la última llamada
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_TIMBRE);
    TEST_ASSERT_NOT_EQUAL(primera, alertas_aviso().desde);
    avanzar(6000);
    COMPROBAR_REPOSO();
}

static void test_timbre_tras_confirmar_vuelve_a_avisar()
{
    empezar(NODO_PASILLO);
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(100);
    alertas_apagar(t);
    COMPROBAR_REPOSO();
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(100);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_TIMBRE);
}

static void test_fuego_exige_confirmacion()
{
    empezar(NODO_COCINA);
    enlace_estado(ALERTA_FUEGO, true, t);
    avanzar(500);
    enlace_estado(ALERTA_FUEGO, false, t);
    avanzar(60000);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_FUEGO);
    TEST_ASSERT_EQUAL(1, saltos[ALERTA_FUEGO]);
    alertas_apagar(t);
    COMPROBAR_REPOSO();
}

static void test_fuego_confirmado_sigue_visible_y_repite()
{
    empezar(NODO_COCINA);
    enlace_estado(ALERTA_FUEGO, true, t);
    avanzar(500);
    alertas_apagar(t);
    avanzar(1000);
    COMPROBAR_AVISO(AVISO_FIJO, ALERTA_FUEGO);
    avanzar(REPETIR_AVISO_MS);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_FUEGO);
    TEST_ASSERT_EQUAL(2, saltos[ALERTA_FUEGO]);
}

static void test_fuego_breve_sin_conexion_tambien_avisa()
{
    empezar(NODO_COCINA);
    avanzar(100);
    perdida = 1;
    enlace_estado(ALERTA_FUEGO, true, t);
    avanzar(1000);
    enlace_estado(ALERTA_FUEGO, false, t);
    avanzar(1000);
    perdida = 0;
    avanzar(5000);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_FUEGO);
    TEST_ASSERT_EQUAL(1, saltos[ALERTA_FUEGO]);
}

static void test_prioridad()
{
    empezar(NODO_COCINA);
    enlace_estado(ALERTA_FUEGO, true, t);
    enlace_estado(ALERTA_AGUA, true, t);
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(500);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_FUEGO);
    enlace_estado(ALERTA_FUEGO, false, t);
    avanzar(500);
    alertas_apagar(t);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_AGUA);
}

static void test_confirmar_no_oculta_otra_alerta()
{
    empezar(NODO_COCINA);
    enlace_estado(ALERTA_FUEGO, true, t);
    enlace_estado(ALERTA_AGUA, true, t);
    avanzar(500);
    enlace_estado(ALERTA_AGUA, false, t);
    avanzar(500);
    // El agua ya ha cesado y nadie la ha visto: tiene que mostrarse después del fuego
    alertas_apagar(t);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_AGUA);
    alertas_apagar(t);
    COMPROBAR_AVISO(AVISO_FIJO, ALERTA_FUEGO);
}

static void test_avisador_reiniciado_recupera_el_fuego()
{
    empezar(NODO_COCINA);
    enlace_estado(ALERTA_FUEGO, true, t);
    avanzar(1000);
    alertas_init();
    avanzar(LATIDO_MS + 100);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_FUEGO);
}

static void test_nodo_perdido_y_recuperado()
{
    empezar(NODO_PASILLO);
    avanzar(1000);
    perdida = 1;
    avanzar(NODO_PERDIDO_MS + 100);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_NODO_PERDIDO);
    TEST_ASSERT_TRUE(alertas_nodo_perdido(NODO_PASILLO));
    perdida = 0;
    avanzar(5000);
    COMPROBAR_REPOSO();
}

static void test_nodo_reiniciado_no_se_toma_por_repetido()
{
    empezar(NODO_PASILLO);
    mensaje_t ack;
    mensaje_t latido = { MSG_LATIDO, NODO_PASILLO, ALERTA_TIMBRE, false, 0, 1, 500 };
    mensaje_t timbre = { MSG_EVENTO, NODO_PASILLO, ALERTA_TIMBRE, true, 0, 2, 1 };
    alertas_recibir(&latido, 0, &ack);
    alertas_recibir(&timbre, 10, &ack);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_TIMBRE);
}

static void test_segundo_nodo_perdido_vuelve_a_avisar()
{
    empezar(NODO_PASILLO);
    mensaje_t ack;
    mensaje_t pasillo = { MSG_LATIDO, NODO_PASILLO, ALERTA_TIMBRE, false, 0, 1, 1 };
    mensaje_t cocina = { MSG_LATIDO, NODO_COCINA, ALERTA_TIMBRE, false, 0, 2, 1 };
    alertas_recibir(&pasillo, 0, &ack);
    alertas_recibir(&cocina, 20000, &ack);
    alertas_update(NODO_PERDIDO_MS + 1);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_NODO_PERDIDO);
    alertas_apagar(NODO_PERDIDO_MS + 1);
    COMPROBAR_AVISO(AVISO_FIJO, ALERTA_NODO_PERDIDO);
    alertas_update(20000 + NODO_PERDIDO_MS + 1);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_NODO_PERDIDO);
}

static void test_vigila_los_nodos_de_antes_del_reinicio()
{
    alertas_init();
    alertas_vigilar(MASCARA(NODO_COCINA), 0);
    TEST_ASSERT_EQUAL(MASCARA(NODO_COCINA), alertas_nodos());
    alertas_update(NODO_PERDIDO_MS);
    COMPROBAR_REPOSO();
    alertas_update(NODO_PERDIDO_MS + 1);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_NODO_PERDIDO);
    TEST_ASSERT_TRUE(alertas_nodo_perdido(NODO_COCINA));
    alertas_vigilar(0, NODO_PERDIDO_MS + 2);
    alertas_update(NODO_PERDIDO_MS + 2);
    COMPROBAR_REPOSO();
}

static void test_desbordamiento_de_millis()
{
    empezar(NODO_PASILLO, 0xFFFFFFFF - 5000);
    avanzar(4000);
    enlace_llamada(ALERTA_TIMBRE, t);
    avanzar(3000);
    TEST_ASSERT_EQUAL(1, saltos[ALERTA_TIMBRE]);
    COMPROBAR_AVISO(AVISO_PARPADEO, ALERTA_TIMBRE);
    avanzar(60000);
    COMPROBAR_REPOSO();
}

static void test_cada_alerta_suena_distinta()
{
    for (int a = 0; a < NUM_ALERTAS; a++) {
        TEST_ASSERT_NOT_EQUAL(0, melodias_tono((alerta_t)a, 0));    // empieza sonando
        for (int b = a + 1; b < NUM_ALERTAS; b++) {
            int distintos = 0;
            for (uint32_t ms = 0; ms < 2000; ms++)
                distintos += melodias_tono((alerta_t)a, ms) != melodias_tono((alerta_t)b, ms);
            TEST_ASSERT_GREATER_THAN(500, distintos);
        }
    }
}

static void test_melodia_se_repite()
{
    // El timbre dura 2 s: "ding", "dong", pausa y otra vez "ding"
    TEST_ASSERT_EQUAL(1319, melodias_tono(ALERTA_TIMBRE, 399));
    TEST_ASSERT_EQUAL(1047, melodias_tono(ALERTA_TIMBRE, 400));
    TEST_ASSERT_EQUAL(0, melodias_tono(ALERTA_TIMBRE, 1000));
    TEST_ASSERT_EQUAL(1319, melodias_tono(ALERTA_TIMBRE, 2000));
    // El fuego: tres pitidos de 500 ms con 500 de silencio, y 1500 de pausa
    TEST_ASSERT_EQUAL(0, melodias_tono(ALERTA_FUEGO, 500));
    TEST_ASSERT_EQUAL(0, melodias_tono(ALERTA_FUEGO, 3999));
    TEST_ASSERT_EQUAL(520, melodias_tono(ALERTA_FUEGO, 4000));
}

// ---------- Timbre de 433 MHz ----------

static int reconocidos;
static codigo_t reconocido;

static void pulso(int us, bool nivel)
{
    codigo_t c;
    if (!codigo433_pulso(PULSO(us, nivel), t, &c)) return;
    reconocidos++;
    reconocido = c;
}

// Trama de 24 bits con pulsos de 1 y 3 partes, y un 15 % de error en cada duración
static void trama(uint32_t bits, int separacion = 10000)
{
    std::uniform_real_distribution<> error(0.85, 1.15);
    for (int i = 23; i >= 0; i--) {
        bool uno = bits >> i & 1;
        pulso((int)((uno ? 1050 : 350) * error(azar)) - 60, true);    // el receptor acorta
        pulso((int)((uno ? 350 : 1050) * error(azar)) + 60, false);   // y alarga
        t++;
    }
    pulso(350, true);
    pulso(separacion, false);
    t += 10;
}

static void empezar433()
{
    azar.seed(1234);
    t = 0;
    reconocidos = 0;
    codigo433_init();
    pulso(10000, false);
}

static void test_433_reconoce_el_mismo_boton()
{
    empezar433();
    trama(0xA53C71);
    TEST_ASSERT_EQUAL(0, reconocidos);
    trama(0xA53C71);
    TEST_ASSERT_EQUAL(1, reconocidos);
    codigo_t primero = reconocido;
    t += 60000;
    for (int i = 0; i < 20; i++) trama(0xA53C71);
    TEST_ASSERT_GREATER_THAN(10, reconocidos);
    TEST_ASSERT_TRUE(codigo433_iguales(&primero, &reconocido));
}

static void test_433_distingue_otro_boton()
{
    empezar433();
    for (int i = 0; i < 2; i++) trama(0xA53C71);
    codigo_t uno = reconocido;
    for (int i = 0; i < 2; i++) trama(0xA53C73);
    TEST_ASSERT_EQUAL(2, reconocidos);
    TEST_ASSERT_FALSE(codigo433_iguales(&uno, &reconocido));
}

// Tres repeticiones, muy juntas, y la primera estropeada por el ruido anterior
static void test_433_con_pocas_repeticiones()
{
    empezar433();
    pulso(500, true);
    pulso(400, false);
    for (int i = 0; i < 3; i++) trama(0xA53C71, 2300);
    TEST_ASSERT_GREATER_THAN(0, reconocidos);
}

static void test_433_ignora_el_ruido()
{
    empezar433();
    std::uniform_int_distribution<> us(20, 4000);
    for (int i = 0; i < 500000; i++) {
        pulso(us(azar), i % 2);
        if (i % 2 == 0) t++;
    }
    TEST_ASSERT_EQUAL(0, reconocidos);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_mensaje_ida_y_vuelta);
    RUN_TEST(test_mensaje_invalido);
    RUN_TEST(test_filtro_ignora_rebotes);
    RUN_TEST(test_histeresis);
    RUN_TEST(test_encuentra_el_canal);
    RUN_TEST(test_router_caido_no_retrasa_los_avisos);
    RUN_TEST(test_con_perdidas_no_falta_ni_se_repite_ninguno);
    RUN_TEST(test_ack_perdido_no_duplica);
    RUN_TEST(test_timbre_viejo_no_se_entrega);
    RUN_TEST(test_latencia);
    RUN_TEST(test_timbre_se_apaga_solo);
    RUN_TEST(test_timbre_repetido_vuelve_a_sonar);
    RUN_TEST(test_timbre_tras_confirmar_vuelve_a_avisar);
    RUN_TEST(test_fuego_exige_confirmacion);
    RUN_TEST(test_fuego_confirmado_sigue_visible_y_repite);
    RUN_TEST(test_fuego_breve_sin_conexion_tambien_avisa);
    RUN_TEST(test_prioridad);
    RUN_TEST(test_confirmar_no_oculta_otra_alerta);
    RUN_TEST(test_avisador_reiniciado_recupera_el_fuego);
    RUN_TEST(test_nodo_perdido_y_recuperado);
    RUN_TEST(test_nodo_reiniciado_no_se_toma_por_repetido);
    RUN_TEST(test_segundo_nodo_perdido_vuelve_a_avisar);
    RUN_TEST(test_vigila_los_nodos_de_antes_del_reinicio);
    RUN_TEST(test_desbordamiento_de_millis);
    RUN_TEST(test_cada_alerta_suena_distinta);
    RUN_TEST(test_melodia_se_repite);
    RUN_TEST(test_433_reconoce_el_mismo_boton);
    RUN_TEST(test_433_distingue_otro_boton);
    RUN_TEST(test_433_con_pocas_repeticiones);
    RUN_TEST(test_433_ignora_el_ruido);
    return UNITY_END();
}
