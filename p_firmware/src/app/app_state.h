#pragma once

#include <Adafruit_Fingerprint.h>
#include <Arduino.h>
#include <FastLED.h>
#include <Preferences.h>
#include <RTClib.h>

#include "modules/armario/armario.h"
#include "modules/biometrias/biometrias.h"
#include "modules/eventos/eventos.h"
#include "modules/sessoes/sessoes.h"
#include "services/tempo/tempo.h"

using Armario = ArmarioModule::Armario;
using SessaoLocal = SessoesModule::SessaoLocal;

struct LockerHardware {
  uint8_t canalHardware;
  uint8_t pinoSolenoide;
  uint8_t pinoRetorno;
  uint8_t pinoLed;
  const char* armarioId;
};

enum class EstadoBotaoLocal {
  Ocioso,
  AguardandoDigital,
  AbrindoArmario,
  Cooldown,
  BloqueadoTemporariamente
};

struct SessaoAtivaLocalCache {
  String sessaoId;
  String armarioId;
  String usuarioId;
  uint16_t sensorId;
  uint8_t canalHardware;
  bool ativa;
};

struct FluxoAberturaLocalPendente {
  bool ativo;
  uint16_t sensorId;
  uint8_t canalHardware;
  String sessaoId;
  String armarioId;
  String usuarioId;
};

struct BiometriaValidadaRemotamente {
  bool ativa;
  String sessaoId;
  String usuarioId;
  uint16_t sensorId;
  uint8_t lockerLocalId;
  unsigned long registradaEmMs;
};

struct ConfirmacaoAberturaPendente {
  bool ativa;
  bool estadoFisicoSincronizado;
  bool conclusaoSincronizada;
  String comandoId;
  String dispositivoId;
  String armarioId;
  int lockerLocalId;
  String estadoFisico;
  uint8_t tentativas;
  String diagnosticoJson;
  unsigned long liberarRpcEmMs;
  unsigned long proximaTentativaEmMs;
};

struct FinalizacaoRetiradaLocalPendente {
  bool ativa;
  bool enfileiradaOffline;
  int lockerLocalId;
  String sessaoId;
  String armarioId;
  String criadoLocalEm;
  String diagnosticoJson;
  uint8_t tentativas;
  unsigned long proximaTentativaEmMs;
};

constexpr size_t TOTAL_LOCKERS = 2;

extern CRGB fita1[];
extern CRGB fita2[];

extern RTC_DS1307 rtc;
extern TempoService::Contexto tempoContexto;
extern EventosModule::Contexto eventosContexto;

extern HardwareSerial fingerSerial;
extern Adafruit_Fingerprint finger;
extern BiometriasModule::Contexto biometriasContexto;

extern bool estadoBotaoAnterior;
extern bool estadoBotaoEstavel;
extern unsigned long ultimoTempoDebounce;
extern unsigned long ultimoPollingSupabase;
extern unsigned long ultimoHeartbeatMs;
extern unsigned long ultimaSincronizacaoSessoesAtivasMs;
extern bool ultimoRetornoArmario1Fechado;
extern bool ultimoRetornoArmario2Fechado;
extern bool ultimoEstadoWiFiConectado;
extern String ultimoErroGlobal;
extern int lockerBiometriaEmAndamento;
extern bool piscarBiometriaAceso;
extern unsigned long ultimoPiscarBiometriaMs;
extern unsigned long feedbackBiometriaSucessoArmario1AteMs;
extern unsigned long feedbackBiometriaSucessoArmario2AteMs;
extern unsigned long feedbackErroArmario1AteMs;
extern unsigned long feedbackErroArmario2AteMs;

extern Armario armario1;
extern Armario armario2;
extern LockerHardware lockersHardware[TOTAL_LOCKERS];
extern Armario* armariosRuntime[TOTAL_LOCKERS];
extern bool* retornosFechadosRuntime[TOTAL_LOCKERS];
extern CRGB* fitasRuntime[TOTAL_LOCKERS];
extern const uint8_t quantidadeLedsRuntime[TOTAL_LOCKERS];

extern SessaoLocal sessao1;
extern SessaoLocal sessao2;
extern SessaoLocal* sessoesRuntime[TOTAL_LOCKERS];

extern EstadoBotaoLocal estadoBotaoLocal;
extern SessaoAtivaLocalCache cacheSessoesAtivasLocais[TOTAL_LOCKERS];
extern size_t quantidadeSessoesAtivasLocais;
extern FluxoAberturaLocalPendente fluxoAberturaLocalPendente;
extern BiometriaValidadaRemotamente biometriasValidadasRemotamente[TOTAL_LOCKERS];
extern unsigned long cooldownBotaoLocalAteMs;
extern unsigned long bloqueioBotaoLocalAteMs;
extern uint8_t falhasBiometriaLocalConsecutivas;
extern Preferences sessoesAtivasPreferences;
extern bool sessoesAtivasStorageInicializado;

extern ConfirmacaoAberturaPendente confirmacaoAberturaPendente;
extern FinalizacaoRetiradaLocalPendente finalizacaoRetiradaLocalPendente;
