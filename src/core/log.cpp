#include "core/log.hpp"

#include <iostream>

namespace core {

namespace {

std::string_view levelTag(LogLevel level)
{
    switch (level) {
    case LogLevel::Info:
        return "[INFO]";
    case LogLevel::Warning:
        return "[WARNING]";
    case LogLevel::Error:
        return "[ERROR]";
    }
    // Irraggiungibile con un valore valido dell'enum; evita il warning
    // "control reaches end of non-void function" su GCC.
    return "[?]";
}

} // namespace

std::string formatLog(LogLevel level, std::string_view message)
{
    std::string line{levelTag(level)};
    line += ' ';
    line += message;
    return line;
}

void log(LogLevel level, std::string_view message)
{
    // '\n' invece di std::endl: std::clog non ha buffer di suo, quindi non
    // serve forzare il flush.
    std::clog << formatLog(level, message) << '\n';
}

} // namespace core
