#include "modules/comandos/comandos.h"

#include "config/secrets.h"

using namespace Secrets;

namespace {

ComandosModule::ComandoEmAndamento g_comandoAtual = {
  false,
  "",
  "",
  SupabaseService::CommandType::Desconhecido,
  "",
  "",
  0,
  "",
  0,
  0,
  ComandosModule::StatusComandoLocal::Pendente,
  0,
  0
};

}

namespace ComandosModule {

void init() {
  limparComandoAtual();
}

bool haComandoEmAndamento() {
  return g_comandoAtual.ativo;
}

bool haComandoAguardandoConclusao() {
  return g_comandoAtual.ativo && g_comandoAtual.status == StatusComandoLocal::EmExecucao;
}

ComandoEmAndamento obterComandoEmAndamento() {
  return g_comandoAtual;
}

SupabaseService::PendingCommand buscarComandoPendente() {
  return SupabaseService::buscarPrimeiroComandoPendente();
}

bool marcarComandoInvalido(const String& commandId, const char* erro) {
  return SupabaseService::falharComando(commandId, DISPOSITIVO_ID, erro, 0, "{}");
}

void iniciarExecucao(const SupabaseService::PendingCommand& comando, unsigned long liberarAtualizacaoEmMs) {
  g_comandoAtual.ativo = true;
  g_comandoAtual.id = comando.id;
  g_comandoAtual.tipo = comando.tipo;
  g_comandoAtual.tipoNormalizado = comando.tipoNormalizado;
  g_comandoAtual.armarioId = comando.armarioId;
  g_comandoAtual.dispositivoId = comando.dispositivoId;
  g_comandoAtual.lockerLocalId = comando.lockerLocalId;
  g_comandoAtual.sessaoId = comando.sessaoId;
  g_comandoAtual.sensorId = comando.sensorId;
  g_comandoAtual.sensorIdEsperado = comando.sensorIdEsperado;
  g_comandoAtual.status = StatusComandoLocal::EmExecucao;
  g_comandoAtual.liberarAtualizacaoEmMs = liberarAtualizacaoEmMs;
  g_comandoAtual.tentativas = comando.tentativas;
}

bool prontoParaConcluir(unsigned long agoraMs, bool existeAcionamentoFisicoEmAndamento) {
  if (!haComandoAguardandoConclusao()) {
    return false;
  }

  if (existeAcionamentoFisicoEmAndamento) {
    return false;
  }

  return agoraMs >= g_comandoAtual.liberarAtualizacaoEmMs;
}

void atualizarTentativasComandoAtual(uint8_t tentativas) {
  g_comandoAtual.tentativas = tentativas;
}

bool concluirComandoAtual(const String& diagnosticoJson) {
  if (!g_comandoAtual.ativo) {
    return false;
  }

  bool ok = SupabaseService::concluirComandoGenerico(
    g_comandoAtual.id,
    DISPOSITIVO_ID,
    diagnosticoJson
  );

  if (ok) {
    g_comandoAtual.status = StatusComandoLocal::Concluido;
    limparComandoAtual();
  }

  return ok;
}

bool concluirCadastroBiometriaAtual(int sensorId, const String& diagnosticoJson) {
  if (!g_comandoAtual.ativo) {
    return false;
  }

  bool ok = SupabaseService::concluirCadastroBiometria(
    g_comandoAtual.id,
    DISPOSITIVO_ID,
    sensorId,
    diagnosticoJson
  );

  if (ok) {
    g_comandoAtual.status = StatusComandoLocal::Concluido;
    limparComandoAtual();
  }

  return ok;
}

bool concluirVerificacaoBiometriaAtual(bool digitalValida, int sensorId, const String& diagnosticoJson) {
  if (!g_comandoAtual.ativo) {
    return false;
  }

  bool ok = SupabaseService::concluirVerificacaoBiometria(
    g_comandoAtual.id,
    DISPOSITIVO_ID,
    digitalValida,
    sensorId,
    diagnosticoJson
  );

  if (ok) {
    g_comandoAtual.status = StatusComandoLocal::Concluido;
    limparComandoAtual();
  }

  return ok;
}

bool concluirAberturaAtual(const char* estadoFisico, uint8_t tentativas, const String& diagnosticoJson) {
  if (!g_comandoAtual.ativo) {
    return false;
  }

  bool ok = SupabaseService::concluirAbertura(
    g_comandoAtual.id,
    DISPOSITIVO_ID,
    tentativas,
    estadoFisico,
    diagnosticoJson
  );

  if (ok) {
    g_comandoAtual.status = StatusComandoLocal::Concluido;
    limparComandoAtual();
  }

  return ok;
}

bool concluirComandoGenericoAtual(const String& diagnosticoJson) {
  return concluirComandoAtual(diagnosticoJson);
}

bool falharComandoAtual(const char* erro, uint8_t tentativas, const String& diagnosticoJson) {
  if (!g_comandoAtual.ativo) {
    return false;
  }

  bool ok = SupabaseService::falharComando(
    g_comandoAtual.id,
    DISPOSITIVO_ID,
    erro,
    tentativas,
    diagnosticoJson
  );

  g_comandoAtual.status = StatusComandoLocal::Falhou;
  limparComandoAtual();
  return ok;
}

void limparComandoAtual() {
  g_comandoAtual.ativo = false;
  g_comandoAtual.id = "";
  g_comandoAtual.tipo = "";
  g_comandoAtual.tipoNormalizado = SupabaseService::CommandType::Desconhecido;
  g_comandoAtual.armarioId = "";
  g_comandoAtual.dispositivoId = "";
  g_comandoAtual.lockerLocalId = 0;
  g_comandoAtual.sessaoId = "";
  g_comandoAtual.sensorId = 0;
  g_comandoAtual.sensorIdEsperado = 0;
  g_comandoAtual.status = StatusComandoLocal::Pendente;
  g_comandoAtual.liberarAtualizacaoEmMs = 0;
  g_comandoAtual.tentativas = 0;
}

}
