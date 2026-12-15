#pragma once

#include <entt/entity/fwd.hpp>

namespace engine::systems {

/// Applies Spin to every entity that is not driven by physics.
void updateSpin(entt::registry& registry, float dt);

} // namespace engine::systems
