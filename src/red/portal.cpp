#include <WiFi.h>
#include <WebServer.h>
#include "portal.h"
#include "ajustes.h"
#include "config.h"

static WebServer servidor(80);
static bool abierto = false;
static uint32_t t_abierto = 0;

static const char PAGINA[] =
    "<!DOCTYPE html><html lang='es'><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width'><title>SAVIA</title>"
    "<body style='font-family:Arial;padding:20px;max-width:400px'>"
    "<h1>Configurar SAVIA</h1>"
    "<p>Lo que dejes en blanco no cambia. Para borrar el token o el chat, escribe un guion."
    "<form action='/guardar' method='POST'>"
    "<p><label>Red Wi-Fi (2,4 GHz)<br><input name='ssid' maxlength='32'></label>"
    "<p><label>Contraseña<br><input name='clave' type='password' maxlength='63'></label>"
    "<p><label>Token del bot de Telegram (opcional)<br><input name='token' type='password'></label>"
    "<p><label>Chat de Telegram (opcional)<br><input name='chat'></label>"
    "<p><button>Guardar</button></form></body></html>";

// Solo lo que puede llevar un token o un número de chat, porque acaba en una URL y en un JSON
static bool es_valido(const String &s)
{
    for (char c : s) {
        if (!isalnum((unsigned char)c) && strchr(":_-@", c) == nullptr) return false;
    }
    return true;
}

static void cambiar(String *valor, String nuevo)
{
    nuevo.trim();
    if (nuevo == "-") *valor = "";
    else if (!nuevo.isEmpty()) *valor = nuevo;
}

static void on_guardar(void)
{
    ajustes_t a = ajustes_leer();
    String ssid = servidor.arg("ssid");
    String clave = servidor.arg("clave");
    // Una red nueva sin contraseña es una red abierta
    if (!clave.isEmpty() || (!ssid.isEmpty() && ssid != a.ssid)) a.clave = clave;
    if (!ssid.isEmpty()) a.ssid = ssid;
    cambiar(&a.telegram_token, servidor.arg("token"));
    cambiar(&a.telegram_chat, servidor.arg("chat"));

    if (!es_valido(a.telegram_token) || !es_valido(a.telegram_chat)) {
        servidor.send(400, "text/plain; charset=utf-8", "El token o el chat tienen caracteres que no valen");
        return;
    }
    if (!ajustes_guardar(&a)) {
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
    t_abierto = millis();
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

bool portal_caducado(uint32_t ahora)
{
    return abierto && (int32_t)(ahora - t_abierto) > (int32_t)PORTAL_DURACION_MS;
}
