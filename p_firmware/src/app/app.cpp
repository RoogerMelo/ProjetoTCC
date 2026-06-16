#include "app/app.h"
#include "app/app_state.h"

#include <Adafruit_Fingerprint.h>
#include <Arduino.h>
#include <ArduinoJson.h>
#include <FastLED.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <RTClib.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <Wire.h>

#include "config/constants.h"
#include "config/pins.h"
#include "config/secrets.h"
#include "drivers/botao/botao.h"
#include "drivers/leds/locker_leds.h"
#include "drivers/leds/leds.h"
#include "drivers/retorno_fechadura/retorno_fechadura.h"
#include "drivers/solenoide/solenoide.h"
#include "modules/armario/armario.h"
#include "modules/biometrias/biometrias.h"
#include "modules/comandos/comandos.h"
#include "modules/eventos/eventos.h"
#include "modules/sessoes/cache_sessoes_ativas.h"
#include "modules/sessoes/sessoes.h"
#include "services/rede/rede.h"
#include "services/supabase/supabase.h"
#include "services/tempo/tempo.h"
#include "utils/logger/logger.h"

using namespace Pins;
using namespace Constants;
using namespace Secrets;


CRGB fita1[NUM_LEDS_FITA_1];
CRGB fita2[NUM_LEDS_FITA_2];

RTC_DS1307 rtc;
TempoService::Contexto tempoContexto;
EventosModule::Contexto eventosContexto;

HardwareSerial fingerSerial(2);
Adafruit_Fingerprint finger = Adafruit_Fingerprint(&fingerSerial);
BiometriasModule::Contexto biometriasContexto;

bool estadoBotaoAnterior = HIGH;
bool estadoBotaoEstavel = HIGH;
unsigned long ultimoTempoDebounce = 0;
unsigned long ultimoPollingSupabase = 0;
unsigned long ultimoHeartbeatMs = 0;
unsigned long ultimaSincronizacaoSessoesAtivasMs = 0;
bool ultimoRetornoArmario1Fechado = true;
bool ultimoRetornoArmario2Fechado = true;
bool ultimoEstadoWiFiConectado = false;
String ultimoErroGlobal = "";
int lockerBiometriaEmAndamento = 0;
bool piscarBiometriaAceso = false;
unsigned long ultimoPiscarBiometriaMs = 0;
unsigned long feedbackBiometriaSucessoArmario1AteMs = 0;
unsigned long feedbackBiometriaSucessoArmario2AteMs = 0;
unsigned long feedbackErroArmario1AteMs = 0;
unsigned long feedbackErroArmario2AteMs = 0;

Armario armario1;
Armario armario2;
LockerHardware lockersHardware[TOTAL_LOCKERS] = {
  {1, PIN_SOLENOIDE_1, PIN_RETORNO_1, PIN_LED_FITA_1, ARMARIO_1_ID},
  {2, PIN_SOLENOIDE_2, PIN_RETORNO_2, PIN_LED_FITA_2, ARMARIO_2_ID}
};
Armario* armariosRuntime[TOTAL_LOCKERS] = {&armario1, &armario2};
bool* retornosFechadosRuntime[TOTAL_LOCKERS] = {&ultimoRetornoArmario1Fechado, &ultimoRetornoArmario2Fechado};
CRGB* fitasRuntime[TOTAL_LOCKERS] = {fita1, fita2};
const uint8_t quantidadeLedsRuntime[TOTAL_LOCKERS] = {NUM_LEDS_FITA_1, NUM_LEDS_FITA_2};
SessaoLocal sessao1;
SessaoLocal sessao2;
SessaoLocal* sessoesRuntime[TOTAL_LOCKERS] = {&sessao1, &sessao2};

EstadoBotaoLocal estadoBotaoLocal = EstadoBotaoLocal::Ocioso;
SessaoAtivaLocalCache cacheSessoesAtivasLocais[2];
size_t quantidadeSessoesAtivasLocais = 0;
FluxoAberturaLocalPendente fluxoAberturaLocalPendente = {false, 0, 0, "", "", ""};
BiometriaValidadaRemotamente biometriasValidadasRemotamente[2] = {
  {false, "", "", 0, 0, 0},
  {false, "", "", 0, 0, 0}
};
unsigned long cooldownBotaoLocalAteMs = 0;
unsigned long bloqueioBotaoLocalAteMs = 0;
uint8_t falhasBiometriaLocalConsecutivas = 0;
Preferences sessoesAtivasPreferences;
bool sessoesAtivasStorageInicializado = false;

void atualizarSessoes();
void consultarComandosPendentesSupabase();
bool algumaSolenoideAtiva();
bool atualizarEstadoFisicoRemoto(
  int lockerLocalId,
  const char* estadoFisico,
  const char* comandoTipo = "",
  SupabaseService::RpcResponse* resposta = nullptr
);
SessaoLocal* obterSessaoPorArmario(int armarioId);
int procurarDigital(unsigned long tempoLimiteMs = TEMPO_LEITURA_DIGITAL);
int cadastrarDigital(uint16_t id);
void processarConfirmacaoAberturaPendente();
void processarFinalizacaoRetiradaLocalPendente();
void executarFluxoLocalPorBotao();
bool sincronizarSessoesAtivas();
bool cancelarComandoBiometriaPorTimeout(
  const SupabaseService::PendingCommand& comando,
  int lockerLocalId,
  const char* etapa
);
bool sincronizarFinalizacaoRetiradaLocal(
  int lockerLocalId,
  const String& sessaoId,
  const String& armarioId,
  const String& criadoLocalEm,
  const String& diagnosticoJson
);
bool enviarEventoSupabase(
  int lockerId,
  int digitalId,
  const char* eventType,
  const char* origem,
  const char* detalhe
);

ConfirmacaoAberturaPendente confirmacaoAberturaPendente = {
  false,
  false,
  true,
  "",
  "",
  "",
  0,
  "",
  0,
  "{}",
  0,
  0
};

FinalizacaoRetiradaLocalPendente finalizacaoRetiradaLocalPendente = {
  false,
  false,
  0,
  "",
  "",
  "",
  "{}",
  0,
  0
};


uint32_t obterEpochAtual() {
  return TempoService::obterEpochAtual(tempoContexto);
}

String obterTimestampISO() {
  return TempoService::obterTimestampIso(tempoContexto);
}

void imprimirTimestamp() {
  TempoService::imprimirTimestamp(tempoContexto);
}

void logEvento(const char* evento) {
  Logger::log(evento);
}

void logEventoArmario(int idArmario, const char* evento) {
  Logger::logArmario(idArmario, evento);
}

void sincronizarSessaoLocalComFluxoRemoto(
  int lockerLocalId,
  const String& sessaoId,
  bool encerramentoPendente = false,
  int sensorId = -1,
  const String& usuarioId = ""
) {
  if (lockerLocalId <= 0 || sessaoId.length() == 0) {
    return;
  }

  SessaoLocal* sessao = obterSessaoPorArmario(lockerLocalId);
  if (sessao == nullptr) {
    return;
  }

  if (encerramentoPendente) {
    SessoesModule::solicitarEncerramentoRemoto(*sessao, sessaoId, sensorId, usuarioId);
    Serial.print("Sessao remota marcada para encerramento | armario=");
    Serial.print(lockerLocalId);
    Serial.print(" | sessao_id=");
    Serial.println(sessaoId);
  } else {
    SessoesModule::iniciarSessaoRemota(*sessao, sessaoId, obterEpochAtual(), sensorId, usuarioId);
    Serial.print("Sessao remota marcada como ativa | armario=");
    Serial.print(lockerLocalId);
    Serial.print(" | sessao_id=");
    Serial.println(sessaoId);
  }

  atualizarCacheSessoesAtivasLocais();
  salvarSessoesAtivasNaNVS();
}

String obterMacIdDispositivo() {
  if (strlen(DEVICE_MAC_ID) > 0) {
    return String(DEVICE_MAC_ID);
  }

  return WiFi.macAddress();
}

const char* obterVersaoFirmware() {
  if (strlen(FIRMWARE_VERSION) > 0) {
    return FIRMWARE_VERSION;
  }

  return "0.1.0-dev";
}

void registrarUltimoErro(const char* erro) {
  ultimoErroGlobal = erro != nullptr ? String(erro) : "";
}

const char* nomeEstadoBotaoLocal(EstadoBotaoLocal estado) {
  switch (estado) {
    case EstadoBotaoLocal::Ocioso:
      return "OCIOSO";
    case EstadoBotaoLocal::AguardandoDigital:
      return "AGUARDANDO_DIGITAL";
    case EstadoBotaoLocal::AbrindoArmario:
      return "ABRINDO_ARMARIO";
    case EstadoBotaoLocal::Cooldown:
      return "COOLDOWN";
    case EstadoBotaoLocal::BloqueadoTemporariamente:
      return "BLOQUEADO_TEMPORARIAMENTE";
    default:
      return "DESCONHECIDO";
  }
}

const char* obterEstadoFisicoPorRetorno(bool retornoFechado) {
  return retornoFechado ? "fechado" : "aberto";
}

void limparFluxoAberturaLocalPendente() {
  fluxoAberturaLocalPendente.ativo = false;
  fluxoAberturaLocalPendente.sensorId = 0;
  fluxoAberturaLocalPendente.canalHardware = 0;
  fluxoAberturaLocalPendente.sessaoId = "";
  fluxoAberturaLocalPendente.armarioId = "";
  fluxoAberturaLocalPendente.usuarioId = "";
}

void registrarBiometriaValidadaRemotamente(
  int lockerLocalId,
  const String& sessaoId,
  const String& usuarioId,
  uint16_t sensorId
) {
  if (lockerLocalId <= 0 || sessaoId.length() == 0 || sensorId == 0) {
    return;
  }

  size_t indice = lockerLocalId == 2 ? 1 : 0;
  biometriasValidadasRemotamente[indice].ativa = true;
  biometriasValidadasRemotamente[indice].sessaoId = sessaoId;
  biometriasValidadasRemotamente[indice].usuarioId = usuarioId;
  biometriasValidadasRemotamente[indice].sensorId = sensorId;
  biometriasValidadasRemotamente[indice].lockerLocalId = static_cast<uint8_t>(lockerLocalId);
  biometriasValidadasRemotamente[indice].registradaEmMs = millis();

  Serial.print("Biometria remota validada armazenada localmente | armario=");
  Serial.print(lockerLocalId);
  Serial.print(" | sessao_id=");
  Serial.print(sessaoId);
  Serial.print(" | sensor_id=");
  Serial.println(sensorId);
}

