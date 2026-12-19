#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include <cstdint>
#include <memory>
#include <string>

namespace engine {

class Mesh;
class ParticleSystem;
struct Material;

struct Name {
    std::string value;
};

struct Transform {
    glm::vec3 position{0.0f};
    glm::quat rotation{1.0f, 0.0f, 0.0f, 0.0f};
    glm::vec3 scale{1.0f};

    [[nodiscard]] glm::mat4 matrix() const {
        glm::mat4 m = glm::mat4_cast(rotation);
        m[0] *= scale.x;
        m[1] *= scale.y;
        m[2] *= scale.z;
        m[3] = glm::vec4(position, 1.0f);
        return m;
    }

    [[nodiscard]] glm::vec3 eulerDegrees() const { return glm::degrees(glm::eulerAngles(rotation)); }
    void setEulerDegrees(const glm::vec3& degrees) { rotation = glm::quat(glm::radians(degrees)); }
};

struct MeshRenderer {
    std::shared_ptr<Mesh> mesh;
    std::shared_ptr<Material> material;
    glm::vec4 tint{1.0f};      ///< Multiplied with the material color; per instance.
    bool frustumCull = true;   ///< Disable for objects that must always draw.
};

/// Rotates the entity continuously around `axis`.
struct Spin {
    glm::vec3 axis{0.0f, 1.0f, 0.0f};
    float radiansPerSecond = 1.0f;
};

enum class BodyType { Static, Kinematic, Dynamic };
enum class ColliderShape { Box, Sphere };

/// Describes a physics body. The physics world creates the body on the next sync
/// and keeps `bodyId` up to date; the entity's Transform is the source of truth for
/// static/kinematic bodies and is written back for dynamic ones.
struct RigidBody {
    static constexpr std::uint32_t kInvalidBody = 0xffffffffu;

    BodyType type = BodyType::Dynamic;
    ColliderShape shape = ColliderShape::Box;
    glm::vec3 halfExtents{0.5f}; ///< Box collider.
    float radius = 0.5f;         ///< Sphere collider.
    float mass = 1.0f;
    float friction = 0.5f;
    float restitution = 0.2f;

    std::uint32_t bodyId = kInvalidBody;
};

/// GPU particle cloud drawn at the entity's position. The system is simulated once per frame.
struct ParticleEmitter {
    std::shared_ptr<ParticleSystem> system;
};

} // namespace engine
