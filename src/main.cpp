// L'implementazione di glad è generata in src/render/glad.cpp.
#include <glad/gl.h>

#include <SFML/Window.hpp>

#include <glm/geometric.hpp>
#include <glm/mat4x4.hpp>

#include <exception>
#include <optional>
#include <string>

#include "core/log.hpp"
#include "core/paths.hpp"
#include "game/level.hpp"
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

// Sensibilità del trascinamento: gradi di rotazione per pixel.
constexpr float kDegreesPerPixel = 0.3F;

// Stato del trascinamento col tasto sinistro: l'ultima posizione del mouse
// serve a calcolare lo spostamento tra due eventi MouseMoved.
struct Drag {
    bool active = false;
    sf::Vector2i last;
};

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
    const render::Shader shader(core::resourcePath("shaders/phong.vert"),
                                core::resourcePath("shaders/phong.frag"));
    const render::Mesh cube(core::resourcePath("meshes/cube.off"));

    // Il primo livello; dalla tappa 10 si passerà da un livello all'altro.
    const game::Level level = game::loadLevel(core::resourcePath("levels/level1.txt"));
    const render::Scene scene(cube);

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10F, 0.12F, 0.16F, 1.0F);
    setViewport(window.getSize());

    render::Camera camera;
    Drag drag;

    // La tavola è ancora ferma: la sua trasformazione è l'identità. Dalla
    // tappa 06 sarà l'inclinazione, applicata a tutti gli elementi insieme.
    const glm::mat4 boardTransform(1.0F);

    // Luce direzionale solidale al mondo, alta e di lato: le facce verticali
    // rivolte verso di lei sono chiare, le altre più scure, e la differenza
    // resta la stessa comunque si giri la camera.
    const glm::vec3 lightDirection = glm::normalize(glm::vec3(0.4F, 1.0F, 0.3F));
    const glm::vec3 lightColor(1.0F);
    const glm::vec3 ambientLight(0.25F);

    // Valori costanti per tutta l'esecuzione: si inviano una volta sola,
    // il programma li conserva finché non cambiano.
    shader.use();
    shader.set("light.direction", lightDirection);
    shader.set("light.color", lightColor);
    shader.set("light.ambient", ambientLight);

    bool running = true;
    while (running) {
        while (const std::optional event = window.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                running = false;
            } else if (const auto* key = event->getIf<sf::Event::KeyPressed>()) {
                // Scancode: il tasto fisico, indipendente dal layout di tastiera.
                if (key->scancode == sf::Keyboard::Scan::Escape) {
                    running = false;
                }
            } else {
                handleCameraEvent(*event, camera, drag);
            }
        }

        // aspectRatio vale 1 con la finestra ridotta a icona (altezza 0).
        const sf::Vector2u size = window.getSize();

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shader.use();
        shader.set("view", camera.view());
        shader.set("projection", camera.projection(render::aspectRatio(size.x, size.y)));
        // Serve alla componente speculare, che dipende da dove si guarda.
        shader.set("camera_position", camera.position());

        scene.draw(shader, level, boardTransform);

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
