#include "modules/eventos/eventos.h"

#include <ArduinoJson.h>

#include "config/secrets.h"
#include "modules/offline/offline_storage.h"
#include "services/rede/rede.h"
#include "services/supabase/supabase.h"

using namespace Secrets;

namespace {

void deslocarFilaParaEsquerda(EventosModule::Contexto& contexto) {
  if (contexto.quantidade == 0) {
    return;
  }

  for (size_t i = 1; i < contexto.quantidade; ++i) {
    contexto.fila[i - 1] = contexto.fila[i];
  }

  contexto.quantidade--;
}

void enfileirar(EventosModule::Contexto& contexto, const EventosModule::EventoPendente& evento) {
  if (contexto.quantidade >= Constants::MAX_EVENTOS_OFFLINE) {
    deslocarFilaParaEsquerda(contexto);
  }

  contexto.fila[contexto.quantidade] = evento;
  contexto.quantidade++;
  OfflineStorageModule::salvarFila(contexto);
}

const char* mapearTipoEvento(const String& eventType) {
  if (eventType == "LOCKER_OPENED") return "abertura_concluida";
  if (eventType == "LOCKER_CLOSED") return "fechamento_detectado";
  if (eventType == "LOCKER_ERROR") return "retorno_fisico_incoerente";
  return eventType.c_str();
}

bool enviar(const EventosModule::EventoPendente& evento) {
  if (evento.tipoPendencia == "finalizar_retirada_local") {
    return SupabaseService::finalizarRetiradaLocal(
      DISPOSITIVO_ID,
      evento.sessaoId,
      evento.armarioId,
      evento.detalhe,
      evento.origem
    );
  }

  JsonDocument diagnostico;
  diagnostico["locker_local_id"] = evento.lockerId;
  diagnostico["digital_id"] = evento.digitalId;
  diagnostico["origem"] = evento.origem;
  diagnostico["rtc_ok"] = evento.rtcOk;

  String diagnosticoJson;
  serializeJson(diagnostico, diagnosticoJson);

  return SupabaseService::registrarEventoOffline(
    DISPOSITIVO_ID,
    mapearTipoEvento(evento.eventType),
    evento.detalhe.c_str(),
    evento.armarioId,
    evento.sessaoId,
    evento.comandoId,
    evento.rtcOk ? String("") : String(""),
    diagnosticoJson
  );
}

}

namespace EventosModule {

void init(Contexto& contexto) {
  contexto.quantidade = 0;
  OfflineStorageModule::init();
  OfflineStorageModule::carregarFila(contexto);
}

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
) {
  if (RedeService::estaConectado()) {
    Serial.print("Evento offline descartado: ESP online e acao ja tratada pelo fluxo principal | tipo=");
    Serial.println(eventType);
    return true;
  }

  EventoPendente evento = {
    lockerId,
    digitalId,
    "evento_offline",
    String(eventType),
    String(origem),
    String(detalhe),
    localEpoch,
    rtcOk,
    "",
    "",
    ""
  };

  enfileirar(contexto, evento);
  Serial.print("Evento offline enfileirado | tipo=");
  Serial.println(eventType);
  return true;
}

bool registrarFinalizacaoRetiradaLocal(
  Contexto& contexto,
  const String& sessaoId,
  const String& armarioId,
  uint32_t localEpoch,
  const String& criadoLocalEm,
  const String& diagnosticoJson
) {
  EventoPendente evento = {
    0,
    0,
    "finalizar_retirada_local",
    "FINALIZAR_RETIRADA_LOCAL",
    diagnosticoJson,
    criadoLocalEm,
    localEpoch,
    true,
    "",
    sessaoId,
    armarioId
  };

  enfileirar(contexto, evento);
  Serial.print("Fila offline: FINALIZAR_RETIRADA_LOCAL enfileirada | sessao_id=");
  Serial.println(sessaoId);
  return true;
}

void sincronizarPendentes(Contexto& contexto, bool permitirEnvioOnline) {
  if (!permitirEnvioOnline || !RedeService::estaConectado() || contexto.quantidade == 0) {
    return;
  }

  if (!enviar(contexto.fila[0])) {
    return;
  }

  if (contexto.fila[0].tipoPendencia == "finalizar_retirada_local") {
    Serial.println("Pendencia FINALIZAR_RETIRADA_LOCAL sincronizada via RPC.");
  } else {
    Serial.println("Evento offline sincronizado via RPC.");
  }
  deslocarFilaParaEsquerda(contexto);
  OfflineStorageModule::salvarFila(contexto);
}

size_t quantidadePendentes(const Contexto& contexto) {
  return contexto.quantidade;
}

}
