#pragma once

#include <Arduino.h>

namespace BotaoDriver {

void init(uint8_t pin);
bool estaPressionado(uint8_t pin);

}