const BiometriaValidadaRemotamente* obterBiometriaValidadaRemotamente(int lockerLocalId, const String& sessaoId) {
  for (const BiometriaValidadaRemotamente& biometria : biometriasValidadasRemotamente) {
    if (!biometria.ativa) {
      continue;
    }

    if (biometria.lockerLocalId != lockerLocalId) {
      continue;
    }

    if (sessaoId.length() > 0 && biometria.sessaoId != sessaoId) {
      continue;
    }

    return &biometria;
  }

  return nullptr;
}

bool operacaoCriticaEmAndamento() {
  return ArmarioModule::algumaSolenoideAtiva(armario1, armario2) ||
         ComandosModule::haComandoEmAndamento() ||
         estadoBotaoLocal == EstadoBotaoLocal::AguardandoDigital ||
         estadoBotaoLocal == EstadoBotaoLocal::AbrindoArmario;
}

void entrarCooldownBotaoLocal() {
  estadoBotaoLocal = EstadoBotaoLocal::Cooldown;
  cooldownBotaoLocalAteMs = millis() + COOLDOWN_BOTAO_LOCAL_MS;
  lockerBiometriaEmAndamento = 0;
  atualizarLeds();
  Serial.print("Botao local entrou em cooldown ate ms=");
  Serial.println(cooldownBotaoLocalAteMs);
}

void registrarFalhaBiometriaLocal(const char* detalhe, int sensorId = -1) {
  falhasBiometriaLocalConsecutivas++;
  registrarUltimoErro(detalhe);
  logEvento(detalhe);

  enviarEventoSupabase(
    0,
    sensorId,
    "LOCAL_BUTTON_AUTH_FAILED",
    "BOTAO_LOCAL",
    detalhe
  );

  iniciarFeedbackErro(1, 1200);
  iniciarFeedbackErro(2, 1200);
  piscarNegado();

  if (falhasBiometriaLocalConsecutivas >= MAX_FALHAS_BIOMETRIA_LOCAL) {
    estadoBotaoLocal = EstadoBotaoLocal::BloqueadoTemporariamente;
    bloqueioBotaoLocalAteMs = millis() + BLOQUEIO_APOS_FALHAS_BIOMETRIA_MS;
    Serial.print("Botao local bloqueado temporariamente ate ms=");
    Serial.println(bloqueioBotaoLocalAteMs);
  } else {
    entrarCooldownBotaoLocal();
  }
}

void adicionarDiagnosticoCompleto(JsonDocument& doc, const char* erro = "") {
  doc["rssi"] = RedeService::obterRssi();
  doc["uptime"] = millis();
  doc["memoria_livre"] = ESP.getFreeHeap();
  doc["ultimo_erro"] = strlen(erro) > 0 ? erro : ultimoErroGlobal;
}

String serializarDiagnostico(JsonDocument& doc) {
  String diagnosticoJson;
  serializeJson(doc, diagnosticoJson);
  return diagnosticoJson;
}

String montarDiagnosticoMinimoHeartbeat() {
  if (!DEBUG_DIAGNOSTICO_COMPLETO) {
    return "{}";
  }

  JsonDocument doc;
  doc["millis_atual"] = millis();
  doc["uptime"] = millis();
  doc["wifi_connected"] = RedeService::estaConectado();
  return serializarDiagnostico(doc);
}

String montarDiagnosticoEstadoFisico(int lockerLocalId, const char* estadoFisico, const char* origem = "") {
  JsonDocument doc;
  doc["locker_local_id"] = lockerLocalId;
  doc["estado_fisico"] = estadoFisico;
  if (strlen(origem) > 0) {
    doc["origem"] = origem;
  }

  if (DEBUG_DIAGNOSTICO_COMPLETO) {
    adicionarDiagnosticoCompleto(doc);
  }

  return serializarDiagnostico(doc);
}

String montarDiagnosticoAbertura(
  int lockerLocalId,
  int tentativas,
  const char* estadoAntes,
  const char* estadoDepois,
  const char* estadoFisico
) {
  JsonDocument doc;
  doc["locker_local_id"] = lockerLocalId;
  doc["tentativas"] = tentativas;
  doc["estado_retorno_antes"] = estadoAntes;
  doc["estado_retorno_depois"] = estadoDepois;
  doc["estado_fisico"] = estadoFisico;

  if (DEBUG_DIAGNOSTICO_COMPLETO) {
    adicionarDiagnosticoCompleto(doc);
  }

  return serializarDiagnostico(doc);
}

String montarDiagnosticoFalha(
  int lockerLocalId,
  int tentativas,
  const char* erro,
  const char* estadoAntes,
  const char* estadoDepois
) {
  JsonDocument doc;
  doc["locker_local_id"] = lockerLocalId;
  doc["tentativas"] = tentativas;
  doc["erro"] = erro;
  doc["estado_retorno_antes"] = estadoAntes;
  doc["estado_retorno_depois"] = estadoDepois;
  adicionarDiagnosticoCompleto(doc, erro);
  return serializarDiagnostico(doc);
}

String montarDiagnosticoBiometria(int lockerLocalId, const char* etapa = "") {
  JsonDocument doc;
  if (lockerLocalId > 0) {
    doc["locker_local_id"] = lockerLocalId;
  }
  if (strlen(etapa) > 0) {
    doc["etapa"] = etapa;
  }
  if (DEBUG_DIAGNOSTICO_COMPLETO) {
    adicionarDiagnosticoCompleto(doc);
  }

  return serializarDiagnostico(doc);
}

bool cancelarComandoBiometriaPorTimeout(
  const SupabaseService::PendingCommand& comando,
  int lockerLocalId,
  const char* etapa
) {
  String diagnostico = montarDiagnosticoBiometria(lockerLocalId, etapa);
  SupabaseService::RpcResponse resposta;
  bool ok = SupabaseService::cancelarBiometriaTimeout(
    comando.id,
    DISPOSITIVO_ID,
    diagnostico,
    &resposta
  );

  Serial.println();
  Serial.println("==============================");
  Serial.println("TIMEOUT BIOMETRIA");
  Serial.println("==============================");
  Serial.print("Comando: ");
  Serial.println(comando.id);
  Serial.print("Tipo: ");
  Serial.println(comando.tipo);
  Serial.print("Locker: ");
  Serial.println(lockerLocalId);
  Serial.print("RPC ok: ");
  Serial.println(ok ? "SIM" : "NAO");
  Serial.println("==============================");
  Serial.println();

  if (!ok) {
    registrarUltimoErro("timeout_biometria_rpc");
  }

  ComandosModule::limparComandoAtual();
  definirBiometriaEmAndamento(lockerLocalId, false);
  return ok;
}

String montarDiagnosticoFinalizacaoRetiradaLocal(int lockerLocalId, const char* origem = "botao_local") {
  JsonDocument doc;
  doc["locker_local_id"] = lockerLocalId;
  doc["estado_fisico"] = "fechado";
  doc["origem"] = origem;
  if (DEBUG_DIAGNOSTICO_COMPLETO) {
    adicionarDiagnosticoCompleto(doc);
  }
  return serializarDiagnostico(doc);
}

void limparConfirmacaoAberturaPendente() {
  confirmacaoAberturaPendente.ativa = false;
  confirmacaoAberturaPendente.estadoFisicoSincronizado = false;
  confirmacaoAberturaPendente.conclusaoSincronizada = true;
  confirmacaoAberturaPendente.comandoId = "";
  confirmacaoAberturaPendente.dispositivoId = "";
  confirmacaoAberturaPendente.armarioId = "";
  confirmacaoAberturaPendente.lockerLocalId = 0;
  confirmacaoAberturaPendente.estadoFisico = "";
  confirmacaoAberturaPendente.tentativas = 0;
  confirmacaoAberturaPendente.diagnosticoJson = "{}";
  confirmacaoAberturaPendente.liberarRpcEmMs = 0;
  confirmacaoAberturaPendente.proximaTentativaEmMs = 0;
}

void agendarConfirmacaoAberturaPendente(const Armario& armario) {
  ComandosModule::ComandoEmAndamento comandoAtual = ComandosModule::obterComandoEmAndamento();
  bool haComandoRelacionado = comandoAtual.ativo && comandoAtual.lockerLocalId == armario.id;

  if (haComandoRelacionado) {
    if (comandoAtual.tipoNormalizado == SupabaseService::CommandType::AbrirParaDeposito &&
        comandoAtual.sessaoId.length() > 0) {
      const BiometriaValidadaRemotamente* biometria = obterBiometriaValidadaRemotamente(armario.id, comandoAtual.sessaoId);
      sincronizarSessaoLocalComFluxoRemoto(
        armario.id,
        comandoAtual.sessaoId,
        false,
        biometria != nullptr ? biometria->sensorId : comandoAtual.sensorIdEsperado,
        biometria != nullptr ? biometria->usuarioId : ""
      );
    } else if (comandoAtual.tipoNormalizado == SupabaseService::CommandType::AbrirParaRetirada &&
               comandoAtual.sessaoId.length() > 0) {
      SessaoLocal* sessao = obterSessaoPorArmario(armario.id);
      sincronizarSessaoLocalComFluxoRemoto(
        armario.id,
        comandoAtual.sessaoId,
        true,
        sessao != nullptr ? sessao->digitalId : comandoAtual.sensorIdEsperado,
        sessao != nullptr ? sessao->usuarioRemotoId : ""
      );
    }
  }

  confirmacaoAberturaPendente.ativa = true;
  confirmacaoAberturaPendente.estadoFisicoSincronizado = false;
  confirmacaoAberturaPendente.conclusaoSincronizada = !haComandoRelacionado || comandoAtual.id.length() == 0;
  confirmacaoAberturaPendente.comandoId = haComandoRelacionado ? comandoAtual.id : "";
  confirmacaoAberturaPendente.dispositivoId = strlen(DISPOSITIVO_ID) > 0 ? String(DISPOSITIVO_ID) : "";
  confirmacaoAberturaPendente.armarioId = haComandoRelacionado ? comandoAtual.armarioId : obterArmarioRemotoPorLocal(armario.id);
  confirmacaoAberturaPendente.lockerLocalId = armario.id;
  confirmacaoAberturaPendente.estadoFisico = "aberto";
  confirmacaoAberturaPendente.tentativas = armario.tentativasAbertura;
  confirmacaoAberturaPendente.diagnosticoJson = montarDiagnosticoAbertura(
    armario.id,
    armario.tentativasAbertura,
    "fechado",
    "aberto",
    "aberto"
  );
  confirmacaoAberturaPendente.liberarRpcEmMs = millis() + JANELA_ESTABILIZACAO_RPC_ABERTURA_MS;
  confirmacaoAberturaPendente.proximaTentativaEmMs = confirmacaoAberturaPendente.liberarRpcEmMs;

  Serial.print("Abertura fisica confirmada | locker_local_id=");
  Serial.println(armario.id);
  Serial.print("Aguardando estabilizacao eletrica antes da RPC | janela_ms=");
  Serial.println(JANELA_ESTABILIZACAO_RPC_ABERTURA_MS);
}

