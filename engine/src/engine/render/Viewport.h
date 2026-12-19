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
    bool open = true;          ///< Panel shown; closed from its tab, reopened from the Window menu.
    bool startTopDown = false; ///< On scene load: look straight down (orthographic) instead of the scene's view.

    // Written by the editor every frame.
    bool visible = false;
    bool hovered = false;  ///< Mouse over the image, not over an overlay.
    bool keyboard = false; ///< Receives keyboard navigation.
};

} // namespace engine
