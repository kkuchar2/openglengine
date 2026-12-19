#pragma once

#include "engine/platform/Input.h"

#include <glm/vec2.hpp>

#include <string>

struct GLFWwindow;

namespace engine {

struct WindowConfig {
    std::string title = "openglengine";
    int width = 1600;
    int height = 900;
    bool vsync = true;
    bool maximized = true;
};

/// Owns GLFW, the native window and its OpenGL 4.5 core context.
class Window {
public:
    explicit Window(const WindowConfig& config);
    ~Window();

    Window(const Window&) = delete;
    Window& operator=(const Window&) = delete;

    [[nodiscard]] bool shouldClose() const;
    void requestClose();

    /// Resets per-frame input state and processes pending OS events.
    void pollEvents();
    void swapBuffers();

    void setVSync(bool enabled);

    /// Hides and locks the cursor (unbounded mouse deltas), e.g. while dragging a camera.
    void setCursorCaptured(bool captured);
    [[nodiscard]] bool vsync() const { return m_vsync; }

    [[nodiscard]] glm::ivec2 framebufferSize() const;
    [[nodiscard]] double time() const;

    [[nodiscard]] GLFWwindow* handle() const { return m_window; }
    [[nodiscard]] Input& input() { return m_input; }
    [[nodiscard]] const Input& input() const { return m_input; }

private:
    void installCallbacks();

    GLFWwindow* m_window = nullptr;
    Input m_input;
    bool m_vsync = true;
    bool m_cursorCaptured = false;
};

} // namespace engine
