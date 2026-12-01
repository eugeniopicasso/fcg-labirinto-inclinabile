# Tappa 02: shader e mesh

## 1. Obiettivo
Disegnare oggetti 3D letti da file: trovare le risorse a partire dall'eseguibile, compilare shader GLSL da file e caricare mesh OFF sulla GPU.

## 2. Cosa è stato implementato
- `core::resourceRootFor`, `core::initResourceRoot`, `core::resourcePath` (`src/core/paths.*`): la cartella `resources/` si cerca accanto all'eseguibile, partendo da `argv[0]`.
- `render::parseOff` e `render::loadOff` (`src/render/off.*`): lettura dei file OFF di soli triangoli e normali per vertice, senza OpenGL.
- `render::Shader` (`src/render/shader.*`): compila e collega vertex e fragment shader letti da file; uniform `mat4` e `vec3`; gli errori vanno nel log e lanciano un'eccezione.
- `render::Mesh` (`src/render/mesh.*`): VAO, VBO interlacciato (posizione e normale) ed EBO; non copiabile, libera tutto nel distruttore.
- `resources/shaders/basic.{vert,frag}`: colore dalla normale nello spazio del mondo.
- `resources/meshes/cube.off` (8 vertici, 12 triangoli, scritto a mano) e `sphere.off` (icosfera, 162 vertici e 320 triangoli) generata da `tools/make_icosphere.cpp`.
- `main.cpp`: cubo che ruota e sfera, vista e proiezione provvisorie; un errore nelle risorse chiude il programma con codice 1 e un messaggio chiaro.
- Test: `test_paths` (radice delle risorse con `argv[0]` assoluto e relativo) e `test_off` (file validi, sette tipi di file errati, normali uscenti di cubo e sfera).

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_01`: 21 file, circa 1400 righe aggiunte (di cui 485 sono `sphere.off`).
- **Aggiunti:** `src/core/paths.*`, `src/render/{off,shader,mesh}.*`, `src/render/glad.cpp`, `resources/`, `tools/make_icosphere.cpp`, `tests/test_paths.cpp`, `tests/test_off.cpp`.
- **Modificati:** `CMakeLists.txt` (GLM, librerie `meshdata` e `render`, copia delle risorse, generatore), `src/main.cpp`, README, relazione, recap 01 (confermato `/utf-8` su MSVC).
- **Spostato:** l'implementazione di glad passa da `main.cpp` a `src/render/glad.cpp`.
- **Comportamento:** al posto della finestra vuota compaiono un cubo che ruota e una sfera.

## 4. Scelte tecniche
- **Risorse da `argv[0]`.** La cartella di lavoro dipende da come si lancia il programma; la posizione dell'eseguibile no. Un `argv[0]` relativo si risolve subito, all'avvio, rispetto alla cartella di lavoro. La funzione pura `resourceRootFor` si testa senza lanciare il programma.
- **Parser separato dalla GPU** (`off.cpp` nella libreria `meshdata`, solo GLM). I test leggono file OFF senza contesto OpenGL. Il codice deriva da `mesh.hh`: le `exit()` diventano eccezioni, così un file errato produce un messaggio e non termina il programma a metà, e si controllano gli indici fuori intervallo, che `mesh.hh` non controlla.
- **Normali per vertice** come nel laboratorio: somma dei prodotti vettoriali delle facce adiacenti (quindi pesata per l'area) e normalizzazione. Un vertice isolato resta a zero invece di diventare NaN. *Concetto del corso:* normali di superficie e mesh indicizzate.
- **VBO interlacciato + EBO.** Un solo buffer con `x y z nx ny nz` e stride di 6 float, come `send_arrays_2a3f`; gli indici in un `GL_ELEMENT_ARRAY_BUFFER`, che resta legato al VAO. *Concetto del corso:* pipeline programmabile, VAO/VBO, `glDrawElements`.
- **Normali trasformate con l'inversa trasposta** della parte 3x3 della matrice di modello: con una scalatura non uniforme la sola matrice di modello non le manterrebbe perpendicolari alla superficie. *Concetto del corso:* trasformazione delle normali.
- **RAII e oggetti non copiabili.** `Shader` e `Mesh` possiedono nomi OpenGL: una copia li cancellerebbe due volte. Gli oggetti vivono dentro `run()`, così sono distrutti prima della finestra, mentre il contesto è ancora valido.
- **Icosfera invece della sfera UV:** triangoli quasi uguali, senza addensamenti ai poli. Il generatore è nel repository, così la mesh è riproducibile e non dipende da `data.zip`.
- **Copia delle risorse a ogni build** con `copy_directory_if_different` verso `$<TARGET_FILE_DIR:labirinto>`: funziona anche con Visual Studio (cartella `Release/`) e una modifica a uno shader non richiede di ricollegare.

## 5. Problemi incontrati
- La sezione di implementazione di `glad/gl.h` non è protetta contro la doppia inclusione: con `GLAD_GL_IMPLEMENTATION` in `main.cpp`, che ora include anche `shader.hpp`, le definizioni comparivano due volte. Soluzione: un'unità di traduzione dedicata, `src/render/glad.cpp`.
- Il linker di macOS segnalava `libcore.a` duplicata: `labirinto` collegava sia `core` sia `render`, che la porta già. Ora l'eseguibile collega solo `render` e `SFML::Window`.
- Con normali per vertice, il cubo a 8 vertici ha normali diagonali sugli spigoli: i colori sfumano invece di essere uniformi per faccia. Va bene per controllare la mesh; per l'illuminazione dei muri (tappa 04) servirà un cubo con 24 vertici, quattro per faccia.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
cd ~ && /percorso/del/progetto/build/labirinto
```
Risultato atteso: a sinistra un cubo che ruota lentamente, a destra una sfera liscia, colorati in base alla direzione delle normali (rosso verso +X, verde verso +Y, blu verso +Z). Le facce nascoste non si vedono attraverso quelle davanti (depth test). Il terminale indica la cartella delle risorse.

Esito su macOS (Apple M3 Pro, AppleClang 21, CMake 4.5.1):
- build con warning trattati come errori: nessun warning nei sorgenti del progetto;
- `ctest`: 3/3 test superati;
- avvio dalla cartella superiore al progetto: risorse trovate in `build/resources/`;
- `basic.frag` tolto da `build/resources`: `[ERROR] impossibile aprire .../basic.frag`, codice 1;
- `basic.frag` con un errore di sintassi: il log del compilatore GLSL (`ERROR: 0:12: 'errore' : syntax error`) e codice 1.

## 7. Codice esterno o riusato e uso dell'AI
- `off.cpp` deriva da `mesh.hh` (laboratori 05-07), `shader.cpp` da `hotshaders.hh` (laboratori 04-07), `mesh.cpp` da `send_arrays_2a3f` (laboratorio 07), gli shader da `shader_normals.*` (laboratorio 07). Le differenze sono elencate nella relazione.
- La dichiarazione `FetchContent` di GLM 1.0.3 è quella dei laboratori.
- Il resto del codice, i test, il generatore dell'icosfera e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare.
