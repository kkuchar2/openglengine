#pragma once

#include <glm/vec2.hpp>

#include <bitset>

namespace engine {

/// Key codes. Values match GLFW so they can be forwarded without a lookup table.
enum class Key : int {
    Space = 32,
    A = 65, D = 68, E = 69, F = 70, Q = 81, S = 83, W = 87,
    Escape = 256,
    Right = 262, Left = 263, Down = 264, Up = 265, PageUp = 266, PageDown = 267,
    LeftShift = 340, LeftControl = 341, LeftAlt = 342,
    RightShift = 344, RightControl = 345, RightAlt = 346,
};

enum class MouseButton : int { Left = 0, Right = 1, Middle = 2 };

/// Polled input state. The window feeds it events; game and editor code query it
/// during the frame instead of subscribing to callbacks.
class Input {
public:
    static constexpr int kMaxKeys = 512;
    static constexpr int kMaxButtons = 8;

    [[nodiscard]] bool isKeyDown(Key key) const;
    [[nodiscard]] bool wasKeyPressed(Key key) const;
    [[nodiscard]] bool isMouseDown(MouseButton button) const;
    [[nodiscard]] bool wasMousePressed(MouseButton button) const;

    [[nodiscard]] glm::vec2 mousePosition() const { return m_mousePosition; }
    [[nodiscard]] glm::vec2 mouseDelta() const { return m_mouseDelta; }
    [[nodiscard]] float scrollDelta() const { return m_scrollDelta; }

    // Called by Window.
    void newFrame();
    /// Forget the last cursor position, so a cursor jump (e.g. capture/release) is not a delta.
    void resetMouseTracking() { m_hasMousePosition = false; }
    void onKey(int key, int action);
    void onMouseButton(int button, int action);
    void onCursorMoved(double x, double y);
    void onScroll(double yOffset);

private:
    std::bitset<kMaxKeys> m_keys;
    std::bitset<kMaxKeys> m_previousKeys;
    std::bitset<kMaxButtons> m_buttons;
    std::bitset<kMaxButtons> m_previousButtons;

    glm::vec2 m_mousePosition{0.0f};
    glm::vec2 m_mouseDelta{0.0f};
    float m_scrollDelta = 0.0f;
    bool m_hasMousePosition = false;
};

} // namespace engine
