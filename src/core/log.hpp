#pragma once

#include <string>
#include <string_view>

namespace core {

enum class LogLevel { Info, Warning, Error };

// Separata da log() perché è una funzione pura: si può testare senza
// catturare lo stream di output.
std::string formatLog(LogLevel level, std::string_view message);

// Scrive su std::clog, che non è legato alla finestra e resta visibile
// nel terminale anche quando il programma termina con un errore.
void log(LogLevel level, std::string_view message);

} // namespace core
