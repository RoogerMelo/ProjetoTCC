#pragma once

#include <Arduino.h>

namespace ArmarioModule {

enum class EstadoArmario {
  Disponivel,
  Abrindo,
  Aberto,
  Fechado,
  Erro
};

enum class ResultadoAtualizacao {
  Nenhum,
  NovaTentativaIniciada,
  AbertoComSucesso,
  AindaFechadoTentaraNovamente,
  FalhaAposMaxTentativas
};

struct Armario {
  int id;
  int pinoSolenoide;
  int pinoRetorno;
  EstadoArmario estado;
  unsigned long inicioAcionamento;
  bool solenoideAtiva;
  uint8_t tentativasAbertura;
  uint8_t maxTentativasAbertura;
  unsigned long proximaTentativaEmMs;
};

void init(Armario& armario, int id, int pinoSolenoide, int pinoRetorno, uint8_t maxTentativasAbertura);
const char* nomeEstado(EstadoArmario estado);
bool lerRetorno(const Armario& armario);
bool algumaSolenoideAtiva(const Armario& armario1, const Armario& armario2);
bool solicitarAbertura(Armario& armario);
ResultadoAtualizacao atualizar(Armario& armario);
void desligarTudo(Armario& armario1, Armario& armario2);

}
