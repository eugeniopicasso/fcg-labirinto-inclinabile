# Labirinto inclinabile: documento di design

Stato: approvato. Specifica iniziale, lasciata invariata; le decisioni prese durante lo sviluppo sono nei recap in `tappe/`.

## Obiettivo
Gioco 3D semplice: si inclina una tavola per guidare una biglia dalla partenza all'arrivo, evitando le buche. Progetto d'esame di Fondamenti di Computer Grafica, basato su quanto visto nel corso. Conta più un programma piccolo, funzionante e spiegabile che uno ricco.

## Non obiettivi
Audio, texture, ombre, menu grafici, testo sulla scena, motori fisici, editor di livelli, librerie aggiuntive, container di deploy (è un'applicazione desktop con finestra).

## Vincoli
- C++ e CMake, compilabile su Linux, macOS e Windows.
- SFML 3.0.2, OpenGL 4.1, glad, GLM 1.0.3 (versioni usate nei laboratori).
- Almeno 10 tappe, ognuna compilabile ed eseguibile, gestite con git tag e `stages.sh`.
- Repository git pubblico, `README.md` e relazione.
- Percorsi solo relativi; risorse nel repository, senza download da servizi esterni.
- La relazione dichiara le fonti e il codice non sviluppato autonomamente, compreso quello scritto con AI.

## Gioco
- Livelli: 3, uno per file di testo. `#` muro, `.` pavimento, `O` buca, `S` partenza, `G` arrivo.
- Buca: la biglia cade quando il suo centro entra nel raggio della buca. Si riparte dall'inizio del livello, tentativi illimitati, il timer continua.
- Arrivo: si passa al livello successivo.
- Titolo della finestra: livello, tempo, stato.

## Comandi
| Comando | Azione |
|---|---|
| Frecce / WASD | Inclinano la tavola, rispetto alla vista |
| Trascinamento del mouse | Ruota la camera (limite verticale sopra il pavimento) |
| Rotella | Zoom |
| `1` `2` `3` | Flat, Gouraud, Phong (predefinito) |
| `P` | Pausa |
| `R` | Ricomincia il livello |
| `Esc` | Esce |

L'inclinazione cresce gradualmente fino a un massimo (indicativamente 10°, da tarare) e torna a zero al rilascio.

## Architettura
- `game`: livelli, movimento, collisioni, stato della partita. Nessuna dipendenza da SFML o OpenGL, quindi testabile.
- `render`: shader, mesh OFF, camera, luci, scena. La tavola è il nodo padre di pavimento, muri, buche, arrivo e biglia.
- `input`: traduce gli eventi in comandi per `game` e per la camera.
- `core`: logger basato sulla standard library e funzioni condivise.

La fisica si calcola nel sistema di riferimento della tavola, in 2D: accelerazione proporzionale all'inclinazione, attrito, rimbalzo smorzato sui muri (cerchio contro rettangoli). Il passo temporale è limitato, per non attraversare i muri quando un frame dura troppo.

## Test
Eseguibili registrati con CTest, senza framework esterni: lettura dei livelli (anche file errati), movimento, collisioni, buche e arrivo. La resa grafica si controlla a vista.

## Tappe
| Tappa | Contenuto |
|---|---|
| 01 | Finestra, contesto OpenGL 4.1, ciclo eventi, logger, CI |
| 02 | Shader e mesh OFF |
| 03 | Camera orbitante, proiezione, zoom |
| 04 | Illuminazione Phong |
| 05 | Livello da file e labirinto statico |
| 06 | Biglia e inclinazione gerarchica relativa alla vista |
| 07 | Movimento della biglia |
| 08 | Collisioni con i muri |
| 09 | Buche, arrivo, ripartenza |
| 10 | Tre livelli, timer, pausa, titolo |
| 11 | Flat, Gouraud, Phong |
| 12 | Rifinitura e prova da clone pulito |

## Documentazione
Ogni tappa ha un file di recap (`docs/tappe/tappa-NN.md`) che dice cosa è stato implementato e cosa è cambiato dalla precedente. I recap, con `docs/relazione.md`, formano la relazione d'esame.

## Approcci considerati
- Sokoban 3D: più semplice, graficamente più statico. Scartato.
- Minigolf 2D: più rapido, ma lascia il 3D all'orale. Scartato.
- Labirinto inclinabile 3D: scelto.

## Git
Branch `main` sempre compilabile, branch brevi `feature/tappa-NN-descrizione`, commit in formato Conventional Commits, tag `Stage_NN` secondo `stages.sh`. Autore dei commit: il titolare del progetto, senza righe di co-autore.

## Punti aperti
Chiusi durante lo sviluppo:
- `cube.off` scritto a mano con normali per faccia (tappa 04), `sphere.off` generato da `tools/make_icosphere.cpp` (tappa 02).
- Codice dei laboratori riusato: elencato nella relazione; le matrici si costruiscono con GLM.
- `stages.sh` su Windows: non provato; la compilazione su Windows è verificata dalla CI.
