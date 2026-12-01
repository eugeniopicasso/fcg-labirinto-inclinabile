#pragma once

#include <filesystem>

#include <glad/gl.h>

namespace render {

// Mesh caricata sulla GPU: un VBO con posizione e normale interlacciate
// (attributi 0 e 1), un EBO con gli indici dei triangoli e il VAO che li
// descrive. Come send_arrays_2a3f del laboratorio, con un buffer di indici.
class Mesh {
public:
    explicit Mesh(const std::filesystem::path& offFile);
    ~Mesh();

    // VAO e buffer hanno un solo proprietario: niente copie.
    Mesh(const Mesh&) = delete;
    Mesh& operator=(const Mesh&) = delete;

    void draw() const;

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};

} // namespace render
