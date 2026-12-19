#include "engine/render/ParticleSystem.h"

#include "engine/assets/AssetManager.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace engine {

namespace {

constexpr std::uint32_t kLocalSize = 256; // must match local_size_x in particles.comp
constexpr GLuint kParticleBinding = 0;
constexpr std::size_t kParticleBytes = 2 * sizeof(glm::vec4); // position + velocity
constexpr float kGravity = 1500.0f;

enum class Mode : int { Seed = 0, Simulate = 1 };

} // namespace

ParticleSystem::ParticleSystem(AssetManager& assets, std::uint32_t count)
    : m_compute(assets.computeShader("particles")), m_render(assets.shader("particles")) {
    GLuint vao = 0;
    glCreateVertexArrays(1, &vao);
    m_emptyVao.reset(vao);
    resize(count);
}

void ParticleSystem::resize(std::uint32_t count) {
    m_count = std::clamp<std::uint32_t>(count, 1, kMaxCount);
    m_particles = gfx::Buffer::storage(static_cast<std::size_t>(m_count) * kParticleBytes);
    reset();
}

void ParticleSystem::reset() {
    ++m_seed;
    m_time = 0.0f;
    updateAttractors();

    m_particles.bindBase(GL_SHADER_STORAGE_BUFFER, kParticleBinding);
    m_compute->set("u_Mode", static_cast<int>(Mode::Seed));
    m_compute->set("u_Count", m_count);
    m_compute->set("u_Seed", m_seed);
    m_compute->dispatch(m_count, kLocalSize);
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void ParticleSystem::updateAttractors() {
    // Attractors wander on slow Lissajous curves, so the cloud keeps changing shape.
    for (std::uint32_t i = 0; i < kAttractors; ++i) {
        const float k = static_cast<float>(i);
        const float phase = k * 1.5707963f;
        const float t = m_time;
        const glm::vec3 position(28.0f * std::sin(t * 0.21f * (1.0f + 0.13f * k) + phase),
                                 9.0f * std::sin(t * 0.37f + k * 2.1f),
                                 28.0f * std::cos(t * 0.17f * (1.0f + 0.11f * k) + phase * 1.3f));
        m_attractors[i] = glm::vec4(position, kGravity * settings.attraction);
    }
}

void ParticleSystem::simulate(float dt) {
    if (settings.paused || dt <= 0.0f) {
        return;
    }
    // Large steps make the integration unstable; slow frames just run in slow motion.
    const float step = std::min(dt, 1.0f / 30.0f) * settings.timeScale;
    m_time += step;
    updateAttractors();

    m_particles.bindBase(GL_SHADER_STORAGE_BUFFER, kParticleBinding);
    m_compute->set("u_Mode", static_cast<int>(Mode::Simulate));
    m_compute->set("u_Count", m_count);
    m_compute->set("u_Dt", step);
    m_compute->set("u_Time", m_time);
    m_compute->set("u_Swirl", settings.swirl);
    m_compute->set("u_Turbulence", settings.turbulence);
    m_compute->set("u_Damping", settings.damping);
    for (std::uint32_t i = 0; i < kAttractors; ++i) {
        m_compute->set("u_Attractors[" + std::to_string(i) + "]", m_attractors[i]);
    }
    m_compute->dispatch(m_count, kLocalSize);

    // The vertex shader reads the buffer next.
    glMemoryBarrier(GL_SHADER_STORAGE_BARRIER_BIT);
}

void ParticleSystem::draw(const Camera& camera, const glm::vec3& origin) const {
    m_particles.bindBase(GL_SHADER_STORAGE_BUFFER, kParticleBinding);
    m_render->set("u_ViewProj", camera.viewProjection());
    m_render->set("u_Origin", origin);
    m_render->set("u_PointSize", settings.pointSize);
    m_render->set("u_Brightness", settings.brightness);
    m_render->use();

    glEnable(GL_PROGRAM_POINT_SIZE);
    glBindVertexArray(m_emptyVao.get());
    glDrawArrays(GL_POINTS, 0, static_cast<GLsizei>(m_count));
    glDisable(GL_PROGRAM_POINT_SIZE);
}

} // namespace engine
