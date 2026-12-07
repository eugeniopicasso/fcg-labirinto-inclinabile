# Relazione: Labirinto inclinabile

## Obiettivo
Gioco 3D in cui si inclina una tavola per portare una biglia all'arrivo evitando le buche, realizzato in 12 tappe con C++20, SFML 3.0.2, OpenGL 4.1 e GLM 1.0.3. Specifica completa in [design.md](design.md).

La relazione è formata da questo file e dai recap delle singole tappe.

## Recap delle tappe
| Tappa | Contenuto | Recap |
|---|---|---|
| 01 | Finestra, contesto OpenGL 4.1, ciclo eventi, logger, CI | [tappa-01.md](tappe/tappa-01.md) |
| 02 | Percorsi delle risorse, shader, mesh OFF sulla GPU | [tappa-02.md](tappe/tappa-02.md) |
| 03 | Camera orbitante, proiezione prospettica, zoom, ridimensionamento | [tappa-03.md](tappe/tappa-03.md) |
| 04 | Illuminazione di Phong con luce direzionale, cubo a normali di faccia | [tappa-04.md](tappe/tappa-04.md) |
| 05 | Livelli da file di testo, labirinto statico come gerarchia di trasformazioni | [tappa-05.md](tappe/tappa-05.md) |
| 06 | Biglia sulla partenza, inclinazione graduale della tavola relativa alla vista | [tappa-06.md](tappe/tappa-06.md) |
| 07 | Moto della biglia: gravità sul piano inclinato, attrito esponenziale, Eulero semi-implicito | [tappa-07.md](tappe/tappa-07.md) |
| 08 | Collisioni cerchio-quadrato con i muri, rimbalzo smorzato, sotto-passi contro il tunneling | [tappa-08.md](tappe/tappa-08.md) |
| 09 | Buche e arrivo, stato della partita (`Session`), ripartenza col tasto R | [tappa-09.md](tappe/tappa-09.md) |
| 10 | Partita completa: tre livelli, tempo totale, pausa, titolo della finestra | [tappa-10.md](tappe/tappa-10.md) |
| 11 | Modelli di shading flat, Gouraud e Phong, scelti con i tasti 1, 2, 3 | [tappa-11.md](tappe/tappa-11.md) |
| 12 | Rifinitura: revisione dei commenti e della documentazione, verifica di tutte le tappe da un clone pulito | [tappa-12.md](tappe/tappa-12.md) |

## Uso dell'AI
Il codice, i test, gli script di build e la documentazione sono stati scritti con un assistente AI (Claude, di Anthropic), seguendo una specifica e un piano scritti e approvati dal titolare del progetto. Il titolare ha controllato e provato ogni tappa. Ogni recap indica cosa è stato scritto con l'AI.

## Codice ripreso dal corso
| File | Origine | Uso |
|---|---|---|
| `stages.sh` | Materiale dei laboratori | Copiato senza modifiche |
| `external/glad/gl.h` | Laboratori 04-07 (glad 2.0.8, `gl:core=4.1`, header-only) | Copiato senza modifiche |
| `src/main.cpp` | Laboratorio 04, `00_hello-gl.cc` | Stessa sequenza: impostazioni del contesto, `sf::Window`, `gladLoadGL(sf::Context::getFunction)`, ciclo degli eventi |
| `CMakeLists.txt` | CMake dei laboratori | Stessa dichiarazione `FetchContent` di SFML 3.0.2 e di GLM 1.0.3 |
| `src/render/off.cpp` | Laboratori 05-07, `mesh.hh` | Lettura OFF e normali per vertice; `exit()` sostituito da eccezioni, aggiunto il controllo degli indici |
| `src/render/shader.cpp` | Laboratori 04-07, `hotshaders.hh` | Lettura dei file, compilazione, collegamento e log degli errori; senza ricaricamento a caldo né shader di riserva |
| `src/render/mesh.cpp` | Laboratorio 07, `send_arrays_2a3f` | VBO interlacciato posizione/normale con due attributi; aggiunto l'EBO |
| `src/render/camera.cpp` | Laboratorio 07, classe `Camera` di `03_multimeshes.cc` | Stessa composizione della vista, `v = tz * r` (rotazione, poi traslazione di −distanza); la trackball è sostituita da yaw e pitch, la matrice di proiezione scritta a mano da `glm::perspective` |
| `resources/shaders/phong.*` | Laboratorio 07, `shader_phong.*` | Phong per frammento nello spazio del mondo; luce direzionale invece che puntiforme, speculare solo sulle facce illuminate (fino alla tappa 03 c'era `basic.*`, da `shader_normals.*`) |
| `resources/shaders/flat.*` | Laboratorio 07, `shader_flat.*` | Normale del triangolo da `cross(dFdx, dFdy)` della posizione; stessa luce e stesso materiale di `phong.frag` |
| `resources/shaders/gouraud.*` | Laboratorio 07, `shader_gouraud.*` | Illuminazione per vertice e colore interpolato; posizione e normale portate nello spazio del mondo con `model` e matrice normale |

## Fonti
- Slide e laboratori del corso di Fondamenti di Computer Grafica.
- Documentazione di SFML 3.0: <https://www.sfml-dev.org/documentation/3.0.2/>
- Documentazione di CMake: <https://cmake.org/cmake/help/latest/>
- Generatore glad 2: <https://gen.glad.sh/>
- GLM 1.0.3: <https://github.com/g-truc/glm>
- Riferimento OpenGL 4.1: <https://registry.khronos.org/OpenGL-Refpages/gl4/>
