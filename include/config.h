// Pines y ajustes. Es el único archivo que hay que tocar al cambiar el montaje.
#pragma once
#include <Arduino.h>

constexpr uint8_t CANAL_INICIAL = 1;

// Sensores conectados en la cocina. Ponlos a true según los vayas montando.
constexpr bool HAY_LLAMA = false;
constexpr bool HAY_AGUA = false;
constexpr bool HAY_GAS = false;

// Umbrales del sensor de agua en tantos por mil. PROVISIONALES: calíbralos con el tuyo.
constexpr uint16_t AGUA_ENCIENDE = 400;
constexpr uint16_t AGUA_APAGA = 250;
// Los MQ necesitan de 10 a 15 minutos tras cada encendido para dar lecturas fiables.
constexpr uint32_t CALENTAMIENTO_GAS_MS = 15UL * 60 * 1000;

// Nivel de la salida DO cuando hay detección. Depende del módulo: compruébalo con su LED.
constexpr int LLAMA_DETECTADA = LOW;
constexpr int GAS_DETECTADO = LOW;

#if defined(ESP8266)  // Wemos D1 Mini
constexpr uint8_t PIN_TIMBRE = D2;
constexpr uint8_t PIN_LLAMA = D5;
constexpr uint8_t PIN_GAS = D6;
constexpr uint8_t PIN_AGUA = A0;
constexpr uint8_t PIN_ENTERADO = D2;
constexpr uint8_t PIN_ANILLO = D5;
constexpr uint8_t PIN_VIBRACION = D6;
constexpr uint8_t PIN_LED = LED_BUILTIN;
constexpr bool LED_INVERTIDO = true;
constexpr uint16_t ADC_MAXIMO = 1023;
#elif defined(CONFIG_IDF_TARGET_ESP32)  // ESP32-WROOM-32 (30 o 38 pines)
constexpr uint8_t PIN_TIMBRE = 25;
constexpr uint8_t PIN_LLAMA = 26;
constexpr uint8_t PIN_GAS = 27;
constexpr uint8_t PIN_AGUA = 34;  // ADC1: el ADC2 no se puede usar con la radio encendida
constexpr uint8_t PIN_ENTERADO = 25;
constexpr uint8_t PIN_ANILLO = 27;
constexpr uint8_t PIN_VIBRACION = 26;
constexpr uint8_t PIN_LED = 2;
constexpr bool LED_INVERTIDO = false;
constexpr uint16_t ADC_MAXIMO = 4095;
#else
#error "Falta la tabla de pines de esta placa en include/config.h"
#endif

inline void led(bool encendido) { digitalWrite(PIN_LED, encendido != LED_INVERTIDO ? HIGH : LOW); }