void publicarEtapaBiometria(
  const char* etapa,
  const char* mensagem,
  int lockerLocalId
) {
  if (!ComandosModule::haComandoEmAndamento()) {
    return;
  }

  definirBiometriaEmAndamento(lockerLocalId, true);
  ComandosModule::ComandoEmAndamento comando = ComandosModule::obterComandoEmAndamento();
  if (comando.id.length() == 0) {
    return;
  }

  SupabaseService::atualizarBiometria(
    comando.id,
    DISPOSITIVO_ID,
    etapa,
    mensagem,
    montarDiagnosticoBiometria(lockerLocalId, etapa)
  );
}

void publicarEtapaBiometriaAtual(const char* etapa, const char* mensagem) {
  int lockerLocalId = 0;
  if (ComandosModule::haComandoEmAndamento()) {
    lockerLocalId = ComandosModule::obterComandoEmAndamento().lockerLocalId;
  }

  publicarEtapaBiometria(etapa, mensagem, lockerLocalId);
}

bool enviarHeartbeatAgora() {
  if (strlen(DISPOSITIVO_ID) == 0) {
    return false;
  }

  SupabaseService::RpcResponse resposta;
  bool ok = SupabaseService::enviarHeartbeat(
    DISPOSITIVO_ID,
    obterMacIdDispositivo().c_str(),
    RedeService::obterRssi(),
    obterVersaoFirmware(),
    montarDiagnosticoMinimoHeartbeat(),
    &resposta
  );

  if (!ok) {
    registrarUltimoErro("falha_heartbeat");
  }

  return ok;
}

bool sincronizarFinalizacaoRetiradaLocal(
  int lockerLocalId,
  const String& sessaoId,
  const String& armarioId,
  const String& criadoLocalEm,
  const String& diagnosticoJson
) {
  if (sessaoId.length() == 0 || armarioId.length() == 0) {
    return false;
  }

  if (RedeService::estaConectado()) {
    SupabaseService::RpcResponse resposta;
    bool ok = SupabaseService::finalizarRetiradaLocal(
      DISPOSITIVO_ID,
      sessaoId,
      armarioId,
      criadoLocalEm,
      diagnosticoJson,
      &resposta
    );

    if (ok) {
      Serial.print("Retirada local finalizada via RPC | locker_local_id=");
      Serial.println(lockerLocalId);
      return true;
    }

    Serial.print("Falha ao finalizar retirada local via RPC | http=");
    Serial.println(resposta.httpCode);
  }

  return false;
}

void limparFinalizacaoRetiradaLocalPendente() {
  finalizacaoRetiradaLocalPendente.ativa = false;
  finalizacaoRetiradaLocalPendente.enfileiradaOffline = false;
  finalizacaoRetiradaLocalPendente.lockerLocalId = 0;
  finalizacaoRetiradaLocalPendente.sessaoId = "";
  finalizacaoRetiradaLocalPendente.armarioId = "";
  finalizacaoRetiradaLocalPendente.criadoLocalEm = "";
  finalizacaoRetiradaLocalPendente.diagnosticoJson = "{}";
  finalizacaoRetiradaLocalPendente.tentativas = 0;
  finalizacaoRetiradaLocalPendente.proximaTentativaEmMs = 0;
}

void agendarFinalizacaoRetiradaLocalPendente(
  int lockerLocalId,
  const String& sessaoId,
  const String& armarioId,
  const String& criadoLocalEm,
  const String& diagnosticoJson
) {
  finalizacaoRetiradaLocalPendente.ativa = true;
  finalizacaoRetiradaLocalPendente.enfileiradaOffline = false;
  finalizacaoRetiradaLocalPendente.lockerLocalId = lockerLocalId;
  finalizacaoRetiradaLocalPendente.sessaoId = sessaoId;
  finalizacaoRetiradaLocalPendente.armarioId = armarioId;
  finalizacaoRetiradaLocalPendente.criadoLocalEm = criadoLocalEm;
  finalizacaoRetiradaLocalPendente.diagnosticoJson = diagnosticoJson;
  finalizacaoRetiradaLocalPendente.tentativas = 0;
  finalizacaoRetiradaLocalPendente.proximaTentativaEmMs = millis();

  Serial.print("Finalizacao retirada local pendente agendada | locker_local_id=");
  Serial.println(lockerLocalId);
}

void processarFinalizacaoRetiradaLocalPendente() {
  if (!finalizacaoRetiradaLocalPendente.ativa) {
    return;
  }

  if (finalizacaoRetiradaLocalPendente.enfileiradaOffline) {
    return;
  }

  if (!RedeService::estaConectado()) {
    return;
  }

  if (algumaSolenoideAtiva() || ComandosModule::haComandoEmAndamento()) {
    return;
  }

  if (estadoBotaoLocal != EstadoBotaoLocal::Ocioso) {
    return;
  }

  if (BotaoDriver::estaPressionado(PIN_BOTAO)) {
    Serial.println("Adiando finalizacao pendente: botao local em uso.");
    finalizacaoRetiradaLocalPendente.proximaTentativaEmMs =
      millis() + INTERVALO_REENVIO_FINALIZACAO_RETIRADA_LOCAL_MS;
    return;
  }

  if (millis() < finalizacaoRetiradaLocalPendente.proximaTentativaEmMs) {
    return;
  }

  finalizacaoRetiradaLocalPendente.tentativas++;
  Serial.print("Tentando finalizar retirada local no Supabase | tentativa=");
  Serial.print(finalizacaoRetiradaLocalPendente.tentativas);
  Serial.print("/");
  Serial.println(MAX_TENTATIVAS_FINALIZACAO_RETIRADA_LOCAL);

  bool ok = sincronizarFinalizacaoRetiradaLocal(
    finalizacaoRetiradaLocalPendente.lockerLocalId,
    finalizacaoRetiradaLocalPendente.sessaoId,
    finalizacaoRetiradaLocalPendente.armarioId,
    finalizacaoRetiradaLocalPendente.criadoLocalEm,
    finalizacaoRetiradaLocalPendente.diagnosticoJson
  );

  if (ok) {
    Serial.println("Confirmacao de finalizacao de retirada reenviada com sucesso.");
    limparFinalizacaoRetiradaLocalPendente();
    return;
  }

  Serial.println("Falha ao finalizar retirada no Supabase. Mantendo pendencia local.");

  if (finalizacaoRetiradaLocalPendente.tentativas >= MAX_TENTATIVAS_FINALIZACAO_RETIRADA_LOCAL) {
    EventosModule::registrarFinalizacaoRetiradaLocal(
      eventosContexto,
      finalizacaoRetiradaLocalPendente.sessaoId,
      finalizacaoRetiradaLocalPendente.armarioId,
      obterEpochAtual(),
      finalizacaoRetiradaLocalPendente.criadoLocalEm,
      finalizacaoRetiradaLocalPendente.diagnosticoJson
    );
    Serial.println("Finalizacao retirada local movida para fila offline apos exceder tentativas.");
    limparFinalizacaoRetiradaLocalPendente();
  } else {
    finalizacaoRetiradaLocalPendente.proximaTentativaEmMs =
      millis() + INTERVALO_REENVIO_FINALIZACAO_RETIRADA_LOCAL_MS;
  }
}

