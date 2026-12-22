#pragma once
#include <stddef.h>
#include <stdint.h>
#include "protocolo.h"

// ESP-NOW con las mismas funciones en ESP32 y en ESP8266

bool radio_init(uint8_t canal);
void radio_fijar_canal(uint8_t canal);
void radio_enviar_a(const uint8_t mac[6], const uint8_t *datos, size_t len);
// Saca el siguiente mensaje válido recibido. false si no hay ninguno
bool radio_recibir(mensaje_t *m, uint8_t mac[6]);
uint32_t radio_aleatorio(void);

// Para los nodos sensores: se envía a todos hasta conocer la dirección del avisador
void radio_enviar(const uint8_t *datos, size_t len);
void radio_buscar_en_canal(uint8_t canal);
void radio_recordar_destino(const uint8_t mac[6]);
