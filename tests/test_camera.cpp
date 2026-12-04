#include <cmath>
#include <limits>

#include <glm/glm.hpp>

#include "check.hpp"
#include "render/camera.hpp"

namespace {

bool near(float a, float b, float eps = 1e-4F)
{
    return std::abs(a - b) <= eps;
}

bool near(const glm::vec3& a, const glm::vec3& b, float eps = 1e-4F)
{
    return glm::length(a - b) <= eps;
}

bool allFinite(const glm::mat4& m)
{
    for (int c = 0; c < 4; ++c) {
        for (int r = 0; r < 4; ++r) {
            if (!std::isfinite(m[c][r])) {
                return false;
            }
        }
    }
    return true;
}

glm::vec3 apply(const glm::mat4& m, const glm::vec3& p)
{
    return glm::vec3(m * glm::vec4(p, 1.0F));
}

} // namespace

int main()
{
    using render::Camera;

    // Valori iniziali del piano.
    {
        const Camera camera;
        CHECK(near(camera.yawDeg, 0.0F));
        CHECK(near(camera.pitchDeg, 50.0F));
        CHECK(near(camera.distance, 18.0F));
    }

    // Pitch limitato a [15, 85] in entrambe le direzioni.
    {
        Camera camera;
        camera.orbit(0.0F, 1000.0F);
        CHECK(near(camera.pitchDeg, 85.0F));
        camera.orbit(0.0F, -1000.0F);
        CHECK(near(camera.pitchDeg, 15.0F));
        camera.orbit(0.0F, 10.0F);
        CHECK(near(camera.pitchDeg, 25.0F));
    }

    // Lo yaw è libero e resta in [0, 360), così non perde precisione.
    {
        Camera camera;
        camera.orbit(370.0F, 0.0F);
        CHECK(near(camera.yawDeg, 10.0F));
        camera.orbit(-20.0F, 0.0F);
        CHECK(near(camera.yawDeg, 350.0F));
    }

    // Distanza limitata a [8, 40]; scatti positivi avvicinano.
    {
        Camera camera;
        camera.zoom(1.0F);
        CHECK(camera.distance < 18.0F);
        camera.zoom(1000.0F);
        CHECK(near(camera.distance, 8.0F));
        camera.zoom(-1000.0F);
        CHECK(near(camera.distance, 40.0F));
    }

    // La vista porta l'occhio nell'origine e il centro della tavola davanti
    // alla camera (asse -Z dello spazio di vista), a distanza `distance`.
    for (const float yaw : {0.0F, 37.0F, 200.0F}) {
        for (const float pitch : {15.0F, 50.0F, 85.0F}) {
            Camera camera;
            camera.yawDeg = yaw;
            camera.pitchDeg = pitch;
            const glm::mat4 view = camera.view();
            CHECK(near(apply(view, camera.position()), glm::vec3(0.0F), 1e-3F));
            CHECK(near(apply(view, glm::vec3(0.0F)), glm::vec3(0.0F, 0.0F, -camera.distance), 1e-3F));
            CHECK(near(glm::length(camera.position()), camera.distance, 1e-3F));
            // Occhio sopra il pavimento.
            CHECK(camera.position().y > 0.0F);
        }
    }

    // Yaw 0: la camera guarda la tavola da +Z.
    {
        const Camera camera;
        CHECK(camera.position().z > 0.0F);
        CHECK(near(camera.position().x, 0.0F));
    }

    // Proporzioni: altezza o larghezza zero (finestra ridotta a icona) danno 1.
    CHECK(near(render::aspectRatio(1280, 720), 1280.0F / 720.0F));
    CHECK(near(render::aspectRatio(1280, 0), 1.0F));
    CHECK(near(render::aspectRatio(0, 720), 1.0F));
    CHECK(near(render::aspectRatio(0, 0), 1.0F));

    // Proiezione con valori finiti anche con un aspect calcolato da altezza 0.
    {
        const Camera camera;
        const float inf = std::numeric_limits<float>::infinity();
        const float nan = std::numeric_limits<float>::quiet_NaN();
        CHECK(allFinite(camera.projection(16.0F / 9.0F)));
        CHECK(allFinite(camera.projection(0.0F)));
        CHECK(allFinite(camera.projection(-1.0F)));
        CHECK(allFinite(camera.projection(inf)));
        CHECK(allFinite(camera.projection(nan)));
        // Un aspect non valido equivale a 1.
        CHECK(camera.projection(nan) == camera.projection(1.0F));
    }

    return checkResult();
}
