#include "modules/sessoes/sessoes.h"

namespace SessoesModule {

void init(SessaoLocal& sessao, int armarioId) {
  sessao.ativa = false;
  sessao.encerramentoPendente = false;
  sessao.jaAbriuDuranteEncerramento = false;
  sessao.armarioId = armarioId;
  sessao.digitalId = -1;
  sessao.sessaoRemotaId = "";
  sessao.usuarioRemotoId = "";
  sessao.inicioEpoch = 0;
  sessao.fimEpoch = 0;
}

SessaoLocal* obterPorArmario(SessaoLocal& sessao1, SessaoLocal& sessao2, int armarioId) {
  if (armarioId == sessao1.armarioId) {
    return &sessao1;
  }

  if (armarioId == sessao2.armarioId) {
    return &sessao2;
  }

  return nullptr;
}

SessaoLocal* obterAtivaPorDigital(SessaoLocal& sessao1, SessaoLocal& sessao2, int digitalId) {
  if (sessao1.ativa && sessao1.digitalId == digitalId) {
    return &sessao1;
  }

  if (sessao2.ativa && sessao2.digitalId == digitalId) {
    return &sessao2;
  }

  return nullptr;
}

void iniciarSessao(SessaoLocal& sessao, int digitalId, uint32_t inicioEpoch) {
  sessao.ativa = true;
  sessao.encerramentoPendente = false;
  sessao.jaAbriuDuranteEncerramento = false;
  sessao.digitalId = digitalId;
  sessao.sessaoRemotaId = "";
  sessao.usuarioRemotoId = "";
  sessao.inicioEpoch = inicioEpoch;
  sessao.fimEpoch = 0;
}

void iniciarSessaoRemota(
  SessaoLocal& sessao,
  const String& sessaoRemotaId,
  uint32_t inicioEpoch,
  int digitalId,
  const String& usuarioRemotoId
) {
  sessao.ativa = true;
  sessao.encerramentoPendente = false;
  sessao.jaAbriuDuranteEncerramento = false;
  sessao.digitalId = digitalId;
  sessao.sessaoRemotaId = sessaoRemotaId;
  sessao.usuarioRemotoId = usuarioRemotoId;
  sessao.inicioEpoch = inicioEpoch;
  sessao.fimEpoch = 0;
}

void solicitarEncerramento(SessaoLocal& sessao) {
  sessao.encerramentoPendente = true;
  sessao.jaAbriuDuranteEncerramento = false;
}

void solicitarEncerramentoRemoto(
  SessaoLocal& sessao,
  const String& sessaoRemotaId,
  int digitalId,
  const String& usuarioRemotoId
) {
  sessao.ativa = true;
  sessao.encerramentoPendente = true;
  sessao.jaAbriuDuranteEncerramento = false;
  if (digitalId > 0) {
    sessao.digitalId = digitalId;
  }
  sessao.sessaoRemotaId = sessaoRemotaId;
  if (usuarioRemotoId.length() > 0) {
    sessao.usuarioRemotoId = usuarioRemotoId;
  }
  if (sessao.inicioEpoch == 0) {
    sessao.inicioEpoch = 0;
  }
}

void limparSessao(SessaoLocal& sessao, uint32_t fimEpoch) {
  sessao.ativa = false;
  sessao.encerramentoPendente = false;
  sessao.jaAbriuDuranteEncerramento = false;
  sessao.fimEpoch = fimEpoch;
  sessao.digitalId = -1;
  sessao.sessaoRemotaId = "";
  sessao.usuarioRemotoId = "";
}

bool finalizarSeFechouNovamente(
  SessaoLocal& sessao,
  bool retornoFechado,
  uint32_t fimEpoch,
  int& digitalEncerrada,
  int& armarioEncerrado
) {
  digitalEncerrada = -1;
  armarioEncerrado = 0;

  if (!sessao.ativa || !sessao.encerramentoPendente) {
    return false;
  }

  if (!retornoFechado) {
    sessao.jaAbriuDuranteEncerramento = true;
    return false;
  }

  if (!sessao.jaAbriuDuranteEncerramento) {
    return false;
  }

  digitalEncerrada = sessao.digitalId;
  armarioEncerrado = sessao.armarioId;
  limparSessao(sessao, fimEpoch);

  return true;
}

}
