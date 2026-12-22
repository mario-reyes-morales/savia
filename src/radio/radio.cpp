#include <Arduino.h>
#include <string.h>
#include "radio.h"

#if defined(ESP32)
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#else
#include <ESP8266WiFi.h>
#include <espnow.h>
extern "C" {
#include <user_interface.h>
}
#endif

#define TAM_COLA 8

typedef struct {
    uint8_t mac[6];
    uint8_t datos[TAM_MENSAJE];
} recibido_t;

static const uint8_t A_TODOS[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
static uint8_t destino[6] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

// Cola entre la función de recepción, que se ejecuta en la tarea Wi-Fi, y loop()
static recibido_t cola[TAM_COLA];
static volatile int primero = 0;
static volatile int cuantos = 0;

#if defined(ESP32)
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
#define BLOQUEAR()     portENTER_CRITICAL(&mux)
#define DESBLOQUEAR()  portEXIT_CRITICAL(&mux)
#else
#define BLOQUEAR()     noInterrupts()
#define DESBLOQUEAR()  interrupts()
#endif

static void guardar(const uint8_t *mac, const uint8_t *datos, int len)
{
    if (len != TAM_MENSAJE) return;
    BLOQUEAR();
    // Si está llena se descarta: el nodo no recibirá el ACK y lo repetirá
    if (cuantos < TAM_COLA) {
        recibido_t *r = &cola[(primero + cuantos) % TAM_COLA];
        memcpy(r->mac, mac, 6);
        memcpy(r->datos, datos, TAM_MENSAJE);
        cuantos = cuantos + 1;
    }
    DESBLOQUEAR();
}

#if defined(ESP32)
static void on_recibir(const uint8_t *mac, const uint8_t *datos, int len) { guardar(mac, datos, len); }
#else
static void on_recibir(uint8_t *mac, uint8_t *datos, uint8_t len) { guardar(mac, datos, len); }
#endif

// ESP-NOW exige registrar cada dirección antes de enviarle nada
static void registrar(const uint8_t mac[6])
{
#if defined(ESP32)
    if (esp_now_is_peer_exist(mac)) return;
    esp_now_peer_info_t par = {};
    memcpy(par.peer_addr, mac, 6);
    par.channel = 0;    // el canal en el que esté la radio
    par.ifidx = WIFI_IF_STA;
    esp_now_add_peer(&par);
#else
    uint8_t copia[6];
    memcpy(copia, mac, 6);
    if (esp_now_is_peer_exist(copia) > 0) return;
    esp_now_add_peer(copia, ESP_NOW_ROLE_COMBO, 0, nullptr, 0);
#endif
}

void radio_fijar_canal(uint8_t canal)
{
#if defined(ESP32)
    esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE);
#else
    wifi_set_channel(canal);
#endif
}

bool radio_init(uint8_t canal)
{
    WiFi.persistent(false);
    WiFi.mode(WIFI_STA);
#if defined(ESP32)
    WiFi.setSleep(false);    // con ahorro de energía se pierden mensajes
    esp_wifi_set_country_code("ES", true);    // en España se usan los canales 1 a 13
#else
    WiFi.disconnect();       // para que no intente unirse a una red guardada
    WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
    radio_fijar_canal(canal);
    if (esp_now_init() != 0) return false;
#if defined(ESP8266)
    esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
#endif
    esp_now_register_recv_cb(on_recibir);
    return true;
}

// No se mira el resultado del envío: la entrega la confirma el ACK de la aplicación
void radio_enviar_a(const uint8_t mac[6], const uint8_t *datos, size_t len)
{
    registrar(mac);
    esp_now_send((uint8_t *)mac, (uint8_t *)datos, len);
}

bool radio_recibir(mensaje_t *m, uint8_t mac[6])
{
    for (;;) {
        recibido_t r;
        BLOQUEAR();
        bool hay = cuantos > 0;
        if (hay) {
            r = cola[primero];
            primero = (primero + 1) % TAM_COLA;
            cuantos = cuantos - 1;
        }
        DESBLOQUEAR();
        if (!hay) return false;
        if (!protocolo_decodificar(r.datos, TAM_MENSAJE, m)) continue;
        memcpy(mac, r.mac, 6);
        return true;
    }
}

uint32_t radio_aleatorio(void)
{
#if defined(ESP32)
    return esp_random();
#else
    return os_random();
#endif
}

void radio_enviar(const uint8_t *datos, size_t len)   { radio_enviar_a(destino, datos, len); }

void radio_recordar_destino(const uint8_t mac[6])     { memcpy(destino, mac, 6); }

void radio_buscar_en_canal(uint8_t canal)
{
    memcpy(destino, A_TODOS, 6);
    radio_fijar_canal(canal);
}