bool sincronizarSessoesAtivas() {
  if (!RedeService::estaConectado() || strlen(DISPOSITIVO_ID) == 0) {
    return false;
  }

  JsonDocument payload;
  payload["p_dispositivo_id"] = DISPOSITIVO_ID;

  String payloadJson;
  serializeJson(payload, payloadJson);

  SupabaseService::RpcResponse resposta = SupabaseService::chamarRpcRaw(
    RPC_SINCRONIZAR_SESSOES_ATIVAS,
    payloadJson
  );

  if (!resposta.ok) {
    Serial.print("Falha ao sincronizar sessoes ativas | http=");
    Serial.println(resposta.httpCode);
    return false;
  }

  JsonDocument doc;
  if (deserializeJson(doc, resposta.body) != DeserializationError::Ok) {
    Serial.println("Falha ao desserializar resposta de sessoes ativas.");
    return false;
  }

  JsonArrayConst sessoes;
  if (doc.is<JsonArray>()) {
    sessoes = doc.as<JsonArrayConst>();
  } else if (doc["sessoes_ativas"].is<JsonArray>()) {
    sessoes = doc["sessoes_ativas"].as<JsonArrayConst>();
  } else if (doc["sessoes"].is<JsonArray>()) {
    sessoes = doc["sessoes"].as<JsonArrayConst>();
  } else if (doc["data"].is<JsonArray>()) {
    sessoes = doc["data"].as<JsonArrayConst>();
  } else if (doc["data"]["sessoes_ativas"].is<JsonArray>()) {
    sessoes = doc["data"]["sessoes_ativas"].as<JsonArrayConst>();
  } else if (doc["data"]["sessoes"].is<JsonArray>()) {
    sessoes = doc["data"]["sessoes"].as<JsonArrayConst>();
  } else {
    Serial.print("Resposta de sessoes ativas sem array reconhecido. body=");
    Serial.println(resposta.body);
    return false;
  }

  SessaoAtivaLocalCache novoCache[TOTAL_LOCKERS];
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    novoCache[i] = {"", "", "", 0, 0, false};
  }
  size_t novaQuantidade = 0;

  for (JsonObjectConst sessao : sessoes) {
    if (novaQuantidade >= TOTAL_LOCKERS) {
      break;
    }

    String sessaoId = String(sessao["sessao_id"] | "");
    String armarioId = String(sessao["armario_id"] | "");
    String usuarioId = String(sessao["usuario_id"] | "");
    uint16_t sensorId = sessao["sensor_id"] | 0;
    int canalHardware = sessao["canal_hardware"] | 0;

    if (canalHardware <= 0) {
      canalHardware = obterArmarioLocalPorRemoto(armarioId);
    }

    if (sessaoId.length() == 0 || armarioId.length() == 0 || sensorId == 0 || canalHardware <= 0) {
      continue;
    }

    SessaoAtivaLocalCache& cache = novoCache[novaQuantidade++];
    cache.sessaoId = sessaoId;
    cache.armarioId = armarioId;
    cache.usuarioId = usuarioId;
    cache.sensorId = sensorId;
    cache.canalHardware = static_cast<uint8_t>(canalHardware);
    cache.ativa = true;
  }

  limparCacheSessoesAtivas();
  quantidadeSessoesAtivasLocais = novaQuantidade;
  for (size_t i = 0; i < novaQuantidade; ++i) {
    cacheSessoesAtivasLocais[i] = novoCache[i];
  }

  reidratarSessoesLocaisComCache();
  salvarSessoesAtivasNaNVS();
  ultimaSincronizacaoSessoesAtivasMs = millis();

  Serial.print("Sessoes ativas sincronizadas via RPC | quantidade=");
  Serial.println(quantidadeSessoesAtivasLocais);
  return true;
}

void testarHeartbeatRpc() {
  if (strlen(DISPOSITIVO_ID) == 0) {
    Serial.println("DISPOSITIVO_ID nao configurado em secrets.h.");
    return;
  }
  bool ok = enviarHeartbeatAgora();
  Serial.print("Heartbeat RPC ok: ");
  Serial.println(ok ? "SIM" : "NAO");
}


bool lerBotao() {
  return BotaoDriver::estaPressionado(PIN_BOTAO);
}

bool algumaSolenoideAtiva() {
  return ArmarioModule::algumaSolenoideAtiva(armario1, armario2);
}



void conectarWiFi() {
  RedeService::conectarWiFi();
}

void atualizarInfraestrutura() {
  bool estavaConectado = ultimoEstadoWiFiConectado;
  RedeService::atualizar();
  bool conectadoAgora = RedeService::estaConectado();
  TempoService::atualizarPeriodicamente(tempoContexto, conectadoAgora);
  EventosModule::sincronizarPendentes(eventosContexto, !algumaSolenoideAtiva());

  if (!estavaConectado && conectadoAgora &&
      !algumaSolenoideAtiva() &&
      !ComandosModule::haComandoEmAndamento()) {
    Serial.println("Wi-Fi reconectado. Sincronizando sessoes ativas.");
    sincronizarSessoesAtivas();
  } else if (conectadoAgora &&
             millis() - ultimaSincronizacaoSessoesAtivasMs >= INTERVALO_SINCRONIZAR_SESSOES_ATIVAS_MS &&
             !algumaSolenoideAtiva() &&
             !ComandosModule::haComandoEmAndamento()) {
    sincronizarSessoesAtivas();
  }

  if (conectadoAgora &&
      millis() - ultimoHeartbeatMs >= INTERVALO_HEARTBEAT_MS) {
    if (enviarHeartbeatAgora()) {
      ultimoHeartbeatMs = millis();
    }
  }

  ultimoEstadoWiFiConectado = conectadoAgora;
}

void atualizarPollingSupabase() {
  if (!RedeService::estaConectado()) {
    return;
  }

  if (algumaSolenoideAtiva() || ComandosModule::haComandoEmAndamento()) {
    return;
  }

  if (millis() - ultimoPollingSupabase < INTERVALO_POLLING_SUPABASE) {
    return;
  }

  ultimoPollingSupabase = millis();
  consultarComandosPendentesSupabase();
}


bool enviarEventoSupabase(
  int lockerId,
  int digitalId,
  const char* eventType,
  const char* origem,
  const char* detalhe
) {
  return EventosModule::registrarEvento(
    eventosContexto,
    lockerId,
    digitalId,
    eventType,
    origem,
    detalhe,
    obterEpochAtual(),
    TempoService::rtcDisponivel(tempoContexto),
    !algumaSolenoideAtiva()
  );
}


void imprimirStatusArmario(const Armario& armario) {
  Serial.print("Armario ");
  Serial.print(armario.id);

  Serial.print(" | Estado: ");
  Serial.print(ArmarioModule::nomeEstado(armario.estado));

  Serial.print(" | Retorno: ");
  Serial.print(ArmarioModule::lerRetorno(armario) ? "FECHADO/ATIVO" : "ABERTO");

  Serial.print(" | Solenoide: ");
  Serial.println(armario.solenoideAtiva ? "LIGADA" : "DESLIGADA");
}

void imprimirStatusGeral() {
  imprimirTimestamp();
  Serial.println("Status geral:");

  imprimirStatusArmario(armario1);
  imprimirStatusArmario(armario2);

  Serial.print("Botao: ");
  Serial.println(lerBotao() ? "PRESSIONADO" : "SOLTO");

  Serial.print("Wi-Fi: ");
  if (RedeService::estaConectado()) {
    Serial.print("CONECTADO | RSSI: ");
    Serial.println(RedeService::obterRssi());
  } else {
    Serial.println("DESCONECTADO");
  }

  Serial.print("Eventos offline pendentes: ");
  Serial.println(EventosModule::quantidadePendentes(eventosContexto));
}

void imprimirRTC() {
  TempoService::imprimirStatusRtc(tempoContexto);
}

void imprimirAS608() {
  BiometriasModule::imprimirStatus(biometriasContexto);
}

void imprimirSessao(const SessaoLocal& sessao) {
  Serial.print("Sessao armario ");
  Serial.print(sessao.armarioId);

  Serial.print(" | Ativa: ");
  Serial.print(sessao.ativa ? "SIM" : "NAO");

  Serial.print(" | Digital ID: ");
  Serial.print(sessao.digitalId);

  Serial.print(" | Sessao remota ID: ");
  Serial.print(sessao.sessaoRemotaId);

  Serial.print(" | Usuario remoto ID: ");
  Serial.print(sessao.usuarioRemotoId);

  Serial.print(" | Encerramento pendente: ");
  Serial.print(sessao.encerramentoPendente ? "SIM" : "NAO");

  Serial.print(" | Inicio epoch: ");
  Serial.print(sessao.inicioEpoch);

  Serial.print(" | Fim epoch: ");
  Serial.println(sessao.fimEpoch);
}

void imprimirSessoes() {
  imprimirTimestamp();
  Serial.println("Sessoes locais:");

  for (SessaoLocal* sessao : sessoesRuntime) {
    imprimirSessao(*sessao);
  }
}


bool solicitarAberturaArmario(Armario& armario, const char* origem) {
  imprimirTimestamp();
  Serial.print("Solicitacao de abertura | Armario ");
  Serial.print(armario.id);
  Serial.print(" | Origem: ");
  Serial.println(origem);

  if (armario.estado == ArmarioModule::EstadoArmario::Abrindo || armario.solenoideAtiva) {
    logEventoArmario(armario.id, "Abertura ignorada: ja esta abrindo.");
    return false;
  }

  if (!ArmarioModule::lerRetorno(armario)) {
    logEventoArmario(armario.id, "Abertura bloqueada: retorno indica aberto.");
    iniciarFeedbackErro(armario.id);
    piscarNegado();
    return false;
  }

  if (!ArmarioModule::solicitarAbertura(armario)) {
    logEventoArmario(armario.id, "Abertura ignorada pelo modulo de armario.");
    return false;
  }

  logEventoArmario(armario.id, "Solenoide acionada com tempo limite.");
  atualizarLeds();
  return true;
}

