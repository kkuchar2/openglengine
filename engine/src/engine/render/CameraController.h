#pragma once

#include "engine/platform/Input.h"
#include "engine/render/Camera.h"

namespace engine {

/// Per-frame facts about the viewport the controller drives.
struct ViewportInput {
    bool hovered = false;      ///< Mouse is over the image (and not over an overlay such as the gizmo).
    bool keyboard = false;     ///< This viewport receives keyboard navigation.
    float heightPixels = 1.0f; ///< Viewport height, used to pan at "grab" speed.
};

/// Scene-view camera in the style of common editors (Unity, Godot):
///
///  - Right mouse drag: look around; with it held WASD/QE fly, wheel changes fly speed
///  - WASD/QE/arrows when the viewport has focus: move (Shift faster, Ctrl slower)
///  - Middle mouse drag: pan
///  - Alt + left drag: orbit around the pivot; Alt + right drag: zoom
///  - Mouse wheel: zoom towards the pivot
///
/// The controller keeps a pivot point `distance()` in front of the camera. Orbit, zoom
/// and framing work around it, and orthographic cameras derive their size from it, so
/// switching projection keeps the same framing.
class CameraController {
public:
    enum class Mode { None, Look, Pan, Orbit, Zoom };

    float moveSpeed = 10.0f;
    float lookSensitivity = 0.15f; ///< Degrees per pixel.
    float zoomStep = 0.15f;        ///< Fraction of the distance per wheel notch.

    void update(Camera& camera, const Input& input, float dt, const ViewportInput& viewport);

    /// Places the camera so it looks at `pivot` from `distance` away, keeping its orientation.
    void setPivot(Camera& camera, const glm::vec3& pivot, float distance);
    /// Smoothly frames a sphere (e.g. the selected entity's bounds).
    void frame(const Camera& camera, const glm::vec3& center, float radius);
    /// Smoothly turns to look along `direction` around the current pivot.
    void lookAlong(const Camera& camera, const glm::vec3& direction);
    /// Switches projection while keeping what is visible at the pivot the same size.
    void setProjection(Camera& camera, Projection projection);
    void toggleProjection(Camera& camera);

    [[nodiscard]] Mode mode() const { return m_mode; }
    [[nodiscard]] bool dragging() const { return m_mode != Mode::None; }
    [[nodiscard]] bool animating() const { return m_animation.active; }
    [[nodiscard]] float distance() const { return m_distance; }
    [[nodiscard]] glm::vec3 pivot(const Camera& camera) const { return camera.position + camera.forward() * m_distance; }

private:
    struct Pose {
        glm::vec3 pivot{0.0f};
        float yaw = 0.0f;
        float pitch = 0.0f;
        float distance = 1.0f;
    };
    struct Animation {
        bool active = false;
        float elapsed = 0.0f;
        Pose from;
        Pose to;
    };

    void animateTo(const Camera& camera, const Pose& target);
    void apply(Camera& camera, const Pose& pose);
    void dolly(Camera& camera, float factor);
    void syncOrtho(Camera& camera) const;

    Mode m_mode = Mode::None;
    float m_distance = 20.0f;
    Animation m_animation;
};

} // namespace engine
