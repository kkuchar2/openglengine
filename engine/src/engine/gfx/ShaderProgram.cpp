#include "engine/gfx/ShaderProgram.h"

#include <glm/gtc/type_ptr.hpp>
#include <spdlog/spdlog.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace engine::gfx {

namespace {

std::string readFile(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("Cannot open shader '" + path.string() + "'");
    }
    std::ostringstream contents;
    contents << file.rdbuf();
    return contents.str();
}

GlHandle<ShaderDeleter> compileSource(GLenum stage, const std::string& source, const std::string& label) {
    const char* text = source.c_str();

    GlHandle<ShaderDeleter> shader(glCreateShader(stage));
    glShaderSource(shader.get(), 1, &text, nullptr);
    glCompileShader(shader.get());

    GLint ok = GL_FALSE;
    glGetShaderiv(shader.get(), GL_COMPILE_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetShaderiv(shader.get(), GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
        glGetShaderInfoLog(shader.get(), length, nullptr, log.data());
        throw std::runtime_error("Failed to compile '" + label + "':\n" + log);
    }
    return shader;
}

GlHandle<ShaderDeleter> compile(GLenum stage, const std::filesystem::path& path) {
    return compileSource(stage, readFile(path), path.string());
}

} // namespace

ShaderProgram::ShaderProgram(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
    : m_name(vertexPath.stem().string() + "/" + fragmentPath.stem().string()) {
    const auto vertex = compile(GL_VERTEX_SHADER, vertexPath);
    const auto fragment = compile(GL_FRAGMENT_SHADER, fragmentPath);
    link({vertex.get(), fragment.get()});
}

ShaderProgram::ShaderProgram(const std::filesystem::path& computePath) : m_name(computePath.stem().string()) {
    const auto compute = compile(GL_COMPUTE_SHADER, computePath);
    link({compute.get()});
}

ShaderProgram ShaderProgram::fromSource(std::string name, const std::string& vertexSource,
                                        const std::string& fragmentSource) {
    ShaderProgram program;
    program.m_name = std::move(name);
    const auto vertex = compileSource(GL_VERTEX_SHADER, vertexSource, program.m_name + " (vertex)");
    const auto fragment = compileSource(GL_FRAGMENT_SHADER, fragmentSource, program.m_name + " (fragment)");
    program.link({vertex.get(), fragment.get()});
    return program;
}

void ShaderProgram::dispatch(std::uint32_t invocations, std::uint32_t localSize) const {
    use();
    glDispatchCompute((invocations + localSize - 1) / localSize, 1, 1);
}

void ShaderProgram::link(std::initializer_list<GLuint> shaders) {
    m_program.reset(glCreateProgram());
    for (const GLuint shader : shaders) {
        glAttachShader(m_program.get(), shader);
    }
    glLinkProgram(m_program.get());
    for (const GLuint shader : shaders) {
        glDetachShader(m_program.get(), shader);
    }

    GLint ok = GL_FALSE;
    glGetProgramiv(m_program.get(), GL_LINK_STATUS, &ok);
    if (ok != GL_TRUE) {
        GLint length = 0;
        glGetProgramiv(m_program.get(), GL_INFO_LOG_LENGTH, &length);
        std::string log(static_cast<std::size_t>(std::max(length, 1)), '\0');
        glGetProgramInfoLog(m_program.get(), length, nullptr, log.data());
        throw std::runtime_error("Failed to link shader '" + m_name + "':\n" + log);
    }

    spdlog::debug("Compiled shader {}", m_name);
}

GLint ShaderProgram::location(std::string_view name) const {
    std::string key(name);
    if (const auto it = m_locations.find(key); it != m_locations.end()) {
        return it->second;
    }
    const GLint loc = glGetUniformLocation(m_program.get(), key.c_str());
    m_locations.emplace(std::move(key), loc);
    return loc; // -1 (unused uniform) is silently ignored by glProgramUniform*
}

void ShaderProgram::set(std::string_view name, int value) const {
    glProgramUniform1i(id(), location(name), value);
}

void ShaderProgram::set(std::string_view name, std::uint32_t value) const {
    glProgramUniform1ui(m_program.get(), location(name), value);
}

void ShaderProgram::set(std::string_view name, bool value) const {
    glProgramUniform1i(id(), location(name), value ? 1 : 0);
}

void ShaderProgram::set(std::string_view name, float value) const {
    glProgramUniform1f(id(), location(name), value);
}

void ShaderProgram::set(std::string_view name, const glm::vec2& value) const {
    glProgramUniform2fv(id(), location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set(std::string_view name, const glm::vec3& value) const {
    glProgramUniform3fv(id(), location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set(std::string_view name, const glm::vec4& value) const {
    glProgramUniform4fv(id(), location(name), 1, glm::value_ptr(value));
}

void ShaderProgram::set(std::string_view name, const glm::mat4& value) const {
    glProgramUniformMatrix4fv(id(), location(name), 1, GL_FALSE, glm::value_ptr(value));
}

} // namespace engine::gfx
