#include "engine/render/Renderer.h"

#include "engine/assets/AssetManager.h"
#include "engine/math/Frustum.h"
#include "engine/render/ParticleSystem.h"
#include "engine/scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>

#include <unordered_map>

namespace engine {

namespace {

constexpr glm::vec4 kBoundsColor{0.1f, 1.0f, 0.3f, 1.0f};
constexpr float kGridSize = 4000.0f;

struct BatchKey {
    const Mesh* mesh;
    const Material* material;
    bool frustumCull;
    bool operator==(const BatchKey&) const = default;
};

struct BatchKeyHash {
    std::size_t operator()(const BatchKey& key) const noexcept {
        const std::size_t a = std::hash<const void*>{}(key.mesh);
        const std::size_t b = std::hash<const void*>{}(key.material);
        return a ^ (b + 0x9e3779b97f4a7c15ULL + (a << 6) + (a >> 2)) ^ static_cast<std::size_t>(key.frustumCull);
    }
};

} // namespace

Renderer::Renderer(AssetManager& assets)
    : m_unlitShader(assets.shader("unlit")),
      m_gridShader(assets.shader("grid")),
      m_skyboxShader(assets.shader("skybox")),
      m_cube(assets.cube()),
      m_wireCube(assets.wireCube()),
      m_plane(assets.plane()) {}

void Renderer::prepare(const Scene& scene) {
    for (Batch& batch : m_batches) {
        batch.items.clear();
    }

    std::unordered_map<BatchKey, std::size_t, BatchKeyHash> lookup;
    for (std::size_t i = 0; i < m_batches.size(); ++i) {
        lookup.emplace(BatchKey{m_batches[i].mesh, m_batches[i].material, m_batches[i].frustumCull}, i);
    }

    const auto view = scene.registry().view<const Transform, const MeshRenderer>();
    for (auto [entity, transform, renderer] : view.each()) {
        if (!renderer.mesh || !renderer.material || !renderer.material->shader) {
            continue;
        }

        const BatchKey key{renderer.mesh.get(), renderer.material.get(), renderer.frustumCull};
        auto [it, inserted] = lookup.try_emplace(key, m_batches.size());
        if (inserted) {
            m_batches.push_back(Batch{key.mesh, key.material, key.frustumCull, {}});
        }

        const glm::mat4 model = transform.matrix();
        const Aabb bounds = renderer.mesh->bounds().transformed(model);
        m_batches[it->second].items.push_back(Item{model, renderer.tint, bounds.center(), bounds.extents()});
    }

    // Drop batches that are no longer used (their mesh/material may have been freed).
    std::erase_if(m_batches, [](const Batch& batch) { return batch.items.empty(); });
}

void Renderer::setCommonUniforms(const gfx::ShaderProgram& shader, const Scene& scene, const Camera& camera,
                                 const RenderSettings& settings, float time) const {
    shader.set("u_ViewProj", camera.viewProjection());
    shader.set("u_CameraPos", camera.position);
    shader.set("u_LightPos", scene.environment.lightPosition);
    shader.set("u_LightColor", scene.environment.lightColor);
    shader.set("u_Ambient", scene.environment.ambient);
    shader.set("u_ShowNormals", settings.showNormals);
    shader.set("u_Time", time);
}

RenderStats Renderer::render(const Scene& scene, const Camera& camera, gfx::Framebuffer& target,
                             const RenderSettings& settings, float time) {
    RenderStats stats;
    const Frustum frustum = Frustum::fromMatrix(camera.viewProjection());

    // 1. Cull and gather instance data for every batch into one buffer.
    m_instances.clear();
    m_commands.clear();
    std::vector<InstanceData> boundsInstances;

    const auto gather = [&](bool transparent) {
        for (const Batch& batch : m_batches) {
            if (batch.material->transparent != transparent) {
                continue;
            }
            const std::size_t first = m_instances.size();
            const bool cull = settings.frustumCulling && batch.frustumCull;
            for (const Item& item : batch.items) {
                if (cull && !frustum.intersectsAabb(item.boundsCenter, item.boundsExtents)) {
                    ++stats.culled;
                    continue;
                }
                m_instances.push_back({item.model, batch.material->color * item.color});
                if (settings.showBounds) {
                    const glm::mat4 box = glm::scale(glm::translate(glm::mat4(1.0f), item.boundsCenter),
                                                     glm::max(item.boundsExtents * 2.0f, glm::vec3(1e-3f)));
                    boundsInstances.push_back({box, kBoundsColor});
                }
            }
            if (const std::size_t count = m_instances.size() - first; count > 0) {
                m_commands.push_back({batch.mesh, batch.material, first, count});
            }
        }
    };
    gather(false);
    const std::size_t transparentStart = m_commands.size();
    gather(true);

    const std::size_t boundsFirst = m_instances.size();
    m_instances.insert(m_instances.end(), boundsInstances.begin(), boundsInstances.end());

    const std::size_t gridInstance = m_instances.size();
    m_instances.push_back({glm::scale(glm::mat4(1.0f), glm::vec3(kGridSize, 1.0f, kGridSize)), glm::vec4(1.0f)});
    const std::size_t skyboxInstance = m_instances.size();
    m_instances.push_back({glm::mat4(1.0f), glm::vec4(1.0f)});

    m_instanceBuffer.upload(std::as_bytes(std::span(m_instances)));

    // 2. Draw.
    target.bind();
    const glm::vec3& clear = scene.environment.clearColor;
    glClearColor(clear.r, clear.g, clear.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    if (settings.backfaceCulling) {
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
    } else {
        glDisable(GL_CULL_FACE);
    }
    glPolygonMode(GL_FRONT_AND_BACK, settings.wireframe ? GL_LINE : GL_FILL);

    const auto draw = [&](const DrawCommand& command) {
        const gfx::ShaderProgram& shader = *command.material->shader;
        shader.use();
        setCommonUniforms(shader, scene, camera, settings, time);
        shader.set("u_HasTexture", command.material->texture != nullptr);
        if (command.material->texture) {
            command.material->texture->bind(0);
        }
        command.mesh->bindInstances(m_instanceBuffer, command.firstInstance);
        command.mesh->drawInstanced(static_cast<GLsizei>(command.instanceCount));
        ++stats.drawCalls;
        stats.instances += static_cast<std::uint32_t>(command.instanceCount);
    };

    for (std::size_t i = 0; i < transparentStart; ++i) {
        draw(m_commands[i]);
    }
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    if (boundsFirst < gridInstance) {
        m_unlitShader->use();
        setCommonUniforms(*m_unlitShader, scene, camera, settings, time);
        m_wireCube->bindInstances(m_instanceBuffer, boundsFirst);
        m_wireCube->drawInstanced(static_cast<GLsizei>(gridInstance - boundsFirst));
        ++stats.drawCalls;
    }

    // Skybox: drawn after opaque geometry at maximum depth so it only fills empty pixels.
    // It only uses the view rotation; orthographic views borrow a perspective projection
    // so they still get a backdrop.
    if (settings.showSkybox && scene.environment.skybox) {
        glDepthFunc(GL_LEQUAL);
        glDepthMask(GL_FALSE);
        glDisable(GL_CULL_FACE);
        m_skyboxShader->use();
        m_skyboxShader->set("u_View", camera.view());
        m_skyboxShader->set("u_Projection", glm::perspective(glm::radians(camera.fovY), camera.aspect, 0.1f, 10.0f));
        scene.environment.skybox->bind(0);
        m_cube->bindInstances(m_instanceBuffer, skyboxInstance);
        m_cube->drawInstanced(1);
        ++stats.drawCalls;
        glDepthFunc(GL_LESS);
    }

    // Transparent pass: grid and transparent materials, blended, no depth writes.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    for (std::size_t i = transparentStart; i < m_commands.size(); ++i) {
        draw(m_commands[i]);
    }

    if (settings.showGrid) {
        m_gridShader->use();
        setCommonUniforms(*m_gridShader, scene, camera, settings, time);
        m_plane->bindInstances(m_instanceBuffer, gridInstance);
        m_plane->drawInstanced(1);
        ++stats.drawCalls;
    }

    // GPU particles: additive, so draw order between particles does not matter.
    glBlendFunc(GL_ONE, GL_ONE);
    for (auto [entity, transform, emitter] : scene.registry().view<const Transform, const ParticleEmitter>().each()) {
        if (emitter.system) {
            emitter.system->draw(camera, transform.position);
            stats.particles += emitter.system->count();
            ++stats.drawCalls;
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    return stats;
}

} // namespace engine
