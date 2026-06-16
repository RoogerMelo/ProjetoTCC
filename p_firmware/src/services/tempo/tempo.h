#pragma once

#include <Arduino.h>
#include <RTClib.h>

namespace TempoService {

struct Contexto {
  RTC_DS1307* rtc;
  bool rtcOk;
  unsigned long ultimaSincronizacaoMs;
};

void init(Contexto& contexto, RTC_DS1307& rtc);
bool iniciarRtc(Contexto& contexto);
bool rtcDisponivel(const Contexto& contexto);
uint32_t obterEpochAtual(const Contexto& contexto);
String obterTimestampIso(const Contexto& contexto);
void imprimirTimestamp(const Contexto& contexto);
void imprimirStatusRtc(const Contexto& contexto);
bool sincronizarRtcComNtp(Contexto& contexto, bool online);
void atualizarPeriodicamente(Contexto& contexto, bool online);

}
