#include "engine/editor/Widgets.h"

#include <imgui.h>

#include <algorithm>

namespace engine::editor {

bool toggle(const char* label, bool* value) {
    constexpr float kAnimationSeconds = 0.08f;

    const ImVec2 origin = ImGui::GetCursorScreenPos();
    ImDrawList* drawList = ImGui::GetWindowDrawList();

    const float height = ImGui::GetFrameHeight();
    const float width = height * 1.8f;
    const float radius = height * 0.5f;

    ImGui::PushID(label);
    const bool clicked = ImGui::InvisibleButton("##toggle", ImVec2(width, height));
    if (clicked) {
        *value = !*value;
    }

    // Animate the knob using per-widget state storage.
    float& t = *ImGui::GetStateStorage()->GetFloatRef(ImGui::GetID("##anim"), *value ? 1.0f : 0.0f);
    const float step = ImGui::GetIO().DeltaTime / kAnimationSeconds;
    t = std::clamp(*value ? t + step : t - step, 0.0f, 1.0f);
    ImGui::PopID();

    const ImU32 track = ImGui::IsItemHovered() ? IM_COL32(85, 85, 85, 255) : IM_COL32(70, 70, 70, 255);
    const ImU32 knob = *value ? IM_COL32(10, 213, 96, 255) : IM_COL32(235, 235, 235, 255);

    drawList->AddRectFilled(origin, ImVec2(origin.x + width, origin.y + height), track, radius);
    drawList->AddCircleFilled(ImVec2(origin.x + radius + t * (width - 2.0f * radius), origin.y + radius),
                              radius - 2.0f, knob);

    ImGui::SameLine();
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    return clicked;
}

} // namespace engine::editor
