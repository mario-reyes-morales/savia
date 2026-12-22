#include <unity.h>

#include <deque>
#include <random>
#include <vector>

#include "Emisor.h"
#include "Filtros.h"
#include "GestorAlertas.h"

void setUp() {}
void tearDown() {}

// Emisor y avisador unidos por una radio simulada con pérdidas y retardo.
struct Casa : Transporte {
  uint32_t t = 0;
  uint8_t canalEmisor = 1, canalAvisador = 1;
  double perdida = 0;
  bool perderAcks = false;
  std::mt19937 azar{1234};
  struct Paquete { uint32_t llega; std::vector<uint8_t> datos; };
  std::deque<Paquete> ida, vuelta;
  GestorAlertas gestor{0, 0};
  Emisor emisor;
  int timbres = 0;

  explicit Casa(Nodo n) : emisor(n, 77, *this) {}
  bool pierde() { return std::uniform_real_distribution<>(0, 1)(azar) < perdida; }
  void enviar(const uint8_t* d, size_t l) override {
    if (canalEmisor == canalAvisador && !pierde()) ida.push_back({t + 2, {d, d + l}});
  }
  void buscarEnCanal(uint8_t c) override { canalEmisor = c; }

  void avanzar(uint32_t ms) {
    for (uint32_t i = 0; i < ms; i++, t++) {
      Trama x, ack;
      while (!ida.empty() && ida.front().llega <= t) {
        TEST_ASSERT_TRUE(decodificar(ida.front().datos.data(), ida.front().datos.size(), x));
        ida.pop_front();
        const uint32_t repetidos = gestor.repetidos();
        if (!gestor.recibir(x, t, ack)) continue;
        if (x.tipo == Tipo::Evento && x.alerta == Alerta::Timbre && gestor.repetidos() == repetidos)
          timbres++;
        uint8_t b[TAM_TRAMA];
        codificar(ack, b);
        if (!perderAcks && !pierde()) vuelta.push_back({t + 2, {b, b + TAM_TRAMA}});
      }
      while (!vuelta.empty() && vuelta.front().llega <= t) {
        decodificar(vuelta.front().datos.data(), TAM_TRAMA, x);
        vuelta.pop_front();
        emisor.recibir(x, t);
      }
      emisor.tick(t);
      gestor.tick(t);
    }
  }
  void esperar(Aviso::Modo m, Alerta a) {
    TEST_ASSERT_EQUAL(int(m), int(gestor.aviso().modo));
    if (m != Aviso::Modo::Reposo) TEST_ASSERT_EQUAL(int(a), int(gestor.aviso().alerta));
  }
};
using Modo = Aviso::Modo;

void test_trama_ida_y_vuelta() {
  Trama a, b;
  a.tipo = Tipo::Evento; a.nodo = Nodo::Cocina; a.alerta = Alerta::Fuego; a.activa = true;
  a.activas = 0x14; a.arranque = 0xDEADBEEF; a.secuencia = 0x01020304;
  uint8_t d[TAM_TRAMA];
  codificar(a, d);
  TEST_ASSERT_TRUE(decodificar(d, TAM_TRAMA, b));
  TEST_ASSERT_EQUAL(int(a.alerta), int(b.alerta));
  TEST_ASSERT_EQUAL_HEX32(a.arranque, b.arranque);
  TEST_ASSERT_EQUAL_HEX32(a.secuencia, b.secuencia);
  TEST_ASSERT_EQUAL_HEX8(a.activas, b.activas);
}

void test_trama_invalida() {
  Trama t;
  uint8_t d[TAM_TRAMA];
  codificar(t, d);
  TEST_ASSERT_FALSE(decodificar(d, TAM_TRAMA - 1, t));
  for (int i : {0, 1, 2, 3, 4, 5, 6}) {
    uint8_t x[TAM_TRAMA];
    codificar(Trama(), x);
    x[i] = 0xEE;
    TEST_ASSERT_FALSE(decodificar(x, TAM_TRAMA, t));
  }
}

void test_antirrebote() {
  Antirrebote a(30);
  int cambios = 0;
  for (uint32_t t = 0; t < 20; t++) cambios += a.actualizar(t % 2, t);
  for (uint32_t t = 20; t < 100; t++) cambios += a.actualizar(true, t);
  TEST_ASSERT_EQUAL(1, cambios);
  TEST_ASSERT_TRUE(a.valor());
}

void test_histeresis() {
  Histeresis h(400, 250);
  TEST_ASSERT_FALSE(h.actualizar(399));
  TEST_ASSERT_TRUE(h.actualizar(400));
  TEST_ASSERT_TRUE(h.actualizar(300));
  TEST_ASSERT_FALSE(h.actualizar(250));
}

void test_timbre_avisa_y_se_apaga_solo() {
  Casa c(Nodo::Pasillo);
  c.avanzar(100);
  c.emisor.timbre(c.t);
  c.avanzar(20);
  c.esperar(Modo::Parpadeo, Alerta::Timbre);
  c.avanzar(GestorAlertas::DURACION_TIMBRE_MS + 10);
  c.esperar(Modo::Reposo, Alerta::Timbre);
}

void test_encuentra_el_canal() {
  Casa c(Nodo::Pasillo);
  c.canalAvisador = 11;
  c.avanzar(13 * 2 * 80 + 100);
  TEST_ASSERT_TRUE(c.emisor.conectado());
  TEST_ASSERT_EQUAL(11, c.emisor.canal());
  c.canalAvisador = 6;  // el router cambia de canal
  c.avanzar(15000);
  TEST_ASSERT_EQUAL(6, c.emisor.canal());
}

