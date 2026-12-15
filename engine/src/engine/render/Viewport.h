#pragma once

#include "engine/gfx/Framebuffer.h"
#include "engine/render/Camera.h"
#include "engine/render/CameraController.h"
#include "engine/render/Renderer.h"

#include <string>

namespace engine {

/// A camera rendering into its own framebuffer, shown as an editor panel.
struct Viewport {
    std::string name;
    Camera camera;
    CameraController controller;
    gfx::Framebuffer framebuffer;
    RenderStats stats;
    bool visible = false;
    bool hovered = false;
};

} // namespace engine
