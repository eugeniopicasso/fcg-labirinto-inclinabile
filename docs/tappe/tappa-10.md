# Tappa 10: partita completa

## 1. Obiettivo
Completare la partita come la descrive la specifica: tre livelli in sequenza, un tempo totale che continua dopo le cadute, la pausa con `P` e il titolo della finestra con livello, tempo e stato.

## 2. Cosa è stato implementato
- `src/game/session.{hpp,cpp}`: `enum class Status { Playing, Paused, Completed }` prende il posto di `finished()`. Nuovi metodi `togglePause()`, `levelIndex()`, `levelCount()`, `elapsedSeconds()`, `status()`. `update` avanza solo in `Playing`, e lì somma `dt` al tempo. `restartLevel()` (tasto `R`) non tocca tempo e pausa; a partita completata ricomincia da capo (primo livello, tempo zero). Il riposizionamento della biglia è ora il metodo privato `resetBall()`, usato da caduta, cambio di livello e `R`.
- Funzioni libere `formatTime(seconds)` (`mm:ss`, secondi troncati, minuti oltre 59) e `windowTitle(session)`, per esempio `Labirinto - Livello 1/3 - 00:12 - In gioco`.
- `resources/levels/level2.txt` (15x11, 3 buche) e `level3.txt` (17x12, 6 buche), più grandi del primo, con buche accanto al percorso e nei vicoli ciechi.
- `src/main.cpp`: carica i tre livelli in ordine, tasto `P` per la pausa, titolo aggiornato solo quando il testo cambia, log con il tempo finale a partita completata.
- `tests/test_session.cpp` (15 casi): ai 9 della tappa 09, adattati a `status()`, si aggiungono l'ultimo arrivo che porta a `Completed` e ferma biglia, inclinazione e tempo; `R` dopo il completamento; la pausa che congela tutto e la ripresa; il tempo totale che sopravvive a `R` e alle cadute; `formatTime`; `windowTitle` nei tre stati.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_09`.
- **Aggiunti:** `resources/levels/level2.txt`, `resources/levels/level3.txt`, questo recap.
- **Modificati:** `src/game/session.{hpp,cpp}`, `src/main.cpp`, `tests/test_session.cpp`, README (stato, tasti `P` e `R`), relazione.
- **Rimossi:** `Session::finished()`, sostituito da `status()`.
- **Comportamento:** dopo il primo livello si passa al secondo e al terzo; il titolo mostra livello, tempo e stato; `P` mette in pausa; a partita completata `R` ricomincia dal primo livello.

## 4. Scelte tecniche
- **Una macchina a stati esplicita.** Tre stati con transizioni chiare (`P`: Playing ↔ Paused; ultimo arrivo: → Completed; `R` da Completed: → Playing) al posto di più booleani che potrebbero contraddirsi. `update` ha una sola guardia all'inizio: fuori da `Playing` nulla cambia, nemmeno il tempo.
- **Tempo come somma dei `dt`.** Il tempo della partita è la somma dei passi di `update`, non un orologio di sistema: si ferma da solo in pausa e a fine partita, ed è testabile senza attese reali. Usa lo stesso `dt` troncato a `kMaxFrame` della fisica, quindi dopo un blocco lungo della finestra il tempo avanza al più di 0.1 s, come la biglia.
- **Titolo calcolato in `game`.** `windowTitle` non dipende da SFML ed è provata da CTest; `main` la passa a `setTitle` solo quando il testo cambia (circa una volta al secondo), invece di chiamare il sistema di finestre a ogni frame. Il testo è solo ASCII, così la conversione in `sf::String` non dipende dalla codifica locale.
- **`R` in pausa.** Ricomincia il livello e lascia la pausa attiva: l'utente riprende con `P` quando vuole.
- **Livelli verificati.** Ogni livello è stato controllato con una ricerca in ampiezza sulla griglia: esiste un percorso dalla partenza all'arrivo che non passa su buche (nella prima versione due buche chiudevano l'unico corridoio e sono state spostate).

## 5. Problemi incontrati
- Nella prima stesura dei livelli 2 e 3 una buca occupava l'unico passaggio verso l'arrivo, rendendo il livello impossibile. Trovato con la ricerca in ampiezza prima di giocarli; le buche sono state spostate in vicoli ciechi.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: il titolo parte da `Labirinto - Livello 1/3 - 00:00 - In gioco` e il tempo cresce; cadendo in una buca o premendo `R` il tempo continua. `P` congela biglia, tavola e tempo e il titolo dice `In pausa`; di nuovo `P` riprende. Sull'arrivo del primo livello compare il secondo, poi il terzo; dopo il terzo il titolo dice `Completato`, il tempo si ferma e `R` riparte dal livello 1 con tempo zero.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 9/9 test superati (15 casi in `test_session`);
- prova visiva superata: tre livelli in sequenza, tempo che continua dopo cadute e `R`, pausa con `P`, titolo nei tre stati, partita completata in 01:14 e ripartenza da capo con `R`.

## 7. Codice esterno o riusato e uso dell'AI
- Stato della partita, livelli 2 e 3, test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa.
