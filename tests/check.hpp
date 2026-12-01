#pragma once

// Macro di verifica minimale al posto di assert: stages.sh compila in Release,
// dove NDEBUG disattiva assert e i test non controllerebbero nulla.
// Un CHECK fallito non interrompe il test, così si vedono tutti gli errori.

#include <iostream>

inline int& checkFailures()
{
    static int failures = 0;
    return failures;
}

#define CHECK(condition)                                                          \
    do {                                                                          \
        if (!(condition)) {                                                       \
            std::cerr << __FILE__ << ':' << __LINE__ << ": CHECK fallito: "       \
                      << #condition << '\n';                                      \
            ++checkFailures();                                                    \
        }                                                                         \
    } while (false)

// Da restituire da main: CTest considera fallito un codice diverso da zero.
inline int checkResult()
{
    if (checkFailures() == 0) {
        std::cout << "Tutti i controlli superati\n";
        return 0;
    }
    std::cerr << checkFailures() << " controlli falliti\n";
    return 1;
}
