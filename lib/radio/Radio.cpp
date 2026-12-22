#include "Radio.h"

#include <string.h>

#if defined(ESP32)
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <espnow.h>
extern "C" {
#include <user_interface.h>
}
#else
#error "Placa no soportada: usa ESP32 o ESP8266"
#endif

static const uint8_t A_TODOS[6] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};

// Cola entre la función de recepción, que corre en la tarea Wi-Fi, y loop().
static constexpr uint8_t TAM_COLA = 8;
static Recibido cola[TAM_COLA];
static volatile uint8_t primero = 0, cuantos = 0;

#if defined(ESP32)
static portMUX_TYPE cerrojo = portMUX_INITIALIZER_UNLOCKED;
#define BLOQUEAR() portENTER_CRITICAL(&cerrojo)
#define DESBLOQUEAR() portEXIT_CRITICAL(&cerrojo)
#else
#define BLOQUEAR() noInterrupts()
#define DESBLOQUEAR() interrupts()
#endif

static void guardar(const uint8_t* mac, const uint8_t* datos, int longitud) {
  if (longitud != int(TAM_TRAMA)) return;
  BLOQUEAR();
  // Si está llena se descarta: el emisor no recibirá el ACK y lo reintentará.
  if (cuantos < TAM_COLA) {
    Recibido& r = cola[(primero + cuantos) % TAM_COLA];
    memcpy(r.mac, mac, 6);
    memcpy(r.datos, datos, TAM_TRAMA);
    cuantos = cuantos + 1;
  }
  DESBLOQUEAR();
}

#if defined(ESP32)
#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void alRecibir(const esp_now_recv_info_t* info, const uint8_t* datos, int longitud) {
  guardar(info->src_addr, datos, longitud);
}
#else
static void alRecibir(const uint8_t* mac, const uint8_t* datos, int longitud) {
  guardar(mac, datos, longitud);
}
#endif
#else
static void alRecibir(uint8_t* mac, uint8_t* datos, uint8_t longitud) {
  guardar(mac, datos, longitud);
}
#endif

static void fijarCanal(uint8_t canal) {
#if defined(ESP32)
  esp_wifi_set_channel(canal, WIFI_SECOND_CHAN_NONE);
#else
  wifi_set_channel(canal);
#endif
}

static void asegurarPar(const uint8_t* mac) {
#if defined(ESP32)
  if (esp_now_is_peer_exist(mac)) return;
  esp_now_peer_info_t par = {};
  memcpy(par.peer_addr, mac, 6);
  par.channel = 0;  // el canal en el que esté la radio
  par.ifidx = WIFI_IF_STA;
  par.encrypt = false;
  esp_now_add_peer(&par);
#else
  uint8_t copia[6];
  memcpy(copia, mac, 6);
  if (esp_now_is_peer_exist(copia) > 0) return;
  esp_now_add_peer(copia, ESP_NOW_ROLE_COMBO, 0, nullptr, 0);
#endif
}

bool Radio::iniciar(uint8_t canal) {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
#if defined(ESP32)
  WiFi.setSleep(false);
#else
  WiFi.disconnect();  // evita que intente unirse a una red guardada y cambie de canal
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#endif
  fijarCanal(canal);
  if (esp_now_init() != 0) return false;
#if defined(ESP8266)
  esp_now_set_self_role(ESP_NOW_ROLE_COMBO);
#endif
  esp_now_register_recv_cb(alRecibir);
  asegurarPar(A_TODOS);
  return true;
}

bool Radio::leer(Recibido& r) {
  bool hay = false;
  BLOQUEAR();
  if (cuantos > 0) {
    r = cola[primero];
    primero = (primero + 1) % TAM_COLA;
    cuantos = cuantos - 1;
    hay = true;
  }
  DESBLOQUEAR();
  return hay;
}

void Radio::enviarA(const uint8_t* mac, const uint8_t* datos, size_t longitud) {
  asegurarPar(mac);
  // El resultado no se mira aquí: la entrega la confirma el ACK de la aplicación.
#if defined(ESP32)
  esp_now_send(mac, datos, longitud);
#else
  esp_now_send(const_cast<uint8_t*>(mac), const_cast<uint8_t*>(datos), int(longitud));
#endif
}

void Radio::enviar(const uint8_t* datos, size_t longitud) { enviarA(destino_, datos, longitud); }

void Radio::buscarEnCanal(uint8_t canal) {
  memcpy(destino_, A_TODOS, 6);
  fijarCanal(canal);
}

void Radio::recordarDestino(const uint8_t* mac) { memcpy(destino_, mac, 6); }

uint32_t Radio::aleatorio() {
#if defined(ESP32)
  return esp_random();
#else
  return os_random();
#endif
}
