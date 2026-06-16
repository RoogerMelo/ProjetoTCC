#include "drivers/leds/locker_leds.h"

#include "app/app_state.h"
#include "config/constants.h"
#include "drivers/leds/leds.h"
#include "modules/sessoes/sessoes.h"

using namespace Constants;

namespace {

unsigned long* obterFeedbackBiometriaSucessoPorLocker(int lockerLocalId) {
  unsigned long* feedbacks[TOTAL_LOCKERS] = {
    &feedbackBiometriaSucessoArmario1AteMs,
    &feedbackBiometriaSucessoArmario2AteMs
  };

  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    if (lockersHardware[i].canalHardware == lockerLocalId) {
      return feedbacks[i];
    }
  }

  return nullptr;
}

unsigned long* obterFeedbackErroPorLocker(int lockerLocalId) {
  unsigned long* feedbacks[TOTAL_LOCKERS] = {
    &feedbackErroArmario1AteMs,
    &feedbackErroArmario2AteMs
  };

  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    if (lockersHardware[i].canalHardware == lockerLocalId) {
      return feedbacks[i];
    }
  }

  return nullptr;
}

bool feedbackBiometriaSucessoAtivo(int lockerLocalId) {
  unsigned long* ateMs = obterFeedbackBiometriaSucessoPorLocker(lockerLocalId);
  return ateMs != nullptr && *ateMs > millis();
}

bool feedbackErroAtivo(int lockerLocalId) {
  unsigned long* ateMs = obterFeedbackErroPorLocker(lockerLocalId);
  return ateMs != nullptr && *ateMs > millis();
}

bool armarioOcupadoNoFluxoLocal(int lockerLocalId) {
  SessaoLocal* sessao = SessoesModule::obterPorArmario(sessao1, sessao2, lockerLocalId);
  return sessao != nullptr && (sessao->ativa || sessao->encerramentoPendente);
}

bool piscarLigado(unsigned long intervaloMs) {
  return ((millis() / intervaloMs) % 2) == 0;
}

void atualizarPiscarBiometria() {
  if (lockerBiometriaEmAndamento == 0 && estadoBotaoLocal != EstadoBotaoLocal::AguardandoDigital) {
    piscarBiometriaAceso = false;
    return;
  }

  if (millis() - ultimoPiscarBiometriaMs >= INTERVALO_PISCAR_BIOMETRIA_MS) {
    ultimoPiscarBiometriaMs = millis();
    piscarBiometriaAceso = !piscarBiometriaAceso;
  }
}

void pintarArmarioPorIndice(size_t indice, CRGB cor) {
  if (indice >= TOTAL_LOCKERS) {
    return;
  }

  LedsDriver::pintar(fitasRuntime[indice], quantidadeLedsRuntime[indice], cor);
}

CRGB corPorEstado(const Armario& armario) {
  atualizarPiscarBiometria();
  CRGB roxoBiometria = CRGB(LED_ROXO_R, LED_ROXO_G, LED_ROXO_B);

  if (feedbackErroAtivo(armario.id)) {
    return piscarLigado(180) ? CRGB::Red : CRGB::Black;
  }

  if (armario.estado == ArmarioModule::EstadoArmario::Erro) {
    return CRGB::Red;
  }

  if (lockerBiometriaEmAndamento == armario.id) {
    return piscarBiometriaAceso ? roxoBiometria : CRGB::Black;
  }

  if (estadoBotaoLocal == EstadoBotaoLocal::AguardandoDigital && lockerBiometriaEmAndamento == 0) {
    return piscarBiometriaAceso ? roxoBiometria : CRGB::Black;
  }

  if (armario.estado == ArmarioModule::EstadoArmario::Abrindo || armario.solenoideAtiva) {
    return piscarLigado(160) ? CRGB::Blue : CRGB::White;
  }

  if (armarioOcupadoNoFluxoLocal(armario.id)) {
    return CRGB::Red;
  }

  if (feedbackBiometriaSucessoAtivo(armario.id)) {
    return piscarLigado(120) ? CRGB::White : CRGB::Black;
  }

  if (armario.estado == ArmarioModule::EstadoArmario::Aberto || !ArmarioModule::lerRetorno(armario)) {
    return CRGB::Blue;
  }

  return CRGB::Green;
}

}

void definirBiometriaEmAndamento(int lockerLocalId, bool ativa) {
  lockerBiometriaEmAndamento = ativa ? lockerLocalId : 0;
  atualizarLeds();
}

void iniciarFeedbackBiometriaSucesso(int lockerLocalId, unsigned long duracaoMs) {
  unsigned long* ateMs = obterFeedbackBiometriaSucessoPorLocker(lockerLocalId);
  if (ateMs == nullptr) {
    return;
  }

  *ateMs = millis() + duracaoMs;
  atualizarLeds();
}

void iniciarFeedbackErro(int lockerLocalId, unsigned long duracaoMs) {
  unsigned long* ateMs = obterFeedbackErroPorLocker(lockerLocalId);
  if (ateMs == nullptr) {
    return;
  }

  *ateMs = millis() + duracaoMs;
  atualizarLeds();
}

void aplicarCorTesteEmTodasAsFitas(CRGB cor, const char* nomeCor) {
  Serial.print("Teste de cor LED: ");
  Serial.println(nomeCor);
  LedsDriver::pintar(fita1, quantidadeLedsRuntime[0], cor);
  LedsDriver::pintar(fita2, quantidadeLedsRuntime[1], cor);
  LedsDriver::mostrar();
}

void atualizarLeds() {
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    pintarArmarioPorIndice(i, corPorEstado(*armariosRuntime[i]));
  }
  LedsDriver::mostrar();
}

void piscarNegado() {
  for (size_t i = 0; i < TOTAL_LOCKERS; ++i) {
    iniciarFeedbackErro(lockersHardware[i].canalHardware, 1200);
  }
  atualizarLeds();
}
