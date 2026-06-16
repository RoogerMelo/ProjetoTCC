#include "services/tempo/tempo.h"
#include <time.h>
#include "config/constants.h"

using namespace Constants;

namespace {

bool obterEpochNtp(time_t& epochSaida, unsigned long timeoutMs) {
  configTime(0, 0, "pool.ntp.org", "time.nist.gov");

  unsigned long inicio = millis();
  while (millis() - inicio < timeoutMs) {
    time_t agora = time(nullptr);
    if (agora > 1700000000) {
      epochSaida = agora;
      return true;
    }
    unsigned long esperaNtpMs = millis();
    while (millis() - esperaNtpMs < 200) {
      yield();
    }
  }

  return false;
}

}

namespace TempoService {

void init(Contexto& contexto, RTC_DS1307& rtc) {
  contexto.rtc = &rtc;
  contexto.rtcOk = false;
  contexto.ultimaSincronizacaoMs = 0;
}

bool iniciarRtc(Contexto& contexto) {
  if (contexto.rtc == nullptr) {
    contexto.rtcOk = false;
    return false;
  }

  if (!contexto.rtc->begin()) {
    contexto.rtcOk = false;
    return false;
  }

  contexto.rtcOk = true;

  if (!contexto.rtc->isrunning()) {
    contexto.rtc->adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  return true;
}

bool rtcDisponivel(const Contexto& contexto) {
  return contexto.rtcOk;
}

uint32_t obterEpochAtual(const Contexto& contexto) {
  if (!contexto.rtcOk || contexto.rtc == nullptr) {
    return millis() / 1000;
  }

  return contexto.rtc->now().unixtime();
}

String obterTimestampIso(const Contexto& contexto) {
  if (!contexto.rtcOk || contexto.rtc == nullptr) {
    return "";
  }

  DateTime now = contexto.rtc->now();
  char buffer[25];
  snprintf(
    buffer,
    sizeof(buffer),
    "%04d-%02d-%02dT%02d:%02d:%02dZ",
    now.year(),
    now.month(),
    now.day(),
    now.hour(),
    now.minute(),
    now.second()
  );

  return String(buffer);
}

void imprimirTimestamp(const Contexto& contexto) {
  if (!contexto.rtcOk || contexto.rtc == nullptr) {
    Serial.print("[RTC_INDISPONIVEL] ");
    return;
  }

  DateTime now = contexto.rtc->now();
  Serial.print("[");
  if (now.day() < 10) Serial.print("0");
  Serial.print(now.day());
  Serial.print("/");
  if (now.month() < 10) Serial.print("0");
  Serial.print(now.month());
  Serial.print("/");
  Serial.print(now.year());
  Serial.print(" ");
  if (now.hour() < 10) Serial.print("0");
  Serial.print(now.hour());
  Serial.print(":");
  if (now.minute() < 10) Serial.print("0");
  Serial.print(now.minute());
  Serial.print(":");
  if (now.second() < 10) Serial.print("0");
  Serial.print(now.second());
  Serial.print("] ");
}

void imprimirStatusRtc(const Contexto& contexto) {
  if (!contexto.rtcOk) {
    Serial.println("RTC nao disponivel.");
    return;
  }

  imprimirTimestamp(contexto);
  Serial.println("RTC funcionando.");
}

bool sincronizarRtcComNtp(Contexto& contexto, bool online) {
  if (!USAR_NTP_PARA_RTC || !online || !contexto.rtcOk || contexto.rtc == nullptr) {
    return false;
  }

  time_t epoch;
  if (!obterEpochNtp(epoch, TIMEOUT_SINCRONIZACAO_HORARIO_MS)) {
    return false;
  }

  contexto.rtc->adjust(DateTime(static_cast<uint32_t>(epoch)));
  contexto.ultimaSincronizacaoMs = millis();
  return true;
}

void atualizarPeriodicamente(Contexto& contexto, bool online) {
  if (!USAR_NTP_PARA_RTC || !online || !contexto.rtcOk) {
    return;
  }

  if (contexto.ultimaSincronizacaoMs != 0 &&
      millis() - contexto.ultimaSincronizacaoMs < INTERVALO_ATUALIZACAO_RTC_MS) {
    return;
  }

  sincronizarRtcComNtp(contexto, online);
}

}
