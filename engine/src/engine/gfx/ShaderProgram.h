#pragma once

#include "engine/gfx/GlHandle.h"

#include <glm/fwd.hpp>

#include <cstdint>
#include <filesystem>
#include <initializer_list>
#include <string>
#include <string_view>
#include <unordered_map>

namespace engine::gfx {

/// Linked GPU program: vertex + fragment, or a single compute shader.
/// Construction throws with the driver's log on failure.
/// Uniforms are set with DSA (glProgramUniform*), so the program does not need to be bound.
class ShaderProgram {
public:
    ShaderProgram(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
    /// Compute program.
    explicit ShaderProgram(const std::filesystem::path& computePath);
    /// Vertex + fragment program from in-memory GLSL. Throws with the driver's log on failure.
    static ShaderProgram fromSource(std::string name, const std::string& vertexSource,
                                    const std::string& fragmentSource);

    void use() const { glUseProgram(m_program.get()); }

    /// Binds the program and runs ceil(invocations / localSize) work groups.
    void dispatch(std::uint32_t invocations, std::uint32_t localSize) const;

    void set(std::string_view name, int value) const;
    void set(std::string_view name, std::uint32_t value) const;
    void set(std::string_view name, bool value) const;
    void set(std::string_view name, float value) const;
    void set(std::string_view name, const glm::vec2& value) const;
    void set(std::string_view name, const glm::vec3& value) const;
    void set(std::string_view name, const glm::vec4& value) const;
    void set(std::string_view name, const glm::mat4& value) const;

    [[nodiscard]] GLuint id() const { return m_program.get(); }
    [[nodiscard]] const std::string& name() const { return m_name; }

private:
    ShaderProgram() = default;
    void link(std::initializer_list<GLuint> shaders);
    [[nodiscard]] GLint location(std::string_view name) const;

    GlHandle<ProgramDeleter> m_program;
    std::string m_name;
    mutable std::unordered_map<std::string, GLint> m_locations;
};

} // namespace engine::gfx
