#include "services/supabase/supabase.h"

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

#include "config/constants.h"
#include "config/secrets.h"
#include "services/rede/rede.h"

using namespace Constants;
using namespace Secrets;

namespace {

constexpr uint16_t HTTP_TIMEOUT_PADRAO_MS = 15000;
constexpr uint16_t HTTP_TIMEOUT_FINALIZACAO_RETIRADA_LOCAL_MS = 4000;

void adicionarHeadersAutenticacao(HTTPClient& http) {
  http.addHeader("apikey", SUPABASE_ANON_KEY);
  http.addHeader("Authorization", String("Bearer ") + SUPABASE_ANON_KEY);
}

bool prepararClienteSupabase(
  WiFiClientSecure& client,
  HTTPClient& http,
  const String& url,
  const char* contexto,
  uint16_t timeoutMs = HTTP_TIMEOUT_PADRAO_MS
) {
  client.setInsecure();
  client.setTimeout(timeoutMs);

  http.setTimeout(timeoutMs);
  http.setReuse(false);

  if (http.begin(client, url)) {
    return true;
  }

  Serial.print("Falha no http.begin() para ");
  Serial.print(contexto);
  Serial.println(".");
  return false;
}

String montarUrlRpc(const char* rpcName) {
  return String(SUPABASE_URL) + String(SUPABASE_RPC_ENDPOINT_PREFIX) + String(rpcName);
}

String obterStringFlex(JsonObjectConst obj, const char* chaveA, const char* chaveB = nullptr, const char* chaveC = nullptr) {
  if (chaveA != nullptr && obj[chaveA].is<const char*>()) {
    return String(obj[chaveA].as<const char*>());
  }

  if (chaveB != nullptr && obj[chaveB].is<const char*>()) {
    return String(obj[chaveB].as<const char*>());
  }

  if (chaveC != nullptr && obj[chaveC].is<const char*>()) {
    return String(obj[chaveC].as<const char*>());
  }

  return "";
}

int obterIntFlex(JsonObjectConst obj, const char* chaveA, const char* chaveB = nullptr, const char* chaveC = nullptr) {
  if (chaveA != nullptr && obj[chaveA].is<int>()) {
    return obj[chaveA].as<int>();
  }

  if (chaveA != nullptr && obj[chaveA].is<const char*>()) {
    return String(obj[chaveA].as<const char*>()).toInt();
  }

  if (chaveB != nullptr && obj[chaveB].is<int>()) {
    return obj[chaveB].as<int>();
  }

  if (chaveB != nullptr && obj[chaveB].is<const char*>()) {
    return String(obj[chaveB].as<const char*>()).toInt();
  }

  if (chaveC != nullptr && obj[chaveC].is<int>()) {
    return obj[chaveC].as<int>();
  }

  if (chaveC != nullptr && obj[chaveC].is<const char*>()) {
    return String(obj[chaveC].as<const char*>()).toInt();
  }

  return 0;
}

bool respostaHttpOk(int httpCode) {
  return httpCode >= 200 && httpCode < 300;
}

void logJsonCompletoSeHabilitado(const char* titulo, const String& json) {
  if (!DEBUG_JSON_COMPLETO || json.length() == 0) {
    return;
  }

  JsonDocument doc;
  Serial.println();
  Serial.println(titulo);
  if (deserializeJson(doc, json) == DeserializationError::Ok) {
    serializeJsonPretty(doc, Serial);
    Serial.println();
  } else {
    Serial.println(json);
  }
  Serial.println();
}

}

