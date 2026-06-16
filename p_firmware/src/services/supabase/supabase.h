#pragma once

#include <Arduino.h>

namespace SupabaseService {

struct RpcResponse {
  bool ok;
  int httpCode;
  String body;
};

enum class CommandType {
  Desconhecido,
  CadastrarBiometria,
  VerificarBiometriaInicio,
  VerificarBiometriaRetirada,
  AbrirParaDeposito,
  AbrirParaRetirada,
  ValidarFechamento,
  SincronizarEstado,
  Diagnostico,
  ReiniciarDispositivo
};

struct Comando {
  bool encontrado;
  String id;
  String tipo;
  String status;
  String armarioId;
  String usuarioId;
  String sessaoId;
  String dispositivoId;
  uint8_t tentativas;
  uint8_t maxTentativas;
  CommandType tipoNormalizado;
  int lockerLocalId;
  int sensorId;
  int sensorIdEsperado;
  int payloadLockerLocalId;
  int payloadSensorIdEsperado;
  String diagnostico;
  String rawJson;
};

using PendingCommand = Comando;

bool enviarEvento(
  int lockerId,
  int digitalId,
  const char* eventType,
  const char* origem,
  const char* detalhe,
  uint32_t localEpoch,
  bool rtcOk
);

bool atualizarStatusComando(
  const String& commandId,
  const char* novoStatus,
  const String& executedAtIso,
  const char* erro
);

PendingCommand buscarPrimeiroComandoPendente();
CommandType normalizarTipoComando(const String& tipo);
const char* nomeTipoComando(CommandType tipo);
Comando parseComando(const String& respostaJson);
void logResumoComando(const Comando& comando);
RpcResponse chamarRpc(const char* rpcName, const String& jsonPayload);
RpcResponse chamarRpcRaw(const char* rpcName, const String& jsonPayload);
bool enviarHeartbeat(
  const char* dispositivoId,
  const char* macId,
  long rssi,
  const char* versaoFirmware,
  const String& diagnosticoJson,
  RpcResponse* resposta = nullptr
);
PendingCommand assumirProximoComando(
  const char* dispositivoId,
  const char* macId,
  long rssi,
  const char* versaoFirmware
);
bool concluirComandoGenerico(
  const String& comandoId,
  const char* dispositivoId,
  const String& diagnosticoJson
);
bool concluirCadastroBiometria(
  const String& comandoId,
  const char* dispositivoId,
  int sensorId,
  const String& diagnosticoJson
);
bool atualizarBiometria(
  const String& comandoId,
  const char* dispositivoId,
  const char* etapa,
  const char* mensagem,
  const String& diagnosticoJson
);
bool concluirVerificacaoBiometria(
  const String& comandoId,
  const char* dispositivoId,
  bool digitalValida,
  int sensorId,
  const String& diagnosticoJson
);
bool concluirAbertura(
  const String& comandoId,
  const char* dispositivoId,
  int tentativas,
  const char* estadoFisico,
  const String& diagnosticoJson,
  RpcResponse* resposta = nullptr
);
bool falharComando(
  const String& comandoId,
  const char* dispositivoId,
  const char* mensagemErro,
  int tentativas,
  const String& diagnosticoJson
);
bool atualizarEstadoFisico(
  const char* dispositivoId,
  const String& armarioId,
  const char* estadoFisico,
  long rssi,
  const String& diagnosticoJson,
  RpcResponse* resposta = nullptr
);
bool registrarEventoOffline(
  const char* dispositivoId,
  const char* tipo,
  const char* descricao,
  const String& armarioId,
  const String& sessaoId,
  const String& comandoId,
  const String& criadoLocalEm,
  const String& diagnosticoJson
);
bool finalizarRetiradaLocal(
  const char* dispositivoId,
  const String& sessaoId,
  const String& armarioId,
  const String& criadoLocalEm,
  const String& diagnosticoJson,
  RpcResponse* resposta = nullptr
);
bool cancelarBiometriaTimeout(
  const String& comandoId,
  const char* dispositivoId,
  const String& diagnosticoJson,
  RpcResponse* resposta = nullptr
);

}