void atualizarArmario(Armario& armario) {
  ArmarioModule::ResultadoAtualizacao resultado = ArmarioModule::atualizar(armario);

  switch (resultado) {
    case ArmarioModule::ResultadoAtualizacao::NovaTentativaIniciada:
      logEventoArmario(armario.id, "Nova tentativa de abertura iniciada.");
      ComandosModule::atualizarTentativasComandoAtual(armario.tentativasAbertura);
      atualizarLeds();
      return;
    case ArmarioModule::ResultadoAtualizacao::AbertoComSucesso:
      logEventoArmario(armario.id, "Retorno indica aberto apos acionamento.");
      atualizarLeds();
      if (fluxoAberturaLocalPendente.ativo && fluxoAberturaLocalPendente.canalHardware == armario.id) {
        falhasBiometriaLocalConsecutivas = 0;
        iniciarFeedbackBiometriaSucesso(armario.id);
        logEventoArmario(armario.id, "Abertura local por botao confirmada com sucesso.");
        enviarEventoSupabase(
          armario.id,
          fluxoAberturaLocalPendente.sensorId,
          "LOCAL_BUTTON_OPEN_SUCCESS",
          "BOTAO_LOCAL",
          "Abertura local validada por biometria e retorno fisico"
        );
        limparFluxoAberturaLocalPendente();
        entrarCooldownBotaoLocal();
      }
      agendarConfirmacaoAberturaPendente(armario);
      return;
    case ArmarioModule::ResultadoAtualizacao::AindaFechadoTentaraNovamente:
      logEventoArmario(armario.id, "Retorno ainda fechado apos acionamento. Nova tentativa sera feita.");
      ComandosModule::atualizarTentativasComandoAtual(armario.tentativasAbertura);
      iniciarFeedbackErro(armario.id, INTERVALO_ENTRE_TENTATIVAS_ABERTURA_MS + 700);
      enviarEventoSupabase(
        armario.id,
        -1,
        "LOCKER_STILL_CLOSED_AFTER_OPEN",
        "RETORNO",
        "Retorno ainda fechado apos acionamento"
      );
      atualizarLeds();
      return;
    case ArmarioModule::ResultadoAtualizacao::FalhaAposMaxTentativas:
      logEventoArmario(armario.id, "Falha apos numero maximo de tentativas.");
      iniciarFeedbackErro(armario.id, 3000);
      atualizarLeds();
      registrarUltimoErro("falha_abertura");
      if (fluxoAberturaLocalPendente.ativo && fluxoAberturaLocalPendente.canalHardware == armario.id) {
        enviarEventoSupabase(
          armario.id,
          fluxoAberturaLocalPendente.sensorId,
          "LOCAL_BUTTON_OPEN_FAILED",
          "BOTAO_LOCAL",
          "Falha de abertura local apos maximo de tentativas"
        );
        limparFluxoAberturaLocalPendente();
        entrarCooldownBotaoLocal();
      }
      if (ComandosModule::haComandoEmAndamento()) {
        ComandosModule::falharComandoAtual(
          "Falha apos numero maximo de tentativas",
          armario.tentativasAbertura,
          montarDiagnosticoFalha(
            armario.id,
            armario.tentativasAbertura,
            "Falha apos numero maximo de tentativas",
            "fechado",
            "fechado"
          )
        );
      }
      return;
    case ArmarioModule::ResultadoAtualizacao::Nenhum:
    default:
      return;
  }
}

void desligarTudo() {
  ArmarioModule::desligarTudo(armario1, armario2);

  logEvento("Solenoides desligadas.");
  atualizarLeds();
}


Armario* obterArmarioPorId(int idArmario) {
  if (idArmario == 1) {
    return &armario1;
  }

  if (idArmario == 2) {
    return &armario2;
  }

  return nullptr;
}

SessaoLocal* obterSessaoPorArmario(int armarioId) {
  return SessoesModule::obterPorArmario(sessao1, sessao2, armarioId);
}

SessaoLocal* obterSessaoAtivaPorDigital(int digitalId) {
  return SessoesModule::obterAtivaPorDigital(sessao1, sessao2, digitalId);
}

bool atualizarEstadoFisicoRemoto(
  int lockerLocalId,
  const char* estadoFisico,
  const char* comandoTipo,
  SupabaseService::RpcResponse* resposta
) {
  if (strlen(DISPOSITIVO_ID) == 0) {
    return false;
  }

  String armarioRemotoId = obterArmarioRemotoPorLocal(lockerLocalId);
  if (armarioRemotoId.length() == 0) {
    return false;
  }

  return SupabaseService::atualizarEstadoFisico(
    DISPOSITIVO_ID,
    armarioRemotoId,
    estadoFisico,
    RedeService::obterRssi(),
    montarDiagnosticoEstadoFisico(lockerLocalId, estadoFisico, comandoTipo),
    resposta
  );
}

void processarConfirmacaoAberturaPendente() {
  if (!confirmacaoAberturaPendente.ativa) {
    return;
  }

  if (millis() < confirmacaoAberturaPendente.liberarRpcEmMs) {
    return;
  }

  if (!RedeService::estaConectado()) {
    return;
  }

  if (millis() < confirmacaoAberturaPendente.proximaTentativaEmMs) {
    return;
  }

  Serial.print("Tentando concluir abertura no Supabase | locker_local_id=");
  Serial.println(confirmacaoAberturaPendente.lockerLocalId);

  if (!confirmacaoAberturaPendente.estadoFisicoSincronizado) {
    String armarioIdParaAtualizar = confirmacaoAberturaPendente.armarioId;
    if (armarioIdParaAtualizar.length() == 0) {
      armarioIdParaAtualizar = obterArmarioRemotoPorLocal(confirmacaoAberturaPendente.lockerLocalId);
    }

    SupabaseService::RpcResponse respostaEstado;
    bool estadoOk = false;
    if (confirmacaoAberturaPendente.dispositivoId.length() > 0 &&
        armarioIdParaAtualizar.length() > 0) {
      estadoOk = SupabaseService::atualizarEstadoFisico(
        confirmacaoAberturaPendente.dispositivoId.c_str(),
        armarioIdParaAtualizar,
        confirmacaoAberturaPendente.estadoFisico.c_str(),
        RedeService::obterRssi(),
        montarDiagnosticoEstadoFisico(
          confirmacaoAberturaPendente.lockerLocalId,
          confirmacaoAberturaPendente.estadoFisico.c_str(),
          "abertura_concluida"
        ),
        &respostaEstado
      );
    }

    if (estadoOk) {
      confirmacaoAberturaPendente.estadoFisicoSincronizado = true;
    } else {
      Serial.print("Falha ao atualizar estado fisico apos abertura | http=");
      Serial.println(respostaEstado.httpCode);
    }
  }

  if (!confirmacaoAberturaPendente.conclusaoSincronizada &&
      confirmacaoAberturaPendente.comandoId.length() > 0 &&
      confirmacaoAberturaPendente.dispositivoId.length() > 0) {
    SupabaseService::RpcResponse respostaConclusao;
    bool conclusaoOk = SupabaseService::concluirAbertura(
      confirmacaoAberturaPendente.comandoId,
      confirmacaoAberturaPendente.dispositivoId.c_str(),
      confirmacaoAberturaPendente.tentativas,
      confirmacaoAberturaPendente.estadoFisico.c_str(),
      confirmacaoAberturaPendente.diagnosticoJson,
      &respostaConclusao
    );

    if (conclusaoOk) {
      confirmacaoAberturaPendente.conclusaoSincronizada = true;

      if (ComandosModule::haComandoEmAndamento() &&
          ComandosModule::obterComandoEmAndamento().id == confirmacaoAberturaPendente.comandoId) {
        ComandosModule::limparComandoAtual();
      }
    } else {
      Serial.print("Falha HTTP, mantendo confirmacao pendente | http=");
      Serial.println(respostaConclusao.httpCode);
    }
  }

  if (confirmacaoAberturaPendente.estadoFisicoSincronizado &&
      confirmacaoAberturaPendente.conclusaoSincronizada) {
    Serial.println("Confirmacao reenviada com sucesso.");
    limparConfirmacaoAberturaPendente();
    return;
  }

  confirmacaoAberturaPendente.proximaTentativaEmMs = millis() + INTERVALO_REENVIO_CONFIRMACAO_ABERTURA_MS;
}

void monitorarEstadoFisicoArmario(Armario& armario, bool& ultimoRetornoFechado) {
  bool retornoAtualFechado = ArmarioModule::lerRetorno(armario);
  if (retornoAtualFechado == ultimoRetornoFechado) {
    return;
  }

  ultimoRetornoFechado = retornoAtualFechado;

  if (!retornoAtualFechado &&
      confirmacaoAberturaPendente.ativa &&
      confirmacaoAberturaPendente.lockerLocalId == armario.id &&
      confirmacaoAberturaPendente.estadoFisico == "aberto") {
    Serial.print("Mudanca de retorno registrada localmente; sincronizacao adiada pela estabilizacao | locker_local_id=");
    Serial.println(armario.id);
    return;
  }

  atualizarEstadoFisicoRemoto(armario.id, obterEstadoFisicoPorRetorno(retornoAtualFechado), "mudanca_retorno");
}


