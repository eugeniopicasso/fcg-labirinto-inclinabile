# Tappa 09: buche e arrivo

## 1. Obiettivo
Dare al labirinto le sue regole: la biglia che entra in una buca fa ricominciare il livello, quella che raggiunge l'arrivo lo completa. Lo stato della partita esce da `main` e diventa una classe di `game`, testabile senza finestra.

## 2. Cosa è stato implementato
- `src/game/rules.{hpp,cpp}`: costanti `kHoleRadius` e `kGoalRadius` (0.35 celle); `isInHole(ball, level)` e `isOnGoal(ball, level)` sono vere quando il centro della biglia dista dal centro della cella buca o arrivo meno del raggio. Basta la cella che contiene il centro, perché il raggio è minore di mezza cella (`static_assert`).
- `src/game/session.{hpp,cpp}`: `Session` con i livelli, il livello corrente, la biglia e l'inclinazione. `update(input, dt)` avvicina l'inclinazione all'input, chiama `advance` (moto e collisioni) e poi controlla buche e arrivo: in una buca chiama `restartLevel`; sull'arrivo passa al livello successivo, o, sull'ultimo, segna la partita come finita e da lì non chiama più `advance`. `restartLevel()` mette la biglia ferma sulla partenza e la tavola piana. Senza livelli il costruttore lancia `std::invalid_argument`.
- `src/main.cpp`: il ciclo usa `Session` al posto di `tilt`, `ball` e `advance` sparsi; il tasto `R` ricomincia il livello; il log segnala una volta la partita completata. Per ora la sessione ha solo `level1.txt`.
- `src/render/scene.cpp`: il lato dei segnalini di buca e arrivo è `2 * kHoleRadius` e `2 * kGoalRadius`, non più una costante a parte.
- `tests/test_session.cpp` (9 casi): raggio della buca (dentro, appena fuori, in diagonale), sfiorare il bordo della cella senza cadere, raggio dell'arrivo e posizioni fuori griglia, sessione vuota, stato iniziale, caduta durante `update` (biglia sulla partenza, velocità e inclinazione nulle), `restartLevel`, arrivo con passaggio al livello successivo, ultimo arrivo che ferma la partita.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_08`.
- **Aggiunti:** `src/game/rules.{hpp,cpp}`, `src/game/session.{hpp,cpp}`, `tests/test_session.cpp`, questo recap.
- **Modificati:** `CMakeLists.txt` (nuovi sorgenti di `game`, test `test_session`), `src/main.cpp`, `src/render/scene.cpp`, README (stato, tasto `R`, struttura), relazione.
- **Comportamento:** prima la biglia passava sopra buche e arrivo; ora cade nelle buche (si riparte dalla partenza) e si ferma sull'arrivo. `R` ricomincia il livello.

## 4. Scelte tecniche
- **Il centro, non il bordo.** Come chiede la specifica, si cade quando il centro entra nel raggio della buca: una biglia che passa accanto e ne copre in parte la cella non cade. Il segnalino disegnato ha lo stesso diametro della zona di caduta, così ciò che si vede coincide con la regola. *Concetto del corso:* distanza euclidea fra punti con GLM.
- **`floor` per la cella.** La cella del centro si ottiene con `std::floor` e non con un cast a `int`, che tronca verso zero e darebbe la cella sbagliata per coordinate negative; fuori griglia `Level::at` restituisce `Wall`, quindi né buca né arrivo.
- **Regole dopo il moto.** Buche e arrivo si controllano dopo `advance`, sulla posizione già separata dai muri; una sola verifica a fine frame basta perché la biglia percorre poco spazio per frame. La velocità limite è g·sin(10°)/k ≈ 2.3 celle/s per asse, ≈ 3.3 in diagonale con entrambe le inclinazioni al massimo: a 60 fps sono ≈ 0.055 celle per frame, e anche nel frame più lungo ammesso (0.1 s) ≈ 0.33 celle, meno del raggio della buca (0.35).
- **Ripartenza da fermi.** Dopo una caduta anche l'inclinazione torna a zero: con il tasto ancora premuto la tavola si riinclina gradualmente invece di lanciare subito la biglia. Il timer della specifica (che continua dopo la caduta) arriva con la tappa 10.
- **Stato della partita in `game`.** `Session` raccoglie ciò che prima era sparso in `main`, così le regole si provano con CTest senza finestra; `main` passa l'input già convertito in coordinate della tavola e legge lo stato per disegnarlo. *Concetto del corso:* separazione fra logica e resa; la biglia resta figlia della tavola nella gerarchia di trasformazioni.
- **Fine partita provvisoria.** Dopo l'ultimo arrivo `update` non fa più nulla (`finished()`), invece di chiamare `advance` su una biglia già arrivata. La tappa 10 la sostituirà con lo stato `Completed`, insieme a pausa e timer.

## 5. Problemi incontrati
- Nessun problema rilevante: i test sono stati scritti prima dell'implementazione e la prima esecuzione è fallita in collegamento (funzioni mancanti), poi tutti superati.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: guidando la biglia in una buca nera, appena il centro entra nel quadrato scuro la biglia ricompare ferma sulla partenza e la tavola torna piana; passandoci accanto senza entrare con il centro non cade. Sul quadrato verde dell'arrivo la biglia si ferma, il log scrive «arrivo raggiunto: partita completata» e i tasti non la muovono più. `R` riporta la biglia alla partenza in qualunque momento della partita in corso.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 9/9 test superati (9 casi in `test_session`);
- prova visiva superata: caduta nelle buche con ripartenza da fermi, nessuna caduta sfiorandole, arrivo che ferma la partita, `R` che riporta alla partenza.

## 7. Codice esterno o riusato e uso dell'AI
- Regole, sessione, test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa.
