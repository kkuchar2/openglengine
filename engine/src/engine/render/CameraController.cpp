#include "engine/render/CameraController.h"

#include <glm/glm.hpp>

#include <cmath>

namespace engine {

void CameraController::update(Camera& camera, const Input& input, float dt, bool hovered) {
    if (hovered && input.wasMousePressed(MouseButton::Right)) {
        m_active = true;
    }
    if (!input.isMouseDown(MouseButton::Right)) {
        m_active = false;
    }

    const bool ortho = camera.projection == Projection::Orthographic;

    if (hovered && input.scrollDelta() != 0.0f) {
        const float factor = std::pow(1.15f, input.scrollDelta());
        if (ortho) {
            camera.orthoHeight = glm::clamp(camera.orthoHeight / factor, 1.0f, 5000.0f);
        } else {
            moveSpeed = glm::clamp(moveSpeed * factor, 0.5f, 500.0f);
        }
    }

    if (!m_active) {
        return;
    }

    const glm::vec2 delta = input.mouseDelta();
    if (ortho) {
        const float worldPerPixel = camera.orthoHeight / 600.0f;
        camera.position += (-camera.right() * delta.x + camera.up() * delta.y) * worldPerPixel;
    } else {
        camera.yaw += delta.x * lookSensitivity;
        camera.pitch = glm::clamp(camera.pitch - delta.y * lookSensitivity, -89.5f, 89.5f);
    }

    float speed = moveSpeed;
    if (input.isKeyDown(Key::LeftShift)) {
        speed *= 4.0f;
    }
    if (input.isKeyDown(Key::LeftControl)) {
        speed *= 0.25f;
    }

    // Orthographic cameras move in their view plane; perspective cameras fly.
    const glm::vec3 forward = ortho ? camera.up() : camera.forward();
    glm::vec3 direction(0.0f);
    if (input.isKeyDown(Key::W)) direction += forward;
    if (input.isKeyDown(Key::S)) direction -= forward;
    if (input.isKeyDown(Key::D)) direction += camera.right();
    if (input.isKeyDown(Key::A)) direction -= camera.right();
    if (input.isKeyDown(Key::E)) direction += glm::vec3(0.0f, 1.0f, 0.0f);
    if (input.isKeyDown(Key::Q)) direction -= glm::vec3(0.0f, 1.0f, 0.0f);

    if (glm::dot(direction, direction) > 0.0f) {
        camera.position += glm::normalize(direction) * speed * dt;
    }
}

} // namespace engine
