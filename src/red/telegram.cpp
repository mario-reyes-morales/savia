#include <Arduino.h>
#include <esp_http_client.h>
#include "telegram.h"
#include "wifi_manager.h"
#include "tipos.h"
#include "config.h"

// Está en ESP-IDF, pero Arduino tapa su cabecera con otra del mismo nombre
extern "C" esp_err_t esp_crt_bundle_attach(void *conf);

static const char *TEXTOS[NUM_ALERTAS] = {
    "Un sensor ha dejado de responder",
    "Llaman al timbre",
    "Hay agua en la cocina",
    "Posible fuga de gas en la cocina",
    "Fuego en la cocina",
};

static String url;
static String chat;
static TaskHandle_t tarea = nullptr;

// Lo escriben loop() y la tarea de envío
static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint8_t pendientes = 0;
static uint32_t t_aviso[NUM_ALERTAS];

static bool enviar(alerta_t alerta)
{
    String cuerpo = "{\"chat_id\":\"" + chat + "\",\"text\":\"" + TEXTOS[alerta] + "\"}";
    esp_http_client_config_t cfg = {};
    cfg.url = url.c_str();
    cfg.method = HTTP_METHOD_POST;
    cfg.timeout_ms = 10000;
    cfg.crt_bundle_attach = esp_crt_bundle_attach;    // comprueba el certificado del servidor

    esp_http_client_handle_t cliente = esp_http_client_init(&cfg);
    if (cliente == nullptr) return false;
    esp_http_client_set_header(cliente, "Content-Type", "application/json");
    esp_http_client_set_post_field(cliente, cuerpo.c_str(), cuerpo.length());
    esp_err_t err = esp_http_client_perform(cliente);
    int codigo = esp_http_client_get_status_code(cliente);
    esp_http_client_cleanup(cliente);

    if (err != ESP_OK) Serial.printf("Telegram: error de red (%s)\n", esp_err_to_name(err));
    else if (codigo != 200) Serial.printf("Telegram: respuesta %d, revisa el token y el chat\n", codigo);
    return err == ESP_OK && codigo == 200;
}

// Devuelve la alerta más importante sin enviar, o -1. Descarta las que ya son viejas
static int siguiente(uint32_t *t)
{
    int elegida = -1;
    uint32_t ahora = millis();
    portENTER_CRITICAL(&mux);
    for (int a = 0; a < NUM_ALERTAS; a++) {
        uint32_t caduca = a == ALERTA_TIMBRE ? TELEGRAM_CADUCA_TIMBRE_MS : TELEGRAM_CADUCA_MS;
        if (!(pendientes & MASCARA(a))) continue;
        if ((int32_t)(ahora - t_aviso[a]) > (int32_t)caduca) {
            pendientes &= (uint8_t)~MASCARA(a);
            continue;
        }
        elegida = a;
        *t = t_aviso[a];
    }
    portEXIT_CRITICAL(&mux);
    return elegida;
}

static void marcar_enviada(int a, uint32_t t)
{
    portENTER_CRITICAL(&mux);
    // Si ha vuelto a saltar mientras se enviaba, se queda pendiente
    if (t_aviso[a] == t) pendientes &= (uint8_t)~MASCARA(a);
    portEXIT_CRITICAL(&mux);
}

static void telegram_task(void *arg)
{
    for (;;) {
        uint32_t t = 0;
        int a = siguiente(&t);
        if (a < 0) {
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        } else if (wifi_manager_conectado() && enviar((alerta_t)a)) {
            marcar_enviada(a, t);
        } else {
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TELEGRAM_REINTENTO_MS));
        }
    }
}

void telegram_init(const ajustes_t *a)
{
    if (a->telegram_token.isEmpty() || a->telegram_chat.isEmpty()) return;
    url = "https://api.telegram.org/bot" + a->telegram_token + "/sendMessage";
    chat = a->telegram_chat;
    if (xTaskCreate(telegram_task, "telegram", 8192, nullptr, 1, &tarea) != pdPASS) {
        Serial.println("Telegram: no se pudo crear la tarea");
        tarea = nullptr;
    }
}

void telegram_avisar(uint8_t alertas)
{
    if (tarea == nullptr || alertas == 0) return;
    uint32_t ahora = millis();
    portENTER_CRITICAL(&mux);
    for (int a = 0; a < NUM_ALERTAS; a++) {
        if (alertas & MASCARA(a)) t_aviso[a] = ahora;
    }
    pendientes |= alertas;
    portEXIT_CRITICAL(&mux);
    xTaskNotifyGive(tarea);
}
