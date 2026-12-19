#pragma once

#include <imgui.h>

namespace engine::editor {

/// Animated on/off switch. Returns true when toggled this frame.
bool toggle(const char* label, bool* value);

/// Slider with a number field next to it for typing an exact value. Typed values may go
/// past the slider range, clamped to [hardMin, hardMax]. Returns true when the value changed.
bool sliderInput(const char* label, float* value, float min, float max, float hardMin, float hardMax,
                 const char* format = "%.2f", ImGuiSliderFlags flags = 0);

/// Width of the number field used by sliderInput, for lining up other rows.
float numberFieldWidth();

} // namespace engine::editor
