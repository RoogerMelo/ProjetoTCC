#include "utils/logger/logger.h"

#include <Arduino.h>

namespace {

Logger::TimestampPrinter g_timestampPrinter = nullptr;

void imprimirPrefixo() {
  if (g_timestampPrinter != nullptr) {
    g_timestampPrinter();
  }
}

}

namespace Logger {

void init(TimestampPrinter timestampPrinter) {
  g_timestampPrinter = timestampPrinter;
}

void log(const char* mensagem) {
  imprimirPrefixo();
  Serial.println(mensagem);
}

void logArmario(int idArmario, const char* mensagem) {
  imprimirPrefixo();
  Serial.print("Armario ");
  Serial.print(idArmario);
  Serial.print(" | ");
  Serial.println(mensagem);
}

}
