# Labirinto inclinabile

Progetto d'esame di Fondamenti di Computer Grafica: un gioco 3D in cui si inclina una tavola per guidare una biglia dalla partenza all'arrivo, evitando le buche. La specifica è in [docs/design.md](docs/design.md).

**Stato:** completo (tappa 12). Tre livelli, letti da `resources/levels/`, disegnati con l'illuminazione di Phong; la tavola si inclina con le frecce o WASD, rispetto alla vista, e la biglia rotola verso il lato abbassato, rallentata dall'attrito, rimbalza contro i muri e vi scorre lungo. Se il centro della biglia entra in una buca il livello ricomincia; sull'arrivo si passa al livello successivo, e dopo il terzo la partita è completata. Il titolo della finestra mostra livello, tempo totale e stato (in gioco, in pausa, completato). La camera orbita attorno al centro con il mouse. I tasti `1`, `2`, `3` scelgono il modello di shading (flat, Gouraud, Phong), indicato in fondo al titolo.

## Requisiti
- Compilatore C++20 (Clang, GCC o MSVC)
- CMake 3.28 o successivo
- Git (CMake scarica SFML 3.0.2 e GLM 1.0.3 alla prima configurazione)
- Su Linux, le librerie di sviluppo di X11, Xrandr, Xcursor, Xi, udev e OpenGL (vedi [.github/workflows/build.yml](.github/workflows/build.yml))

## Compilazione, test e avvio
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Su Windows con Visual Studio: `cmake --build build --config Release` e `ctest --test-dir build -C Release`; l'eseguibile è in `build/Release/`.

La build copia `resources/` accanto all'eseguibile; il programma la cerca a partire dalla propria posizione, quindi si può lanciare da qualunque cartella.

## Comandi
| Tasto | Azione |
|---|---|
| Trascinamento col tasto sinistro | Ruota la camera attorno alla tavola (sempre sopra il pavimento) |
| Rotella | Zoom |
| Frecce / WASD | Inclinano la tavola rispetto alla vista (avanti = lontano da chi guarda); al rilascio torna piana |
| `1` `2` `3` | Shading flat, Gouraud, Phong (predefinito) |
| `P` | Pausa e ripresa |
| `R` | Ricomincia il livello; a partita completata ricomincia da capo |
| `Esc` | Esce |

## Struttura
```
src/core/        funzioni comuni (logger, percorsi delle risorse)
src/game/        logica senza grafica: livelli, inclinazione, biglia, collisioni, regole, partita
src/input/       tasti relativi alla vista convertiti in direzioni sulla tavola
src/render/      shader, mesh sulla GPU, lettura dei file OFF, camera, scena, loader glad
src/main.cpp     finestra, contesto OpenGL, ciclo degli eventi
resources/       shader GLSL, mesh OFF e livelli, copiati accanto all'eseguibile
tools/           generatore dell'icosfera (resources/meshes/sphere.off)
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
