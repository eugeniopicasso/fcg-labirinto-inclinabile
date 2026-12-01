# Relazione: Labirinto inclinabile

## Obiettivo
Gioco 3D in cui si inclina una tavola per portare una biglia all'arrivo evitando le buche, realizzato in 12 tappe con C++20, SFML 3.0.2, OpenGL 4.1 e GLM 1.0.3. Specifica completa in [design.md](design.md).

La relazione è formata da questo file e dai recap delle singole tappe.

## Recap delle tappe
| Tappa | Contenuto | Recap |
|---|---|---|
| 01 | Finestra, contesto OpenGL 4.1, ciclo eventi, logger, CI | [tappa-01.md](tappe/tappa-01.md) |

## Uso dell'AI
Il codice, i test, gli script di build e la documentazione sono stati scritti con un assistente AI (Claude, di Anthropic), seguendo una specifica e un piano scritti e approvati dal titolare del progetto. Il titolare ha controllato e provato ogni tappa. Ogni recap indica cosa è stato scritto con l'AI.

## Codice ripreso dal corso
| File | Origine | Uso |
|---|---|---|
| `stages.sh` | Materiale dei laboratori | Copiato senza modifiche |
| `external/glad/gl.h` | Laboratori 04-07 (glad 2.0.8, `gl:core=4.1`, header-only) | Copiato senza modifiche |
| `src/main.cpp` | Laboratorio 04, `00_hello-gl.cc` | Stessa sequenza: impostazioni del contesto, `sf::Window`, `gladLoadGL(sf::Context::getFunction)`, ciclo degli eventi |
| `CMakeLists.txt` | CMake dei laboratori | Stessa dichiarazione `FetchContent` di SFML 3.0.2 |

## Fonti
- Slide e laboratori del corso di Fondamenti di Computer Grafica.
- Documentazione di SFML 3.0: <https://www.sfml-dev.org/documentation/3.0.2/>
- Documentazione di CMake: <https://cmake.org/cmake/help/latest/>
- Generatore glad 2: <https://gen.glad.sh/>
