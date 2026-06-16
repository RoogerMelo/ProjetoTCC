#pragma once

#include <Arduino.h>

#include "modules/eventos/eventos.h"

namespace OfflineStorageModule {

void init();
bool salvarFila(const EventosModule::Contexto& contexto);
bool carregarFila(EventosModule::Contexto& contexto);
size_t quantidadePersistida();

}