void executarComandoSupabase(const SupabaseService::PendingCommand& comando) {
  Serial.println();
  Serial.println("Executando comando recebido do Supabase");
  SupabaseService::logResumoComando(comando);
  Serial.print("Locker local ID: ");
  Serial.println(comando.lockerLocalId);
  Serial.print("Sensor ID esperado: ");
  Serial.println(comando.sensorIdEsperado);

  int lockerLocalId = comando.lockerLocalId > 0 ? comando.lockerLocalId : 0;
  Armario* armario = obterArmarioPorId(lockerLocalId);

  switch (comando.tipoNormalizado) {
    case SupabaseService::CommandType::Diagnostico:
      Serial.println("Status execucao: concluindo comando diagnostico.");
      ComandosModule::iniciarExecucao(comando, millis());
      ComandosModule::concluirComandoGenericoAtual(
        DEBUG_DIAGNOSTICO_COMPLETO ? montarDiagnosticoBiometria(lockerLocalId, "diagnostico") : "{}"
      );
      return;

    case SupabaseService::CommandType::SincronizarEstado:
      Serial.println("Status execucao: sincronizando estado.");
      ComandosModule::iniciarExecucao(comando, millis());
      if (armario != nullptr) {
        atualizarEstadoFisicoRemoto(
          lockerLocalId,
          obterEstadoFisicoPorRetorno(ArmarioModule::lerRetorno(*armario)),
          "sincronizar_estado"
        );
      }
      ComandosModule::concluirComandoGenericoAtual(
        DEBUG_DIAGNOSTICO_COMPLETO ? montarDiagnosticoEstadoFisico(lockerLocalId, armario != nullptr && ArmarioModule::lerRetorno(*armario) ? "fechado" : "aberto", "sincronizar_estado") : "{}"
      );
      return;

    case SupabaseService::CommandType::ReiniciarDispositivo:
      Serial.println("Status execucao: reinicio solicitado.");
      ComandosModule::iniciarExecucao(comando, millis());
      ComandosModule::concluirComandoGenericoAtual(
        DEBUG_DIAGNOSTICO_COMPLETO ? montarDiagnosticoBiometria(0, "reiniciar_dispositivo") : "{}"
      );
      ESP.restart();
      return;

    case SupabaseService::CommandType::CadastrarBiometria: {
      Serial.println("Status execucao: cadastrando biometria.");
      definirBiometriaEmAndamento(lockerLocalId, true);
      int sensorId = comando.sensorId > 0 ? comando.sensorId : BiometriasModule::encontrarSensorIdLivre(biometriasContexto);
      if (sensorId <= 0) {
        registrarUltimoErro("sensor_sem_slot");
        ComandosModule::iniciarExecucao(comando, millis());
        ComandosModule::falharComandoAtual(
          "Nenhum sensor_id livre encontrado no AS608",
          0,
          montarDiagnosticoFalha(lockerLocalId, 0, "Nenhum sensor_id livre encontrado no AS608", "", "")
        );
        definirBiometriaEmAndamento(lockerLocalId, false);
        return;
      }

      ComandosModule::iniciarExecucao(comando, millis());
      int resultadoCadastro = cadastrarDigital(static_cast<uint16_t>(sensorId));
      if (resultadoCadastro > 0) {
        iniciarFeedbackBiometriaSucesso(lockerLocalId);
        ComandosModule::concluirCadastroBiometriaAtual(
          resultadoCadastro,
          montarDiagnosticoBiometria(lockerLocalId, "cadastro_concluido")
        );
      } else if (BiometriasModule::obterUltimoResultadoBusca(biometriasContexto) ==
                 BiometriasModule::ResultadoBuscaDigital::Timeout) {
        cancelarComandoBiometriaPorTimeout(comando, lockerLocalId, "timeout_biometria");
        return;
      } else {
        registrarUltimoErro("falha_cadastro_biometria");
        ComandosModule::falharComandoAtual(
          "Falha ao cadastrar biometria no AS608",
          0,
          montarDiagnosticoFalha(lockerLocalId, 0, "Falha ao cadastrar biometria no AS608", "", "")
        );
      }
      definirBiometriaEmAndamento(lockerLocalId, false);
      return;
    }

    case SupabaseService::CommandType::VerificarBiometriaInicio:
    case SupabaseService::CommandType::VerificarBiometriaRetirada: {
      Serial.println("Status execucao: verificando biometria.");
      definirBiometriaEmAndamento(lockerLocalId, true);
      ComandosModule::iniciarExecucao(comando, millis());
      int sensorLido = procurarDigital(TIMEOUT_BIOMETRIA_COMANDO_MS);
      bool valida = sensorLido > 0;

      if (!valida &&
          BiometriasModule::obterUltimoResultadoBusca(biometriasContexto) ==
            BiometriasModule::ResultadoBuscaDigital::Timeout) {
        cancelarComandoBiometriaPorTimeout(comando, lockerLocalId, "timeout_biometria");
        return;
      }

      if (valida && comando.sensorIdEsperado > 0) {
        valida = sensorLido == comando.sensorIdEsperado;
      }

      if (!ComandosModule::concluirVerificacaoBiometriaAtual(
            valida,
            sensorLido > 0 ? sensorLido : 0,
            montarDiagnosticoBiometria(lockerLocalId, comando.tipo.c_str())
          )) {
        registrarUltimoErro("falha_verificacao_biometria");
      } else if (valida) {
        registrarBiometriaValidadaRemotamente(
          lockerLocalId,
          comando.sessaoId,
          comando.usuarioId,
          static_cast<uint16_t>(sensorLido)
        );
        iniciarFeedbackBiometriaSucesso(lockerLocalId);
      }
      definirBiometriaEmAndamento(lockerLocalId, false);
      return;
    }

    case SupabaseService::CommandType::ValidarFechamento:
      Serial.println("Status execucao: validando fechamento.");
      ComandosModule::iniciarExecucao(comando, millis());
      if (armario == nullptr) {
        registrarUltimoErro("armario_invalido");
        ComandosModule::falharComandoAtual(
          "Armario local nao identificado para validar fechamento",
          0,
          montarDiagnosticoFalha(lockerLocalId, 0, "Armario local nao identificado para validar fechamento", "", "")
        );
        return;
      }

      if (ArmarioModule::lerRetorno(*armario)) {
        atualizarEstadoFisicoRemoto(lockerLocalId, "fechado", "validar_fechamento");
        ComandosModule::concluirComandoGenericoAtual(
          montarDiagnosticoAbertura(lockerLocalId, 0, "aberto", "fechado", "fechado")
        );
      } else {
        registrarUltimoErro("falha_fechamento");
        ComandosModule::falharComandoAtual(
          "Armario ainda esta aberto",
          armario->tentativasAbertura,
          montarDiagnosticoFalha(lockerLocalId, armario->tentativasAbertura, "Armario ainda esta aberto", "aberto", "aberto")
        );
      }
      return;

    case SupabaseService::CommandType::AbrirParaDeposito:
    case SupabaseService::CommandType::AbrirParaRetirada:
      Serial.println("Status execucao: abrindo armario.");
      if (armario == nullptr) {
        registrarUltimoErro("armario_invalido");
        iniciarFeedbackErro(lockerLocalId);
        ComandosModule::iniciarExecucao(comando, millis());
        ComandosModule::falharComandoAtual(
          "Armario local nao identificado para comando de abertura",
          0,
          montarDiagnosticoFalha(lockerLocalId, 0, "Armario local nao identificado para comando de abertura", "", "")
        );
        return;
      }

      if (!ArmarioModule::lerRetorno(*armario)) {
        registrarUltimoErro("armario_ja_aberto");
        iniciarFeedbackErro(lockerLocalId);
        ComandosModule::iniciarExecucao(comando, millis());
        ComandosModule::falharComandoAtual(
          "Armario ja esta aberto",
          0,
          montarDiagnosticoFalha(lockerLocalId, 0, "Armario ja esta aberto", "aberto", "aberto")
        );
        return;
      }

      atualizarLeds();
      solicitarAberturaArmario(
        *armario,
        comando.tipoNormalizado == SupabaseService::CommandType::AbrirParaDeposito
          ? "RPC_ABRIR_DEPOSITO"
          : "RPC_ABRIR_RETIRADA"
      );
      ComandosModule::iniciarExecucao(comando, millis() + TEMPO_ACIONAMENTO + 300);
      ComandosModule::atualizarTentativasComandoAtual(armario->tentativasAbertura);
      return;

    case SupabaseService::CommandType::Desconhecido:
    default:
      registrarUltimoErro("tipo_comando_desconhecido");
      ComandosModule::marcarComandoInvalido(comando.id, "Tipo de comando desconhecido");
      return;
  }
}

void atualizarComandoRemotoAposAbertura() {
  if (!ComandosModule::prontoParaConcluir(millis(), algumaSolenoideAtiva())) {
    return;
  }

  if (!RedeService::estaConectado()) {
    return;
  }

  ComandosModule::ComandoEmAndamento comando = ComandosModule::obterComandoEmAndamento();

  if (comando.tipoNormalizado == SupabaseService::CommandType::Diagnostico ||
      comando.tipoNormalizado == SupabaseService::CommandType::SincronizarEstado ||
      comando.tipoNormalizado == SupabaseService::CommandType::ReiniciarDispositivo) {
    ComandosModule::concluirComandoGenericoAtual(
      DEBUG_DIAGNOSTICO_COMPLETO ? montarDiagnosticoBiometria(comando.lockerLocalId, comando.tipo.c_str()) : "{}"
    );
  }
}

void consultarComandosPendentesSupabase() {
  if (!RedeService::estaConectado()) {
    return;
  }

  SupabaseService::PendingCommand comando = ComandosModule::buscarComandoPendente();

  if (!comando.encontrado) {
    return;
  }

  if (comando.id.length() == 0 || comando.tipo.length() == 0) {
    Serial.println("Comando invalido recebido.");

    if (comando.id.length() > 0) {
      ComandosModule::marcarComandoInvalido(comando.id, "Comando incompleto");
    }

    return;
  }

  executarComandoSupabase(comando);
}


void manterSistemaResponsivo() {
  atualizarInfraestrutura();
  atualizarArmario(armario1);
  atualizarArmario(armario2);
  monitorarEstadoFisicoArmario(armario1, ultimoRetornoArmario1Fechado);
  monitorarEstadoFisicoArmario(armario2, ultimoRetornoArmario2Fechado);
  processarConfirmacaoAberturaPendente();
  atualizarSessoes();
  atualizarComandoRemotoAposAbertura();
  atualizarPollingSupabase();
  atualizarLeds();
}

int procurarDigital(unsigned long tempoLimiteMs) {
  return BiometriasModule::procurarDigital(
    biometriasContexto,
    tempoLimiteMs,
    manterSistemaResponsivo
  );
}

void atualizarEstadoBotaoLocal() {
  if (estadoBotaoLocal == EstadoBotaoLocal::Cooldown && millis() >= cooldownBotaoLocalAteMs) {
    estadoBotaoLocal = EstadoBotaoLocal::Ocioso;
    cooldownBotaoLocalAteMs = 0;
    Serial.println("Botao local voltou para ocioso.");
  }

  if (estadoBotaoLocal == EstadoBotaoLocal::BloqueadoTemporariamente && millis() >= bloqueioBotaoLocalAteMs) {
    estadoBotaoLocal = EstadoBotaoLocal::Ocioso;
    bloqueioBotaoLocalAteMs = 0;
    falhasBiometriaLocalConsecutivas = 0;
    Serial.println("Botao local saiu do bloqueio temporario.");
  }
}

