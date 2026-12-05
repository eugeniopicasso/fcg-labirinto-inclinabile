# 3.28: FetchContent_Declare accetta EXCLUDE_FROM_ALL (3.28) e SYSTEM (3.25).
cmake_minimum_required(VERSION 3.28)

project(Labirinto LANGUAGES CXX)

# L'eseguibile finisce direttamente in build/ (come nei laboratori), così il
# percorso è lo stesso su tutti i sistemi con generatori a configurazione singola.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})

option(LABIRINTO_WARNINGS_AS_ERRORS "Tratta i warning come errori (usato dalla CI)" OFF)

# ---------------------------------------------------------------------------
# Dipendenze scaricate da FetchContent, come nei laboratori: SFML 3.0.2 (solo
# il modulo Window: finestra, eventi, contesto OpenGL) e GLM 1.0.3.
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

# GLM 1.0.3, header-only, come nei laboratori.
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG 1.0.3
    GIT_SHALLOW ON
    EXCLUDE_FROM_ALL
    SYSTEM)
FetchContent_MakeAvailable(glm)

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
    src/core/log.cpp
    src/core/paths.cpp)
target_include_directories(core PUBLIC ${CMAKE_SOURCE_DIR}/src)
target_link_libraries(core PUBLIC project_options)

# ---------------------------------------------------------------------------
# Lettura delle mesh OFF: solo GLM, nessuna chiamata OpenGL, quindi testabile.
# ---------------------------------------------------------------------------
add_library(meshdata STATIC
    src/render/off.cpp)
target_link_libraries(meshdata PUBLIC core glm::glm-header-only)

# Camera orbitante: anche lei solo GLM, testabile senza contesto OpenGL.
add_library(camera STATIC
    src/render/camera.cpp)
target_link_libraries(camera PUBLIC core glm::glm-header-only)

# ---------------------------------------------------------------------------
# game: logica di gioco, solo GLM e standard library, quindi testabile.
# ---------------------------------------------------------------------------
add_library(game STATIC
    src/game/ball.cpp
    src/game/collision.cpp
    src/game/level.cpp
    src/game/rules.cpp
    src/game/session.cpp
    src/game/tilt.cpp)
target_link_libraries(game PUBLIC core glm::glm-header-only)

# input: dai tasti premuti alla direzione sulla tavola. Solo GLM, testabile;
# la lettura degli eventi SFML resta in main.
add_library(input STATIC
    src/input/controls.cpp)
target_link_libraries(input PUBLIC core glm::glm-header-only)

# ---------------------------------------------------------------------------
# render: shader e mesh sulla GPU, più l'implementazione del loader glad.
# ---------------------------------------------------------------------------
add_library(render STATIC
    src/render/glad.cpp
    src/render/shader.cpp
    src/render/mesh.cpp
    src/render/scene.cpp)
target_link_libraries(render PUBLIC meshdata camera game glad OpenGL::GL)

# ---------------------------------------------------------------------------
# Eseguibile del gioco.
# ---------------------------------------------------------------------------
add_executable(labirinto src/main.cpp)
# core, glad e OpenGL arrivano da render come dipendenze pubbliche.
target_link_libraries(labirinto PRIVATE render input SFML::Window)

# Le risorse vengono copiate accanto all'eseguibile a ogni build (solo i file
# cambiati), così una modifica a uno shader non richiede di ricollegare.
# TARGET_FILE_DIR vale anche per Visual Studio, dove l'eseguibile sta in Release/.
add_custom_target(resources ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_SOURCE_DIR}/resources $<TARGET_FILE_DIR:labirinto>/resources
    COMMENT "Copia delle risorse accanto all'eseguibile")
add_dependencies(labirinto resources)

# Generatore della sfera (icosfera) usata per la biglia: non serve al gioco,
# si lancia a mano per rigenerare resources/meshes/sphere.off.
add_executable(make_icosphere tools/make_icosphere.cpp)
target_link_libraries(make_icosphere PRIVATE project_options glm::glm-header-only)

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
labirinto_test(test_paths core)
labirinto_test(test_off meshdata)
labirinto_test(test_camera camera)
labirinto_test(test_ball game)
labirinto_test(test_collision game)
labirinto_test(test_level game)
labirinto_test(test_session game)
labirinto_test(test_tilt game input)
# I test leggono le risorse vere dalla cartella dei sorgenti.
target_compile_definitions(test_off PRIVATE LABIRINTO_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
target_compile_definitions(test_level PRIVATE LABIRINTO_RESOURCES_DIR="${CMAKE_SOURCE_DIR}/resources")
