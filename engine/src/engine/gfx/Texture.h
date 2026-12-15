#pragma once

#include "engine/gfx/GlHandle.h"

#include <glm/vec2.hpp>

#include <array>
#include <filesystem>

namespace engine::gfx {

class Texture {
public:
    enum class Kind { Texture2D, Cubemap };

    /// Loads a 2D texture (any format stb_image supports) with mipmaps.
    static Texture fromFile(const std::filesystem::path& path);

    /// Loads a cubemap from six images ordered +X, -X, +Y, -Y, +Z, -Z.
    static Texture cubemapFromFiles(const std::array<std::filesystem::path, 6>& faces);

    void bind(GLuint unit) const { glBindTextureUnit(unit, m_handle.get()); }

    [[nodiscard]] GLuint id() const { return m_handle.get(); }
    [[nodiscard]] Kind kind() const { return m_kind; }
    [[nodiscard]] glm::ivec2 size() const { return m_size; }

private:
    Texture(GLuint id, Kind kind, glm::ivec2 size) : m_handle(id), m_kind(kind), m_size(size) {}

    GlHandle<TextureDeleter> m_handle;
    Kind m_kind = Kind::Texture2D;
    glm::ivec2 m_size{0};
};

} // namespace engine::gfx