namespace SupabaseService {

CommandType normalizarTipoComando(const String& tipo) {
  if (tipo == "cadastrar_biometria") return CommandType::CadastrarBiometria;
  if (tipo == "verificar_biometria_inicio") return CommandType::VerificarBiometriaInicio;
  if (tipo == "verificar_biometria_retirada") return CommandType::VerificarBiometriaRetirada;
  if (tipo == "abrir_para_deposito") return CommandType::AbrirParaDeposito;
  if (tipo == "abrir_para_retirada") return CommandType::AbrirParaRetirada;
  if (tipo == "validar_fechamento") return CommandType::ValidarFechamento;
  if (tipo == "sincronizar_estado") return CommandType::SincronizarEstado;
  if (tipo == "diagnostico") return CommandType::Diagnostico;
  if (tipo == "reiniciar_dispositivo") return CommandType::ReiniciarDispositivo;
  return CommandType::Desconhecido;
}

const char* nomeTipoComando(CommandType tipo) {
  switch (tipo) {
    case CommandType::CadastrarBiometria:
      return "cadastrar_biometria";
    case CommandType::VerificarBiometriaInicio:
      return "verificar_biometria_inicio";
    case CommandType::VerificarBiometriaRetirada:
      return "verificar_biometria_retirada";
    case CommandType::AbrirParaDeposito:
      return "abrir_para_deposito";
    case CommandType::AbrirParaRetirada:
      return "abrir_para_retirada";
    case CommandType::ValidarFechamento:
      return "validar_fechamento";
    case CommandType::SincronizarEstado:
      return "sincronizar_estado";
    case CommandType::Diagnostico:
      return "diagnostico";
    case CommandType::ReiniciarDispositivo:
      return "reiniciar_dispositivo";
    case CommandType::Desconhecido:
    default:
      return "desconhecido";
  }
}

RpcResponse chamarRpc(const char* rpcName, const String& jsonPayload) {
  return chamarRpcRaw(rpcName, jsonPayload);
}

RpcResponse chamarRpcRaw(const char* rpcName, const String& jsonPayload) {
  RpcResponse resultado = {false, 0, ""};

  if (rpcName == nullptr || strlen(rpcName) == 0) {
    Serial.println("RPC invalida: nome vazio.");
    return resultado;
  }

  if (!RedeService::garantirWiFi()) {
    Serial.println("RPC nao enviada. Wi-Fi indisponivel.");
    return resultado;
  }

  WiFiClientSecure client;
  HTTPClient http;
  String url = montarUrlRpc(rpcName);

  Serial.print("URL RPC: ");
  Serial.println(url);

  if (!prepararClienteSupabase(client, http, url, rpcName)) {
    return resultado;
  }

  http.addHeader("Content-Type", "application/json");
  adicionarHeadersAutenticacao(http);
  http.addHeader("Accept", "application/json");
  unsigned long inicioRpcMs = millis();
  Serial.print("RPC ");
  Serial.print(rpcName);
  Serial.print(" | payload_bytes=");
  Serial.println(jsonPayload.length());
  logJsonCompletoSeHabilitado("Payload RPC:", jsonPayload);

  resultado.httpCode = http.POST(jsonPayload);

  Serial.print("RPC ");
  Serial.print(rpcName);
  Serial.print(" | http_code=");
  Serial.println(resultado.httpCode);

  if (resultado.httpCode > 0) {
    resultado.body = http.getString();
    Serial.print("RPC ");
    Serial.print(rpcName);
    Serial.print(" | response_bytes=");
    Serial.print(resultado.body.length());
    Serial.print(" | elapsed_ms=");
    Serial.println(millis() - inicioRpcMs);
    logJsonCompletoSeHabilitado("Resposta RPC:", resultado.body);
  } else {
    Serial.print("Erro RPC HTTPClient: ");
    Serial.println(http.errorToString(resultado.httpCode));
  }

  http.end();
  resultado.ok = respostaHttpOk(resultado.httpCode);
  return resultado;
}

bool enviarHeartbeat(
  const char* dispositivoId,
  const char* macId,
  long rssi,
  const char* versaoFirmware,
  const String& diagnosticoJson,
  RpcResponse* resposta
) {
  JsonDocument payload;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_mac_id"] = macId;
  payload["p_rssi"] = rssi;
  payload["p_versao_firmware"] = versaoFirmware;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  } else {
    payload["p_diagnostico"] = JsonObject();
  }

  String payloadJson;
  serializeJson(payload, payloadJson);

  RpcResponse local = chamarRpc(RPC_HEARTBEAT, payloadJson);
  if (resposta != nullptr) {
    *resposta = local;
  }
  return local.ok;
}

PendingCommand assumirProximoComando(
  const char* dispositivoId,
  const char* macId,
  long rssi,
  const char* versaoFirmware
) {
  PendingCommand resultado = {
    false, "", "", "", "", "", "", "", 0, 0,
    CommandType::Desconhecido, 0, 0, 0, 0, 0, "", ""
  };

  JsonDocument payload;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_mac_id"] = macId;
  payload["p_rssi"] = rssi;
  payload["p_versao_firmware"] = versaoFirmware;

  String payloadJson;
  serializeJson(payload, payloadJson);

  RpcResponse resposta = chamarRpc(RPC_ASSUMIR_COMANDO, payloadJson);
  resultado = parseComando(resposta.body);
  resultado.rawJson = resposta.body;
  if (resultado.encontrado) {
    logResumoComando(resultado);
  }
  return resultado;
}

