#pragma once

#include <Arduino.h>

namespace SessoesModule {

struct SessaoLocal {
  bool ativa;
  bool encerramentoPendente;
  bool jaAbriuDuranteEncerramento;
  int armarioId;
  int digitalId;
  String sessaoRemotaId;
  String usuarioRemotoId;
  uint32_t inicioEpoch;
  uint32_t fimEpoch;
};

void init(SessaoLocal& sessao, int armarioId);
SessaoLocal* obterPorArmario(SessaoLocal& sessao1, SessaoLocal& sessao2, int armarioId);
SessaoLocal* obterAtivaPorDigital(SessaoLocal& sessao1, SessaoLocal& sessao2, int digitalId);
void iniciarSessao(SessaoLocal& sessao, int digitalId, uint32_t inicioEpoch);
void iniciarSessaoRemota(
  SessaoLocal& sessao,
  const String& sessaoRemotaId,
  uint32_t inicioEpoch,
  int digitalId = -1,
  const String& usuarioRemotoId = ""
);
void solicitarEncerramento(SessaoLocal& sessao);
void solicitarEncerramentoRemoto(
  SessaoLocal& sessao,
  const String& sessaoRemotaId,
  int digitalId = -1,
  const String& usuarioRemotoId = ""
);
void limparSessao(SessaoLocal& sessao, uint32_t fimEpoch);
bool finalizarSeFechouNovamente(
  SessaoLocal& sessao,
  bool retornoFechado,
  uint32_t fimEpoch,
  int& digitalEncerrada,
  int& armarioEncerrado
);

}
