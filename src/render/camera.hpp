#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace render {

// Camera che orbita attorno all'origine, dove sta il centro della tavola.
// Solo GLM, nessuna chiamata OpenGL: si testa senza contesto.
struct Camera {
    static constexpr float kMinPitchDeg = 15.0F; // resta sopra il pavimento
    static constexpr float kMaxPitchDeg = 85.0F; // non arriva alla verticale
    static constexpr float kMinDistance = 8.0F;
    static constexpr float kMaxDistance = 40.0F;
    static constexpr float kFovYDeg = 45.0F;
    static constexpr float kNear = 0.5F;
    static constexpr float kFar = 100.0F;

    float yawDeg = 0.0F;    // rotazione attorno all'asse Y del mondo
    float pitchDeg = 50.0F; // elevazione sopra il piano XZ
    float distance = 18.0F; // distanza dall'origine

    // Variazioni in gradi; il pitch resta in [kMinPitchDeg, kMaxPitchDeg].
    void orbit(float dYawDeg, float dPitchDeg);
    // Scatti di rotella: positivi avvicinano. La distanza resta nei limiti.
    void zoom(float steps);

    // Posizione dell'occhio nel mondo (servirà alla luce speculare).
    glm::vec3 position() const;
    glm::mat4 view() const;
    // Un aspect non valido (zero, infinito, NaN) viene sostituito da 1.
    glm::mat4 projection(float aspect) const;
};

// Proporzioni della finestra; 1 se una dimensione è zero (finestra ridotta a icona).
float aspectRatio(unsigned width, unsigned height);

} // namespace render
