#pragma once

#include "engine/platform/Input.h"
#include "engine/render/Camera.h"

namespace engine {

/// Editor-style fly camera.
///  - Hold right mouse inside the viewport to look around (perspective) or pan (orthographic).
///  - While holding it: WASD move, Q/E down/up, Shift faster, Ctrl slower.
///  - Mouse wheel over the viewport changes speed (perspective) or zoom (orthographic).
class CameraController {
public:
    float moveSpeed = 10.0f;
    float lookSensitivity = 0.15f;

    void update(Camera& camera, const Input& input, float dt, bool hovered);

    [[nodiscard]] bool active() const { return m_active; }

private:
    bool m_active = false;
};

} // namespace engine
