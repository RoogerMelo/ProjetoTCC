#pragma once

#include <Adafruit_Fingerprint.h>
#include <Arduino.h>

namespace BiometriasModule {

enum class ResultadoBuscaDigital {
  Sucesso,
  Timeout,
  NaoEncontrada,
  Erro,
  SensorIndisponivel
};

struct Contexto {
  bool disponivel;
  HardwareSerial* serial;
  Adafruit_Fingerprint* sensor;
  ResultadoBuscaDigital ultimoResultadoBusca;
};

void init(Contexto& contexto, HardwareSerial& serial, Adafruit_Fingerprint& sensor);
bool iniciar(Contexto& contexto, int baudRate, int rxPin, int txPin);
void imprimirStatus(Contexto& contexto);
int definirArmarioPorDigital(int idDigital);
int procurarDigital(
  Contexto& contexto,
  unsigned long tempoLimiteMs,
  void (*duranteEspera)()
);
uint16_t lerIdPeloSerial(void (*duranteEspera)());
int cadastrarDigital(
  Contexto& contexto,
  uint16_t id,
  unsigned long tempoLimiteMs,
  void (*duranteEspera)(),
  void (*aoAtualizarEtapa)(const char* etapa, const char* mensagem) = nullptr
);
int encontrarSensorIdLivre(Contexto& contexto);
ResultadoBuscaDigital obterUltimoResultadoBusca(const Contexto& contexto);

}
