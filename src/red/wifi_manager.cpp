#include <WiFi.h>
#include "wifi_manager.h"
#include "radio.h"
#include "config.h"

typedef enum {
    RED_SIN_CONFIGURAR,
    RED_ESPERANDO,
    RED_BUSCANDO,
    RED_CONECTANDO,
    RED_CONECTADA
} estado_red_t;

static estado_red_t estado = RED_SIN_CONFIGURAR;
static String ssid;
static String clave;
static uint8_t canal = CANAL_INICIAL;       // donde esperan los nodos
static uint8_t canal_buscado = CANAL_INICIAL;
static uint32_t t_estado = 0;
static uint32_t espera = 0;

static void ir_a(estado_red_t nuevo, uint32_t ahora)
{
    estado = nuevo;
    t_estado = ahora;
}

static void esperar(uint32_t ms, uint32_t ahora)
{
    radio_fijar_canal(canal);
    espera = ms;
    ir_a(RED_ESPERANDO, ahora);
}

// Fuera de su canal, la ESP32 no oye a los nodos. Por eso la red se busca en un solo
// canal cada vez: es menos de lo que tarda un nodo en rendirse y buscar en otro canal
static void buscar(uint32_t ahora)
{
    WiFi.scanNetworks(true, true, false, WIFI_BUSCAR_MS, canal_buscado, ssid.c_str());
    canal_buscado = canal_buscado % NUM_CANALES + 1;
    ir_a(RED_BUSCANDO, ahora);
}

static void terminar_busqueda(int redes, uint32_t ahora)
{
    if (redes <= 0) {
        WiFi.scanDelete();
        esperar(WIFI_PAUSA_MS, ahora);
        return;
    }
    // Se adopta el canal del router aunque luego falle la clave: así los siguientes
    // intentos se hacen en el canal donde ya están los nodos
    canal = WiFi.channel(0);
    canal_buscado = canal;
    WiFi.scanDelete();
    WiFi.begin(ssid.c_str(), clave.c_str(), canal);
    ir_a(RED_CONECTANDO, ahora);
}

static void desconectar(const char *motivo, uint32_t ms, uint32_t ahora)
{
    WiFi.disconnect();
    Serial.printf("Wi-Fi: %s\n", motivo);
    esperar(ms, ahora);
}

void wifi_manager_init(const ajustes_t *a)
{
    if (a->ssid.isEmpty()) {
        Serial.println("Wi-Fi sin configurar: solo alertas locales");
        return;
    }
    ssid = a->ssid;
    clave = a->clave;
    WiFi.setAutoReconnect(false);
    Serial.println("Wi-Fi: buscando la red");
    buscar(millis());
}

void wifi_manager_update(bool pausa, uint32_t ahora)
{
    bool hay_red = WiFi.status() == WL_CONNECTED;

    switch (estado) {
    case RED_SIN_CONFIGURAR:
        break;

    case RED_ESPERANDO:
        if (!pausa && ahora - t_estado > espera) buscar(ahora);
        break;

    case RED_BUSCANDO: {
        int redes = WiFi.scanComplete();
        if (redes != WIFI_SCAN_RUNNING) terminar_busqueda(redes, ahora);
        break;
    }

    case RED_CONECTANDO:
        if (hay_red) {
            canal = WiFi.channel();
            Serial.printf("Wi-Fi conectado, canal %u\n", canal);
            ir_a(RED_CONECTADA, ahora);
        } else if (ahora - t_estado > WIFI_INTENTO_MS) {
            desconectar("no se ha podido conectar. ¿Es correcta la clave?", WIFI_REINTENTO_MS, ahora);
        }
        break;

    case RED_CONECTADA:
        if (!hay_red) desconectar("conexión perdida, buscando la red", WIFI_PAUSA_MS, ahora);
        break;
    }
}

bool wifi_manager_conectado(void)
{
    return estado == RED_CONECTADA;
}
