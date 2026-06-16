#include "drivers/retorno_fechadura/retorno_fechadura.h"

namespace RetornoFechaduraDriver {

void init(uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
}

bool estaFechado(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

}
