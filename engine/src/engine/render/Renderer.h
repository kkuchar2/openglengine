#pragma once

#include "engine/gfx/Buffer.h"
#include "engine/gfx/Framebuffer.h"
#include "engine/render/Camera.h"
#include "engine/render/Material.h"
#include "engine/render/Mesh.h"

#include <cstdint>
#include <memory>
#include <vector>

namespace engine {

class AssetManager;
class Scene;

struct RenderSettings {
    bool frustumCulling = true;
    bool showBounds = false;
    bool showNormals = false;
    bool wireframe = false;
    bool backfaceCulling = true;
    bool showGrid = true;
    bool showSkybox = true;
};

struct RenderStats {
    std::uint32_t drawCalls = 0;
    std::uint32_t instances = 0;
    std::uint32_t culled = 0;
    std::uint32_t particles = 0;
};

/// Draws a scene from a camera into a framebuffer.
///
/// Entities sharing the same mesh and material are batched into one instanced draw.
/// prepare() gathers the scene once per frame; render() can then be called for any
/// number of views (each does its own frustum culling).
class Renderer {
public:
    explicit Renderer(AssetManager& assets);

    void prepare(const Scene& scene);
    RenderStats render(const Scene& scene, const Camera& camera, gfx::Framebuffer& target,
                       const RenderSettings& settings, float time);

private:
    struct Item {
        glm::mat4 model;
        glm::vec4 color;
        glm::vec3 boundsCenter;
        glm::vec3 boundsExtents;
    };

    struct Batch {
        const Mesh* mesh = nullptr;
        const Material* material = nullptr;
        bool frustumCull = true;
        std::vector<Item> items;
    };

    struct DrawCommand {
        const Mesh* mesh;
        const Material* material;
        std::size_t firstInstance;
        std::size_t instanceCount;
    };

    void setCommonUniforms(const gfx::ShaderProgram& shader, const Scene& scene, const Camera& camera,
                           const RenderSettings& settings, float time) const;

    std::vector<Batch> m_batches;
    std::vector<InstanceData> m_instances;
    std::vector<DrawCommand> m_commands;
    gfx::Buffer m_instanceBuffer;

    std::shared_ptr<gfx::ShaderProgram> m_unlitShader;
    std::shared_ptr<gfx::ShaderProgram> m_gridShader;
    std::shared_ptr<gfx::ShaderProgram> m_skyboxShader;
    std::shared_ptr<Mesh> m_cube;
    std::shared_ptr<Mesh> m_wireCube;
    std::shared_ptr<Mesh> m_plane;
};

} // namespace engine
