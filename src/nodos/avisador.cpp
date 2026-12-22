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
        if (c == 'r') alertas_apagar(ahora);
        if (c == 'w') portal_abrir();
        if (c == 'o') alertas_vigilar(0, ahora);
    }
}

static void escribir_aviso(const aviso_t *aviso)
{
    static aviso_t anterior = { AVISO_REPOSO, ALERTA_NODO_PERDIDO, 0 };
    if (aviso->modo == anterior.modo && aviso->alerta == anterior.alerta) return;
    anterior = *aviso;

    if (aviso->modo == AVISO_REPOSO) Serial.println("Sin alertas");
    else if (aviso->modo == AVISO_FIJO) Serial.printf("%s (apagada, sigue activa)\n", alertas_nombre(aviso->alerta));
    else Serial.println(alertas_nombre(aviso->alerta));

    if (alertas_nodo_perdido(NODO_PASILLO)) Serial.println("  sin noticias del pasillo");
    if (alertas_nodo_perdido(NODO_COCINA)) Serial.println("  sin noticias de la cocina");
}

// Si un nodo se rompe durante un apagón, hay que notarlo al volver la luz
static void recordar_nodos(void)
{
    static uint8_t guardados = ajustes_leer_nodos();
    if (alertas_nodos() == guardados) return;
    guardados = alertas_nodos();
    ajustes_guardar_nodos(guardados);
}

// Mantener pulsado "Apagar alarma" al encender abre el portal de configuración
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
    Serial.println("\nSAVIA, avisador. r: apagar alarma, w: abrir el portal Wi-Fi, o: olvidar los nodos");
    alertas_init();
    avisos_init();
    pantalla_init();
    pulsador_init(PIN_APAGAR);
    if (!radio_init(CANAL_INICIAL)) {
        Serial.println("ERROR: no arranca ESP-NOW. Reinicio en 3 s");
        delay(3000);
        ESP.restart();
    }

    alertas_vigilar(ajustes_leer_nodos(), millis());
    bool portal = piden_portal();
    enableLoopWDT();    // si loop() se atasca 5 s, la placa se reinicia
    if (portal) {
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
    if (pulsador_pulsado(ahora)) alertas_apagar(ahora);
    alertas_update(ahora);

    aviso_t aviso = alertas_aviso();
    avisos_mostrar(&aviso, ahora);
    pantalla_mostrar(&aviso);
    escribir_aviso(&aviso);

    telegram_avisar(alertas_nuevas());
    recordar_nodos();
    portal_update();
    if (portal_caducado(ahora) && aviso.modo == AVISO_REPOSO) ESP.restart();
    // Con el portal abierto no se busca la red: cambiaría de canal y cortaría el móvil
    wifi_manager_update(portal_abierto(), ahora);
    delay(1);
}
