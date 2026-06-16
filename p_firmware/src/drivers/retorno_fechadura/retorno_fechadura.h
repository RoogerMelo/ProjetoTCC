#pragma once

#include <Arduino.h>

namespace RetornoFechaduraDriver {

void init(uint8_t pin);
bool estaFechado(uint8_t pin);

}
