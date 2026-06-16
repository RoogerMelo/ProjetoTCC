#pragma once

#include <FastLED.h>

void definirBiometriaEmAndamento(int lockerLocalId, bool ativa);
void iniciarFeedbackBiometriaSucesso(int lockerLocalId, unsigned long duracaoMs = 450);
void iniciarFeedbackErro(int lockerLocalId, unsigned long duracaoMs = 1800);
void aplicarCorTesteEmTodasAsFitas(CRGB cor, const char* nomeCor);
void atualizarLeds();
void piscarNegado();

