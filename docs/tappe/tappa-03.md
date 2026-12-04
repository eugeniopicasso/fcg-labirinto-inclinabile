# Tappa 03: camera

## 1. Obiettivo
Sostituire la vista fissa con una camera che orbita attorno al centro della tavola: rotazione con il mouse, zoom con la rotella, proiezione prospettica corretta quando la finestra cambia dimensione o viene ridotta a icona.

## 2. Cosa è stato implementato
- `render::Camera` (`src/render/camera.*`): yaw, pitch e distanza; `orbit` e `zoom` con i limiti (pitch in [15°, 85°], distanza in [8, 40]); `view`, `projection` e `position` (l'occhio nel mondo, servirà alla luce speculare nella tappa 04).
- `render::aspectRatio`: proporzioni della finestra, 1 se una dimensione è zero.
- Libreria `camera` (solo GLM), separata da `render`, così il test non richiede un contesto OpenGL.
- `main.cpp`: trascinamento col tasto sinistro, rotella, `glViewport` all'avvio e a ogni `Resized`; la perdita del focus interrompe il trascinamento. Scena di prova: tavola 12 x 9, pilastro nell'angolo (+X, −Z), sfera sul lato +Z.
- Test `test_camera`: valori iniziali, limiti del pitch e della distanza, yaw riportato in [0°, 360°), vista che porta l'occhio nell'origine e il centro della tavola sull'asse −Z, proiezione finita con aspect nullo, negativo, infinito o NaN.

## 3. Cosa è cambiato rispetto alla tappa precedente
`git diff --stat Stage_02`.
- **Aggiunti:** `src/render/camera.{hpp,cpp}`, `tests/test_camera.cpp`, questo recap.
- **Modificati:** `CMakeLists.txt` (libreria `camera`, test), `src/main.cpp` (camera ed eventi del mouse al posto della vista fissa e della rotazione automatica), README, relazione.
- **Comportamento:** la scena non ruota più da sola; la si guarda da dove si vuole con il mouse.

## 4. Scelte tecniche
- **Orbita in coordinate sferiche.** L'occhio sta a `distance * (cos p sin y, sin p, cos p cos y)`. Due angoli bastano perché la camera guarda sempre il centro e non deve rollare; con la trackball del laboratorio la scena potrebbe finire capovolta o sotto il pavimento. *Concetto del corso:* camera, trasformazione di vista.
- **Vista come composizione di trasformazioni**, come in `03_multimeshes.cc` (`v = tz * r`): `T(0, 0, −d) · Rx(pitch) · Ry(−yaw)`. È l'inversa del moto della camera: si ruota il mondo in senso opposto e lo si allontana lungo −Z, dove guarda la camera in OpenGL. Il test verifica che l'occhio finisca nell'origine e il centro della tavola in (0, 0, −d). *Concetto del corso:* composizione di matrici, ordine di applicazione da destra a sinistra.
- **Proiezione prospettica** con `glm::perspective` (FOV verticale 45°, near 0.5, far 100): stessa matrice che il laboratorio scrive a mano dalla distanza focale. Near non troppo piccolo per non sprecare la precisione dello z-buffer. *Concetto del corso:* proiezione prospettica, frustum, depth buffer.
- **Limiti del pitch** in [15°, 85°]: sotto 15° la tavola si vedrebbe di taglio (e si andrebbe sotto il pavimento), a 90° la direzione di vista diventerebbe parallela all'asse Y e la rotazione di yaw perderebbe senso.
- **Zoom moltiplicativo** (×0.9 per scatto): lo stesso scatto dà lo stesso effetto percepito da vicino e da lontano. I trackpad di macOS danno scatti frazionari, gestiti dalla potenza.
- **Aspect non valido sostituito da 1** sia in `aspectRatio` (altezza zero, finestra ridotta a icona) sia in `projection` (difesa in profondità contro infinito e NaN). La condizione `!(aspect > 0)` è vera anche per NaN.
- **Yaw riportato in [0°, 360°)**: girando a lungo nello stesso verso il valore non cresce senza limite.

## 5. Problemi incontrati
- Nella scena di prova le scale erano state calcolate per un cubo di lato 2: il cubo OFF ha lato 1 (da −0.5 a 0.5), quindi la scala è direttamente la dimensione voluta.
- Il rilascio del tasto fuori dalla finestra non genera `MouseButtonReleased`: il trascinamento si interrompe anche con `FocusLost`.

## 6. Come provarla
```bash
cmake -B build -D CMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure
./build/labirinto
```
Risultato atteso: la tavola vista dall'alto con un'inclinazione di 50°, il pilastro in fondo a destra e la sfera sul bordo vicino. Il trascinamento orizzontale fa girare la scena attorno al centro, quello verticale cambia l'elevazione senza mai andare sotto la tavola né in verticale; la rotella avvicina e allontana entro i limiti. Ridimensionando la finestra le proporzioni restano corrette; riducendola a icona e riaprendola non succede nulla di strano.

Esito su macOS (Apple M3 Pro, AppleClang 21, CMake 4.5.1):
- build con warning trattati come errori: nessun warning nei sorgenti del progetto;
- `ctest`: 4/4 test superati;
- prova visiva superata: rotazione, limiti del pitch, zoom, ridimensionamento, riduzione a icona e rilascio del tasto fuori dalla finestra.

## 7. Codice esterno o riusato e uso dell'AI
- La composizione della vista riprende la classe `Camera` di `03_multimeshes.cc` (laboratorio 07); la gestione degli eventi del mouse segue gli esempi d'aula `main_event_*.cpp`.
- Il resto del codice, i test e questa documentazione sono stati scritti con un assistente AI (Claude) e rivisti dal titolare.
