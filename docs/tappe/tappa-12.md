# Tappa 12: rifinitura

## 1. Obiettivo
Chiudere il progetto: valori di gioco confermati, commenti e documentazione rivisti, ogni tappa verificata da un clone pulito, revisione finale del codice.

## 2. Cosa è stato implementato
- Revisione dei commenti: tolti i riferimenti alle tappe (`scene.hpp`, `level.hpp`), che invecchiano quando il codice è letto come prodotto finito.
- README: stato finale. Relazione: riga della tappa 12 nell'indice.
- Verifica di tutte le tappe con `./stages.sh all` su un clone pulito del repository.
- Revisione del codice delle tappe 09-12 da parte di un revisore indipendente (un secondo assistente AI senza il contesto della sessione); esito al punto 5.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_11`.
- **Aggiunti:** questo recap.
- **Modificati:** `src/main.cpp` (ripetizione dei tasti disattivata), `src/render/scene.hpp`, `src/game/level.hpp`, `src/game/collision.cpp` (solo commenti), `docs/design.md` (stato e punti aperti chiusi), `docs/tappe/tappa-09.md` (velocità limite corretta), README, relazione.
- **Rimossi:** nessuno.
- **Comportamento:** tenendo premuto `P` la pausa cambia una volta sola; il resto è invariato.

## 4. Scelte tecniche
- **Valori di gioco.** Restano quelli iniziali del piano (`kBallRadius 0.3`, `kGravity 20`, `kFriction 1.5`, `kRestitution 0.4`, `kMaxTilt 10°`, `kTiltSpeed 30°/s`, raggi di buca e arrivo 0.35): nelle prove visive delle tappe 08-11 la biglia risponde in modo controllabile, i tre livelli sono completabili e le buche si evitano con attenzione ma senza frustrazione.
- **Clone pulito.** `stages.sh` esporta ogni tag in una cartella a sé e la compila da zero: è la prova che ogni tappa è autosufficiente (niente file non versionati, niente percorsi assoluti, dipendenze scaricate da CMake).

## 5. Problemi incontrati
La revisione indipendente delle tappe 09-12 non ha trovato errori critici. Correzioni fatte:
- **Pausa che lampeggia.** SFML ripete l'evento `KeyPressed` finché un tasto resta premuto (ripetizione attiva per impostazione predefinita): tenendo premuto `P` la pausa si alternava a ogni ripetizione. Soluzione: `window.setKeyRepeatEnabled(false)`. L'inclinazione non cambia, perché `HeldKeys` registra pressione e rilascio, non le ripetizioni.
- **Velocità limite nel recap 09.** Il valore 2.4 celle/s valeva per un asse solo; in diagonale si arriva a circa 3.3 celle/s. La conclusione (una verifica di buche e arrivo per frame basta) resta valida: anche nel frame più lungo ammesso la biglia percorre meno del raggio della buca.
- **`docs/design.md`.** Stato aggiornato ad «approvato» e punti aperti chiusi.

Le tre osservazioni minori rimaste dalla revisione sono state chiuse subito dopo: `test_level` richiede esattamente tre livelli e verifica con una ricerca in ampiezza (quattro direzioni, senza muri né buche) che l'arrivo sia raggiungibile dalla partenza; `Session::update` ignora un `dt` nullo, negativo o non numerico e lo tronca a `kMaxFrame` anche per tempo e inclinazione, senza affidarsi a `main` (nuovo caso `testAbnormalDt` in `test_session`); la sezione Struttura del README cita la scena.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
./stages.sh all
```
Risultato atteso: il gioco si comporta come nella tappa 11; `stages.sh all` esporta e compila tutte le tappe senza errori.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto; `ctest`: 9/9 test superati;
- `./stages.sh all` su un clone pulito: le tappe da `Stage_01` a `Stage_11` esportate e compilate da sole senza errori; la tappa 12 coincide con `main`, compilata e provata sopra;
- prova visiva superata: tenendo premuto `P` la pausa cambia una volta sola, inclinazione, livelli, `R`, shading ed `Esc` come nella tappa 11, risorse trovate anche lanciando il gioco da un'altra cartella.

## 7. Codice esterno o riusato e uso dell'AI
Nessun codice nuovo. Le modifiche e questa documentazione sono state scritte con un assistente AI (Claude) e riviste dal titolare.
