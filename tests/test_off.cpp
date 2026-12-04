#include <algorithm>
#include <cmath>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <string>

#include <glm/geometric.hpp>

#include "check.hpp"
#include "render/off.hpp"

namespace {

// Vero se il parser rifiuta il testo con un'eccezione (e non termina il programma).
bool rejects(const std::string& text)
{
    std::istringstream in(text);
    try {
        render::parseOff(in);
    } catch (const std::runtime_error&) {
        return true;
    }
    return false;
}

// Mesh convessa centrata nell'origine: ogni normale deve puntare verso
// l'esterno, cioè nella stessa direzione della posizione del vertice.
// Un triangolo con l'ordine sbagliato la farebbe puntare all'interno.
bool hasOutwardNormals(const render::MeshData& mesh)
{
    for (std::size_t i = 0; i < mesh.positions.size(); ++i) {
        if (glm::dot(mesh.normals[i], mesh.positions[i]) <= 0.0F) {
            return false;
        }
    }
    return true;
}

bool near(float a, float b)
{
    return std::abs(a - b) < 1e-5F;
}

} // namespace

int main()
{
    // Un triangolo nel piano XY, con commento, riga vuota e fine riga Windows.
    {
        std::istringstream in("OFF\r\n# commento\n\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n");
        const render::MeshData mesh = render::parseOff(in);
        CHECK(mesh.positions.size() == 3);
        CHECK(mesh.normals.size() == 3);
        CHECK(mesh.triangles.size() == 1);
        CHECK(mesh.triangles[0] == glm::uvec3(0, 1, 2));
        // Ordine antiorario visto da +Z: la normale punta verso +Z.
        for (const glm::vec3& n : mesh.normals) {
            CHECK(near(n.x, 0.0F) && near(n.y, 0.0F) && near(n.z, 1.0F));
        }
    }

    // Normali per vertice: media normalizzata delle facce adiacenti.
    {
        std::istringstream in("OFF\n4 2 0\n0 0 0\n1 0 0\n0 1 0\n0 0 1\n"
                              "3 0 1 2\n3 0 1 3\n");
        const render::MeshData mesh = render::parseOff(in);
        CHECK(near(glm::length(mesh.normals[0]), 1.0F));
        CHECK(near(mesh.normals[0].x, 0.0F));
        CHECK(near(mesh.normals[0].y, -std::sqrt(0.5F)));
        CHECK(near(mesh.normals[0].z, std::sqrt(0.5F)));
    }

    // Un vertice che non appartiene a nessuna faccia non produce NaN.
    {
        std::istringstream in("OFF\n4 1 0\n0 0 0\n1 0 0\n0 1 0\n5 5 5\n3 0 1 2\n");
        const render::MeshData mesh = render::parseOff(in);
        CHECK(mesh.normals[3] == glm::vec3(0.0F));
    }

    // File errati: eccezione con messaggio, nessuna uscita dal programma.
    CHECK(rejects(""));                                            // vuoto
    CHECK(rejects("PLY\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 2\n"));  // intestazione
    CHECK(rejects("OFF\ntre uno zero\n"));                         // contatori
    CHECK(rejects("OFF\n3 1 0\n0 0 0\n1 0 0\n"));                  // vertici mancanti
    CHECK(rejects("OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n"));           // facce mancanti
    CHECK(rejects("OFF\n4 1 0\n0 0 0\n1 0 0\n0 1 0\n1 1 0\n4 0 1 2 3\n")); // quadrilatero
    CHECK(rejects("OFF\n3 1 0\n0 0 0\n1 0 0\n0 1 0\n3 0 1 7\n"));  // indice fuori intervallo

    // loadOff segnala un file inesistente con un'eccezione.
    bool missing = false;
    try {
        render::loadOff("file-che-non-esiste.off");
    } catch (const std::runtime_error&) {
        missing = true;
    }
    CHECK(missing);

    // Le mesh delle risorse: si leggono, hanno le dimensioni attese e
    // normali uscenti.
    {
        const std::filesystem::path meshes = std::filesystem::path(LABIRINTO_RESOURCES_DIR) / "meshes";
        const render::MeshData cube = render::loadOff(meshes / "cube.off");
        // Quattro vertici per faccia: ogni faccia ha le sue normali, così
        // l'illuminazione non viene smussata sugli spigoli.
        CHECK(cube.positions.size() == 24);
        CHECK(cube.triangles.size() == 12);
        CHECK(hasOutwardNormals(cube));
        for (const glm::vec3& n : cube.normals) {
            // Normale di faccia: parallela a un asse, quindi un componente vale ±1.
            const float largest = std::max({std::abs(n.x), std::abs(n.y), std::abs(n.z)});
            CHECK(near(largest, 1.0F));
        }

        // Icosfera con due suddivisioni: 162 vertici, 320 triangoli, raggio 1.
        const render::MeshData sphere = render::loadOff(meshes / "sphere.off");
        CHECK(sphere.positions.size() == 162);
        CHECK(sphere.triangles.size() == 320);
        CHECK(hasOutwardNormals(sphere));
        for (const glm::vec3& p : sphere.positions) {
            CHECK(near(glm::length(p), 1.0F));
        }
    }

    return checkResult();
}
