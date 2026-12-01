# Labirinto inclinabile

Progetto d'esame di Fondamenti di Computer Grafica: un gioco 3D in cui si inclina una tavola per guidare una biglia dalla partenza all'arrivo, evitando le buche. La specifica è in [docs/design.md](docs/design.md).

**Stato:** tappa 01. Si apre una finestra con un contesto OpenGL 4.1 core e si chiude con `Esc`.

## Requisiti
- Compilatore C++20 (Clang, GCC o MSVC)
- CMake 3.28 o successivo
- Git (CMake scarica SFML 3.0.2 alla prima configurazione)
- Su Linux, le librerie di sviluppo di X11, Xrandr, Xcursor, Xi, udev e OpenGL (vedi [.github/workflows/build.yml](.github/workflows/build.yml))

## Compilazione, test e avvio
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Su Windows con Visual Studio: `cmake --build build --config Release` e `ctest --test-dir build -C Release`; l'eseguibile è in `build/Release/`.

## Comandi
| Tasto | Azione |
|---|---|
| `Esc` | Esce |

## Struttura
```
src/core/        funzioni comuni (logger)
src/main.cpp     finestra, contesto OpenGL, ciclo degli eventi
tests/           test eseguiti con CTest (macro CHECK propria)
external/glad/   loader OpenGL generato con glad (gl:core=4.1, header-only)
docs/            design, relazione e recap delle tappe
stages.sh        gestione delle tappe con i tag git (script del corso)
```

## Tappe
Ogni tappa è un tag `Stage_NN`, con un recap in [docs/tappe](docs/tappe).
```bash
./stages.sh print   # elenca le tappe
./stages.sh all     # esporta ogni tappa in FCG_Stages/ e la compila da sola
```

## Relazione
[docs/relazione.md](docs/relazione.md). Il codice è stato scritto con l'aiuto di un assistente AI; la relazione elenca le parti riprese dal corso.
