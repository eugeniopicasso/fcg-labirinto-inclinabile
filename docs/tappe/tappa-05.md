# Tappa 05: livelli

## 1. Obiettivo
Leggere un livello da un file di testo e disegnarlo come labirinto statico: pavimento, muri, buche e arrivo, tutti figli della trasformazione della tavola, che dalla tappa 06 verrà inclinata.

## 2. Cosa è stato implementato
- `src/game/level.{hpp,cpp}` (libreria `game`, solo GLM e standard library): `enum class Cell`, `struct Level` con `at(c, r)` che fuori dalla griglia restituisce `Wall`, `parseLevel` e `loadLevel`.
- Errori come `std::runtime_error` con riga e colonna: file vuoto, righe di lunghezza diversa, partenza o arrivo mancanti o doppi, carattere sconosciuto, bordo non chiuso da muri. `loadLevel` aggiunge il nome del file.
- `resources/levels/level1.txt`: primo livello, 13 x 9 celle.
- `src/render/scene.{hpp,cpp}`: `render::Scene` disegna il livello riusando il cubo OFF; `drawObject` spostata qui da `main.cpp`; `boardToLocal` centra la griglia nell'origine.
- `tests/test_level.cpp`: livello valido, celle fuori griglia, fine riga `\r\n`, ultima riga senza a capo, gli errori del caso 2 del piano, file mancante, validità dei livelli in `resources/levels`.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_04`.
- **Aggiunti:** `src/game/level.{hpp,cpp}`, `src/render/scene.{hpp,cpp}`, `resources/levels/level1.txt`, `tests/test_level.cpp`, questo recap.
- **Modificati:** `CMakeLists.txt` (libreria `game`, `scene.cpp` in `render`, test `test_level`), `src/main.cpp` (la scena di prova è sostituita dal livello, la sfera non si carica più fino alla tappa 06), README, relazione.
- **Comportamento:** al posto di tavola, pilastro e sfera di prova compare il labirinto del primo livello. Un file di livello errato chiude il programma con un messaggio nel log che indica file, riga e colonna.

## 4. Scelte tecniche
- **Logica separata dalla grafica.** `game` non include SFML né OpenGL: il parser si prova con stringhe in memoria (`std::istringstream`), senza finestra.
- **Fuori griglia = muro.** Le collisioni della tappa 08 guarderanno le celle vicine alla biglia senza controllare i limiti dell'array. In più il parser pretende un bordo di muri, così la biglia non può uscire dalla tavola nemmeno in teoria.
- **Errori come eccezioni, non `exit()`.** Il chiamante decide: `main` li scrive nel log e termina con codice 1; i test verificano che il messaggio contenga la riga giusta.
- **Gerarchia di trasformazioni.** Ogni elemento ha la matrice `boardTransform * boardToLocal * box(centro, dimensioni)`: mondo ← tavola ← griglia centrata ← elemento. Oggi `boardTransform` è l'identità; quando sarà una rotazione, tutto il labirinto ruoterà insieme senza toccare `Scene`. *Concetto del corso:* composizione di trasformazioni affini, coordinate locali e di mondo (slide 04, mesh e trasformazioni).
- **Una sola mesh.** Pavimento, muri, buche e arrivo sono lo stesso cubo OFF di lato 1, con scalature diverse; la matrice normale (tappa 04) mantiene corrette le normali anche con scale non uniformi. *Concetto del corso:* trasformazione delle normali.
- **Buche e arrivo appena sopra il pavimento** (0.005): due facce alla stessa quota darebbero z-fighting, cioè pixel che alternano i due colori perché le profondità sono uguali. *Concetto del corso:* z-buffer.
- **Dimensioni:** muri alti 0.6 (il doppio del raggio della biglia), quadrati di lato 0.7 (il diametro della buca, `kHoleRadius 0.35`).

## 5. Problemi incontrati
- Il primo messaggio d'errore usava due volte i due punti ("riga 2: colonna 4: ..."): riformulato in "riga 2, colonna 4: ...".

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: labirinto 13 x 9 con pavimento color legno, muri azzurri alti poco più di mezza cella, tre quadrati neri (buche) e un quadrato verde (arrivo) nell'angolo in basso a destra del file, cioè verso +X e +Z. Girando la camera nessun quadrato sfarfalla.

Prova dell'errore: modificare `build/resources/levels/level1.txt` (per esempio una lettera al posto di un `.`) e avviare: il log mostra file, riga e colonna e il programma termina senza crash. La build successiva ripristina il file.

Esito su macOS (Apple M3 Pro, AppleClang 21, CMake 4.5.1):
- build con warning trattati come errori: nessun warning nei sorgenti del progetto;
- `ctest`: 5/5 test superati;
- livello errato: `riga 2, colonna 4: carattere 'x' non valido` nel log, nessun crash;
- avvio da un'altra cartella: livello e shader trovati, nessun errore nel log;
- prova visiva superata: labirinto, buche e arrivo al posto giusto, nessuno sfarfallio girando la camera.

## 7. Codice esterno o riusato e uso dell'AI
- Il parser dei livelli, la scena, il test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa: `drawObject` era già in `main.cpp` (tappa 04) ed è stata solo spostata.
