// Il loader glad è header-only: l'implementazione va generata in una sola
// unità di traduzione, questa. Opzioni: gl:core=4.1 (vedi external/glad/gl.h).
#define GLAD_GL_IMPLEMENTATION
#include <glad/gl.h>

#include <SFML/Window.hpp>

#include <optional>
#include <string>

#include "core/log.hpp"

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

} // namespace

int main()
{
    using core::log;
    using core::LogLevel;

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

    glClearColor(0.10F, 0.12F, 0.16F, 1.0F);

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
                // Il viewport segue la finestra; le proporzioni della
                // proiezione arrivano con la camera (tappa 03).
                glViewport(0, 0, static_cast<GLsizei>(resized->size.x),
                           static_cast<GLsizei>(resized->size.y));
            }
        }

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        window.display();
    }

    log(LogLevel::Info, "chiusura");
    return 0;
}
