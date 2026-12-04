#pragma once

#include <filesystem>

#include <glad/gl.h>
#include <glm/mat3x3.hpp>
#include <glm/mat4x4.hpp>
#include <glm/vec3.hpp>

namespace render {

// Programma GLSL: vertex e fragment shader letti da file, compilati e
// collegati. Derivato da hotshaders.hh del laboratorio, senza ricaricamento
// a caldo e senza shader di riserva: un errore lancia std::runtime_error
// dopo aver scritto nel log il messaggio del compilatore GLSL.
class Shader {
public:
    Shader(const std::filesystem::path& vertexFile, const std::filesystem::path& fragmentFile);
    ~Shader();

    // Il programma è una risorsa OpenGL con un solo proprietario: una copia
    // lo cancellerebbe due volte.
    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    void use() const;

    // Uniform del programma attivo (chiamare prima use()). Un nome assente,
    // per esempio eliminato dal compilatore perché inutilizzato, è ignorato.
    void set(const char* name, const glm::mat4& value) const;
    void set(const char* name, const glm::mat3& value) const;
    void set(const char* name, const glm::vec3& value) const;

private:
    GLuint program_ = 0;
};

} // namespace render
