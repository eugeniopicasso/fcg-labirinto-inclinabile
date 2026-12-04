# Tappa 08: collisioni

## 1. Obiettivo
Far urtare la biglia contro i muri del labirinto: rimbalzo smorzato, scorrimento lungo le pareti e nessun attraversamento, neppure quando un frame dura molto (finestra trascinata).

## 2. Cosa è stato implementato
- `src/game/collision.{hpp,cpp}` (libreria `game`): costanti `kRestitution` 0.4, `kMaxStep` 1/120 s, `kMaxFrame` 0.1 s.
  - `resolveWalls(ball, level)`: per le celle muro fra le 9 attorno al centro calcola il punto del quadrato più vicino al centro (cerchio contro rettangolo); se è più vicino del raggio, sposta la biglia fuori lungo la normale e riflette la componente normale della velocità diretta verso il muro, ridotta di `kRestitution`. I muri si trattano dal più vicino al più lontano.
  - `advance(ball, tilt, level, dt)`: ignora un `dt` nullo, negativo o non finito, limita `dt` a `kMaxFrame` e lo divide in sotto-passi `stepBall` + `resolveWalls`, ciascuno lungo al più `kMaxStep` e tale che la biglia percorra meno di mezzo raggio.
- `src/main.cpp`: il ciclo chiama `advance` al posto di `stepBall`; rimossa `keepInsideBorder`. Il `dt` del frame è troncato a `kMaxFrame` anche per l'inclinazione.
- `tests/test_collision.cpp`, su un livello 7x5 con un pilastro isolato: urto frontale (fuori dal muro, velocità invertita e ridotta), biglia che compenetra ma si allontana (solo spinta), urto sullo spigolo (normale diagonale), scorrimento al confine fra due celle muro (nessuna deviazione laterale), rotolamento lungo una parete con `advance`, `dt = 2` troncato a 0.1 s, biglie velocissime (fino a 200 celle/s) con `dt = 2` che non entrano né oltrepassano alcun muro, angolo concavo (due muri insieme), centro dentro un muro (esce verso il pavimento), `dt` nullo, negativo, NaN o infinito (biglia invariata).

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_07`.
- **Aggiunti:** `src/game/collision.{hpp,cpp}`, `tests/test_collision.cpp`, questo recap.
- **Modificati:** `CMakeLists.txt` (`collision.cpp` in `game`, test `test_collision`), `src/main.cpp` (`advance`, tolto il limite provvisorio), `src/game/ball.hpp` (commento), README, relazione.
- **Comportamento:** la biglia rimbalza contro tutti i muri, anche quelli interni, e vi scorre lungo; prima si fermava solo al bordo e attraversava i muri interni.

## 4. Scelte tecniche
- **Cerchio contro quadrato.** Il punto del quadrato più vicino al centro si ottiene con un `clamp` della posizione fra gli angoli della cella; la distanza da quel punto decide il contatto e la direzione `centro − punto` è la normale. Lo stesso calcolo vale per le facce (normale perpendicolare) e per gli spigoli (normale diagonale), senza casi separati. *Concetto del corso:* geometria vettoriale con GLM (prodotto scalare, normalizzazione, proiezione sulla normale).
- **Urto smorzato.** La velocità si scompone in normale `(v·n)n` e tangente; solo la normale, se va verso il muro, si inverte e si moltiplica per `kRestitution`: `v −= (1 + e)(v·n)n`. La tangente resta, così la biglia scorre lungo le pareti. Se la biglia si sta già allontanando si corregge solo la posizione.
- **Prima il muro più vicino.** Lungo una parete fatta di più celle, la biglia vicina al confine fra due celle tocca la faccia di una e lo spigolo dell'altra. Trattando prima la faccia (più vicina) la biglia esce perpendicolarmente e lo spigolo non la tocca più; nell'ordine opposto lo spigolo la spingerebbe di lato (il "gradino fantasma"). Il test di scorrimento fallisce se si toglie l'ordinamento.
- **Sotto-passi.** L'integrazione e le collisioni si fanno a passi brevi: almeno `dt / kMaxStep` passi e almeno tanti da percorrere al più mezzo raggio ciascuno. Il centro non entra mai in un muro, quindi non può uscire dalla parte opposta (tunneling). In partita la biglia non supera circa 2.4 celle/s (velocità limite g·sin 10° / k) e decide `kMaxStep`: il limite sullo spazio è una difesa per velocità più alte, non una necessità. Un tetto di 10000 passi protegge da velocità assurde. Il frame è prima troncato a 0.1 s, anche per l'inclinazione: dopo una pausa lunga il gioco rallenta invece di saltare in avanti. Un `dt` non valido si scarta prima di contare i passi, perché convertire un NaN in `int` è comportamento indefinito. *Concetto del corso:* animazione dipendente da `dt`.
- **Centro dentro un muro.** Se la distanza è nulla la normale non è definita: si esce dal lato più vicino fra quelli che danno su una cella libera, altrimenti la spinta porterebbe la biglia nel muro accanto. Con i sotto-passi non accade; resta come difesa per una biglia posta dentro un muro (per esempio quando riapparirà, dalla tappa 09).
- **Raggio minore di mezza cella.** Un `static_assert` lo verifica in compilazione: giustifica il controllo delle sole 9 celle vicine e garantisce che la biglia passi in un corridoio largo una cella.

## 5. Problemi incontrati
- La prima versione del test di rotolamento simulava solo 1/3 di secondo e si aspettava uno spostamento maggiore di quello fisicamente possibile (circa 0.09 celle con 5°): corretta la durata del test, non il codice.
- La revisione del codice (agente revisore, con 2 milioni di frame casuali senza compenetrazioni) ha segnalato solo problemi minori, corretti prima del merge: la difesa "centro dentro un muro" poteva spingere la biglia nel muro accanto; un `dt` NaN finiva in un cast indefinito; l'ipotesi sul raggio era solo un commento; la tolleranza di un test dipendeva da `kMaxStep`; l'inclinazione usava il `dt` non troncato. Ogni correzione ha un test, salvo quella in `main`.
- In CI GCC 15 (Ubuntu, con `-Werror`) segnalava `-Warray-bounds` su `std::sort` applicato ai primi `count` elementi di uno `std::array`: un falso allarme, perché `count` non supera 9 ma il compilatore non lo deduce. L'ordinamento è diventato un inserimento ordinato durante la raccolta dei muri (al più 9 elementi), senza `std::sort`; il test dello scorrimento fallisce ancora se si toglie l'ordine.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: inclinando la tavola la biglia rotola, rimbalza contro i muri (anche interni) perdendo velocità e scorre lungo le pareti; contro uno spigolo devia in diagonale. Trascinando la finestra per qualche secondo e rilasciandola, la biglia non attraversa nulla.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 8/8 test superati (10 casi in `test_collision`);
- avvio senza errori nel log;
- prova visiva superata: rimbalzo smorzato contro muri esterni e interni, scorrimento lungo le pareti, deviazione sugli spigoli, nessun attraversamento.

## 7. Codice esterno o riusato e uso dell'AI
- Collisioni, test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa.
