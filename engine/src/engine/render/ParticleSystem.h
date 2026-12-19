#pragma once

#include "engine/gfx/Buffer.h"
#include "engine/gfx/GlHandle.h"
#include "engine/gfx/ShaderProgram.h"
#include "engine/render/Camera.h"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>
#include <memory>

namespace engine {

class AssetManager;

/// Tunables for ParticleSystem, edited live in the inspector.
struct ParticleSettings {
    float attraction = 1.0f; ///< Pull of the moving attractors.
    float swirl = 0.4f;      ///< Spin around the vertical axis.
    float turbulence = 0.5f; ///< Strength of the noise flow field.
    float damping = 0.2f;    ///< Fraction of velocity lost per second.
    float timeScale = 1.0f;
    float pointSize = 2.5f;   ///< In pixels; above 1.5 points are drawn as soft discs.
    float brightness = 0.15f; ///< Particles blend additively, so dense areas glow.
    bool paused = false;
};

/// Millions of particles simulated entirely on the GPU.
///
/// Positions and velocities live in a shader storage buffer. A compute shader advances
/// them every frame and the vertex shader reads the same buffer by gl_VertexID, so the
/// CPU never touches per-particle data and nothing is copied between passes.
class ParticleSystem {
public:
    static constexpr std::uint32_t kAttractors = 4;
    static constexpr std::uint32_t kMaxCount = 16u * 1024u * 1024u;

    ParticleSystem(AssetManager& assets, std::uint32_t count);

    /// Reallocates for `count` particles and reseeds them.
    void resize(std::uint32_t count);
    /// Puts every particle back to its starting state.
    void reset();

    /// Advances the simulation by `dt` seconds (scaled by settings.timeScale).
    void simulate(float dt);
    /// Draws the particles offset by `origin`. Expects depth testing on and additive blending.
    void draw(const Camera& camera, const glm::vec3& origin) const;

    [[nodiscard]] std::uint32_t count() const { return m_count; }
    [[nodiscard]] const std::array<glm::vec4, kAttractors>& attractors() const { return m_attractors; }

    ParticleSettings settings;

private:
    void updateAttractors();

    std::shared_ptr<gfx::ShaderProgram> m_compute;
    std::shared_ptr<gfx::ShaderProgram> m_render;
    gfx::Buffer m_particles;
    gfx::GlHandle<gfx::VertexArrayDeleter> m_emptyVao; ///< Core profile needs a VAO even without attributes.
    std::uint32_t m_count = 0;
    std::uint32_t m_seed = 1;
    float m_time = 0.0f;
    std::array<glm::vec4, kAttractors> m_attractors{}; ///< xyz position, w strength.
};

} // namespace engine
