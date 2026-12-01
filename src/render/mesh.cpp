#include "render/mesh.hpp"

#include <vector>

#include "render/off.hpp"

namespace render {

Mesh::Mesh(const std::filesystem::path& offFile)
{
    // Il caricamento può lanciare un'eccezione: avviene prima di creare
    // qualunque oggetto OpenGL, così non resta nulla da liberare.
    const MeshData data = loadOff(offFile);

    // Vertici interlacciati: x y z nx ny nz.
    std::vector<float> points;
    points.reserve(data.positions.size() * 6);
    for (std::size_t i = 0; i < data.positions.size(); ++i) {
        const auto& p = data.positions[i];
        const auto& n = data.normals[i];
        points.insert(points.end(), {p.x, p.y, p.z, n.x, n.y, n.z});
    }
    std::vector<GLuint> indices;
    indices.reserve(data.triangles.size() * 3);
    for (const auto& t : data.triangles) {
        indices.insert(indices.end(), {t[0], t[1], t[2]});
    }
    indexCount_ = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);

    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(points.size() * sizeof(float)),
                 points.data(), GL_STATIC_DRAW);

    // L'EBO legato mentre il VAO è attivo resta associato al VAO.
    glGenBuffers(1, &ebo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(indices.size() * sizeof(GLuint)),
                 indices.data(), GL_STATIC_DRAW);

    constexpr GLsizei kStride = 6 * sizeof(float);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, kStride, nullptr);
    glEnableVertexAttribArray(0);
    // L'offset si passa come puntatore per ragioni storiche dell'API.
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, kStride,
                          reinterpret_cast<const void*>(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

Mesh::~Mesh()
{
    glDeleteBuffers(1, &ebo_);
    glDeleteBuffers(1, &vbo_);
    glDeleteVertexArrays(1, &vao_);
}

void Mesh::draw() const
{
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

} // namespace render
