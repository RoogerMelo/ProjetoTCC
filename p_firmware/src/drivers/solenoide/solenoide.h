#pragma once

#include <Arduino.h>

namespace SolenoideDriver {

void init(uint8_t pin, uint8_t estadoDesligado);
void ligar(uint8_t pin, uint8_t estadoLigado);
void desligar(uint8_t pin, uint8_t estadoDesligado);

}
