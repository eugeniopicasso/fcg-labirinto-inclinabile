// L'implementazione di glad è generata in src/render/glad.cpp.
#include <glad/gl.h>

#include <SFML/Window.hpp>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

#include <algorithm>
#include <exception>
#include <optional>
#include <string>

#include "core/log.hpp"
#include "core/paths.hpp"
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

// Ciclo principale. Separato da main perché shader e mesh vanno distrutti
// mentre il contesto OpenGL è ancora valido, cioè prima della finestra.
void run(sf::Window& window)
{
    const render::Shader shader(core::resourcePath("shaders/basic.vert"),
                                core::resourcePath("shaders/basic.frag"));
    const render::Mesh cube(core::resourcePath("meshes/cube.off"));
    const render::Mesh sphere(core::resourcePath("meshes/sphere.off"));

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.10F, 0.12F, 0.16F, 1.0F);

    // Vista fissa e provvisoria: la camera arriva nella tappa 03.
    const glm::mat4 view = glm::lookAt(glm::vec3(0.0F, 1.5F, 4.0F), glm::vec3(0.0F),
                                       glm::vec3(0.0F, 1.0F, 0.0F));
    const sf::Clock clock;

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
            } else if (const auto* resized = event->getIf<sf::Event::Resized>()) {
                glViewport(0, 0, static_cast<GLsizei>(resized->size.x),
                           static_cast<GLsizei>(resized->size.y));
            }
        }

        // Proporzioni dalla finestra; max evita la divisione per zero con
        // la finestra ridotta a icona (il caso completo è nella tappa 03).
        const sf::Vector2u size = window.getSize();
        const float aspect = static_cast<float>(size.x) / static_cast<float>(std::max(size.y, 1U));
        const glm::mat4 projection = glm::perspective(glm::radians(45.0F), aspect, 0.1F, 100.0F);

        // Rotazione lenta attorno a un asse obliquo, per vedere tutte le facce.
        const float angle = clock.getElapsedTime().asSeconds() * glm::radians(40.0F);
        const glm::vec3 axis = glm::normalize(glm::vec3(1.0F, 1.0F, 0.0F));
        const glm::mat4 identity(1.0F);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        shader.use();
        shader.set("view_projection", projection * view);

        shader.set("model", glm::rotate(glm::translate(identity, glm::vec3(-1.0F, 0.0F, 0.0F)),
                                        angle, axis));
        cube.draw();

        shader.set("model", glm::scale(glm::translate(identity, glm::vec3(1.0F, 0.0F, 0.0F)),
                                       glm::vec3(0.6F)));
        sphere.draw();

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
