#include "modules/sessoes/cache_sessoes_ativas.h"

#include <ArduinoJson.h>

#include "modules/sessoes/sessoes.h"

String obterArmarioRemotoPorLocal(int lockerLocalId) {
  for (const LockerHardware& locker : lockersHardware) {
    if (locker.canalHardware == lockerLocalId) {
      return String(locker.armarioId != nullptr ? locker.armarioId : "");
    }
  }

  return "";
}

int obterArmarioLocalPorRemoto(const String& armarioRemotoId) {
  for (const LockerHardware& locker : lockersHardware) {
    if (armarioRemotoId == String(locker.armarioId != nullptr ? locker.armarioId : "")) {
      return locker.canalHardware;
    }
  }

  return 0;
}

bool iniciarStorageSessoesAtivas() {
  if (sessoesAtivasStorageInicializado) {
    return true;
  }

  sessoesAtivasStorageInicializado = sessoesAtivasPreferences.begin("sess_cache", false);
  if (!sessoesAtivasStorageInicializado) {
    Serial.println("SessoesAtivasStorage: falha ao iniciar NVS.");
  }

  return sessoesAtivasStorageInicializado;
}

void limparSessoesLocaisAtivas() {
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    SessoesModule::init(*sessoesRuntime[i], lockersHardware[i].canalHardware);
  }
}

void reidratarSessoesLocaisComCache() {
  limparSessoesLocaisAtivas();

  for (size_t i = 0; i < quantidadeSessoesAtivasLocais; ++i) {
    const SessaoAtivaLocalCache& cache = cacheSessoesAtivasLocais[i];
    if (!cache.ativa || cache.canalHardware == 0 || cache.sensorId == 0) {
      continue;
    }

    SessaoLocal* sessao = SessoesModule::obterPorArmario(sessao1, sessao2, cache.canalHardware);
    if (sessao == nullptr) {
      continue;
    }

    SessoesModule::iniciarSessaoRemota(
      *sessao,
      cache.sessaoId,
      0,
      static_cast<int>(cache.sensorId),
      cache.usuarioId
    );
  }
}

void atualizarCacheSessoesAtivasLocais() {
  quantidadeSessoesAtivasLocais = 0;

  SessaoLocal* sessoesLocais[TOTAL_LOCKERS] = {&sessao1, &sessao2};

  for (SessaoLocal* sessao : sessoesLocais) {
    if (sessao == nullptr || !sessao->ativa || sessao->digitalId <= 0 || sessao->armarioId <= 0) {
      continue;
    }

    String armarioRemotoId = obterArmarioRemotoPorLocal(sessao->armarioId);
    if (sessao->sessaoRemotaId.length() == 0 || armarioRemotoId.length() == 0) {
      continue;
    }

    SessaoAtivaLocalCache& cache = cacheSessoesAtivasLocais[quantidadeSessoesAtivasLocais++];
    cache.sessaoId = sessao->sessaoRemotaId;
    cache.armarioId = armarioRemotoId;
    cache.usuarioId = sessao->usuarioRemotoId;
    cache.sensorId = static_cast<uint16_t>(sessao->digitalId);
    cache.canalHardware = static_cast<uint8_t>(sessao->armarioId);
    cache.ativa = true;

    if (quantidadeSessoesAtivasLocais >= TOTAL_LOCKERS) {
      break;
    }
  }
}

void limparCacheSessoesAtivas() {
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    cacheSessoesAtivasLocais[i] = {"", "", "", 0, 0, false};
  }
  quantidadeSessoesAtivasLocais = 0;
}

bool salvarSessoesAtivasNaNVS() {
  if (!iniciarStorageSessoesAtivas()) {
    return false;
  }

  JsonDocument doc;
  JsonArray sessoes = doc["sessoes"].to<JsonArray>();

  for (size_t i = 0; i < quantidadeSessoesAtivasLocais; ++i) {
    const SessaoAtivaLocalCache& cache = cacheSessoesAtivasLocais[i];
    if (!cache.ativa) {
      continue;
    }

    JsonObject obj = sessoes.add<JsonObject>();
    obj["sessao_id"] = cache.sessaoId;
    obj["armario_id"] = cache.armarioId;
    obj["usuario_id"] = cache.usuarioId;
    obj["sensor_id"] = cache.sensorId;
    obj["canal_hardware"] = cache.canalHardware;
    obj["ativa"] = cache.ativa;
  }

  String json;
  serializeJson(doc, json);
  bool ok = sessoesAtivasPreferences.putString("json", json) > 0 || quantidadeSessoesAtivasLocais == 0;

  Serial.print("SessoesAtivasStorage: cache salvo | sessoes=");
  Serial.print(quantidadeSessoesAtivasLocais);
  Serial.print(" | bytes=");
  Serial.println(json.length());

  return ok;
}

bool carregarSessoesAtivasDaNVS() {
  limparCacheSessoesAtivas();

  if (!iniciarStorageSessoesAtivas()) {
    return false;
  }

  String json = sessoesAtivasPreferences.getString("json", "");
  if (json.length() == 0) {
    Serial.println("SessoesAtivasStorage: cache vazio na NVS.");
    reidratarSessoesLocaisComCache();
    return true;
  }

  JsonDocument doc;
  if (deserializeJson(doc, json) != DeserializationError::Ok) {
    Serial.println("SessoesAtivasStorage: falha ao ler cache persistido.");
    return false;
  }

  JsonArray sessoes = doc["sessoes"].as<JsonArray>();
  for (JsonObject sessao : sessoes) {
    if (quantidadeSessoesAtivasLocais >= TOTAL_LOCKERS) {
      break;
    }

    SessaoAtivaLocalCache& cache = cacheSessoesAtivasLocais[quantidadeSessoesAtivasLocais++];
    cache.sessaoId = String(sessao["sessao_id"] | "");
    cache.armarioId = String(sessao["armario_id"] | "");
    cache.usuarioId = String(sessao["usuario_id"] | "");
    cache.sensorId = sessao["sensor_id"] | 0;
    cache.canalHardware = sessao["canal_hardware"] | 0;
    cache.ativa = sessao["ativa"] | false;
  }

  reidratarSessoesLocaisComCache();

  Serial.print("SessoesAtivasStorage: cache carregado | sessoes=");
  Serial.println(quantidadeSessoesAtivasLocais);
  return true;
}

const SessaoAtivaLocalCache* buscarSessaoAtivaEmCachePorSensorId(uint16_t sensorId, bool& ambiguo) {
  ambiguo = false;

  const SessaoAtivaLocalCache* encontrada = nullptr;

  for (size_t i = 0; i < quantidadeSessoesAtivasLocais; ++i) {
    const SessaoAtivaLocalCache& sessao = cacheSessoesAtivasLocais[i];

    if (!sessao.ativa || sessao.sensorId != sensorId) {
      continue;
    }

    if (encontrada != nullptr) {
      ambiguo = true;
      return nullptr;
    }

    encontrada = &sessao;
  }

  return encontrada;
}

