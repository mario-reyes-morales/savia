#include <WiFi.h>
#include <WebServer.h>
#include "portal.h"
#include "ajustes.h"
#include "config.h"

static WebServer servidor(80);
static bool abierto = false;

static const char PAGINA[] =
    "<!DOCTYPE html><html lang='es'><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width'><title>Avisador</title>"
    "<body style='font-family:Arial;padding:20px;max-width:400px'>"
    "<h1>Configurar el avisador</h1><form action='/guardar' method='POST'>"
    "<p><label>Red Wi-Fi (2,4 GHz)<br><input name='ssid' maxlength='32' required></label>"
    "<p><label>Contraseña<br><input name='clave' type='password' maxlength='63'></label>"
    "<p><label>Token del bot de Telegram (opcional)<br><input name='token' type='password'></label>"
    "<p><label>Chat de Telegram (opcional)<br><input name='chat'></label>"
    "<p><button>Guardar</button></form></body></html>";

static void on_guardar(void)
{
    ajustes_t a;
    a.ssid = servidor.arg("ssid");
    a.clave = servidor.arg("clave");
    a.telegram_token = servidor.arg("token");
    a.telegram_chat = servidor.arg("chat");
    a.telegram_token.trim();
    a.telegram_chat.trim();

    if (a.ssid.isEmpty() || !ajustes_guardar(&a)) {
        servidor.send(500, "text/plain; charset=utf-8", "No se ha podido guardar");
        return;
    }
    servidor.send(200, "text/plain; charset=utf-8", "Guardado. El avisador se reinicia");
    delay(1000);
    ESP.restart();
}

void portal_abrir(void)
{
    if (abierto) return;
    abierto = true;
    // En el mismo canal que la radio, para no perder a los nodos
    uint8_t canal = WiFi.channel();
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(AP_SSID, AP_CLAVE, canal);
    servidor.on("/", HTTP_GET, [] { servidor.send(200, "text/html; charset=utf-8", PAGINA); });
    servidor.on("/guardar", HTTP_POST, on_guardar);
    servidor.begin();
    Serial.printf("Portal abierto: red %s, clave %s, http://%s\n", AP_SSID, AP_CLAVE,
                  WiFi.softAPIP().toString().c_str());
}

void portal_update(void)
{
    if (abierto) servidor.handleClient();
}

bool portal_abierto(void)
{
    return abierto;
}
