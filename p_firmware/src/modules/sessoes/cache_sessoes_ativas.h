#pragma once

#include <Arduino.h>

#include "app/app_state.h"

String obterArmarioRemotoPorLocal(int lockerLocalId);
int obterArmarioLocalPorRemoto(const String& armarioRemotoId);
void limparSessoesLocaisAtivas();
void reidratarSessoesLocaisComCache();
bool iniciarStorageSessoesAtivas();
void atualizarCacheSessoesAtivasLocais();
void limparCacheSessoesAtivas();
bool salvarSessoesAtivasNaNVS();
bool carregarSessoesAtivasDaNVS();
const SessaoAtivaLocalCache* buscarSessaoAtivaEmCachePorSensorId(uint16_t sensorId, bool& ambiguo);