Comando parseComando(const String& respostaJson) {
  Comando resultado = {
    false, "", "", "", "", "", "", "", 0, 0,
    CommandType::Desconhecido, 0, 0, 0, 0, 0, "", ""
  };

  if (respostaJson.length() == 0) {
    return resultado;
  }

  JsonDocument doc;
  if (deserializeJson(doc, respostaJson) != DeserializationError::Ok) {
    Serial.println("Falha ao parsear resposta da RPC de comando.");
    return resultado;
  }

  JsonObjectConst raiz = doc.as<JsonObjectConst>();
  if (!(raiz["tem_comando"] | false)) {
    return resultado;
  }

  JsonObjectConst comando = raiz["comando"].is<JsonObjectConst>()
    ? raiz["comando"].as<JsonObjectConst>()
    : (raiz["dados"].is<JsonObjectConst>() ? raiz["dados"].as<JsonObjectConst>() : raiz);
  JsonObjectConst payloadComando = comando["payload"].is<JsonObjectConst>()
    ? comando["payload"].as<JsonObjectConst>()
    : JsonObjectConst();

  resultado.id = obterStringFlex(comando, "id", "comando_id");
  resultado.tipo = obterStringFlex(comando, "tipo", "command_type");
  resultado.status = obterStringFlex(comando, "status");
  resultado.armarioId = obterStringFlex(comando, "armario_id", "locker_id");
  resultado.usuarioId = obterStringFlex(comando, "usuario_id", "user_id");
  resultado.sessaoId = obterStringFlex(comando, "sessao_id", "session_id");
  resultado.dispositivoId = obterStringFlex(comando, "dispositivo_id", "device_id");
  resultado.tentativas = static_cast<uint8_t>(obterIntFlex(comando, "tentativas", "attempts"));
  resultado.maxTentativas = static_cast<uint8_t>(obterIntFlex(comando, "max_tentativas", "max_attempts"));
  resultado.tipoNormalizado = normalizarTipoComando(resultado.tipo);
  resultado.lockerLocalId = obterIntFlex(comando, "locker_local_id", "armario_local_id", "armario_numero");
  resultado.sensorId = obterIntFlex(comando, "sensor_id");
  resultado.sensorIdEsperado = obterIntFlex(comando, "sensor_id_esperado", "expected_sensor_id");
  resultado.payloadLockerLocalId = obterIntFlex(payloadComando, "locker_local_id", "armario_local_id", "armario_numero");
  resultado.payloadSensorIdEsperado = obterIntFlex(payloadComando, "sensor_id_esperado", "expected_sensor_id");
  resultado.diagnostico = obterStringFlex(comando, "diagnostico");

  if (resultado.lockerLocalId <= 0) {
    resultado.lockerLocalId = resultado.payloadLockerLocalId;
  }

  if (resultado.sensorIdEsperado <= 0) {
    resultado.sensorIdEsperado = resultado.payloadSensorIdEsperado;
  }

  resultado.encontrado = resultado.id.length() > 0 && resultado.tipo.length() > 0;
  resultado.rawJson = respostaJson;
  return resultado;
}

void logResumoComando(const Comando& comando) {
  Serial.println();
  Serial.println("==============================");
  Serial.println("COMANDO RECEBIDO");
  Serial.println("==============================");
  Serial.print("ID: ");
  Serial.println(comando.id);
  Serial.print("Tipo: ");
  Serial.println(comando.tipo);
  Serial.print("Sessao: ");
  Serial.println(comando.sessaoId);
  Serial.print("Armario: ");
  Serial.println(comando.armarioId);
  Serial.print("Tentativas: ");
  Serial.print(comando.tentativas);
  Serial.print("/");
  Serial.println(comando.maxTentativas);
  Serial.println("==============================");
  Serial.println();
  if (DEBUG_JSON_COMPLETO && comando.rawJson.length() > 0) {
    logJsonCompletoSeHabilitado("JSON COMPLETO:", comando.rawJson);
  }
}

bool concluirComandoGenerico(
  const String& comandoId,
  const char* dispositivoId,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_CONCLUIR_GENERICO, payloadJson).ok;
}

