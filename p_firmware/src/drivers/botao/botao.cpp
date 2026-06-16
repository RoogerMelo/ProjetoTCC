#include "drivers/botao/botao.h"

namespace BotaoDriver {

void init(uint8_t pin) {
  pinMode(pin, INPUT_PULLUP);
}

bool estaPressionado(uint8_t pin) {
  return digitalRead(pin) == LOW;
}

}
