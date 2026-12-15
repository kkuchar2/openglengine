#include "engine/render/Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace engine {

namespace {
constexpr glm::vec3 kWorldUp{0.0f, 1.0f, 0.0f};
constexpr float kMaxPitch = 89.5f;
} // namespace

glm::vec3 Camera::forward() const {
    const float yawRad = glm::radians(yaw);
    const float pitchRad = glm::radians(pitch);
    return {std::cos(pitchRad) * std::sin(yawRad), std::sin(pitchRad), -std::cos(pitchRad) * std::cos(yawRad)};
}

glm::vec3 Camera::right() const {
    return glm::normalize(glm::cross(forward(), kWorldUp));
}

glm::vec3 Camera::up() const {
    return glm::cross(right(), forward());
}

glm::mat4 Camera::view() const {
    return glm::lookAt(position, position + forward(), kWorldUp);
}

glm::mat4 Camera::projectionMatrix() const {
    if (projection == Projection::Orthographic) {
        const float halfHeight = orthoHeight * 0.5f;
        const float halfWidth = halfHeight * aspect;
        return glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, nearPlane, farPlane);
    }
    return glm::perspective(glm::radians(fovY), aspect, nearPlane, farPlane);
}

void Camera::lookAt(const glm::vec3& target) {
    const glm::vec3 direction = target - position;
    if (glm::dot(direction, direction) < 1e-8f) {
        return;
    }
    const glm::vec3 d = glm::normalize(direction);
    pitch = glm::clamp(glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f))), -kMaxPitch, kMaxPitch);
    yaw = glm::degrees(std::atan2(d.x, -d.z));
}

} // namespace engine
