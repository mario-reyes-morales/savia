#include "pantalla.h"
#include "config.h"

#if HAY_PANTALLA
#include <U8g2lib.h>
#include <Wire.h>

// Modelo de la pantalla. Si es otro, solo hay que cambiar esta línea por la suya:
//   OLED de 1,3" con SH1106:  U8G2_SH1106_128X64_NONAME_F_HW_I2C
// Las de color (ST7735, ILI9341...) no sirven con U8g2 y necesitan otra biblioteca
static U8G2_SSD1306_128X64_NONAME_F_HW_I2C pantalla(U8G2_R0, U8X8_PIN_NONE);

#define ANCHO  128
#define ICONO  32

typedef struct {
    uint16_t    icono;      // código en la fuente open_iconic
    const char *texto;
} dibujo_t;

static const dibujo_t DIBUJOS[NUM_ALERTAS] = {
    /* NODO_PERDIDO: triángulo */ { 280, "SIN SEÑAL" },
    /* TIMBRE: campana         */ {  93, "TIMBRE" },
    /* AGUA: gota              */ { 152, "AGUA" },
    /* GAS: nube               */ { 124, "GAS" },
    /* FUEGO: llama            */ { 168, "FUEGO" },
};

static void centrar(int y, const char *texto)
{
    pantalla.drawUTF8((ANCHO - pantalla.getUTF8Width(texto)) / 2, y, texto);
}

static void dibujar(const aviso_t *aviso)
{
    pantalla.clearBuffer();
    if (aviso->modo == AVISO_REPOSO) {
        // Con poco brillo, para no molestar de noche ni desgastar la pantalla
        pantalla.setContrast(1);
        pantalla.setFont(u8g2_font_helvR12_tf);
        centrar(38, "Sin alertas");
    } else {
        const dibujo_t *d = &DIBUJOS[aviso->alerta];
        bool confirmada = aviso->modo == AVISO_FIJO;
        pantalla.setContrast(255);
        pantalla.setFont(u8g2_font_open_iconic_all_4x_t);
        pantalla.drawGlyph(confirmada ? 0 : (ANCHO - ICONO) / 2, ICONO, d->icono);
        if (confirmada) {
            pantalla.setFont(u8g2_font_helvR12_tf);
            pantalla.drawUTF8(ICONO + 8, 22, "Confirmada");
        }
        pantalla.setFont(u8g2_font_helvB24_tf);
        if (pantalla.getUTF8Width(d->texto) > ANCHO) pantalla.setFont(u8g2_font_helvB14_tf);
        centrar(63, d->texto);
    }
    pantalla.sendBuffer();
}

void pantalla_init(void)
{
    Wire.begin(PIN_PANTALLA_SDA, PIN_PANTALLA_SCL);
    pantalla.setBusClock(400000);
    pantalla.begin();
}

// Solo se dibuja al cambiar el aviso: enviar la imagen tarda unos 25 ms
void pantalla_mostrar(const aviso_t *aviso)
{
    static aviso_t anterior;
    static bool dibujada = false;
    if (dibujada && aviso->modo == anterior.modo && aviso->alerta == anterior.alerta) return;
    anterior = *aviso;
    dibujada = true;
    dibujar(aviso);
}

#else

void pantalla_init(void)
{
}

void pantalla_mostrar(const aviso_t *aviso)
{
    (void)aviso;
}

#endif
