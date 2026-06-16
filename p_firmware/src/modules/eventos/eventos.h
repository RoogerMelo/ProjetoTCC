#pragma once

#include <Arduino.h>

#include "config/constants.h"

namespace EventosModule {

struct EventoPendente {
  int lockerId;
  int digitalId;
  String tipoPendencia;
  String eventType;
  String origem;
  String detalhe;
  uint32_t localEpoch;
  bool rtcOk;
  String comandoId;
  String sessaoId;
  String armarioId;
};

struct Contexto {
  EventoPendente fila[Constants::MAX_EVENTOS_OFFLINE];
  size_t quantidade;
};

void init(Contexto& contexto);
bool registrarEvento(
  Contexto& contexto,
  int lockerId,
  int digitalId,
  const char* eventType,
  const char* origem,
  const char* detalhe,
  uint32_t localEpoch,
  bool rtcOk,
  bool permitirEnvioOnline
);
bool registrarFinalizacaoRetiradaLocal(
  Contexto& contexto,
  const String& sessaoId,
  const String& armarioId,
  uint32_t localEpoch,
  const String& criadoLocalEm,
  const String& diagnosticoJson
);
void sincronizarPendentes(Contexto& contexto, bool permitirEnvioOnline);
size_t quantidadePendentes(const Contexto& contexto);

}
