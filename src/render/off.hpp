#pragma once

#include <filesystem>
#include <istream>
#include <vector>

#include <glm/ext/vector_uint3.hpp>
#include <glm/vec3.hpp>

namespace render {

// Dati di una mesh in memoria centrale, senza OpenGL: così il parser si
// testa senza contesto grafico. Una normale per vertice (stesso indice).
struct MeshData {
    std::vector<glm::vec3> positions;
    std::vector<glm::vec3> normals;
    std::vector<glm::uvec3> triangles;
};

// Legge un file OFF di soli triangoli e calcola le normali per vertice.
// Derivato da mesh.hh del laboratorio: gli errori lanciano
// std::runtime_error invece di chiamare exit().
MeshData parseOff(std::istream& in);
MeshData loadOff(const std::filesystem::path& file);

} // namespace render
