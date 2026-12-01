# 3.28: FetchContent_Declare accetta EXCLUDE_FROM_ALL (3.28) e SYSTEM (3.25).
cmake_minimum_required(VERSION 3.28)

project(Labirinto LANGUAGES CXX)

# L'eseguibile finisce direttamente in build/ (come nei laboratori), così il
# percorso è lo stesso su tutti i sistemi con generatori a configurazione singola.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

option(LABIRINTO_WARNINGS_AS_ERRORS "Tratta i warning come errori (usato dalla CI)" OFF)

# ---------------------------------------------------------------------------
# Dipendenze: SFML 3.0.2 scaricata da FetchContent, come nei laboratori.
# Serve solo il modulo Window (finestra, eventi, contesto OpenGL).
# ---------------------------------------------------------------------------
include(FetchContent)

set(SFML_BUILD_GRAPHICS OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(SFML)

find_package(OpenGL REQUIRED)

# ---------------------------------------------------------------------------
# Opzioni comuni ai nostri target (non a quelli delle dipendenze).
# ---------------------------------------------------------------------------
add_library(project_options INTERFACE)
target_compile_features(project_options INTERFACE cxx_std_20)
target_compile_options(project_options INTERFACE
    $<$<CXX_COMPILER_ID:Clang,AppleClang,GNU>:-Wall -Wextra -Wpedantic>
    $<$<AND:$<CXX_COMPILER_ID:Clang,AppleClang,GNU>,$<BOOL:${LABIRINTO_WARNINGS_AS_ERRORS}>>:-Werror>
    # /utf-8: i sorgenti contengono commenti in italiano con lettere accentate.
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /permissive- /utf-8>
    $<$<AND:$<CXX_COMPILER_ID:MSVC>,$<BOOL:${LABIRINTO_WARNINGS_AS_ERRORS}>>:/WX>)
# macOS segna OpenGL come deprecato: senza questa macro ogni chiamata è un warning.
target_compile_definitions(project_options INTERFACE GL_SILENCE_DEPRECATION)

# glad header-only (gl:core=4.1), stesso file dei laboratori. SYSTEM: i warning
# del codice generato non riguardano il progetto.
add_library(glad INTERFACE)
target_include_directories(glad SYSTEM INTERFACE ${CMAKE_SOURCE_DIR}/external)

# ---------------------------------------------------------------------------
# core: funzioni comuni senza dipendenze grafiche, testabili da sole.
# ---------------------------------------------------------------------------
add_library(core STATIC
    src/core/log.cpp)
target_include_directories(core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(core PUBLIC project_options)

# ---------------------------------------------------------------------------
# Eseguibile del gioco.
# ---------------------------------------------------------------------------
add_executable(labirinto src/main.cpp)
target_link_libraries(labirinto PRIVATE core glad SFML::Window OpenGL::GL)

# ---------------------------------------------------------------------------
# Test: eseguibili semplici registrati in CTest, senza framework esterni.
# ---------------------------------------------------------------------------
enable_testing()

function(labirinto_test name)
    add_executable(${name} tests/${name}.cpp)
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/tests)
    target_link_libraries(${name} PRIVATE ${ARGN})
    add_test(NAME ${name} COMMAND ${name})
endfunction()

labirinto_test(test_log core)
