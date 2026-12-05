# Tappa 11: modelli di shading

## 1. Obiettivo
Confrontare i tre modelli di shading visti nel corso (flat, Gouraud, Phong) sulla stessa scena, con la stessa luce e gli stessi materiali, passando dall'uno all'altro con i tasti `1`, `2`, `3`.

## 2. Cosa è stato implementato
- `resources/shaders/flat.{vert,frag}`: il vertex shader passa solo la posizione nel mondo; il fragment shader ricava la normale del triangolo con `normalize(cross(dFdx(p), dFdy(p)))` e applica lo stesso modello di illuminazione di `phong.frag` (ambientale, Lambert, speculare di Phong).
- `resources/shaders/gouraud.{vert,frag}`: tutta l'illuminazione nel vertex shader, nello spazio del mondo; il fragment shader scrive il colore interpolato.
- `src/main.cpp`: i tre programmi (`std::array<render::Shader, 3>`) si compilano all'avvio; la luce si invia a ciascuno; vista, proiezione e posizione della camera solo al programma attivo. Tasti `1`, `2`, `3` (`shadingForKey`), Phong predefinito. Il titolo termina con il nome del modello, per esempio `Labirinto - Livello 1/3 - 00:12 - In gioco - Phong`.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_10`.
- **Aggiunti:** `resources/shaders/flat.{vert,frag}`, `resources/shaders/gouraud.{vert,frag}`, questo recap.
- **Modificati:** `src/main.cpp`, README (stato, tasti), relazione (indice, codice dal corso).
- **Rimossi:** nessuno.
- **Comportamento:** con `1` la sfera mostra le facce dell'icosfera; con `2` è liscia ma il riflesso speculare è sbiadito e segue i vertici; con `3` (all'avvio) liscia con riflesso netto. Il titolo indica il modello attivo.

## 4. Scelte tecniche
- **Stessa interfaccia di uniform nei tre programmi.** `model`, `view`, `projection`, `normal_matrix`, `light.*`, `camera_position`, `color`: `Scene` e `drawObject` non cambiano, cambia solo il programma attivo. Uno uniform che un programma non usa (per esempio `normal_matrix` nel flat) ha location −1 e OpenGL ignora la chiamata `glUniform*` senza errore.
- **Uniform per programma.** Gli uniform sono stato del singolo programma: la luce, costante, si invia una volta a ciascuno; le matrici, che cambiano a ogni frame, solo a quello che disegna.
- **Flat con le derivate (corso, laboratorio 07).** Dentro un triangolo la posizione varia linearmente, quindi `dFdx` e `dFdy` sono due vettori sul suo piano e il loro prodotto vettoriale è la normale, uguale in tutti i frammenti. Non servono vertici duplicati né normali per faccia nella mesh. L'ordine `(dx, dy)` la orienta verso la camera sulle facce anteriori, perché la y della finestra cresce verso l'alto.
- **Gouraud.** L'illuminazione si valuta solo nei vertici (meno calcoli) e si interpola il colore. Il riflesso speculare, più piccolo di un triangolo dell'icosfera, si perde o si spalma sui vertici vicini: è il limite che Phong risolve interpolando la normale.
- **Il cubo non cambia.** `cube.off` ha 24 vertici con normali per faccia, quindi muri e pavimento sono già piatti con tutti e tre i modelli (a parte la speculare di Gouraud, interpolata tra i quattro vertici di una faccia). La differenza si osserva sulla sfera.
- **Tutti compilati all'avvio.** Un errore di compilazione in uno qualunque dei sei file ferma subito il programma con il messaggio nel log; il cambio di modello in gioco non ha ritardi.
- **Codice ripetuto.** GLSL 4.10 non ha `#include`: il calcolo della luce compare in tre file. È stato lasciato identico per rendere il confronto equo.

## 5. Problemi incontrati
Nessuno: build e test senza errori al primo tentativo.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: il titolo finisce con `Phong`. Avvicinando la camera alla sfera (rotella), `1` mostra triangoli a tinta unita e il titolo dice `Flat`; `2` rende la sfera liscia ma con il riflesso bianco debole o a macchie, `Gouraud`; `3` torna al riflesso netto. Muri e pavimento restano uguali, tranne il riflesso sulle facce larghe con Gouraud. Il gioco continua normalmente con qualunque modello.

Esito su macOS (Apple M3 Pro, AppleClang, CMake 4.5.1):
- build senza warning nei sorgenti del progetto;
- `ctest`: 9/9 test superati;
- i sei shader compilano all'avvio (nessun errore nel log);
- prova visiva superata: facce visibili con flat, riflesso sbiadito con Gouraud, riflesso netto con Phong, titolo aggiornato, gioco invariato con tutti e tre i modelli.

## 7. Codice esterno o riusato e uso dell'AI
- `flat.*` e `gouraud.*` derivano da `shader_flat.*` e `shader_gouraud.*` del laboratorio 07 (vedi la relazione), adattati alla luce direzionale e agli uniform del progetto.
- Gli shader, le modifiche a `main.cpp` e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare.
