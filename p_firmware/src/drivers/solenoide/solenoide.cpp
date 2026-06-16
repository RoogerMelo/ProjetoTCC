#include "drivers/solenoide/solenoide.h"

namespace SolenoideDriver {

void init(uint8_t pin, uint8_t estadoDesligado) {
  pinMode(pin, OUTPUT);
  digitalWrite(pin, estadoDesligado);
}

void ligar(uint8_t pin, uint8_t estadoLigado) {
  digitalWrite(pin, estadoLigado);
}

void desligar(uint8_t pin, uint8_t estadoDesligado) {
  digitalWrite(pin, estadoDesligado);
}

}
