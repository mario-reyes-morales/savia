#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include "avisos.h"
#include "melodias.h"
#include "config.h"

typedef struct {
    uint8_t  r, g, b;
    uint16_t encendido_ms;
    uint16_t apagado_ms;
    bool     vibrar_con_luz;     // si no, vibra con el sonido
} patron_t;

// Cada alerta tiene su propio ritmo, para distinguirlas también por la vibración o si se
// confunden los colores. Como mucho 2 destellos por segundo: las WCAG piden no pasar de 3.
// Colores elegidos para que no se confundan con daltonismo (docs/arquitectura.md)
static const patron_t PATRONES[NUM_ALERTAS] = {
    /* NODO_PERDIDO: ámbar   */ { 255, 160,  80,  200, 2800, false },
    /* TIMBRE: blanco        */ { 255, 255, 255, 1000, 1000, true },
    /* AGUA: azul            */ {   0,   0, 255,  500,  500, true },
    /* GAS: magenta          */ { 255,  40, 255, 1200,  300, true },
    /* FUEGO: rojo naranja   */ { 255,  40,   0,  250,  250, true },
};

static Adafruit_NeoPixel anillo(ANILLO_NUM_LEDS, PIN_ANILLO, NEO_GRB + NEO_KHZ800);
static uint32_t color_actual = 0;
static uint16_t tono_actual = 0;

// Solo se escribe al cambiar de color, para no ocupar tiempo en cada vuelta
static void pintar(uint32_t color)
{
    if (color == color_actual) return;
    color_actual = color;
    anillo.fill(color);
    anillo.show();
}

static void sonar(uint16_t hz)
{
    if (hz == tono_actual) return;
    tono_actual = hz;
    ledcWriteTone(CANAL_ZUMBADOR, hz);
}

// Rojo, verde y azul al encender: así se ve si el anillo está bien conectado
static void probar_anillo(void)
{
    const uint32_t colores[] = { 0xFF0000, 0x00FF00, 0x0000FF, 0 };
    for (uint32_t c : colores) {
        pintar(c);
        delay(300);
    }
}

void avisos_init(void)
{
    pinMode(PIN_LED, OUTPUT);
    pinMode(PIN_VIBRACION, OUTPUT);
    digitalWrite(PIN_VIBRACION, LOW);
    ledcSetup(CANAL_ZUMBADOR, 1000, 10);
    ledcAttachPin(PIN_ZUMBADOR, CANAL_ZUMBADOR);
    ledcWrite(CANAL_ZUMBADOR, 0);
    anillo.begin();
    anillo.setBrightness(ANILLO_BRILLO);
    anillo.show();
    probar_anillo();
}

void avisos_mostrar(const aviso_t *aviso, uint32_t ahora)
{
    // El ritmo empieza de nuevo al cambiar el aviso o si vuelven a llamar al timbre
    static aviso_t anterior = { AVISO_REPOSO, ALERTA_NODO_PERDIDO, 0 };
    static uint32_t t_inicio = 0;
    if (aviso->modo != anterior.modo || aviso->alerta != anterior.alerta || aviso->desde != anterior.desde) {
        anterior = *aviso;
        t_inicio = ahora;
    }

    const patron_t *p = &PATRONES[aviso->alerta];
    bool parpadeo = aviso->modo == AVISO_PARPADEO;
    bool pulso = (ahora - t_inicio) % (p->encendido_ms + p->apagado_ms) < p->encendido_ms;
    bool luz = aviso->modo == AVISO_FIJO || (parpadeo && pulso);

    pintar(luz ? Adafruit_NeoPixel::Color(p->r, p->g, p->b) : 0);
    digitalWrite(PIN_LED, luz ? LED_NIVEL_ON : !LED_NIVEL_ON);

    uint16_t tono = parpadeo ? melodias_tono(aviso->alerta, ahora - t_inicio) : 0;
    sonar(tono);
    digitalWrite(PIN_VIBRACION, parpadeo && (p->vibrar_con_luz ? luz : tono > 0));
}
