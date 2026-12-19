#pragma once

#include "engine/gfx/Texture.h"
#include "engine/scene/Components.h"

#include <entt/entity/registry.hpp>
#include <glm/vec3.hpp>

#include <memory>
#include <string>

namespace engine {

struct Environment {
    glm::vec3 lightPosition{30.0f, 60.0f, 40.0f};
    glm::vec3 lightColor{1.0f};
    float ambient = 0.25f;
    glm::vec3 clearColor{0.13f, 0.14f, 0.16f};
    std::shared_ptr<gfx::Texture> skybox; ///< Optional cubemap.
};

/// Where the editor cameras start when the scene is loaded.
struct InitialView {
    glm::vec3 position{0.0f, 12.0f, 45.0f};
    glm::vec3 target{0.0f};
    float topViewHeight = 70.0f; ///< Visible height of the orthographic top view.
    bool singleView = false;     ///< Only open the main viewport for this scene.
    bool shaderPlayground = false; ///< Show the shader playground in place of the 3D viewports.
};

/// A world of entities. Components are plain structs stored in an EnTT registry.
class Scene {
public:
    entt::entity create(std::string name, const Transform& transform = {});
    void destroy(entt::entity entity) { m_registry.destroy(entity); }
    void clear();

    [[nodiscard]] entt::registry& registry() { return m_registry; }
    [[nodiscard]] const entt::registry& registry() const { return m_registry; }

    Environment environment;
    InitialView initialView;

private:
    entt::registry m_registry;
};

} // namespace engine
