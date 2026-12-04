# Tappa 07: movimento

## 1. Obiettivo
Far rotolare la biglia sulla tavola inclinata: accelera verso il lato abbassato e rallenta per attrito, con un moto indipendente dalla frequenza dei frame.

## 2. Cosa è stato implementato
- `src/game/ball.{hpp,cpp}` (libreria `game`): `struct Ball` (posizione e velocità in coordinate della tavola), costanti `kGravity` 20 e `kFriction` 1.5 accanto a `kBallRadius`, `stepBall(ball, tilt, dt)` con accelerazione `kGravity·sin(tilt)` per asse, attrito esponenziale e integrazione di Eulero semi-implicita.
- `src/main.cpp`: la biglia parte dal centro della cella di partenza, a ogni frame `stepBall` con l'inclinazione corrente e il `dt` misurato; la sfera è disegnata in `ball.position`. `keepInsideBorder` (provvisoria) la ferma contro il lato interno dei muri di bordo finché mancano le collisioni.
- `tests/test_ball.cpp`: tavola piana e biglia ferma restano ferme; `tilt.x > 0` aumenta `position.x` senza deviare in y; `tilt.y > 0` aumenta `position.y`; inclinazione negativa va all'indietro; senza inclinazione la velocità diminuisce secondo `e^(−k·t)` senza cambiare verso; più inclinazione, più accelerazione.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_06`.
- **Aggiunti:** `src/game/ball.cpp`, `tests/test_ball.cpp`, questo recap.
- **Modificati:** `src/game/ball.hpp` (stato e moto), `CMakeLists.txt` (`ball.cpp` in `game`, test `test_ball`), `src/main.cpp` (aggiornamento e disegno della biglia, limite provvisorio al bordo), README, relazione.
- **Comportamento:** inclinando la tavola la biglia rotola e, rilasciati i tasti, rallenta fino a fermarsi. Attraversa ancora i muri interni (tappa 08).

## 4. Scelte tecniche
- **Gravità sul piano inclinato.** Su un piano inclinato di θ la componente della gravità lungo il piano vale g·sin θ. Le due inclinazioni si trattano come indipendenti per asse: con angoli fino a 10° l'errore è trascurabile. Il rotolamento non è simulato a parte: la costante `kGravity` è "effettiva" e si tara giocando.
- **Eulero semi-implicito.** Prima si aggiorna la velocità, poi la posizione con la velocità nuova. Costa quanto Eulero esplicito, ma conserva meglio l'energia ed è quello usato di solito nei giochi. *Concetto del corso:* animazione dipendente dal tempo trascorso, `dt` misurato a ogni frame.
- **Attrito esponenziale.** L'equazione dv/dt = −k·v ha soluzione v·e^(−k·dt): moltiplicare per questo fattore è esatto per qualunque `dt` e non inverte mai il verso, come invece farebbe `v -= k·v·dt` con `dt > 1/k`.
- **Logica senza grafica.** `Ball` e `stepBall` usano solo GLM e la standard library: si provano senza finestra. La biglia vive in 2D sulla tavola; la terza coordinata (quota pari al raggio) e l'inclinazione le aggiunge la catena di matrici della scena.
- **Limite provvisorio al bordo.** Senza collisioni la biglia uscirebbe dalla tavola e la prova sarebbe da riavviare a ogni caduta; poiché il bordo è sempre di muri, `keepInsideBorder` blocca posizione e velocità sull'asse che esce. Viene rimossa nella tappa 08.

## 5. Problemi incontrati
Nessun problema rilevante.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: la biglia parte ferma sulla cella di partenza. Inclinando la tavola rotola verso il lato abbassato, sempre più veloce; rilasciando i tasti la tavola torna piana e la biglia rallenta fino a fermarsi. Al bordo si ferma contro i muri esterni; i muri interni li attraversa ancora.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 7/7 test superati;
- avvio senza errori nel log;
- prova visiva superata: rotolamento verso il lato abbassato, rallentamento fino all'arresto, arresto ai muri di bordo.

## 7. Codice esterno o riusato e uso dell'AI
- Moto della biglia, test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa.
