#pragma once

namespace Logger {

using TimestampPrinter = void (*)();

void init(TimestampPrinter timestampPrinter);
void log(const char* mensagem);
void logArmario(int idArmario, const char* mensagem);

}
