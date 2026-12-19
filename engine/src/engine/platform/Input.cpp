#include "engine/platform/Input.h"

#include <GLFW/glfw3.h>

namespace engine {

static_assert(static_cast<int>(Key::W) == GLFW_KEY_W);
static_assert(static_cast<int>(Key::Escape) == GLFW_KEY_ESCAPE);
static_assert(static_cast<int>(Key::LeftShift) == GLFW_KEY_LEFT_SHIFT);
static_assert(static_cast<int>(Key::RightAlt) == GLFW_KEY_RIGHT_ALT);
static_assert(static_cast<int>(Key::PageDown) == GLFW_KEY_PAGE_DOWN);
static_assert(static_cast<int>(MouseButton::Middle) == GLFW_MOUSE_BUTTON_MIDDLE);
static_assert(static_cast<int>(MouseButton::Right) == GLFW_MOUSE_BUTTON_RIGHT);

namespace {

bool validIndex(int value, int max) {
    return value >= 0 && value < max;
}

} // namespace

bool Input::isKeyDown(Key key) const {
    const int index = static_cast<int>(key);
    return validIndex(index, kMaxKeys) && m_keys.test(static_cast<std::size_t>(index));
}

bool Input::wasKeyPressed(Key key) const {
    const int index = static_cast<int>(key);
    return validIndex(index, kMaxKeys) && m_keys.test(static_cast<std::size_t>(index)) &&
           !m_previousKeys.test(static_cast<std::size_t>(index));
}

bool Input::isMouseDown(MouseButton button) const {
    const int index = static_cast<int>(button);
    return validIndex(index, kMaxButtons) && m_buttons.test(static_cast<std::size_t>(index));
}

bool Input::wasMousePressed(MouseButton button) const {
    const int index = static_cast<int>(button);
    return validIndex(index, kMaxButtons) && m_buttons.test(static_cast<std::size_t>(index)) &&
           !m_previousButtons.test(static_cast<std::size_t>(index));
}

void Input::newFrame() {
    m_previousKeys = m_keys;
    m_previousButtons = m_buttons;
    m_mouseDelta = glm::vec2(0.0f);
    m_scrollDelta = 0.0f;
}

void Input::onKey(int key, int action) {
    if (!validIndex(key, kMaxKeys) || action == GLFW_REPEAT) {
        return;
    }
    m_keys.set(static_cast<std::size_t>(key), action == GLFW_PRESS);
}

void Input::onMouseButton(int button, int action) {
    if (!validIndex(button, kMaxButtons)) {
        return;
    }
    m_buttons.set(static_cast<std::size_t>(button), action == GLFW_PRESS);
}

void Input::onCursorMoved(double x, double y) {
    const glm::vec2 position(static_cast<float>(x), static_cast<float>(y));
    if (m_hasMousePosition) {
        m_mouseDelta += position - m_mousePosition;
    }
    m_mousePosition = position;
    m_hasMousePosition = true;
}

void Input::onScroll(double yOffset) {
    m_scrollDelta += static_cast<float>(yOffset);
}

} // namespace engine
