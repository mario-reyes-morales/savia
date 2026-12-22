// Filtros para que un rebote o un pico de ruido no se conviertan en una alerta.
#pragma once
#include <stdint.h>

// Una entrada digital solo cambia si se mantiene estable el tiempo indicado.
class Antirrebote {
 public:
  explicit Antirrebote(uint32_t estableMs) : estableMs_(estableMs) {}

  // Devuelve true justo cuando cambia el valor filtrado.
  bool actualizar(bool lectura, uint32_t ahora) {
    if (lectura != candidata_) {
      candidata_ = lectura;
      desde_ = ahora;
    }
    if (candidata_ != valor_ && ahora - desde_ >= estableMs_) {
      valor_ = candidata_;
      return true;
    }
    return false;
  }
  bool valor() const { return valor_; }

 private:
  uint32_t estableMs_;
  uint32_t desde_ = 0;
  bool candidata_ = false;
  bool valor_ = false;
};

// Entrada analógica: se activa al subir de un umbral y se apaga al bajar de otro menor.
class Histeresis {
 public:
  Histeresis(uint16_t encender, uint16_t apagar) : encender_(encender), apagar_(apagar) {}
  bool actualizar(uint16_t lectura) {
    if (lectura >= encender_) valor_ = true;
    else if (lectura <= apagar_) valor_ = false;
    return valor_;
  }

 private:
  uint16_t encender_, apagar_;
  bool valor_ = false;
};
