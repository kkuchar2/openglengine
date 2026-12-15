#pragma once

#include "engine/gfx/GlHandle.h"

#include <glm/vec2.hpp>

namespace engine::gfx {

/// Off-screen render target: RGBA8 color texture + 24-bit depth / 8-bit stencil.
class Framebuffer {
public:
    Framebuffer() : Framebuffer(glm::ivec2(1)) {}
    explicit Framebuffer(glm::ivec2 size);

    /// Recreates the attachments when the size changes. Sizes below 1 are clamped.
    void resize(glm::ivec2 size);

    /// Binds the framebuffer and sets the viewport to cover it.
    void bind() const;

    [[nodiscard]] glm::ivec2 size() const { return m_size; }
    [[nodiscard]] GLuint colorTexture() const { return m_color.get(); }

private:
    void createAttachments();

    GlHandle<FramebufferDeleter> m_framebuffer;
    GlHandle<TextureDeleter> m_color;
    GlHandle<RenderbufferDeleter> m_depth;
    glm::ivec2 m_size{1};
};

} // namespace engine::gfx
