#pragma once

namespace engine::editor {

/// Animated on/off switch. Returns true when toggled this frame.
bool toggle(const char* label, bool* value);

} // namespace engine::editor