bool concluirCadastroBiometria(
  const String& comandoId,
  const char* dispositivoId,
  int sensorId,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_sensor_id"] = sensorId;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_CONCLUIR_CADASTRO_BIOMETRIA, payloadJson).ok;
}

bool atualizarBiometria(
  const String& comandoId,
  const char* dispositivoId,
  const char* etapa,
  const char* mensagem,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_etapa"] = etapa;
  payload["p_mensagem"] = mensagem;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_ATUALIZAR_BIOMETRIA, payloadJson).ok;
}

bool concluirVerificacaoBiometria(
  const String& comandoId,
  const char* dispositivoId,
  bool digitalValida,
  int sensorId,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_digital_valida"] = digitalValida;
  payload["p_sensor_id"] = sensorId;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_CONCLUIR_VERIFICACAO_BIOMETRIA, payloadJson).ok;
}

bool concluirAbertura(
  const String& comandoId,
  const char* dispositivoId,
  int tentativas,
  const char* estadoFisico,
  const String& diagnosticoJson,
  RpcResponse* resposta
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_tentativas"] = tentativas;
  payload["p_estado_fisico"] = estadoFisico;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  RpcResponse local = chamarRpc(RPC_CONCLUIR_ABERTURA, payloadJson);
  if (resposta != nullptr) {
    *resposta = local;
  }
  return local.ok;
}

bool falharComando(
  const String& comandoId,
  const char* dispositivoId,
  const char* mensagemErro,
  int tentativas,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_mensagem_erro"] = mensagemErro;
  payload["p_tentativas"] = tentativas;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_FALHAR_COMANDO, payloadJson).ok;
}

bool atualizarEstadoFisico(
  const char* dispositivoId,
  const String& armarioId,
  const char* estadoFisico,
  long rssi,
  const String& diagnosticoJson,
  RpcResponse* resposta
) {
  if (armarioId.length() == 0) {
    return false;
  }

  JsonDocument payload;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_armario_id"] = armarioId;
  payload["p_estado_fisico"] = estadoFisico;
  payload["p_rssi"] = rssi;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  RpcResponse local = chamarRpc(RPC_ATUALIZAR_ESTADO_FISICO, payloadJson);
  if (resposta != nullptr) {
    *resposta = local;
  }
  return local.ok;
}

bool registrarEventoOffline(
  const char* dispositivoId,
  const char* tipo,
  const char* descricao,
  const String& armarioId,
  const String& sessaoId,
  const String& comandoId,
  const String& criadoLocalEm,
  const String& diagnosticoJson
) {
  JsonDocument payload;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_tipo"] = tipo;
  payload["p_descricao"] = descricao;
  if (armarioId.length() > 0) {
    payload["p_armario_id"] = armarioId;
  } else {
    payload["p_armario_id"] = nullptr;
  }

  if (sessaoId.length() > 0) {
    payload["p_sessao_id"] = sessaoId;
  } else {
    payload["p_sessao_id"] = nullptr;
  }

  if (comandoId.length() > 0) {
    payload["p_comando_id"] = comandoId;
  } else {
    payload["p_comando_id"] = nullptr;
  }

  if (criadoLocalEm.length() > 0) {
    payload["p_criado_local_em"] = criadoLocalEm;
  } else {
    payload["p_criado_local_em"] = nullptr;
  }

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  return chamarRpc(RPC_REGISTRAR_EVENTO_OFFLINE, payloadJson).ok;
}

