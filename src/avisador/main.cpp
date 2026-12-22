// Avisador: recibe las alertas y las convierte en luz y vibración.
// El botón "enterado" también se puede simular con "r" en el monitor serie.
#include "Filtros.h"
#include "GestorAlertas.h"
#include "Radio.h"
#include "config.h"

#ifndef NODOS_ESPERADOS
#define NODOS_ESPERADOS 0  // 0: solo vigila los nodos que ya hayan hablado
#endif

#if NUM_LEDS_ANILLO > 0
#include <Adafruit_NeoPixel.h>
static Adafruit_NeoPixel anillo(NUM_LEDS_ANILLO, PIN_ANILLO, NEO_GRB + NEO_KHZ800);
#endif

static Radio radio;
static GestorAlertas gestor(NODOS_ESPERADOS, 0);
static Antirrebote enterado(30);

struct Patron {
  uint8_t r, g, b;
  uint16_t encendidoMs, apagadoMs;
};

// Ningún patrón pasa de 2 destellos por segundo: por debajo del límite de 3 de las WCAG.
static Patron patron(Alerta a) {
  switch (a) {
    case Alerta::Fuego: return {255, 0, 0, 250, 250};
    case Alerta::Gas: return {255, 120, 0, 250, 250};
    case Alerta::Agua: return {0, 0, 255, 500, 500};
    case Alerta::Timbre: return {255, 255, 255, 700, 300};
    case Alerta::NodoPerdido: return {160, 0, 160, 200, 2800};
  }
  return {0, 0, 0, 0, 1};
}

static void mostrar(const Aviso& aviso, uint32_t ahora) {
  const Patron p = patron(aviso.alerta);
  const bool parpadeo = aviso.modo == Aviso::Modo::Parpadeo;
  const bool luz = aviso.modo == Aviso::Modo::Fijo ||
                   (parpadeo && ahora % (p.encendidoMs + p.apagadoMs) < p.encendidoMs);
  led(luz);
  // Un nodo perdido no es urgente: se ve, pero no vibra.
  digitalWrite(PIN_VIBRACION, luz && parpadeo && aviso.alerta != Alerta::NodoPerdido);

#if NUM_LEDS_ANILLO > 0
  // Solo se escribe al cambiar: enviar datos al anillo bloquea las interrupciones.
  static uint32_t anterior = 0xFFFFFFFF;
  const uint32_t color = luz ? Adafruit_NeoPixel::Color(p.r, p.g, p.b) : 0;
  if (color != anterior) {
    anterior = color;
    anillo.fill(color);
    anillo.show();
  }
#endif
}

static void informar(const Aviso& aviso) {
  static Aviso anterior;
  if (aviso.modo == anterior.modo && aviso.alerta == anterior.alerta) return;
  anterior = aviso;
  if (aviso.modo == Aviso::Modo::Reposo) {
    Serial.println("Sin alertas");
    return;
  }
  Serial.printf("%s%s\n", nombre(aviso.alerta),
                aviso.modo == Aviso::Modo::Fijo ? " (confirmada, sigue activa)" : "");
  for (Nodo n : {Nodo::Pasillo, Nodo::Cocina}) {
    if (gestor.perdido(n)) Serial.printf("  sin noticias de: %s\n", nombre(n));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nAVISADOR. Escribe r para confirmar una alerta");
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_VIBRACION, OUTPUT);
  digitalWrite(PIN_VIBRACION, LOW);
  pinMode(PIN_ENTERADO, INPUT_PULLUP);
#if NUM_LEDS_ANILLO > 0
  anillo.begin();
  anillo.setBrightness(60);  // limita el consumo desde USB
  anillo.show();
#endif
  if (!radio.iniciar(CANAL_INICIAL)) {
    Serial.println("ERROR: ESP-NOW no arranca. Reinicio en 3 s");
    delay(3000);
    ESP.restart();
  }
}

void loop() {
  const uint32_t ahora = millis();

  Recibido r;
  Trama t, ack;
  while (radio.leer(r)) {
    if (!decodificar(r.datos, TAM_TRAMA, t) || !gestor.recibir(t, ahora, ack)) continue;
    uint8_t datos[TAM_TRAMA];
    codificar(ack, datos);
    radio.enviarA(r.mac, datos, TAM_TRAMA);
  }

  bool confirmar =
      enterado.actualizar(digitalRead(PIN_ENTERADO) == LOW, ahora) && enterado.valor();
  while (Serial.available()) confirmar |= Serial.read() == 'r';
  if (confirmar) gestor.confirmar(ahora);

  gestor.tick(ahora);
  const Aviso aviso = gestor.aviso();
  mostrar(aviso, ahora);
  informar(aviso);
  delay(1);
}