void test_con_perdidas_no_falta_ni_se_repite_ninguno() {
  Casa c(Nodo::Pasillo);
  c.perdida = 0.4;
  for (int i = 0; i < 200; i++) {
    c.emisor.timbre(c.t);
    c.avanzar(5000);
  }
  c.avanzar(20000);
  TEST_ASSERT_EQUAL(200, c.timbres);
  TEST_ASSERT_GREATER_THAN(0, c.gestor.repetidos());
}

void test_ack_perdido_no_duplica() {
  Casa c(Nodo::Pasillo);
  c.avanzar(100);
  c.perderAcks = true;
  c.emisor.timbre(c.t);
  c.avanzar(200);
  c.perderAcks = false;
  c.avanzar(5000);
  TEST_ASSERT_EQUAL(1, c.timbres);
  TEST_ASSERT_TRUE(c.emisor.conectado());
}

void test_fuego_exige_confirmacion() {
  Casa c(Nodo::Cocina);
  c.emisor.estado(Alerta::Fuego, true, c.t);
  c.avanzar(500);
  c.emisor.estado(Alerta::Fuego, false, c.t);
  c.avanzar(60000);
  c.esperar(Modo::Parpadeo, Alerta::Fuego);
  c.gestor.confirmar(c.t);
  c.esperar(Modo::Reposo, Alerta::Fuego);
}

void test_fuego_confirmado_sigue_visible_y_repite() {
  Casa c(Nodo::Cocina);
  c.emisor.estado(Alerta::Fuego, true, c.t);
  c.avanzar(500);
  c.gestor.confirmar(c.t);
  c.avanzar(1000);
  c.esperar(Modo::Fijo, Alerta::Fuego);
  c.avanzar(GestorAlertas::REPETIR_AVISO_MS);
  c.esperar(Modo::Parpadeo, Alerta::Fuego);
}

void test_fuego_tapa_al_timbre() {
  Casa c(Nodo::Cocina);
  c.emisor.estado(Alerta::Fuego, true, c.t);
  c.emisor.timbre(c.t);
  c.avanzar(500);
  c.esperar(Modo::Parpadeo, Alerta::Fuego);
}

void test_avisador_reiniciado_recupera_el_fuego() {
  Casa c(Nodo::Cocina);
  c.emisor.estado(Alerta::Fuego, true, c.t);
  c.avanzar(1000);
  c.gestor = GestorAlertas(0, c.t);
  c.avanzar(Emisor::LATIDO_MS + 100);
  c.esperar(Modo::Parpadeo, Alerta::Fuego);
}

void test_nodo_perdido_y_recuperado() {
  Casa c(Nodo::Pasillo);
  c.avanzar(1000);
  c.perdida = 1;
  c.avanzar(GestorAlertas::NODO_PERDIDO_MS + 100);
  c.esperar(Modo::Parpadeo, Alerta::NodoPerdido);
  c.perdida = 0;
  c.avanzar(5000);
  c.esperar(Modo::Reposo, Alerta::NodoPerdido);
}

void test_timbre_viejo_no_se_entrega() {
  Casa c(Nodo::Pasillo);
  c.avanzar(100);
  c.perdida = 1;
  c.emisor.timbre(c.t);
  c.avanzar(Emisor::CADUCIDAD_TIMBRE_MS + 1000);
  c.perdida = 0;
  c.avanzar(5000);
  TEST_ASSERT_EQUAL(0, c.timbres);
  TEST_ASSERT_TRUE(c.emisor.conectado());
}

void test_nodo_reiniciado_no_se_toma_por_repetido() {
  GestorAlertas g(0, 0);
  Trama t, ack;
  t.tipo = Tipo::Latido; t.nodo = Nodo::Pasillo; t.arranque = 1; t.secuencia = 500;
  g.recibir(t, 0, ack);
  t.tipo = Tipo::Evento; t.alerta = Alerta::Timbre; t.activa = true;
  t.arranque = 2; t.secuencia = 1;
  g.recibir(t, 10, ack);
  TEST_ASSERT_EQUAL(0, g.repetidos());
  TEST_ASSERT_EQUAL(int(Modo::Parpadeo), int(g.aviso().modo));
}

void test_desbordamiento_de_millis() {
  Casa c(Nodo::Pasillo);
  c.t = 0xFFFFFFFF - 5000;
  c.gestor = GestorAlertas(0, c.t);
  c.avanzar(4000);
  c.emisor.timbre(c.t);
  c.avanzar(3000);
  TEST_ASSERT_EQUAL(1, c.timbres);
  c.esperar(Modo::Parpadeo, Alerta::Timbre);
  c.avanzar(60000);
  c.esperar(Modo::Reposo, Alerta::Timbre);
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_trama_ida_y_vuelta);
  RUN_TEST(test_trama_invalida);
  RUN_TEST(test_antirrebote);
  RUN_TEST(test_histeresis);
  RUN_TEST(test_timbre_avisa_y_se_apaga_solo);
  RUN_TEST(test_encuentra_el_canal);
  RUN_TEST(test_con_perdidas_no_falta_ni_se_repite_ninguno);
  RUN_TEST(test_ack_perdido_no_duplica);
  RUN_TEST(test_fuego_exige_confirmacion);
  RUN_TEST(test_fuego_confirmado_sigue_visible_y_repite);
  RUN_TEST(test_fuego_tapa_al_timbre);
  RUN_TEST(test_avisador_reiniciado_recupera_el_fuego);
  RUN_TEST(test_nodo_perdido_y_recuperado);
  RUN_TEST(test_timbre_viejo_no_se_entrega);
  RUN_TEST(test_nodo_reiniciado_no_se_toma_por_repetido);
  RUN_TEST(test_desbordamiento_de_millis);
  return UNITY_END();
}
