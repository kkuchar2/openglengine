#pragma once

#include "engine/gfx/ShaderProgram.h"
#include "engine/gfx/Texture.h"

#include <glm/vec4.hpp>

#include <memory>

namespace engine {

/// How a surface is shaded. Shared between many entities; per-entity variation goes
/// into MeshRenderer::tint so instances can still be batched together.
struct Material {
    std::shared_ptr<gfx::ShaderProgram> shader;
    glm::vec4 color{1.0f};
    std::shared_ptr<gfx::Texture> texture; ///< Optional, bound to unit 0.
    bool transparent = false;              ///< Drawn after opaque geometry with blending.
};

} // namespace engine
