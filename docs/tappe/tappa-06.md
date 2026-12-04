# Tappa 06: biglia e inclinazione

## 1. Obiettivo
Mettere la biglia sulla partenza e inclinare la tavola con la tastiera, gradualmente e rispetto alla vista, come radice della gerarchia di trasformazioni: pavimento, muri, buche, arrivo e biglia si inclinano insieme.

## 2. Cosa è stato implementato
- `src/game/tilt.{hpp,cpp}` (libreria `game`): `struct Tilt` (radianti, coordinate della tavola), `kMaxTilt` 10°, `kTiltSpeed` 30°/s, `approachTilt` (avvicina l'inclinazione al bersaglio a velocità costante, senza superarlo né superare il massimo), `boardTransform` (rotazione di −`tilt.x` attorno a Z e di +`tilt.y` attorno a X).
- `src/input/controls.{hpp,cpp}` (nuova libreria `input`, solo GLM): `viewRelativeDirection` converte la direzione sullo schermo (x destra, y avanti) in una direzione sulla tavola secondo lo yaw della camera.
- `src/game/ball.hpp`: per ora solo `kBallRadius` (0.3); la tappa 07 aggiunge stato e moto.
- `src/main.cpp`: `HeldKeys` segue frecce e WASD con `KeyPressed`/`KeyReleased` e si azzera con `FocusLost`; a ogni frame `dt` da `sf::Clock`, direzione relativa alla vista, `approachTilt`, `boardTransform`; la sfera (icosfera di raggio 1 scalata a 0.3) è disegnata sulla partenza con la stessa catena di matrici della scena.
- `tests/test_tilt.cpp`: direzioni a yaw 0 e 90, crescita graduale, limite di 10° anche tenendo premuto a lungo, con un frame lunghissimo e con input fuori da [−1, 1], ritorno graduale a zero, verso delle due rotazioni, centro della tavola fermo.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_05`.
- **Aggiunti:** `src/game/tilt.{hpp,cpp}`, `src/game/ball.hpp`, `src/input/controls.{hpp,cpp}`, `tests/test_tilt.cpp`, questo recap.
- **Modificati:** `CMakeLists.txt` (`tilt.cpp` in `game`, libreria `input`, test `test_tilt`), `src/main.cpp` (tasti, focus, inclinazione, biglia), `src/render/scene.cpp` (solo un commento), README, relazione.
- **Comportamento:** compare la biglia sulla partenza; frecce e WASD inclinano la tavola fino a 10°, al rilascio torna piana. La biglia non si muove ancora (tappa 07).

## 4. Scelte tecniche
- **Inclinazione come radice della gerarchia.** `boardTransform(tilt)` precede `boardToLocal` e la matrice di ogni elemento: basta cambiare una matrice perché tutto ruoti attorno al centro della tavola. La biglia usa la stessa catena, quindi resta appoggiata al pavimento anche inclinato. *Concetto del corso:* composizione di trasformazioni, gerarchie (slide 04).
- **Verso delle rotazioni.** Ruotare di un angolo positivo attorno a Z porta +X verso +Y; per abbassare il lato +X serve −`tilt.x`. Ruotare di un angolo positivo attorno a X porta +Z verso −Y, quindi +`tilt.y` abbassa già il lato +Z. Con angoli di 10° l'ordine delle due rotazioni non si nota.
- **Velocità costante in secondi.** L'inclinazione varia di al più `kTiltSpeed * dt` per frame, con `dt` misurato: stessa risposta a 60 o 120 Hz. Il bersaglio è limitato, quindi nemmeno un frame lunghissimo supera i 10°.
- **Comandi relativi alla vista.** Con yaw 0 la camera sta su +Z e guarda verso −Z, quindi "avanti" sulla tavola è (0, −1) e "destra" (1, 0); girando la camera di yaw attorno a Y questi due vettori ruotano dello stesso angolo: avanti = (−sin ψ, −cos ψ), destra = (cos ψ, −sin ψ). *Concetto del corso:* rotazione nel piano, sistema di riferimento della camera.
- **Tasti seguiti con gli eventi, non interrogati.** Lo stato si aggiorna con `KeyPressed`/`KeyReleased` sugli scancode (posizione fisica: WASD funziona con qualunque layout). Alla perdita del focus il rilascio non arriverebbe: `FocusLost` azzera i tasti e la tavola torna piana (caso 5 del piano).
- **Logica senza grafica.** `Tilt` e `viewRelativeDirection` usano solo GLM: si provano senza finestra; `main` traduce soltanto gli eventi SFML.

## 5. Problemi incontrati
- Nel ciclo degli eventi un tasto premuto andava a `Esc` oppure alla camera, mai a entrambi: con l'input da tastiera uno stesso evento (per esempio `FocusLost`) deve arrivare sia ai tasti sia alla camera. Il ciclo ora passa ogni evento a entrambi i gestori.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: biglia chiara sulla cella di partenza. Tenendo premuta la freccia su (o W) il lato lontano dall'osservatore si abbassa gradualmente fino a circa 10° e si ferma; al rilascio la tavola torna piana. Destra abbassa il lato destro dello schermo. Girando la camera di circa 90° i comandi restano relativi alla vista. Tenendo premuto un tasto e passando a un'altra finestra (Cmd+Tab) la tavola torna piana. Biglia, muri e marcatori si inclinano insieme.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 6/6 test superati;
- avvio senza errori nel log;
- prova visiva superata: inclinazione graduale fino a circa 10°, ritorno al piano, comandi relativi alla vista, tavola piana dopo la perdita del focus.

## 7. Codice esterno o riusato e uso dell'AI
- Inclinazione, controlli, test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare. Nessun codice dei laboratori è stato copiato in questa tappa: le rotazioni usano `glm::rotate` come nei laboratori; la sfera è l'icosfera generata alla tappa 02.
