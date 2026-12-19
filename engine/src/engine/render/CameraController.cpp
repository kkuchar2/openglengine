#include "engine/render/CameraController.h"

#include <glm/glm.hpp>

#include <cmath>

namespace engine {

namespace {

constexpr float kMinDistance = 0.5f;
constexpr float kMaxDistance = 10000.0f;
constexpr float kAnimationSeconds = 0.3f;

float wrapDegrees(float degrees) {
    return std::remainder(degrees, 360.0f);
}

MouseButton buttonFor(CameraController::Mode mode) {
    switch (mode) {
        case CameraController::Mode::Pan: return MouseButton::Middle;
        case CameraController::Mode::Orbit: return MouseButton::Left;
        default: return MouseButton::Right;
    }
}

float halfFovTan(const Camera& camera) {
    return std::tan(glm::radians(camera.fovY) * 0.5f);
}

} // namespace

void CameraController::update(Camera& camera, const Input& input, float dt, const ViewportInput& viewport) {
    syncOrtho(camera);

    const bool alt = input.isKeyDown(Key::LeftAlt) || input.isKeyDown(Key::RightAlt);
    const bool ortho = camera.projection == Projection::Orthographic;

    // Begin / end mouse drags. A drag keeps going when the cursor leaves the viewport.
    if (m_mode == Mode::None && viewport.hovered) {
        if (input.wasMousePressed(MouseButton::Right)) {
            m_mode = alt ? Mode::Zoom : Mode::Look;
        } else if (input.wasMousePressed(MouseButton::Middle)) {
            m_mode = Mode::Pan;
        } else if (alt && input.wasMousePressed(MouseButton::Left)) {
            m_mode = Mode::Orbit;
        }
    }
    if (m_mode != Mode::None && !input.isMouseDown(buttonFor(m_mode))) {
        m_mode = Mode::None;
    }

    if (m_mode != Mode::None) {
        m_animation.active = false; // the user takes over
    }
    if (m_animation.active) {
        m_animation.elapsed += dt;
        const float t = glm::clamp(m_animation.elapsed / kAnimationSeconds, 0.0f, 1.0f);
        const float s = t * t * (3.0f - 2.0f * t);
        const Pose& a = m_animation.from;
        const Pose& b = m_animation.to;
        apply(camera, {glm::mix(a.pivot, b.pivot, s), glm::mix(a.yaw, b.yaw, s), glm::mix(a.pitch, b.pitch, s),
                       glm::mix(a.distance, b.distance, s)});
        if (t >= 1.0f) {
            m_animation.active = false;
        }
        return;
    }

    // Mouse drags.
    const glm::vec2 delta = input.mouseDelta();
    switch (m_mode) {
        case Mode::Look:
            camera.yaw = wrapDegrees(camera.yaw + delta.x * lookSensitivity);
            camera.pitch = glm::clamp(camera.pitch - delta.y * lookSensitivity, -Camera::kMaxPitch, Camera::kMaxPitch);
            break;
        case Mode::Orbit: {
            const glm::vec3 center = pivot(camera);
            camera.yaw = wrapDegrees(camera.yaw + delta.x * lookSensitivity * 2.0f);
            camera.pitch =
                glm::clamp(camera.pitch - delta.y * lookSensitivity * 2.0f, -Camera::kMaxPitch, Camera::kMaxPitch);
            camera.position = center - camera.forward() * m_distance;
            break;
        }
        case Mode::Pan: {
            // Move so the point under the cursor at the pivot depth follows the mouse.
            const float visibleHeight = ortho ? camera.orthoHeight : 2.0f * m_distance * halfFovTan(camera);
            const float worldPerPixel = visibleHeight / glm::max(viewport.heightPixels, 1.0f);
            camera.position += (-camera.right() * delta.x + camera.up() * delta.y) * worldPerPixel;
            break;
        }
        case Mode::Zoom:
            dolly(camera, std::exp(-(delta.x - delta.y) * 0.005f));
            break;
        case Mode::None:
            break;
    }

    // Mouse wheel: fly speed while looking, otherwise zoom towards the pivot.
    const float scroll = input.scrollDelta();
    if (scroll != 0.0f) {
        if (m_mode == Mode::Look) {
            moveSpeed = glm::clamp(moveSpeed * std::pow(1.2f, scroll), 0.1f, 1000.0f);
        } else if (viewport.hovered) {
            dolly(camera, std::pow(1.0f - zoomStep, scroll));
        }
    }

    // Keyboard movement: while looking, or when this viewport has keyboard focus.
    if (m_mode != Mode::Look && !(m_mode == Mode::None && viewport.keyboard)) {
        return;
    }

    float speedScale = 1.0f;
    if (input.isKeyDown(Key::LeftShift) || input.isKeyDown(Key::RightShift)) {
        speedScale *= 4.0f;
    }
    if (input.isKeyDown(Key::LeftControl) || input.isKeyDown(Key::RightControl)) {
        speedScale *= 0.25f;
    }

    const auto axis = [&input](Key positive, Key alternative, Key negative, Key negativeAlternative) {
        float value = 0.0f;
        if (input.isKeyDown(positive) || input.isKeyDown(alternative)) value += 1.0f;
        if (input.isKeyDown(negative) || input.isKeyDown(negativeAlternative)) value -= 1.0f;
        return value;
    };
    const float forwardAxis = axis(Key::W, Key::Up, Key::S, Key::Down);
    const float rightAxis = axis(Key::D, Key::Right, Key::A, Key::Left);
    const float upAxis = axis(Key::E, Key::PageUp, Key::Q, Key::PageDown);

    if (ortho) {
        // Flat views: WASD pans across the screen, Q/E zooms.
        const float speed = camera.orthoHeight * 0.75f * speedScale;
        const glm::vec3 direction = camera.up() * forwardAxis + camera.right() * rightAxis;
        if (glm::dot(direction, direction) > 0.0f) {
            camera.position += glm::normalize(direction) * speed * dt;
        }
        if (upAxis != 0.0f) {
            dolly(camera, std::exp(-upAxis * 1.5f * speedScale * dt));
        }
        return;
    }

    const glm::vec3 direction =
        camera.forward() * forwardAxis + camera.right() * rightAxis + glm::vec3(0.0f, 1.0f, 0.0f) * upAxis;
    if (glm::dot(direction, direction) > 0.0f) {
        camera.position += glm::normalize(direction) * moveSpeed * speedScale * dt;
    }
}

void CameraController::setPivot(Camera& camera, const glm::vec3& pivot, float distance) {
    m_animation.active = false;
    apply(camera, {pivot, camera.yaw, camera.pitch, distance});
}

void CameraController::frame(const Camera& camera, const glm::vec3& center, float radius) {
    // Distance at which a sphere of `radius` fills the view, plus some margin.
    const float halfFov = glm::radians(camera.fovY) * 0.5f;
    const float distance = glm::max(radius, 0.1f) / std::sin(halfFov) * 1.2f;
    animateTo(camera, {center, camera.yaw, camera.pitch, distance});
}

void CameraController::lookAlong(const Camera& camera, const glm::vec3& direction) {
    const glm::vec3 d = glm::normalize(direction);
    const float pitch =
        glm::clamp(glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f))), -Camera::kMaxPitch, Camera::kMaxPitch);
    // Straight up/down: yaw is arbitrary, use 0 so top/bottom views have +X to the right.
    const float yaw = std::abs(d.y) > 0.999f ? 0.0f : glm::degrees(std::atan2(d.x, -d.z));
    animateTo(camera, {pivot(camera), yaw, pitch, m_distance});
}

