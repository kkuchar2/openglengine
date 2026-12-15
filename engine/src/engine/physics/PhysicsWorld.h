#pragma once

#include <entt/entity/fwd.hpp>
#include <glm/vec3.hpp>

#include <cstddef>
#include <memory>

namespace engine {

struct RigidBody;
struct Transform;

/// Jolt-backed physics world mirroring the scene's RigidBody components.
///
/// Each frame: sync() creates bodies for new RigidBody components and removes bodies
/// whose entity or component is gone; step() advances the simulation; writeBack()
/// copies dynamic body poses into Transform.
class PhysicsWorld {
public:
    PhysicsWorld();
    ~PhysicsWorld();

    PhysicsWorld(const PhysicsWorld&) = delete;
    PhysicsWorld& operator=(const PhysicsWorld&) = delete;

    void sync(entt::registry& registry);
    void step(float dt);
    void writeBack(entt::registry& registry) const;

    /// Moves a body to `transform` immediately (e.g. after editing it in the inspector).
    void teleport(const RigidBody& body, const Transform& transform);

    /// Removes every body.
    void clear();

    void setGravity(const glm::vec3& gravity);
    [[nodiscard]] std::size_t bodyCount() const;

private:
    struct Impl;
    std::unique_ptr<Impl> m_impl;
};

} // namespace engine