void executarFluxoLocalPorBotao() {
  atualizarEstadoBotaoLocal();

  Serial.print("Botao local acionado | estado=");
  Serial.println(nomeEstadoBotaoLocal(estadoBotaoLocal));

  if (!biometriasContexto.disponivel) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: AS608 nao inicializado.");
    return;
  }

  if (estadoBotaoLocal == EstadoBotaoLocal::Cooldown) {
    Serial.println("Botao local ignorado: cooldown em andamento.");
    return;
  }

  if (estadoBotaoLocal == EstadoBotaoLocal::BloqueadoTemporariamente) {
    Serial.println("Botao local ignorado: bloqueio temporario por falhas biometricas.");
    return;
  }

  if (operacaoCriticaEmAndamento()) {
    logEvento("Botao local ignorado: operacao critica em andamento.");
    return;
  }

  estadoBotaoLocal = EstadoBotaoLocal::AguardandoDigital;
  lockerBiometriaEmAndamento = 0;
  atualizarLeds();
  Serial.println("Botao local: aguardando digital para validar sessao ativa local.");

  int sensorIdLido = procurarDigital(TIMEOUT_BOTAO_BIOMETRIA_MS);

  if (sensorIdLido <= 0) {
    logEvento("Botao local cancelado: nenhuma digital valida reconhecida no timeout.");
    entrarCooldownBotaoLocal();
    return;
  }

  if (quantidadeSessoesAtivasLocais == 0) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: cache local de sessoes ativas esta vazio.", sensorIdLido);
    return;
  }

  bool sessaoAmbigua = false;
  const SessaoAtivaLocalCache* sessaoOffline = buscarSessaoAtivaEmCachePorSensorId(
    static_cast<uint16_t>(sensorIdLido),
    sessaoAmbigua
  );

  if (sessaoAmbigua) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: ambiguidade de sessao ativa para a digital.", sensorIdLido);
    return;
  }

  if (sessaoOffline == nullptr || !sessaoOffline->ativa) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: nenhuma sessao ativa local encontrada para a digital.", sensorIdLido);
    return;
  }

  Armario* armarioDestino = obterArmarioPorId(sessaoOffline->canalHardware);
  SessaoLocal* sessaoDestino = obterSessaoPorArmario(sessaoOffline->canalHardware);

  if (armarioDestino == nullptr || sessaoDestino == nullptr) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: sessao ativa aponta para armario invalido.", sensorIdLido);
    return;
  }

  if (!sessaoDestino->ativa) {
    registrarFalhaBiometriaLocal("Botao local bloqueado: sessao local nao esta mais ativa.", sensorIdLido);
    return;
  }

  lockerBiometriaEmAndamento = sessaoOffline->canalHardware;
  estadoBotaoLocal = EstadoBotaoLocal::AbrindoArmario;
  atualizarLeds();

  if (sessaoDestino->sessaoRemotaId.length() > 0) {
    SessoesModule::solicitarEncerramentoRemoto(
      *sessaoDestino,
      sessaoDestino->sessaoRemotaId,
      sensorIdLido,
      sessaoDestino->usuarioRemotoId
    );
  } else {
    SessoesModule::solicitarEncerramento(*sessaoDestino);
  }

  logEventoArmario(
    sessaoOffline->canalHardware,
    "Botao local: encerramento da sessao solicitado antes da abertura."
  );

  enviarEventoSupabase(
    sessaoOffline->canalHardware,
    sensorIdLido,
    "SESSION_END_REQUESTED",
    "BOTAO_LOCAL",
    "Usuario validado por biometria local para retirada"
  );

  fluxoAberturaLocalPendente.ativo = true;
  fluxoAberturaLocalPendente.sensorId = static_cast<uint16_t>(sensorIdLido);
  fluxoAberturaLocalPendente.canalHardware = sessaoOffline->canalHardware;
  fluxoAberturaLocalPendente.sessaoId = sessaoOffline->sessaoId;
  fluxoAberturaLocalPendente.armarioId = sessaoOffline->armarioId;
  fluxoAberturaLocalPendente.usuarioId = sessaoOffline->usuarioId;

  Serial.print("Botao local: sessao ativa encontrada | sensor_id=");
  Serial.print(sensorIdLido);
  Serial.print(" | armario=");
  Serial.println(sessaoOffline->canalHardware);

  if (!solicitarAberturaArmario(*armarioDestino, "BOTAO_LOCAL_BIOMETRIA")) {
    enviarEventoSupabase(
      sessaoOffline->canalHardware,
      sensorIdLido,
      "LOCAL_BUTTON_OPEN_BLOCKED",
      "BOTAO_LOCAL",
      "Falha ao iniciar abertura local apos biometria valida"
    );
    limparFluxoAberturaLocalPendente();
    entrarCooldownBotaoLocal();
  }
}


void iniciarSessaoPorDigital() {
  logEvento("Comando: iniciar sessao por biometria.");

  int idDigital = procurarDigital(TEMPO_LEITURA_DIGITAL);

  if (idDigital < 0) {
    logEvento("Inicio de sessao falhou: digital nao reconhecida.");

    enviarEventoSupabase(
      0,
      -1,
      "AUTH_FAILED",
      "BIOMETRIA",
      "Falha ao iniciar sessao: digital nao reconhecida"
    );

    piscarNegado();
    return;
  }

  int idArmario = BiometriasModule::definirArmarioPorDigital(idDigital);
  Armario* armario = obterArmarioPorId(idArmario);
  SessaoLocal* sessao = obterSessaoPorArmario(idArmario);

  if (armario == nullptr || sessao == nullptr) {
    logEvento("Inicio bloqueado: digital sem armario associado.");

    enviarEventoSupabase(
      0,
      idDigital,
      "AUTH_WITHOUT_LOCKER",
      "BIOMETRIA",
      "Digital reconhecida sem armario associado"
    );

    piscarNegado();
    return;
  }

  if (sessao->ativa) {
    logEventoArmario(idArmario, "Inicio bloqueado: armario ja ocupado.");

    enviarEventoSupabase(
      idArmario,
      idDigital,
      "LOCKER_OCCUPIED",
      "BIOMETRIA",
      "Tentativa de iniciar sessao em armario ocupado"
    );

    piscarNegado();
    return;
  }

  if (!ArmarioModule::lerRetorno(*armario)) {
    logEventoArmario(idArmario, "Inicio bloqueado: armario esta aberto.");

    enviarEventoSupabase(
      idArmario,
      idDigital,
      "SESSION_START_BLOCKED_LOCKER_OPEN",
      "BIOMETRIA",
      "Tentativa de iniciar sessao com armario fisicamente aberto"
    );

    piscarNegado();
    return;
  }

  iniciarFeedbackBiometriaSucesso(idArmario);
  SessoesModule::iniciarSessao(*sessao, idDigital, obterEpochAtual());

  logEventoArmario(idArmario, "Sessao iniciada.");

  enviarEventoSupabase(
    idArmario,
    idDigital,
    "SESSION_STARTED",
    "BIOMETRIA",
    "Sessao iniciada localmente"
  );

  solicitarAberturaArmario(*armario, "INICIO_SESSAO");

  imprimirSessao(*sessao);
}


void solicitarEncerramentoPorDigital() {
  logEvento("Comando: encerrar sessao por biometria.");

  int idDigital = procurarDigital(TEMPO_LEITURA_DIGITAL);

  if (idDigital < 0) {
    logEvento("Encerramento falhou: digital nao reconhecida.");

    enviarEventoSupabase(
      0,
      -1,
      "AUTH_FAILED",
      "BIOMETRIA",
      "Falha ao encerrar sessao: digital nao reconhecida"
    );

    piscarNegado();
    return;
  }

  SessaoLocal* sessao = obterSessaoAtivaPorDigital(idDigital);

  if (sessao == nullptr) {
    logEvento("Encerramento bloqueado: nao existe sessao ativa para esta digital.");

    enviarEventoSupabase(
      0,
      idDigital,
      "SESSION_END_BLOCKED_NO_ACTIVE_SESSION",
      "BIOMETRIA",
      "Digital reconhecida, mas nao existe sessao ativa"
    );

    piscarNegado();
    return;
  }

  Armario* armario = obterArmarioPorId(sessao->armarioId);

  if (armario == nullptr) {
    logEvento("Encerramento bloqueado: armario invalido.");

    enviarEventoSupabase(
      0,
      idDigital,
      "SESSION_END_BLOCKED_INVALID_LOCKER",
      "BIOMETRIA",
      "Sessao ativa aponta para armario invalido"
    );

    piscarNegado();
    return;
  }

  iniciarFeedbackBiometriaSucesso(sessao->armarioId);
  SessoesModule::solicitarEncerramento(*sessao);

  logEventoArmario(sessao->armarioId, "Encerramento solicitado. Abrindo armario para retirada.");

  enviarEventoSupabase(
    sessao->armarioId,
    idDigital,
    "SESSION_END_REQUESTED",
    "BIOMETRIA",
    "Usuario solicitou encerramento da sessao"
  );

  solicitarAberturaArmario(*armario, "ENCERRAMENTO_SESSAO");

  imprimirSessao(*sessao);
}

void atualizarEncerramentoSessao(SessaoLocal& sessao) {
  Armario* armario = obterArmarioPorId(sessao.armarioId);

  if (armario == nullptr) {
    return;
  }

  String sessaoRemotaId = sessao.sessaoRemotaId;
  String armarioRemotoId = obterArmarioRemotoPorLocal(sessao.armarioId);
  String criadoLocalEm = obterTimestampISO();
  String diagnosticoJson = montarDiagnosticoFinalizacaoRetiradaLocal(sessao.armarioId);
  int digitalEncerrada = -1;
  int armarioEncerrado = 0;
  if (SessoesModule::finalizarSeFechouNovamente(
        sessao,
        ArmarioModule::lerRetorno(*armario),
        obterEpochAtual(),
        digitalEncerrada,
        armarioEncerrado)) {
    logEventoArmario(sessao.armarioId, "Sessao encerrada: armario fechado novamente.");
    atualizarLeds();
    enviarEventoSupabase(
      armarioEncerrado,
      digitalEncerrada,
      "SESSION_ENDED",
      "RETORNO",
      "Armario fechado novamente apos retirada"
    );

    if (sessaoRemotaId.length() > 0 && armarioRemotoId.length() > 0) {
      agendarFinalizacaoRetiradaLocalPendente(
        armarioEncerrado,
        sessaoRemotaId,
        armarioRemotoId,
        criadoLocalEm,
        diagnosticoJson
      );
    }

    atualizarCacheSessoesAtivasLocais();
    salvarSessoesAtivasNaNVS();

    imprimirSessao(sessao);
  }
}

void atualizarSessoes() {
  for (SessaoLocal* sessao : sessoesRuntime) {
    atualizarEncerramentoSessao(*sessao);
  }
}