void CameraController::setProjection(Camera& camera, Projection projection) {
    camera.projection = projection;
    syncOrtho(camera);
}

void CameraController::toggleProjection(Camera& camera) {
    setProjection(camera, camera.projection == Projection::Perspective ? Projection::Orthographic
                                                                        : Projection::Perspective);
}

void CameraController::animateTo(const Camera& camera, const Pose& target) {
    m_animation.active = true;
    m_animation.elapsed = 0.0f;
    m_animation.from = {pivot(camera), camera.yaw, camera.pitch, m_distance};
    m_animation.to = target;
    // Turn the short way round.
    m_animation.to.yaw = m_animation.from.yaw + wrapDegrees(target.yaw - m_animation.from.yaw);
}

void CameraController::apply(Camera& camera, const Pose& pose) {
    camera.yaw = wrapDegrees(pose.yaw);
    camera.pitch = glm::clamp(pose.pitch, -Camera::kMaxPitch, Camera::kMaxPitch);
    m_distance = glm::clamp(pose.distance, kMinDistance, kMaxDistance);
    camera.position = pose.pivot - camera.forward() * m_distance;
    syncOrtho(camera);
}

void CameraController::dolly(Camera& camera, float factor) {
    const glm::vec3 forward = camera.forward();
    const float wanted = m_distance * factor;
    if (wanted < kMinDistance) {
        // Reached the pivot: keep going by pushing the pivot forward instead.
        camera.position += forward * (m_distance - wanted);
        m_distance = kMinDistance;
    } else {
        const glm::vec3 center = camera.position + forward * m_distance;
        m_distance = glm::min(wanted, kMaxDistance);
        camera.position = center - forward * m_distance;
    }
    syncOrtho(camera);
}

void CameraController::syncOrtho(Camera& camera) const {
    if (camera.projection == Projection::Orthographic) {
        camera.orthoHeight = 2.0f * m_distance * halfFovTan(camera);
    }
}

} // namespace engine
