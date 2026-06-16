#pragma once

#include <Arduino.h>

#include "services/supabase/supabase.h"

namespace ComandosModule {

enum class StatusComandoLocal {
  Pendente,
  EmExecucao,
  Concluido,
  Falhou
};

struct ComandoEmAndamento {
  bool ativo;
  String id;
  String tipo;
  SupabaseService::CommandType tipoNormalizado;
  String armarioId;
  String dispositivoId;
  int lockerLocalId;
  String sessaoId;
  int sensorId;
  int sensorIdEsperado;
  StatusComandoLocal status;
  unsigned long liberarAtualizacaoEmMs;
  uint8_t tentativas;
};

void init();
bool haComandoEmAndamento();
bool haComandoAguardandoConclusao();
ComandoEmAndamento obterComandoEmAndamento();
SupabaseService::PendingCommand buscarComandoPendente();
bool marcarComandoInvalido(const String& commandId, const char* erro);
void iniciarExecucao(const SupabaseService::PendingCommand& comando, unsigned long liberarAtualizacaoEmMs);
bool prontoParaConcluir(unsigned long agoraMs, bool existeAcionamentoFisicoEmAndamento);
void atualizarTentativasComandoAtual(uint8_t tentativas);
bool concluirComandoAtual(const String& diagnosticoJson = "{}");
bool concluirCadastroBiometriaAtual(int sensorId, const String& diagnosticoJson = "{}");
bool concluirVerificacaoBiometriaAtual(bool digitalValida, int sensorId, const String& diagnosticoJson = "{}");
bool concluirAberturaAtual(const char* estadoFisico, uint8_t tentativas, const String& diagnosticoJson = "{}");
bool concluirComandoGenericoAtual(const String& diagnosticoJson = "{}");
bool falharComandoAtual(const char* erro, uint8_t tentativas, const String& diagnosticoJson = "{}");
void limparComandoAtual();

}