void autenticarComDigital() {
  logEvento("Tentativa de autenticacao por digital.");

  int idDigital = procurarDigital(TEMPO_LEITURA_DIGITAL);

  if (idDigital < 0) {
    logEvento("Autenticacao falhou.");

    enviarEventoSupabase(
      0,
      -1,
      "AUTH_FAILED",
      "BIOMETRIA",
      "Falha na autenticacao direta"
    );

    piscarNegado();
    return;
  }

  Serial.print("ID digital reconhecido: ");
  Serial.println(idDigital);

  int idArmario = BiometriasModule::definirArmarioPorDigital(idDigital);
  Armario* armario = obterArmarioPorId(idArmario);

  if (armario == nullptr) {
    logEvento("Digital reconhecida, mas sem armario associado.");

    enviarEventoSupabase(
      0,
      idDigital,
      "AUTH_WITHOUT_LOCKER",
      "BIOMETRIA",
      "Digital reconhecida sem armario associado"
    );

    piscarNegado();
    return;
  }

  iniciarFeedbackBiometriaSucesso(idArmario);
  logEvento("Autenticacao biometrica aprovada.");
  solicitarAberturaArmario(*armario, "BIOMETRIA_TESTE");
}


uint16_t lerIdPeloSerial() {
  return BiometriasModule::lerIdPeloSerial(manterSistemaResponsivo);
}

int cadastrarDigital(uint16_t id) {
  return BiometriasModule::cadastrarDigital(
    biometriasContexto,
    id,
    TIMEOUT_BIOMETRIA_COMANDO_MS,
    manterSistemaResponsivo,
    publicarEtapaBiometriaAtual
  );
}


void tratarBotao() {
  atualizarEstadoBotaoLocal();

  bool leituraAtual = lerBotao() ? LOW : HIGH;

  if (leituraAtual != estadoBotaoAnterior) {
    ultimoTempoDebounce = millis();
  }

  if ((millis() - ultimoTempoDebounce) > TEMPO_DEBOUNCE) {
    if (leituraAtual != estadoBotaoEstavel) {
      estadoBotaoEstavel = leituraAtual;

      if (estadoBotaoEstavel == LOW) {
        executarFluxoLocalPorBotao();
      }
    }
  }

  estadoBotaoAnterior = leituraAtual;
}


void tratarSerial() {
  if (!Serial.available()) {
    return;
  }

  char comando = Serial.read();

  if (comando == '\n' || comando == '\r') {
    return;
  }

  if (comando == 'R') {
    aplicarCorTesteEmTodasAsFitas(CRGB::Red, "vermelho");
  }

  else if (comando == 'G') {
    aplicarCorTesteEmTodasAsFitas(CRGB::Green, "verde");
  }

  else if (comando == 'B') {
    aplicarCorTesteEmTodasAsFitas(CRGB::Blue, "azul");
  }

  else if (comando == 'W') {
    aplicarCorTesteEmTodasAsFitas(CRGB::White, "branco");
  }

  else if (comando == 'i') {
    iniciarSessaoPorDigital();
  }

  else if (comando == 'c') {
    solicitarEncerramentoPorDigital();
  }

  else if (comando == 'p') {
    imprimirSessoes();
  }

  else if (comando == 'w') {
    logEvento("Comando serial: testar envio Supabase");

    enviarEventoSupabase(
      0,
      -1,
      "TEST_EVENT",
      "SERIAL",
      "Teste manual de comunicacao com Supabase"
    );
  }

  else if (comando == 'g') {
    logEvento("Comando serial: consultar comandos Supabase agora");
    consultarComandosPendentesSupabase();
  }

  else if (comando == 'h') {
    logEvento("Comando serial: testar heartbeat RPC");
    testarHeartbeatRpc();
  }

  else if (comando == '1') {
    solicitarAberturaArmario(armario1, "SERIAL");
  }

  else if (comando == '2') {
    solicitarAberturaArmario(armario2, "SERIAL");
  }

  else if (comando == 'a') {
    solicitarAberturaArmario(armario1, "SERIAL");
    solicitarAberturaArmario(armario2, "SERIAL");
  }

  else if (comando == '0') {
    logEvento("Comando serial: desligar tudo");
    desligarTudo();
  }

  else if (comando == 'r') {
    logEvento("Comando serial: status geral");
    imprimirStatusGeral();
  }

  else if (comando == 'b') {
    Serial.print("Botao: ");
    Serial.println(lerBotao() ? "PRESSIONADO" : "SOLTO");
  }

  else if (comando == 'm') {
    logEvento("Comando serial: imprimir MAC do dispositivo");
    Serial.print("MAC ID: ");
    Serial.println(obterMacIdDispositivo());
  }

  else if (comando == 'l') {
    logEvento("Comando serial: atualizar LEDs");
    atualizarLeds();
  }

  else if (comando == 't') {
    logEvento("Comando serial: ler RTC");
    imprimirRTC();
  }

  else if (comando == 's') {
    logEvento("Comando serial: status AS608");
    imprimirAS608();
  }

  else if (comando == 'f') {
    logEvento("Comando serial: autenticar digital e abrir direto");
    autenticarComDigital();
  }

  else if (comando == 'e') {
    logEvento("Comando serial: cadastrar nova digital");

    uint16_t id = lerIdPeloSerial();

    if (id > 0) {
      int resultado = cadastrarDigital(id);

      if (resultado > 0) {
        logEvento("Cadastro biometrico concluido.");
        imprimirAS608();
      } else {
        logEvento("Falha no cadastro biometrico.");
      }
    }
  }

  else {
    Serial.print("Comando desconhecido: ");
    Serial.println(comando);
  }
}


void appSetup() {
  Serial.begin(115200);

  ComandosModule::init();
  limparConfirmacaoAberturaPendente();
  EventosModule::init(eventosContexto);
  TempoService::init(tempoContexto, rtc);
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    ArmarioModule::init(
      *armariosRuntime[i],
      lockersHardware[i].canalHardware,
      lockersHardware[i].pinoSolenoide,
      lockersHardware[i].pinoRetorno,
      MAX_TENTATIVAS_ABERTURA_LOCAL
    );
  }
  BiometriasModule::init(biometriasContexto, fingerSerial, finger);
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    SessoesModule::init(*sessoesRuntime[i], lockersHardware[i].canalHardware);
  }

  for (const LockerHardware& locker : lockersHardware) {
    SolenoideDriver::init(locker.pinoSolenoide, SOLENOIDE_DESLIGADA);
    RetornoFechaduraDriver::init(locker.pinoRetorno);
  }
  BotaoDriver::init(PIN_BOTAO);
  Logger::init(imprimirTimestamp);

  RedeService::conectarWiFi();

  LedsDriver::init(
    fita1, NUM_LEDS_FITA_1, PIN_LED_FITA_1,
    fita2, NUM_LEDS_FITA_2, PIN_LED_FITA_2,
    50
  );

  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);

  if (!TempoService::iniciarRtc(tempoContexto)) {
    Serial.println("RTC nao encontrado. Sistema continua sem horario.");
  } else {
    Serial.println("RTC iniciado com sucesso.");

    if (TempoService::sincronizarRtcComNtp(tempoContexto, RedeService::estaConectado())) {
      Serial.println("RTC sincronizado com NTP.");
    }
  }

  if (BiometriasModule::iniciar(biometriasContexto, 57600, PIN_AS608_RX, PIN_AS608_TX)) {
    Serial.println("AS608 encontrado com sucesso.");
    imprimirAS608();
  } else {
    Serial.println("AS608 nao encontrado. Sistema continua sem biometria.");
  }

  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    bool retornoFechado = ArmarioModule::lerRetorno(*armariosRuntime[i]);
    armariosRuntime[i]->estado = retornoFechado
      ? ArmarioModule::EstadoArmario::Fechado
      : ArmarioModule::EstadoArmario::Aberto;
    *retornosFechadosRuntime[i] = retornoFechado;
  }

  if (RedeService::estaConectado()) {
    if (!sincronizarSessoesAtivas()) {
      carregarSessoesAtivasDaNVS();
    }
  } else {
    carregarSessoesAtivasDaNVS();
  }

  ultimoEstadoWiFiConectado = RedeService::estaConectado();

  Serial.println();
  Serial.println("LOCKER LOCAL + SUPABASE COMMANDS - ESP32");
  Serial.println("Digital ID 1 -> Armario 1");
  Serial.println("Digital ID 2 -> Armario 2");
  Serial.println();
  Serial.println("Comandos:");
  Serial.println("i = iniciar sessao por digital");
  Serial.println("c = encerrar sessao por digital");
  Serial.println("p = imprimir sessoes locais");
  Serial.println("w = testar envio de evento ao Supabase");
  Serial.println("g = assumir proximo comando via RPC");
  Serial.println("h = testar RPC esp32_heartbeat");
  Serial.println("R = teste LED vermelho");
  Serial.println("G = teste LED verde");
  Serial.println("B = teste LED azul");
  Serial.println("W = teste LED branco");
  Serial.println("1 = solicitar abertura armario 1");
  Serial.println("2 = solicitar abertura armario 2");
  Serial.println("a = solicitar abertura dos dois armarios");
  Serial.println("0 = desligar tudo");
  Serial.println("r = status geral");
  Serial.println("b = ler botao");
  Serial.println("m = imprimir MAC ID do dispositivo");
  Serial.println("l = atualizar LEDs");
  Serial.println("t = ler RTC");
  Serial.println("s = status AS608");
  Serial.println("f = autenticar digital e abrir direto");
  Serial.println("e = cadastrar nova digital");
  Serial.println(WiFi.macAddress());
  Serial.println(WiFi.localIP());
  Serial.println();

  imprimirStatusGeral();
  imprimirRTC();
  imprimirAS608();
  imprimirSessoes();
  atualizarLeds();
  atualizarInfraestrutura();
  enviarHeartbeatAgora();
}

void appLoop() {
  tratarSerial();
  tratarBotao();

  atualizarInfraestrutura();
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    atualizarArmario(*armariosRuntime[i]);
    monitorarEstadoFisicoArmario(*armariosRuntime[i], *retornosFechadosRuntime[i]);
  }
  processarConfirmacaoAberturaPendente();
  processarFinalizacaoRetiradaLocalPendente();
  atualizarSessoes();
  atualizarComandoRemotoAposAbertura();
  atualizarPollingSupabase();
  atualizarLeds();
}
