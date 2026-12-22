#pragma once

// Pines, tiempos y umbrales de los tres nodos. Es el único archivo que hay que tocar
// al cambiar el montaje. Las conexiones están explicadas en docs/conexiones.md

// ---------- Pasillo (D1 Mini) ----------
#define PIN_TIMBRE              D2      // pulsador de la puerta, a GND
#define PIN_LUZ_LLAMADA         D1      // LED junto al pulsador, con resistencia de 330 ohmios
#define LUZ_RECIBIDO_MS         3000

// Botón inalámbrico de 433 MHz. Poner a 1 al montar el receptor RXB6
#define HAY_TIMBRE_433          0
#define PIN_RF                  D5      // salida DATA del receptor, alimentado a 3,3 V
#define RF_SEPARACION_US        2000    // un silencio así separa dos tramas
#define RF_RUIDO_US             80      // los pulsos más cortos son ruido
#define RF_REPETICIONES         2       // veces seguidas que debe llegar el mismo código
#define RF_REPETICION_MS        300     // separación máxima entre ellas
#define RF_FIN_LLAMADA_MS       1000    // sin señal este tiempo, lo siguiente es otra llamada
#define RF_APRENDER_MS          20000
#define RF_DIAGNOSTICO_MS       5000

// ---------- Cocina (D1 Mini) ----------
#define PIN_LLAMA               D5      // salida DO del módulo
#define PIN_GAS                 D6      // salida DO del módulo, con divisor 22k/39k
#define PIN_AGUA                A0      // única entrada analógica de la placa

// Poner a 1 según se vayan montando. A 0 el sensor se ignora
#define HAY_LLAMA               0
#define HAY_AGUA                0
#define HAY_GAS                 0

// Nivel de la salida DO al detectar. Depende del módulo: comprobarlo con su LED
#define LLAMA_NIVEL_ON          0
#define GAS_NIVEL_ON            0

// Agua, en tantos por mil del ADC. Provisionales: calibrar con el sensor real
#define AGUA_ENCIENDE           400
#define AGUA_APAGA              250
#define AGUA_PERIODO_MS         200     // leer el ADC sin pausa molesta a la radio
#define ADC_MAXIMO              1023

// Tiempo que debe mantenerse una lectura para darla por buena
#define PULSADOR_ESTABLE_MS     30
#define LLAMA_ESTABLE_MS        300
#define AGUA_ESTABLE_MS         500
#define GAS_ESTABLE_MS          1000
// Los sensores MQ tardan de 10 a 15 minutos en dar lecturas fiables
#define GAS_CALENTAMIENTO_MS    (15UL * 60 * 1000)

// ---------- Avisador (ESP32-WROOM-32D de 38 pines) ----------
#define PIN_APAGAR              25      // botón de la lámpara, a GND
#define PIN_VIBRACION           26      // entrada IN del módulo de vibración
#define PIN_ANILLO              27      // entrada DI del anillo CJMCU-2812
#define PIN_ZUMBADOR            32      // entrada del módulo de zumbador pasivo
#define CANAL_ZUMBADOR          0       // canal PWM de la ESP32
#define ANILLO_NUM_LEDS         12
#define ANILLO_BRILLO           60      // de 0 a 255; limita el consumo por USB

// Pantalla OLED de 128x64 por I2C. Poner a 1 al montarla. El modelo se elige en pantalla.cpp
#define HAY_PANTALLA            0
#define PIN_PANTALLA_SDA        21
#define PIN_PANTALLA_SCL        22
// Pines reservados, no usar para otra cosa:
//   pantalla SPI, si no fuera I2C: 18 (SCK), 23 (MOSI), 5 (CS), 19 (DC) y 4 (RST)
//   relé, como ampliación: 33
//   mensajes de voz, como ampliación: 16 (RX) y 17 (TX)

// ---------- LED de la placa ----------
#if defined(ESP8266)
#define PIN_LED                 2
#define LED_NIVEL_ON            0
#else
#define PIN_LED                 2       // algunas ESP32 de 38 pines no lo llevan
#define LED_NIVEL_ON            1
#endif

// ---------- Radio ----------
#define CANAL_INICIAL           1
#define NUM_CANALES             13
#define ESPERA_ACK_MS           80
#define LATIDO_MS               10000
#define INTENTOS_POR_CANAL      4       // fallos seguidos antes de buscar al avisador
#define INTENTOS_BUSCANDO       2       // intentos en cada canal durante la búsqueda
#define CADUCIDAD_LLAMADA_MS    30000   // una llamada más vieja ya no se entrega

// ---------- Alertas ----------
#define DURACION_LLAMADA_MS     15000
#define REPETIR_AVISO_MS        (5UL * 60 * 1000)   // alarma apagada, pero el peligro sigue
#define NODO_PERDIDO_MS         35000               // tres latidos y un margen

// ---------- Wi-Fi y Telegram ----------
// Los datos de la red y del bot no van aquí: se guardan en la placa desde el portal
#define AP_SSID                 "SAVIA"
#define AP_CLAVE                "avisador"          // solo para el portal de configuración
#define PORTAL_PULSACION_MS     3000
#define PORTAL_DURACION_MS      (10UL * 60 * 1000)  // después se cierra solo
#define WIFI_BUSCAR_MS          120                 // en un canal. Menos que ESPERA_ACK_MS * INTENTOS_POR_CANAL
#define WIFI_PAUSA_MS           2000                // entre un canal y el siguiente
#define WIFI_INTENTO_MS         15000
#define WIFI_REINTENTO_MS       (2UL * 60 * 1000)   // si la red está, pero no deja entrar
#define TELEGRAM_REINTENTO_MS   5000
#define TELEGRAM_CADUCA_MS      (10UL * 60 * 1000)
#define TELEGRAM_CADUCA_LLAMADA_MS 60000

// ---------- Prueba de enlace (comando "p" del pasillo) ----------
#define PRUEBA_NUM_ENVIOS       100
#define PRUEBA_PAUSA_MS         1000
