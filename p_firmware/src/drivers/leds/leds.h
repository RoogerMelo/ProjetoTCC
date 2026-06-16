#pragma once

#include <Arduino.h>
#include <FastLED.h>

namespace LedsDriver {

void init(CRGB* fita1, uint8_t numLedsFita1, uint8_t pinFita1,
          CRGB* fita2, uint8_t numLedsFita2, uint8_t pinFita2,
          uint8_t brilho);
void pintar(CRGB* fita, uint8_t quantidade, CRGB cor);
void limpar();
void mostrar();

}
