// L'implementazione di glad è generata in src/render/glad.cpp.
#include <glad/gl.h>

#include <SFML/Window.hpp>

#include <glm/ext/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec2.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/log.hpp"
#include "core/paths.hpp"
#include "game/ball.hpp"
#include "game/collision.hpp"
#include "game/level.hpp"
#include "game/session.hpp"
#include "game/tilt.hpp"
#include "input/controls.hpp"
#include "render/camera.hpp"
#include "render/mesh.hpp"
#include "render/scene.hpp"
#include "render/shader.hpp"

namespace {

constexpr unsigned kWindowWidth = 1280;
constexpr unsigned kWindowHeight = 720;
constexpr unsigned kRequiredMajor = 4;
constexpr unsigned kRequiredMinor = 1;

bool isAtLeastRequired(unsigned major, unsigned minor)
{
    return major > kRequiredMajor || (major == kRequiredMajor && minor >= kRequiredMinor);
}

std::string glString(GLenum name)
{
    // glGetString restituisce const GLubyte*, nullptr se la chiamata fallisce.
    const auto* text = reinterpret_cast<const char*>(glGetString(name));
    return text ? text : "(non disponibile)";
}

// Colore della biglia: chiaro, perché si distingua da pavimento e muri.
const glm::vec3 kBallColor(0.85F, 0.85F, 0.90F);

// Modelli di shading, nell'ordine dei tasti 1, 2, 3. Ogni modello è una
// coppia di shader con la stessa interfaccia di uniform: cambiare modello è
// solo scegliere quale programma usare.
constexpr std::array<const char*, 3> kShadingNames{"Flat", "Gouraud", "Phong"};
constexpr std::size_t kDefaultShading = 2; // Phong

// Indice del modello scelto con i tasti 1, 2, 3, o nessuno per un altro tasto.
std::optional<std::size_t> shadingForKey(sf::Keyboard::Scancode code)
{
    using Scan = sf::Keyboard::Scan;
    switch (code) {
    case Scan::Num1:
        return 0;
    case Scan::Num2:
        return 1;
    case Scan::Num3:
        return 2;
    default:
        return std::nullopt;
    }
}

// Sensibilità del trascinamento: gradi di rotazione per pixel.
constexpr float kDegreesPerPixel = 0.3F;

// Stato del trascinamento col tasto sinistro: l'ultima posizione del mouse
// serve a calcolare lo spostamento tra due eventi MouseMoved.
struct Drag {
    bool active = false;
    sf::Vector2i last;
};

// Direzioni tenute premute (frecce o WASD). Si segue lo stato dei tasti con
// gli eventi KeyPressed e KeyReleased invece di interrogare la tastiera.
struct HeldKeys {
    bool forward = false;
    bool back = false;
    bool left = false;
    bool right = false;

    // Direzione rispetto allo schermo: x verso destra, y in avanti.
    glm::vec2 screenDirection() const
    {
        return {static_cast<float>(right) - static_cast<float>(left),
                static_cast<float>(forward) - static_cast<float>(back)};
    }
};

// Aggiorna i tasti tenuti premuti. Alla perdita del focus il rilascio di un
// tasto non arriverebbe più alla finestra: si azzera tutto, così la tavola
// non resta inclinata e torna piana da sola.
void handleKeyEvent(const sf::Event& event, HeldKeys& keys)
{
    bool pressed = false;
    sf::Keyboard::Scancode code{};
    if (const auto* down = event.getIf<sf::Event::KeyPressed>()) {
        pressed = true;
        code = down->scancode;
    } else if (const auto* up = event.getIf<sf::Event::KeyReleased>()) {
        code = up->scancode;
    } else {
        if (event.is<sf::Event::FocusLost>()) {
            keys = {};
        }
        return;
    }

    // Scancode: il tasto fisico, quindi WASD sta nella stessa posizione anche
    // con tastiere non QWERTY.
    using Scan = sf::Keyboard::Scan;
    switch (code) {
    case Scan::Up:
    case Scan::W:
        keys.forward = pressed;
        break;
    case Scan::Down:
    case Scan::S:
        keys.back = pressed;
        break;
    case Scan::Left:
    case Scan::A:
        keys.left = pressed;
        break;
    case Scan::Right:
    case Scan::D:
        keys.right = pressed;
        break;
    default:
        break;
    }
}

void setViewport(sf::Vector2u size)
{
    glViewport(0, 0, static_cast<GLsizei>(size.x), static_cast<GLsizei>(size.y));
}

// Un evento del mouse o della finestra che riguarda la camera.
void handleCameraEvent(const sf::Event& event, render::Camera& camera, Drag& drag)
{
    if (const auto* pressed = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (pressed->button == sf::Mouse::Button::Left) {
            drag.active = true;
            drag.last = pressed->position;
        }
    } else if (const auto* released = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (released->button == sf::Mouse::Button::Left) {
            drag.active = false;
        }
    } else if (event.is<sf::Event::FocusLost>()) {
        // Il rilascio del tasto fuori dalla finestra non arriva: si chiude qui.
        drag.active = false;
    } else if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        if (drag.active) {
            const sf::Vector2i delta = moved->position - drag.last;
            drag.last = moved->position;
            // Si "afferra" la scena: trascinando a destra ruota verso destra,
            // trascinando in basso la si vede più dall'alto.
            camera.orbit(-static_cast<float>(delta.x) * kDegreesPerPixel,
                         static_cast<float>(delta.y) * kDegreesPerPixel);
        }
    } else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (wheel->wheel == sf::Mouse::Wheel::Vertical) {
            camera.zoom(wheel->delta);
        }
    } else if (const auto* resized = event.getIf<sf::Event::Resized>()) {
        setViewport(resized->size);
    }
}

