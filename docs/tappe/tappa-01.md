# Tappa 01: finestra, contesto, logger, CI

## 1. Obiettivo
Avere lo scheletro del progetto: una finestra con un contesto OpenGL 4.1 core funzionante, un ciclo degli eventi, un logger su `std::clog`, i test con CTest e la compilazione automatica su Linux, macOS e Windows.

## 2. Cosa è stato implementato
- `core::LogLevel`, `core::formatLog` e `core::log` (`src/core/log.*`).
- `tests/check.hpp`: macro `CHECK` e funzione `checkResult()`; `tests/test_log.cpp` controlla il formato dei messaggi.
- `src/main.cpp`: finestra 1280x720 con contesto core 4.1 e depth buffer da 24 bit, caricamento delle funzioni con `gladLoadGL(sf::Context::getFunction)`, vsync, chiusura con `Esc` o dalla finestra, log della versione OpenGL e della GPU, uscita con codice 1 se il contesto è inferiore a 4.1. Il viewport segue il ridimensionamento della finestra.
- `CMakeLists.txt`: SFML 3.0.2 con `FetchContent` (solo il modulo Window), libreria `core`, eseguibile `labirinto`, test registrati in CTest.
- `.github/workflows/build.yml`: configure, build e test su ubuntu, macos e windows, con i warning trattati come errori.
- `stages.sh`, `.gitignore`, `README.md`, `docs/design.md`, `docs/relazione.md`.

## 3. Cosa è cambiato rispetto alla tappa precedente
È la prima tappa: tutti i file sono nuovi.

## 4. Scelte tecniche
- **Contesto core 4.1.** È la versione più alta disponibile su macOS ed è quella usata nei laboratori. Il programma controlla la versione *ottenuta* (`window.getSettings()`) e quella caricata da glad, perché SFML può restituire un contesto diverso da quello richiesto. *Concetto del corso:* contesto OpenGL e caricamento delle funzioni a runtime (laboratorio 04).
- **glad header-only.** L'implementazione si genera con `GLAD_GL_IMPLEMENTATION` in una sola unità di traduzione (`main.cpp`); altrimenti il linker troverebbe definizioni duplicate.
- **Ciclo degli eventi di SFML 3** con `pollEvent()`, che restituisce `std::optional<sf::Event>`, e con `is<>`/`getIf<>` per riconoscere il tipo di evento. *Concetto del corso:* programmazione a eventi.
- **`Esc` per scancode:** è il tasto fisico, indipendente dal layout di tastiera (come nei laboratori).
- **Logger separato in `formatLog` (pura) e `log` (scrive).** La parte che decide il testo si testa senza catturare l'output.
- **`CHECK` invece di `assert`.** `stages.sh` compila in Release, dove `NDEBUG` disattiva `assert` e un test passerebbe sempre.
- **Solo il modulo Window di SFML.** Il gioco disegna con OpenGL, quindi i moduli Graphics, Audio e Network non servono. La build è più veloce e su Linux bastano meno librerie di sistema.
- **Warning come errori solo in CI** (`LABIRINTO_WARNINGS_AS_ERRORS`), solo sui nostri target. Localmente un warning non blocca la build mentre si sviluppa.

## 5. Problemi incontrati
- `FetchContent_Declare` con `EXCLUDE_FROM_ALL` richiede CMake 3.28, quindi il minimo dichiarato è 3.28.
- I commenti in italiano contengono lettere accentate. Su MSVC si è aggiunto `/utf-8` per prevenire il warning C4819, che con `/WX` farebbe fallire la build. La prima esecuzione della CI lo ha confermato: build verde su Windows, come su ubuntu (con le dipendenze apt elencate nel workflow) e su macOS.
- La compilazione di SFML su macOS produce un warning in `InputImpl.mm`. È codice della dipendenza, non del progetto, e non blocca la build.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: si apre una finestra 1280x720 grigio-blu scuro. Nel terminale compaiono la versione OpenGL (4.1), la GPU e il depth buffer (24 bit). `Esc` o la chiusura della finestra terminano il programma con codice 0.

Esito su macOS (Apple M3 Pro, AppleClang 21, CMake 4.5.1):
- build con warning trattati come errori: nessun warning nei sorgenti del progetto;
- `ctest`: 1/1 test superato;
- avvio: `[INFO] OpenGL 4.1 Metal - 91.7`, `[INFO] GPU Apple M3 Pro`, `[INFO] depth buffer 24 bit`.

## 7. Codice esterno o riusato e uso dell'AI
- `stages.sh` e `external/glad/gl.h` vengono dal materiale dei laboratori, senza modifiche.
- La sequenza di inizializzazione in `main.cpp` segue `00_hello-gl.cc` del laboratorio 04, e la dichiarazione di SFML in `CMakeLists.txt` segue il CMake dei laboratori.
- Il resto del codice, il workflow di CI e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare.
