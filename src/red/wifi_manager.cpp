#include <WiFi.h>
#include "wifi_manager.h"
#include "radio.h"
#include "config.h"

typedef enum {
    RED_SIN_CONFIGURAR,
    RED_CONECTANDO,
    RED_CONECTADA,
    RED_ESPERANDO
} estado_red_t;

static estado_red_t estado = RED_SIN_CONFIGURAR;
static String ssid;
static String clave;
static uint8_t canal = CANAL_INICIAL;
static uint32_t t_estado = 0;

static void ir_a(estado_red_t nuevo, uint32_t ahora)
{
    estado = nuevo;
    t_estado = ahora;
}

static void conectar(uint32_t ahora)
{
    WiFi.begin(ssid.c_str(), clave.c_str());
    ir_a(RED_CONECTANDO, ahora);
}

// Mientras busca la red, la ESP32 salta de canal y no oye a los nodos. Por eso cada
// intento es corto y, si falla, se vuelve al último canal bueno hasta el siguiente
static void esperar(const char *motivo, uint32_t ahora)
{
    WiFi.disconnect();
    radio_fijar_canal(canal);
    Serial.printf("Wi-Fi: %s\n", motivo);
    ir_a(RED_ESPERANDO, ahora);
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
    conectar(millis());
}

void wifi_manager_update(bool pausa, uint32_t ahora)
{
    bool hay_red = WiFi.status() == WL_CONNECTED;

    switch (estado) {
    case RED_SIN_CONFIGURAR:
        break;

    case RED_CONECTANDO:
        if (hay_red) {
            canal = WiFi.channel();
            Serial.printf("Wi-Fi conectado, canal %u\n", canal);
            ir_a(RED_CONECTADA, ahora);
        } else if (ahora - t_estado > WIFI_INTENTO_MS) {
            esperar("no se ha podido conectar", ahora);
        }
        break;

    case RED_CONECTADA:
        if (!hay_red) esperar("conexión perdida", ahora);
        break;

    case RED_ESPERANDO:
        if (!pausa && ahora - t_estado > WIFI_REINTENTO_MS) conectar(ahora);
        break;
    }
}

bool wifi_manager_conectado(void)
{
    return estado == RED_CONECTADA;
}
