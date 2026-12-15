#include "engine/scene/Systems.h"

#include "engine/scene/Components.h"

#include <entt/entity/registry.hpp>

namespace engine::systems {

void updateSpin(entt::registry& registry, float dt) {
    const auto view = registry.view<Transform, const Spin>(entt::exclude<RigidBody>);
    for (auto [entity, transform, spin] : view.each()) {
        const glm::quat delta = glm::angleAxis(spin.radiansPerSecond * dt, glm::normalize(spin.axis));
        transform.rotation = glm::normalize(delta * transform.rotation);
    }
}

} // namespace engine::systems
