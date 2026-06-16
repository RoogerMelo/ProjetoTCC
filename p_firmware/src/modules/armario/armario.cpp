#include "modules/armario/armario.h"

#include "config/constants.h"
#include "drivers/retorno_fechadura/retorno_fechadura.h"
#include "drivers/solenoide/solenoide.h"

using namespace Constants;

namespace {

void mudarEstado(ArmarioModule::Armario& armario, ArmarioModule::EstadoArmario novoEstado) {
  armario.estado = novoEstado;
}

void desligarSolenoide(ArmarioModule::Armario& armario) {
  SolenoideDriver::desligar(armario.pinoSolenoide, SOLENOIDE_DESLIGADA);
  armario.solenoideAtiva = false;
}

void ligarSolenoide(ArmarioModule::Armario& armario) {
  SolenoideDriver::ligar(armario.pinoSolenoide, SOLENOIDE_LIGADA);
  armario.solenoideAtiva = true;
  armario.inicioAcionamento = millis();
}

void sincronizarEstadoPeloRetorno(ArmarioModule::Armario& armario) {
  if (armario.estado == ArmarioModule::EstadoArmario::Abrindo || armario.solenoideAtiva) {
    return;
  }

  if (ArmarioModule::lerRetorno(armario)) {
    if (armario.estado != ArmarioModule::EstadoArmario::Fechado &&
        armario.estado != ArmarioModule::EstadoArmario::Disponivel) {
      mudarEstado(armario, ArmarioModule::EstadoArmario::Fechado);
    }
  } else {
    if (armario.estado != ArmarioModule::EstadoArmario::Aberto) {
      mudarEstado(armario, ArmarioModule::EstadoArmario::Aberto);
    }
  }
}

}

namespace ArmarioModule {

void init(Armario& armario, int id, int pinoSolenoide, int pinoRetorno, uint8_t maxTentativasAbertura) {
  armario.id = id;
  armario.pinoSolenoide = pinoSolenoide;
  armario.pinoRetorno = pinoRetorno;
  armario.estado = EstadoArmario::Disponivel;
  armario.inicioAcionamento = 0;
  armario.solenoideAtiva = false;
  armario.tentativasAbertura = 0;
  armario.maxTentativasAbertura = maxTentativasAbertura;
  armario.proximaTentativaEmMs = 0;
}

const char* nomeEstado(EstadoArmario estado) {
  switch (estado) {
    case EstadoArmario::Disponivel:
      return "DISPONIVEL";
    case EstadoArmario::Abrindo:
      return "ABRINDO";
    case EstadoArmario::Aberto:
      return "ABERTO";
    case EstadoArmario::Fechado:
      return "FECHADO";
    case EstadoArmario::Erro:
      return "ERRO";
    default:
      return "DESCONHECIDO";
  }
}

bool lerRetorno(const Armario& armario) {
  return RetornoFechaduraDriver::estaFechado(armario.pinoRetorno);
}

bool algumaSolenoideAtiva(const Armario& armario1, const Armario& armario2) {
  return armario1.solenoideAtiva || armario2.solenoideAtiva;
}

bool solicitarAbertura(Armario& armario) {
  if (armario.estado == EstadoArmario::Abrindo || armario.solenoideAtiva) {
    return false;
  }

  if (!lerRetorno(armario)) {
    mudarEstado(armario, EstadoArmario::Aberto);
    return false;
  }

  armario.tentativasAbertura = 1;
  armario.proximaTentativaEmMs = 0;
  mudarEstado(armario, EstadoArmario::Abrindo);
  ligarSolenoide(armario);
  return true;
}

ResultadoAtualizacao atualizar(Armario& armario) {
  if (armario.solenoideAtiva) {
    if (millis() - armario.inicioAcionamento < TEMPO_ACIONAMENTO) {
      return ResultadoAtualizacao::Nenhum;
    }

    desligarSolenoide(armario);

    if (!lerRetorno(armario)) {
      mudarEstado(armario, EstadoArmario::Aberto);
      armario.proximaTentativaEmMs = 0;
      return ResultadoAtualizacao::AbertoComSucesso;
    }

    if (armario.tentativasAbertura >= armario.maxTentativasAbertura) {
      mudarEstado(armario, EstadoArmario::Erro);
      armario.proximaTentativaEmMs = 0;
      return ResultadoAtualizacao::FalhaAposMaxTentativas;
    }

    armario.proximaTentativaEmMs = millis() + INTERVALO_ENTRE_TENTATIVAS_ABERTURA_MS;
    return ResultadoAtualizacao::AindaFechadoTentaraNovamente;
  }

  if (armario.estado == EstadoArmario::Abrindo &&
      armario.proximaTentativaEmMs > 0 &&
      millis() >= armario.proximaTentativaEmMs) {
    armario.tentativasAbertura++;
    armario.proximaTentativaEmMs = 0;
    ligarSolenoide(armario);
    return ResultadoAtualizacao::NovaTentativaIniciada;
  }

  sincronizarEstadoPeloRetorno(armario);
  return ResultadoAtualizacao::Nenhum;
}

void desligarTudo(Armario& armario1, Armario& armario2) {
  desligarSolenoide(armario1);
  desligarSolenoide(armario2);
  armario1.tentativasAbertura = 0;
  armario1.proximaTentativaEmMs = 0;
  armario2.tentativasAbertura = 0;
  armario2.proximaTentativaEmMs = 0;
  sincronizarEstadoPeloRetorno(armario1);
  sincronizarEstadoPeloRetorno(armario2);
}

}
