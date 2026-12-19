#pragma once

#include <glm/glm.hpp>

namespace engine {

enum class Projection { Perspective, Orthographic };

/// Free-look camera. Angles are in degrees; yaw 0 looks down -Z, pitch > 0 looks up.
struct Camera {
    static constexpr float kMaxPitch = 89.5f; ///< Degrees; avoids the singularity looking straight up/down.

    glm::vec3 position{0.0f, 5.0f, 10.0f};
    float yaw = 0.0f;
    float pitch = 0.0f;

    Projection projection = Projection::Perspective;
    float fovY = 60.0f;          ///< Perspective vertical field of view, degrees.
    float orthoHeight = 50.0f;   ///< Orthographic visible height in world units.
    float nearPlane = 0.1f;      ///< Perspective only; orthographic views see from -farPlane to farPlane.
    float farPlane = 2000.0f;
    float aspect = 1.0f;

    [[nodiscard]] glm::vec3 forward() const;
    [[nodiscard]] glm::vec3 right() const;
    [[nodiscard]] glm::vec3 up() const;

    [[nodiscard]] glm::mat4 view() const;
    [[nodiscard]] glm::mat4 projectionMatrix() const;
    [[nodiscard]] glm::mat4 viewProjection() const { return projectionMatrix() * view(); }

    /// Points the camera at `target` (pitch is clamped just short of straight up/down).
    void lookAt(const glm::vec3& target);
};

} // namespace engine
