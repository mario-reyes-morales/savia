#include <Arduino.h>
#include "alertas.h"
#include "avisos.h"
#include "ajustes.h"
#include "pantalla.h"
#include "portal.h"
#include "pulsador.h"
#include "radio.h"
#include "telegram.h"
#include "wifi_manager.h"
#include "config.h"

static void recibir_mensajes(uint32_t ahora)
{
    mensaje_t m, ack;
    uint8_t mac[6];
    while (radio_recibir(&m, mac)) {
        if (!alertas_recibir(&m, ahora, &ack)) continue;
        uint8_t datos[TAM_MENSAJE];
        protocolo_codificar(&ack, datos);
        radio_enviar_a(mac, datos, TAM_MENSAJE);
    }
}

static void leer_consola(uint32_t ahora)
{
    while (Serial.available()) {
        char c = Serial.read();
        if (c == 'r') alertas_confirmar(ahora);
        if (c == 'w') portal_abrir();
    }
}

static void escribir_aviso(const aviso_t *aviso)
{
    static aviso_t anterior = { AVISO_REPOSO, ALERTA_NODO_PERDIDO, 0 };
    if (aviso->modo == anterior.modo && aviso->alerta == anterior.alerta) return;
    anterior = *aviso;

    if (aviso->modo == AVISO_REPOSO) Serial.println("Sin alertas");
    else if (aviso->modo == AVISO_FIJO) Serial.printf("%s (confirmada, sigue activa)\n", alertas_nombre(aviso->alerta));
    else Serial.println(alertas_nombre(aviso->alerta));

    if (alertas_nodo_perdido(NODO_PASILLO)) Serial.println("  sin noticias del pasillo");
    if (alertas_nodo_perdido(NODO_COCINA)) Serial.println("  sin noticias de la cocina");
}

// Mantener pulsado "enterado" al encender abre el portal de configuración
static bool piden_portal(void)
{
    uint32_t inicio = millis();
    while (pulsador_apretado()) {
        if (millis() - inicio > PORTAL_PULSACION_MS) return true;
        delay(10);
    }
    return false;
}

void setup()
{
    Serial.begin(115200);
    Serial.println("\nSAVIA, avisador. r: confirmar alerta, w: abrir el portal Wi-Fi");
    alertas_init();
    avisos_init();
    pantalla_init();
    pulsador_init(PIN_ENTERADO);
    if (!radio_init(CANAL_INICIAL)) {
        Serial.println("ERROR: no arranca ESP-NOW. Reinicio en 3 s");
        delay(3000);
        ESP.restart();
    }

    if (piden_portal()) {
        portal_abrir();
        return;
    }
    ajustes_t ajustes = ajustes_leer();
    telegram_init(&ajustes);
    wifi_manager_init(&ajustes);
}

void loop()
{
    uint32_t ahora = millis();
    recibir_mensajes(ahora);
    leer_consola(ahora);
    if (pulsador_pulsado(ahora)) alertas_confirmar(ahora);
    alertas_update(ahora);

    aviso_t aviso = alertas_aviso();
    avisos_mostrar(&aviso, ahora);
    pantalla_mostrar(&aviso);
    escribir_aviso(&aviso);

    telegram_avisar(alertas_nuevas());
    portal_update();
    // Con el portal abierto no se busca la red: cambiaría de canal y cortaría el móvil
    wifi_manager_update(portal_abierto(), ahora);
    delay(1);
}
