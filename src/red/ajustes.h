#pragma once
#include <Arduino.h>

// Datos privados. Se guardan en la memoria de la placa, nunca en el código
typedef struct {
    String ssid;
    String clave;
    String telegram_token;
    String telegram_chat;
} ajustes_t;

ajustes_t ajustes_leer(void);
bool ajustes_guardar(const ajustes_t *a);
