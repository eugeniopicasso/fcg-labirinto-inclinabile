#include "render/camera.hpp"

#include <algorithm>
#include <cmath>

#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>
#include <glm/trigonometric.hpp>

namespace render {

namespace {

// Ogni scatto di rotella riduce la distanza del 10%: lo zoom moltiplicativo
// dà lo stesso effetto percepito da vicino e da lontano.
constexpr float kZoomFactor = 0.9F;

} // namespace

void Camera::orbit(float dYawDeg, float dPitchDeg)
{
    // fmod tiene lo yaw in (-360, 360); il secondo passo lo porta in [0, 360).
    yawDeg = std::fmod(yawDeg + dYawDeg, 360.0F);
    if (yawDeg < 0.0F) {
        yawDeg += 360.0F;
    }
    pitchDeg = std::clamp(pitchDeg + dPitchDeg, kMinPitchDeg, kMaxPitchDeg);
}

void Camera::zoom(float steps)
{
    distance = std::clamp(distance * std::pow(kZoomFactor, steps), kMinDistance, kMaxDistance);
}

glm::vec3 Camera::position() const
{
    // Coordinate sferiche: con yaw 0 l'occhio sta sul semiasse +Z, sopra il piano XZ.
    const float yaw = glm::radians(yawDeg);
    const float pitch = glm::radians(pitchDeg);
    return distance * glm::vec3(std::cos(pitch) * std::sin(yaw), std::sin(pitch),
                                std::cos(pitch) * std::cos(yaw));
}

glm::mat4 Camera::view() const
{
    // Come nel laboratorio 07 (v = tz * r): prima si ruota il mondo, poi lo si
    // allontana lungo -Z. La rotazione inversa dell'orbita è -yaw attorno a Y
    // seguita da +pitch attorno a X; nel prodotto si legge da destra a sinistra.
    const glm::mat4 identity(1.0F);
    const glm::mat4 yawRotation = glm::rotate(identity, glm::radians(-yawDeg), glm::vec3(0.0F, 1.0F, 0.0F));
    const glm::mat4 pitchRotation = glm::rotate(identity, glm::radians(pitchDeg), glm::vec3(1.0F, 0.0F, 0.0F));
    const glm::mat4 translation = glm::translate(identity, glm::vec3(0.0F, 0.0F, -distance));
    return translation * pitchRotation * yawRotation;
}

glm::mat4 Camera::projection(float aspect) const
{
    // Il confronto con > è falso anche per NaN, quindi copre tutti i casi non validi.
    if (!(aspect > 0.0F) || !std::isfinite(aspect)) {
        aspect = 1.0F;
    }
    return glm::perspective(glm::radians(kFovYDeg), aspect, kNear, kFar);
}

float aspectRatio(unsigned width, unsigned height)
{
    if (width == 0 || height == 0) {
        return 1.0F;
    }
    return static_cast<float>(width) / static_cast<float>(height);
}

} // namespace render