// Ciclo principale. Separato da main perché shader e mesh vanno distrutti
// mentre il contesto OpenGL è ancora valido, cioè prima della finestra.
void run(sf::Window& window)
{
    // Si compilano tutti all'avvio: un errore in uno shader si scopre subito
    // e il cambio di modello durante il gioco non ha ritardi.
    const auto loadShader = [](const char* stem) {
        const std::string base = std::string("shaders/") + stem;
        return render::Shader(core::resourcePath(base + ".vert"), core::resourcePath(base + ".frag"));
    };
    const std::array<render::Shader, 3> shaders{loadShader("flat"), loadShader("gouraud"),
                                                loadShader("phong")};
    std::size_t shading = kDefaultShading;
    const render::Mesh cube(core::resourcePath("meshes/cube.off"));
    const render::Mesh sphere(core::resourcePath("meshes/sphere.off"));

    // I livelli si giocano nell'ordine dei file; un file errato ferma l'avvio
    // con il messaggio di loadLevel.
    std::vector<game::Level> levels;
    for (const char* file : {"levels/level1.txt", "levels/level2.txt", "levels/level3.txt"}) {
        levels.push_back(game::loadLevel(core::resourcePath(file)));
    }
    game::Session session(std::move(levels));
    const render::Scene scene(cube);

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10F, 0.12F, 0.16F, 1.0F);
    setViewport(window.getSize());

    render::Camera camera;
    Drag drag;

    HeldKeys keys;
    // Il titolo si cambia solo quando il testo cambia (al più una volta al
    // secondo, per il tempo), non a ogni frame.
    std::string title;
    // Per scrivere nel log una volta sola che la partita è completata.
    bool finishLogged = false;
    // Misura la durata di ogni frame: l'inclinazione varia a velocità costante
    // in secondi, non in frame, qualunque sia la frequenza dello schermo.
    sf::Clock frameClock;

    // Luce direzionale solidale al mondo, alta e di lato: le facce verticali
    // rivolte verso di lei sono chiare, le altre più scure, e la differenza
    // resta la stessa comunque si giri la camera.
    const glm::vec3 lightDirection = glm::normalize(glm::vec3(0.4F, 1.0F, 0.3F));
    const glm::vec3 lightColor(1.0F);
    const glm::vec3 ambientLight(0.25F);

    // Valori costanti per tutta l'esecuzione: si inviano una volta sola a
    // ogni programma, che li conserva finché non cambiano. Gli uniform sono
    // dello stato del singolo programma, non condivisi tra programmi.
    for (const render::Shader& shader : shaders) {
        shader.use();
        shader.set("light.direction", lightDirection);
        shader.set("light.color", lightColor);
        shader.set("light.ambient", ambientLight);
    }

    bool running = true;
    while (running) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                running = false;
                continue;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>();
                key && key->scancode == sf::Keyboard::Scan::Escape) {
                running = false;
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>();
                key && key->scancode == sf::Keyboard::Scan::R) {
                session.restartLevel();
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>();
                key && key->scancode == sf::Keyboard::Scan::P) {
                session.togglePause();
            }
            if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                if (const std::optional chosen = shadingForKey(key->scancode)) {
                    shading = *chosen;
                }
            }
            // Lo stesso evento può interessare entrambi: FocusLost, per esempio,
            // azzera i tasti e interrompe il trascinamento.
            handleKeyEvent(*event, keys);
            handleCameraEvent(*event, camera, drag);
        }

        // Troncato come in advance: dopo un blocco lungo (finestra trascinata)
        // inclinazione e fisica avanzano dello stesso tempo, non l'una di più.
        const float dt = std::min(frameClock.restart().asSeconds(), game::kMaxFrame);
        // I tasti sono relativi alla vista: si convertono in una direzione sulla
        // tavola con la rotazione attuale della camera.
        const glm::vec2 direction = input::viewRelativeDirection(keys.screenDirection(), camera.yawDeg);
        // Inclinazione, moto con collisioni, buche e arrivo: tutto nella sessione.
        session.update(direction, dt);
        const bool completed = session.status() == game::Status::Completed;
        if (completed && !finishLogged) {
            core::log(core::LogLevel::Info, "partita completata in " + game::formatTime(session.elapsedSeconds()));
        }
        // Dopo R a partita completata si potrà completarla di nuovo.
        finishLogged = completed;
        if (std::string next = game::windowTitle(session) + " - " + kShadingNames[shading]; next != title) {
            title = std::move(next);
            window.setTitle(title);
        }
        const game::Level& level = session.level();
        const game::Ball& ball = session.ball();
        const glm::mat4 boardTransform = game::boardTransform(session.tilt());

        // aspectRatio vale 1 con la finestra ridotta a icona (altezza 0).
        const sf::Vector2u size = window.getSize();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        // Le matrici di vista e proiezione cambiano a ogni frame: si inviano
        // solo al programma attivo, l'unico che disegna.
        const render::Shader& shader = shaders[shading];
        shader.use();
        shader.set("view", camera.view());
        shader.set("projection", camera.projection(render::aspectRatio(size.x, size.y)));
        // Serve alla componente speculare, che dipende da dove si guarda.
        shader.set("camera_position", camera.position());

        scene.draw(shader, level, boardTransform);
        // La biglia è figlia della tavola: stessa catena di trasformazioni,
        // appoggiata al pavimento (centro a quota raggio) nella sua posizione 2D.
        render::drawObject(shader, sphere,
                           boardTransform * render::boardToLocal(level) *
                               glm::scale(glm::translate(glm::mat4(1.0F),
                                                         glm::vec3(ball.position.x, game::kBallRadius,
                                                                   ball.position.y)),
                                          glm::vec3(game::kBallRadius)),
                           kBallColor);

        window.display();
    }
}

} // namespace