bool finalizarRetiradaLocal(
  const char* dispositivoId,
  const String& sessaoId,
  const String& armarioId,
  const String& criadoLocalEm,
  const String& diagnosticoJson,
  RpcResponse* resposta
) {
  if (sessaoId.length() == 0 || armarioId.length() == 0) {
    return false;
  }

  JsonDocument payload;
  payload["p_dispositivo_id"] = dispositivoId;
  payload["p_sessao_id"] = sessaoId;
  payload["p_armario_id"] = armarioId;
  if (criadoLocalEm.length() > 0) {
    payload["p_criado_local_em"] = criadoLocalEm;
  } else {
    payload["p_criado_local_em"] = nullptr;
  }

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);

  RpcResponse local = {false, 0, ""};
  if (!RedeService::garantirWiFi()) {
    if (resposta != nullptr) {
      *resposta = local;
    }
    return false;
  }

  WiFiClientSecure client;
  HTTPClient http;
  String url = montarUrlRpc(RPC_FINALIZAR_RETIRADA_LOCAL);

  if (!prepararClienteSupabase(
        client,
        http,
        url,
        RPC_FINALIZAR_RETIRADA_LOCAL,
        HTTP_TIMEOUT_FINALIZACAO_RETIRADA_LOCAL_MS
      )) {
    if (resposta != nullptr) {
      *resposta = local;
    }
    return false;
  }

  http.addHeader("Content-Type", "application/json");
  adicionarHeadersAutenticacao(http);
  http.addHeader("Accept", "application/json");

  unsigned long inicioRpcMs = millis();
  Serial.print("RPC ");
  Serial.print(RPC_FINALIZAR_RETIRADA_LOCAL);
  Serial.print(" | payload_bytes=");
  Serial.println(payloadJson.length());

  local.httpCode = http.POST(payloadJson);

  Serial.print("RPC ");
  Serial.print(RPC_FINALIZAR_RETIRADA_LOCAL);
  Serial.print(" | http_code=");
  Serial.println(local.httpCode);

  if (local.httpCode > 0) {
    local.body = http.getString();
    Serial.print("RPC ");
    Serial.print(RPC_FINALIZAR_RETIRADA_LOCAL);
    Serial.print(" | response_bytes=");
    Serial.print(local.body.length());
    Serial.print(" | elapsed_ms=");
    Serial.println(millis() - inicioRpcMs);
  } else {
    Serial.print("Erro RPC HTTPClient: ");
    Serial.println(http.errorToString(local.httpCode));
  }

  http.end();
  local.ok = respostaHttpOk(local.httpCode);
  if (resposta != nullptr) {
    *resposta = local;
  }
  return local.ok;
}

bool cancelarBiometriaTimeout(
  const String& comandoId,
  const char* dispositivoId,
  const String& diagnosticoJson,
  RpcResponse* resposta
) {
  if (comandoId.length() == 0) {
    return false;
  }

  JsonDocument payload;
  payload["p_comando_id"] = comandoId;
  payload["p_dispositivo_id"] = dispositivoId;

  if (diagnosticoJson.length() > 0) {
    JsonDocument diagnostico;
    if (deserializeJson(diagnostico, diagnosticoJson) == DeserializationError::Ok) {
      payload["p_diagnostico"] = diagnostico.as<JsonVariantConst>();
    } else {
      payload["p_diagnostico"] = diagnosticoJson;
    }
  }

  String payloadJson;
  serializeJson(payload, payloadJson);
  RpcResponse local = chamarRpc(RPC_CANCELAR_BIOMETRIA_TIMEOUT, payloadJson);
  if (resposta != nullptr) {
    *resposta = local;
  }
  return local.ok;
}

bool enviarEvento(
  int lockerId,
  int digitalId,
  const char* eventType,
  const char* origem,
  const char* detalhe,
  uint32_t localEpoch,
  bool rtcOk
) {
  if (!RedeService::garantirWiFi()) {
    Serial.println("Supabase: evento nao enviado. Wi-Fi indisponivel.");
    return false;
  }

  JsonDocument diagnostico;
  diagnostico["locker_local_id"] = lockerId;
  diagnostico["digital_id"] = digitalId;
  diagnostico["origem"] = origem;
  diagnostico["local_epoch"] = localEpoch;
  diagnostico["rtc_ok"] = rtcOk;

  String diagnosticoJson;
  serializeJson(diagnostico, diagnosticoJson);

  return registrarEventoOffline(
    DISPOSITIVO_ID,
    eventType,
    detalhe,
    "",
    "",
    "",
    "",
    diagnosticoJson
  );
}

bool atualizarStatusComando(
  const String& commandId,
  const char* novoStatus,
  const String& executedAtIso,
  const char* erro
) {
  Serial.print("Atualizacao legada de comando ignorada. Use RPC no fluxo principal | command_id=");
  Serial.println(commandId);
  return false;
}

PendingCommand buscarPrimeiroComandoPendente() {
  return assumirProximoComando(
    DISPOSITIVO_ID,
    strlen(DEVICE_MAC_ID) > 0 ? DEVICE_MAC_ID : WiFi.macAddress().c_str(),
    RedeService::obterRssi(),
    FIRMWARE_VERSION
  );
}

}
