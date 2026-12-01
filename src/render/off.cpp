#include "render/off.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>

#include <glm/geometric.hpp>

namespace render {

namespace {

[[noreturn]] void fail(const std::string& message)
{
    throw std::runtime_error("file OFF non valido: " + message);
}

// Toglie il '\r' dei file salvati su Windows, come std::erase in mesh.hh.
std::string withoutCarriageReturn(std::string line)
{
    std::erase(line, '\r');
    return line;
}

// Normale per vertice come nel laboratorio: somma dei prodotti vettoriali
// delle facce adiacenti (pesati quindi per l'area), poi normalizzazione.
void computeNormals(MeshData& mesh)
{
    mesh.normals.assign(mesh.positions.size(), glm::vec3(0.0F));
    for (const glm::uvec3& t : mesh.triangles) {
        const glm::vec3 v0 = mesh.positions[t[0]];
        const glm::vec3 v1 = mesh.positions[t[1]];
        const glm::vec3 v2 = mesh.positions[t[2]];
        const glm::vec3 n = glm::cross(v1 - v0, v2 - v0);
        mesh.normals[t[0]] += n;
        mesh.normals[t[1]] += n;
        mesh.normals[t[2]] += n;
    }
    // Un vertice senza facce ha somma nulla: normalizzarlo darebbe NaN.
    for (glm::vec3& n : mesh.normals) {
        if (glm::length(n) > 0.0F) {
            n = glm::normalize(n);
        }
    }
}

} // namespace

MeshData parseOff(std::istream& in)
{
    std::string line;
    if (!std::getline(in, line) || withoutCarriageReturn(line) != "OFF") {
        fail("manca l'intestazione OFF");
    }

    // Salta commenti e righe vuote fino ai contatori.
    while (std::getline(in, line)) {
        line = withoutCarriageReturn(line);
        if (!line.empty() && line[0] != '#') {
            break;
        }
    }

    // Contatori: vertici, facce, spigoli (il terzo non si usa).
    std::istringstream header(line);
    unsigned vertexCount = 0;
    unsigned faceCount = 0;
    unsigned edgeCount = 0;
    if (!(header >> vertexCount >> faceCount >> edgeCount)) {
        fail("contatori di vertici e facce mancanti");
    }

    MeshData mesh;
    mesh.positions.reserve(vertexCount);
    mesh.triangles.reserve(faceCount);

    for (unsigned i = 0; i < vertexCount; ++i) {
        glm::vec3 p;
        if (!(in >> p.x >> p.y >> p.z)) {
            fail("vertice " + std::to_string(i) + " illeggibile");
        }
        mesh.positions.push_back(p);
    }

    for (unsigned i = 0; i < faceCount; ++i) {
        unsigned corners = 0;
        if (!(in >> corners)) {
            fail("faccia " + std::to_string(i) + " illeggibile");
        }
        if (corners != 3) {
            fail("la faccia " + std::to_string(i) + " non è un triangolo");
        }
        glm::uvec3 t;
        if (!(in >> t[0] >> t[1] >> t[2])) {
            fail("indici della faccia " + std::to_string(i) + " illeggibili");
        }
        // Controllo assente in mesh.hh: un indice fuori intervallo farebbe
        // leggere oltre il vettore, qui e poi sulla GPU.
        for (int k = 0; k < 3; ++k) {
            if (t[k] >= vertexCount) {
                fail("indice fuori intervallo nella faccia " + std::to_string(i));
            }
        }
        mesh.triangles.push_back(t);
    }

    computeNormals(mesh);
    return mesh;
}

MeshData loadOff(const std::filesystem::path& file)
{
    std::ifstream in(file);
    if (!in.is_open()) {
        throw std::runtime_error("impossibile aprire " + file.string());
    }
    try {
        return parseOff(in);
    } catch (const std::runtime_error& error) {
        // Aggiunge il nome del file al messaggio, utile nel log.
        throw std::runtime_error(file.string() + ": " + error.what());
    }
}

} // namespace render