int main(int argc, char* argv[])
{
    using core::log;
    using core::LogLevel;

    // Prima di tutto: argv[0] può essere relativo alla cartella del lancio.
    core::initResourceRoot(argc > 0 ? argv[0] : nullptr);

    // Le impostazioni del contesto devono corrispondere a quelle di glad:
    // profilo core 4.1, l'ultima versione supportata da macOS.
    sf::ContextSettings settings;
    settings.depthBits = 24;
    settings.attributeFlags = sf::ContextSettings::Attribute::Core;
    settings.majorVersion = kRequiredMajor;
    settings.minorVersion = kRequiredMinor;

    sf::Window window(sf::VideoMode({kWindowWidth, kWindowHeight}), "Labirinto", sf::Style::Default,
                      sf::State::Windowed, settings);
    window.setVerticalSyncEnabled(true);
    // Senza ripetizione automatica: tenendo premuto P la pausa non lampeggia.
    // L'inclinazione non ne risente, perché usa pressione e rilascio (HeldKeys).
    window.setKeyRepeatEnabled(false);

    if (!window.setActive(true)) {
        log(LogLevel::Error, "impossibile attivare il contesto OpenGL della finestra");
        return 1;
    }

    // SFML può restituire un contesto diverso da quello chiesto: si controlla
    // quello ottenuto, non quello richiesto.
    const sf::ContextSettings obtained = window.getSettings();
    if (!isAtLeastRequired(obtained.majorVersion, obtained.minorVersion)) {
        log(LogLevel::Error, "contesto OpenGL " + std::to_string(obtained.majorVersion) + "." +
                                 std::to_string(obtained.minorVersion) + ", richiesto almeno 4.1");
        return 1;
    }

    // glad carica i puntatori alle funzioni OpenGL tramite SFML; restituisce
    // 0 in caso di errore, altrimenti la versione caricata.
    const int gladVersion = gladLoadGL(sf::Context::getFunction);
    if (gladVersion == 0) {
        log(LogLevel::Error, "glad non è riuscito a caricare le funzioni OpenGL");
        return 1;
    }
    if (!isAtLeastRequired(GLAD_VERSION_MAJOR(gladVersion), GLAD_VERSION_MINOR(gladVersion))) {
        log(LogLevel::Error, "glad ha caricato OpenGL " + std::to_string(GLAD_VERSION_MAJOR(gladVersion)) +
                                 "." + std::to_string(GLAD_VERSION_MINOR(gladVersion)) +
                                 ", richiesto almeno 4.1");
        return 1;
    }

    log(LogLevel::Info, "OpenGL " + glString(GL_VERSION));
    log(LogLevel::Info, "GPU " + glString(GL_RENDERER));
    log(LogLevel::Info, "depth buffer " + std::to_string(obtained.depthBits) + " bit");

    log(LogLevel::Info, "risorse in " + core::resourcePath("").string());

    // Un errore nelle risorse (file mancante, shader che non compila, livello
    // errato) si segnala nel log e chiude il programma con codice 1, senza crash.
    try {
        run(window);
    } catch (const std::exception& error) {
        log(LogLevel::Error, error.what());
        return 1;
    }

    log(LogLevel::Info, "chiusura");
    return 0;
}
