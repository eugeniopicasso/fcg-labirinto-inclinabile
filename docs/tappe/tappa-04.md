# Tappa 04: illuminazione Phong

## 1. Obiettivo
Sostituire il colore dalle normali con un'illuminazione vera: modello di Phong (ambientale, diffusa, speculare) calcolato per frammento, con una luce direzionale fissa nel mondo, così le facce restano illuminate in modo coerente comunque si giri la camera.

## 2. Cosa è stato implementato
- `resources/shaders/phong.{vert,frag}`: il vertex shader porta posizione e normale nello spazio del mondo; il fragment shader calcola le tre componenti di Phong per ogni pixel.
- Luce direzionale (`light.direction`, `light.color`, `light.ambient`) inviata una volta all'avvio; `view`, `projection` e `camera_position` a ogni frame; `model`, `normal_matrix` e `color` per ogni oggetto.
- `Shader::set` per `glm::mat3`, usata dalla matrice normale.
- `drawObject` in `main.cpp`: imposta modello, matrice normale e colore, poi disegna.
- `cube.off` con 24 vertici (4 per faccia) invece di 8: ogni faccia ha le proprie normali e gli spigoli restano netti.
- `test_off`: il cubo delle risorse ha 24 vertici, 12 triangoli, normali uscenti e parallele a un asse.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_03`.
- **Aggiunti:** `resources/shaders/phong.{vert,frag}`, questo recap.
- **Rimossi:** `resources/shaders/basic.{vert,frag}` (colore dalle normali, serviva solo a controllare le mesh).
- **Modificati:** `resources/meshes/cube.off`, `src/render/shader.{hpp,cpp}`, `src/main.cpp`, `tests/test_off.cpp`, README, relazione.
- **Comportamento:** gli oggetti hanno un colore proprio, chiaro sulle facce rivolte alla luce e scuro sulle altre, con un riflesso bianco che si sposta quando si muove la camera.

## 4. Scelte tecniche
- **Phong per frammento** (shading di Phong, non di Gouraud): le normali interpolate si rinormalizzano nel fragment shader e l'illuminazione si calcola per pixel; il riflesso speculare sulla sfera resta tondo e non segue i triangoli. *Concetto del corso:* modello di illuminazione di Phong, shading di Phong.
- **Calcolo nello spazio del mondo**, come `shader_phong.*` del laboratorio 07: la luce e la posizione della camera sono già lì, nessuna conversione.
- **Luce direzionale** invece della luce puntiforme del laboratorio: la direzione è la stessa in ogni punto, quindi la tavola è illuminata in modo uniforme ovunque. È solidale al mondo, non alla camera: girando la vista una faccia in ombra resta in ombra. *Concetto del corso:* sorgenti di luce direzionali e puntiformi.
- **Matrice normale** = inversa trasposta della parte 3x3 della matrice di modello. Con una scalatura non uniforme (la tavola 12 x 0.4 x 9, i futuri muri) la matrice di modello inclinerebbe le normali; l'inversa trasposta le mantiene perpendicolari alle superfici. Si calcola sulla CPU una volta per oggetto con `glm::inverseTranspose`, come il `tr_inv_model` del laboratorio, invece di invertire una matrice per ogni vertice. *Concetto del corso:* trasformazione delle normali.
- **Speculare solo sulle facce illuminate** (`diffuseFactor > 0`): con una luce che arriva da dietro la superficie, il vettore riflesso può comunque puntare verso l'occhio e darebbe un riflesso su una faccia in ombra. Il laboratorio non ha questo controllo.
- **Cubo a 24 vertici.** Le normali per vertice sono la media delle facce adiacenti: con 8 vertici condivisi ogni normale punta in diagonale e il cubo sembra arrotondato. Duplicando i vertici per faccia, ogni normale è quella della faccia.
- **Materiale semplice:** il colore dell'oggetto fa da coefficiente ambientale e diffusivo; speculare bianco (0.4) ed esponente 32 uguali per tutti, come costanti nello shader.

## 5. Problemi incontrati
- Il parser OFF, come `mesh.hh`, accetta commenti solo prima dei contatori: i commenti tra i vertici del nuovo cubo facevano fallire la lettura. La legenda delle facce è stata spostata nell'intestazione del file, senza cambiare il parser.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: tavola color legno, pilastro azzurro e sfera rossa. La faccia superiore della tavola è chiara, le facce laterali rivolte verso +X e +Z più chiare di quelle opposte. Girando la camera le facce chiare e scure non cambiano; il riflesso bianco sulla sfera si sposta con il punto di vista. Gli spigoli del pilastro sono netti.

Esito su macOS (Apple M3 Pro, AppleClang 21, CMake 4.5.1):
- build con warning trattati come errori: nessun warning nei sorgenti del progetto;
- `ctest`: 4/4 test superati;
- avvio da un'altra cartella: shader compilati, nessun errore nel log;
- prova visiva superata: colori, facce chiare e scure stabili girando la camera, riflesso sulla sfera che segue la vista, spigoli netti.

## 7. Codice esterno o riusato e uso dell'AI
- Gli shader derivano da `shader_phong.vert` e `shader_phong.frag` del laboratorio 07 (`07_modelling_stages`): stessa struttura e stesse formule; la luce puntiforme è diventata direzionale, il materiale è ridotto a un colore e lo speculare è limitato alle facce illuminate.
- Il resto del codice, i test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare.
