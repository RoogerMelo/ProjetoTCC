#include "modules/offline/offline_storage.h"

#include <ArduinoJson.h>
#include <Preferences.h>

#include "config/constants.h"

using namespace Constants;

namespace {

constexpr char NAMESPACE_OFFLINE[] = "offline_evt";
constexpr char KEY_FILA[] = "fila_json";

Preferences g_preferences;
bool g_inicializado = false;

void adicionarEvento(JsonArray& filaJson, const EventosModule::EventoPendente& evento) {
  JsonObject obj = filaJson.add<JsonObject>();
  obj["locker_id"] = evento.lockerId;
  obj["digital_id"] = evento.digitalId;
  obj["tipo_pendencia"] = evento.tipoPendencia;
  obj["event_type"] = evento.eventType;
  obj["origem"] = evento.origem;
  obj["detalhe"] = evento.detalhe;
  obj["local_epoch"] = evento.localEpoch;
  obj["rtc_ok"] = evento.rtcOk;
  obj["comando_id"] = evento.comandoId;
  obj["sessao_id"] = evento.sessaoId;
  obj["armario_id"] = evento.armarioId;
}

}

namespace OfflineStorageModule {

void init() {
  if (g_inicializado) {
    return;
  }

  g_inicializado = g_preferences.begin(NAMESPACE_OFFLINE, false);
  if (!g_inicializado) {
    Serial.println("OfflineStorage: falha ao iniciar NVS.");
  }
}

bool salvarFila(const EventosModule::Contexto& contexto) {
  init();
  if (!g_inicializado) {
    return false;
  }

  JsonDocument doc;
  JsonArray filaJson = doc["fila"].to<JsonArray>();

  for (size_t i = 0; i < contexto.quantidade; ++i) {
    adicionarEvento(filaJson, contexto.fila[i]);
  }

  String json;
  serializeJson(doc, json);
  bool ok = g_preferences.putString(KEY_FILA, json) > 0 || contexto.quantidade == 0;

  Serial.print("OfflineStorage: fila salva | pendentes=");
  Serial.print(contexto.quantidade);
  Serial.print(" | bytes=");
  Serial.println(json.length());

  return ok;
}

bool carregarFila(EventosModule::Contexto& contexto) {
  init();
  contexto.quantidade = 0;

  if (!g_inicializado) {
    return false;
  }

  String json = g_preferences.getString(KEY_FILA, "");
  if (json.length() == 0) {
    return true;
  }

  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) {
    Serial.println("OfflineStorage: falha ao ler fila persistida.");
    return false;
  }

  JsonArray filaJson = doc["fila"].as<JsonArray>();
  for (JsonObject obj : filaJson) {
    if (contexto.quantidade >= MAX_EVENTOS_OFFLINE) {
      break;
    }

    EventosModule::EventoPendente& evento = contexto.fila[contexto.quantidade++];
    evento.lockerId = obj["locker_id"] | 0;
    evento.digitalId = obj["digital_id"] | 0;
    evento.tipoPendencia = String(obj["tipo_pendencia"] | "evento_offline");
    evento.eventType = String(obj["event_type"] | "");
    evento.origem = String(obj["origem"] | "");
    evento.detalhe = String(obj["detalhe"] | "");
    evento.localEpoch = obj["local_epoch"] | 0;
    evento.rtcOk = obj["rtc_ok"] | false;
    evento.comandoId = String(obj["comando_id"] | "");
    evento.sessaoId = String(obj["sessao_id"] | "");
    evento.armarioId = String(obj["armario_id"] | "");
  }

  Serial.print("OfflineStorage: fila carregada | pendentes=");
  Serial.println(contexto.quantidade);
  return true;
}

size_t quantidadePersistida() {
  init();
  if (!g_inicializado) {
    return 0;
  }

  String json = g_preferences.getString(KEY_FILA, "");
  if (json.length() == 0) {
    return 0;
  }

  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) {
    return 0;
  }

  return doc["fila"].is<JsonArray>() ? doc["fila"].as<JsonArray>().size() : 0;
}

}
