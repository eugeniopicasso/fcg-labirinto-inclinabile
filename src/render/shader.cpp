#include "render/shader.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>

#include <glm/gtc/type_ptr.hpp>

#include "core/log.hpp"

namespace render {

namespace {

std::string readFile(const std::filesystem::path& file)
{
    // Binario: il sorgente GLSL arriva al driver esattamente com'è su disco.
    std::ifstream in(file, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("impossibile aprire " + file.string());
    }
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

// Log di compilazione o di collegamento. Le due coppie di funzioni
// (shader e programma) hanno la stessa firma, come in hotshaders.hh.
using GetIvFunc = void (*)(GLuint, GLenum, GLint*);
using GetInfoLogFunc = void (*)(GLuint, GLsizei, GLsizei*, GLchar*);

std::string infoLog(GLuint object, GetIvFunc getIv, GetInfoLogFunc getInfoLog)
{
    GLint length = 0;
    getIv(object, GL_INFO_LOG_LENGTH, &length);
    if (length <= 0) {
        return {};
    }
    std::string text(static_cast<std::size_t>(length), '\0');
    getInfoLog(object, length, nullptr, text.data());
    // La lunghezza comprende il terminatore nullo.
    if (!text.empty() && text.back() == '\0') {
        text.pop_back();
    }
    return text;
}

GLuint compile(GLenum type, const std::filesystem::path& file)
{
    const std::string source = readFile(file);
    const char* text = source.c_str();

    const GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &text, nullptr);
    glCompileShader(shader);

    GLint ok = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (ok == GL_FALSE) {
        const std::string message = infoLog(shader, glGetShaderiv, glGetShaderInfoLog);
        glDeleteShader(shader);
        core::log(core::LogLevel::Error, file.string() + ":\n" + message);
        throw std::runtime_error("compilazione fallita: " + file.string());
    }
    return shader;
}

} // namespace

Shader::Shader(const std::filesystem::path& vertexFile, const std::filesystem::path& fragmentFile)
{
    const GLuint vertex = compile(GL_VERTEX_SHADER, vertexFile);
    GLuint fragment = 0;
    try {
        fragment = compile(GL_FRAGMENT_SHADER, fragmentFile);
    } catch (...) {
        // Il costruttore non è terminato, quindi il distruttore non verrà
        // chiamato: il vertex shader va liberato qui.
        glDeleteShader(vertex);
        throw;
    }

    program_ = glCreateProgram();
    glAttachShader(program_, vertex);
    glAttachShader(program_, fragment);
    glLinkProgram(program_);

    // Dopo il collegamento gli shader non servono più: il programma ne
    // conserva il codice compilato.
    glDetachShader(program_, vertex);
    glDetachShader(program_, fragment);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint ok = GL_FALSE;
    glGetProgramiv(program_, GL_LINK_STATUS, &ok);
    if (ok == GL_FALSE) {
        const std::string message = infoLog(program_, glGetProgramiv, glGetProgramInfoLog);
        glDeleteProgram(program_);
        core::log(core::LogLevel::Error, "collegamento di " + vertexFile.string() + " e " +
                                             fragmentFile.string() + ":\n" + message);
        throw std::runtime_error("collegamento del programma fallito");
    }
}

Shader::~Shader()
{
    glDeleteProgram(program_);
}

void Shader::use() const
{
    glUseProgram(program_);
}

void Shader::set(const char* name, const glm::mat4& value) const
{
    // GLM memorizza le matrici per colonne come OpenGL: niente trasposizione.
    glUniformMatrix4fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::mat3& value) const
{
    glUniformMatrix3fv(glGetUniformLocation(program_, name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::set(const char* name, const glm::vec3& value) const
{
    glUniform3fv(glGetUniformLocation(program_, name), 1, glm::value_ptr(value));
}

} // namespace render
