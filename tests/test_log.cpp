#include "check.hpp"
#include "core/log.hpp"

int main()
{
    using core::formatLog;
    using core::LogLevel;

    CHECK(formatLog(LogLevel::Error, "x") == "[ERROR] x");
    CHECK(formatLog(LogLevel::Warning, "x") == "[WARNING] x");
    CHECK(formatLog(LogLevel::Info, "contesto pronto") == "[INFO] contesto pronto");
    CHECK(formatLog(LogLevel::Info, "") == "[INFO] ");

    return checkResult();
}
