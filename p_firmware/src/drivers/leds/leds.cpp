#include "drivers/leds/leds.h"

namespace {

template <uint8_t TPin>
void adicionarFita(CRGB* fita, uint8_t quantidade) {
  FastLED.addLeds<WS2811, TPin, BRG>(fita, quantidade);
}

void adicionarFitaPorPino(uint8_t pin, CRGB* fita, uint8_t quantidade) {
  switch (pin) {
    case 13:
      adicionarFita<13>(fita, quantidade);
      break;
    case 14:
      adicionarFita<14>(fita, quantidade);
      break;
    default:
      break;
  }
}

}

namespace LedsDriver {

void init(CRGB* fita1, uint8_t numLedsFita1, uint8_t pinFita1,
          CRGB* fita2, uint8_t numLedsFita2, uint8_t pinFita2,
          uint8_t brilho) {
  adicionarFitaPorPino(pinFita1, fita1, numLedsFita1);
  adicionarFitaPorPino(pinFita2, fita2, numLedsFita2);
  FastLED.setBrightness(brilho);
  FastLED.clear();
  FastLED.show();
}

void pintar(CRGB* fita, uint8_t quantidade, CRGB cor) {
  fill_solid(fita, quantidade, cor);
}

void limpar() {
  FastLED.clear();
}

void mostrar() {
  FastLED.show();
}

}
