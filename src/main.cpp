// L'implementazione di glad è generata in src/render/glad.cpp.
#include <glad/gl.h>

#include <SFML/Window.hpp>

#include <glm/ext/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <glm/gtc/matrix_inverse.hpp>

#include <exception>
#include <optional>
#include <string>

#include "core/log.hpp"
#include "core/paths.hpp"
#include "render/camera.hpp"
#include "render/mesh.hpp"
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

// Disegna una mesh con la sua matrice di modello e il suo colore. La matrice
// normale (inversa trasposta della parte 3x3) si calcola qui, una volta per
// oggetto, invece che per ogni vertice nello shader.
void drawObject(const render::Shader& shader, const render::Mesh& mesh, const glm::mat4& model,
                const glm::vec3& color)
{
    shader.set("model", model);
    shader.set("normal_matrix", glm::inverseTranspose(glm::mat3(model)));
    shader.set("color", color);
    mesh.draw();
}

// Ciclo principale. Separato da main perché shader e mesh vanno distrutti
// mentre il contesto OpenGL è ancora valido, cioè prima della finestra.
void run(sf::Window& window)
{
    const render::Shader shader(core::resourcePath("shaders/phong.vert"),
                                core::resourcePath("shaders/phong.frag"));
    const render::Mesh cube(core::resourcePath("meshes/cube.off"));
    const render::Mesh sphere(core::resourcePath("meshes/sphere.off"));

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10F, 0.12F, 0.16F, 1.0F);
    setViewport(window.getSize());

    render::Camera camera;
    Drag drag;

    // Scena provvisoria per provare la camera: una tavola 12 x 9 centrata
    // nell'origine, un pilastro nell'angolo (+X, -Z) e una sfera sul lato +Z,
    // così l'orientamento si riconosce da ogni punto di vista. Il cubo OFF ha
    // lato 1 e la sfera raggio 1: la scala è direttamente la dimensione voluta.
    const glm::mat4 identity(1.0F);
    const glm::mat4 board = glm::scale(glm::translate(identity, glm::vec3(0.0F, -0.2F, 0.0F)),
                                       glm::vec3(12.0F, 0.4F, 9.0F));
    const glm::mat4 pillar = glm::scale(glm::translate(identity, glm::vec3(5.5F, 1.0F, -4.0F)),
                                        glm::vec3(1.0F, 2.0F, 1.0F));
    const glm::mat4 ball = glm::scale(glm::translate(identity, glm::vec3(0.0F, 0.3F, 3.5F)),
                                      glm::vec3(0.3F));

    // Colori provvisori degli oggetti di prova.
    const glm::vec3 boardColor(0.75F, 0.60F, 0.40F);
    const glm::vec3 pillarColor(0.35F, 0.45F, 0.65F);
    const glm::vec3 ballColor(0.80F, 0.20F, 0.20F);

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

        drawObject(shader, cube, board, boardColor);
        drawObject(shader, cube, pillar, pillarColor);
        drawObject(shader, sphere, ball, ballColor);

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

    // Un errore nelle risorse (file mancante, shader che non compila) si
    // segnala nel log e chiude il programma con codice 1, senza crash.
    try {
        run(window);
    } catch (const std::exception& error) {
        log(LogLevel::Error, error.what());
        return 1;
    }

    log(LogLevel::Info, "chiusura");
    return 0;
}
