#include "engine/editor/ViewGizmo.h"

#include "engine/render/Viewport.h"

#include <glm/glm.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

namespace engine::editor {

namespace {

constexpr float kRadius = 46.0f;
constexpr float kMargin = 10.0f;
constexpr float kPositiveHandle = 9.0f;
constexpr float kNegativeHandle = 6.5f;
constexpr float kCenterHalf = 6.5f;

struct Handle {
    glm::vec3 axis;
    ImU32 color;
    const char* label; ///< Drawn on positive handles.
    const char* view;  ///< Name of the view you get by clicking it.
    ImVec2 position{};
    float depth = 0.0f; ///< > 0 points away from the viewer.

    [[nodiscard]] bool positive() const { return axis.x + axis.y + axis.z > 0.0f; }
    [[nodiscard]] float radius() const { return positive() ? kPositiveHandle : kNegativeHandle; }
};

ImU32 withAlpha(ImU32 color, float alpha) {
    const auto a = static_cast<ImU32>(static_cast<float>((color >> IM_COL32_A_SHIFT) & 0xFF) * alpha);
    return (color & ~IM_COL32_A_MASK) | (a << IM_COL32_A_SHIFT);
}

float distance(ImVec2 a, ImVec2 b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

bool contains(ImVec2 min, ImVec2 max, ImVec2 point) {
    return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y;
}

} // namespace

bool viewGizmo(Viewport& viewport, ImVec2 imageMin, ImVec2 imageMax, bool imageHovered) {
    if (imageMax.x - imageMin.x < 4.0f * kRadius || imageMax.y - imageMin.y < 3.0f * kRadius) {
        return false; // too small to be useful
    }

    Camera& camera = viewport.camera;
    const bool ortho = camera.projection == Projection::Orthographic;
    const ImVec2 center(imageMax.x - kMargin - kRadius, imageMin.y + kMargin + kRadius);
    const glm::vec3 right = camera.right();
    const glm::vec3 up = camera.up();
    const glm::vec3 forward = camera.forward();

    const ImU32 red = IM_COL32(230, 75, 75, 255);
    const ImU32 green = IM_COL32(120, 205, 70, 255);
    const ImU32 blue = IM_COL32(75, 135, 240, 255);
    std::array<Handle, 6> handles{{
        {{1.0f, 0.0f, 0.0f}, red, "X", "Right"},
        {{0.0f, 1.0f, 0.0f}, green, "Y", "Top"},
        {{0.0f, 0.0f, 1.0f}, blue, "Z", "Front"},
        {{-1.0f, 0.0f, 0.0f}, red, "", "Left"},
        {{0.0f, -1.0f, 0.0f}, green, "", "Bottom"},
        {{0.0f, 0.0f, -1.0f}, blue, "", "Back"},
    }};
    const float armLength = kRadius - kPositiveHandle - 3.0f;
    for (Handle& handle : handles) {
        handle.position = ImVec2(center.x + glm::dot(handle.axis, right) * armLength,
                                 center.y - glm::dot(handle.axis, up) * armLength);
        handle.depth = glm::dot(handle.axis, forward);
    }
    // Far to near, so nearer handles are drawn on top.
    std::sort(handles.begin(), handles.end(), [](const Handle& a, const Handle& b) { return a.depth > b.depth; });

    // Hit test in front-to-back order: front handles, the centre square, back handles.
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const bool overDisc = imageHovered && distance(mouse, center) <= kRadius;
    int hoveredHandle = -1;
    bool hoveredCenter = false;
    if (overDisc) {
        const auto hit = [&](int i) { return distance(mouse, handles[i].position) <= handles[i].radius() + 2.0f; };
        for (int i = 5; i >= 0 && hoveredHandle < 0; --i) {
            if (handles[i].depth <= 0.0f && hit(i)) hoveredHandle = i;
        }
        if (hoveredHandle < 0) {
            hoveredCenter = std::abs(mouse.x - center.x) <= kCenterHalf + 2.0f &&
                            std::abs(mouse.y - center.y) <= kCenterHalf + 2.0f;
        }
        for (int i = 5; i >= 0 && hoveredHandle < 0 && !hoveredCenter; --i) {
            if (handles[i].depth > 0.0f && hit(i)) hoveredHandle = i;
        }
    }

    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddCircleFilled(center, kRadius, IM_COL32(18, 20, 24, overDisc ? 150 : 90), 48);

    const auto drawHandle = [&](int i) {
        const Handle& handle = handles[i];
        const float alpha = 1.0f - 0.45f * glm::clamp(handle.depth, 0.0f, 1.0f);
        if (handle.positive()) {
            draw->AddLine(center, handle.position, withAlpha(handle.color, alpha), 2.5f);
            draw->AddCircleFilled(handle.position, kPositiveHandle, withAlpha(handle.color, alpha), 20);
            const ImVec2 size = ImGui::CalcTextSize(handle.label);
            draw->AddText(ImVec2(handle.position.x - size.x * 0.5f, handle.position.y - size.y * 0.5f),
                          IM_COL32(15, 15, 15, 255), handle.label);
        } else {
            draw->AddCircleFilled(handle.position, kNegativeHandle, withAlpha(IM_COL32(150, 150, 150, 255), alpha),
                                  20);
            draw->AddCircle(handle.position, kNegativeHandle, withAlpha(handle.color, alpha), 20, 1.5f);
        }
        if (i == hoveredHandle) {
            draw->AddCircle(handle.position, handle.radius() + 2.0f, IM_COL32_WHITE, 20, 2.0f);
        }
    };

    for (int i = 0; i < 6; ++i) {
        if (handles[i].depth > 0.0f) drawHandle(i);
    }
    const ImVec2 cMin(center.x - kCenterHalf, center.y - kCenterHalf);
    const ImVec2 cMax(center.x + kCenterHalf, center.y + kCenterHalf);
    draw->AddRectFilled(cMin, cMax, hoveredCenter ? IM_COL32(255, 255, 255, 255) : IM_COL32(200, 200, 200, 220), 2.0f);
    if (ortho) {
        draw->AddRect(cMin, cMax, IM_COL32(40, 40, 40, 255), 2.0f, 0, 1.5f);
    }
    for (int i = 0; i < 6; ++i) {
        if (handles[i].depth <= 0.0f) drawHandle(i);
    }

    // Label under the disc: "Top (Ortho)", "Persp", ... Click to switch projection.
    const char* viewName = nullptr;
    for (const Handle& handle : handles) {
        if (glm::dot(-forward, handle.axis) > 0.9995f) {
            viewName = handle.view;
        }
    }
    char text[48];
    if (viewName != nullptr) {
        std::snprintf(text, sizeof(text), "%s (%s)", viewName, ortho ? "Ortho" : "Persp");
    } else {
        std::snprintf(text, sizeof(text), "%s", ortho ? "Ortho" : "Persp");
    }
    const ImVec2 textSize = ImGui::CalcTextSize(text);
    const ImVec2 labelMin(center.x - textSize.x * 0.5f - 6.0f, center.y + kRadius + 4.0f);
    const ImVec2 labelMax(center.x + textSize.x * 0.5f + 6.0f, labelMin.y + textSize.y + 4.0f);
    const bool overLabel = imageHovered && contains(labelMin, labelMax, mouse);
    draw->AddRectFilled(labelMin, labelMax, IM_COL32(18, 20, 24, overLabel ? 210 : 140), 4.0f);
    draw->AddText(ImVec2(labelMin.x + 6.0f, labelMin.y + 2.0f), IM_COL32(230, 230, 230, 255), text);

    if (hoveredHandle >= 0) {
        ImGui::SetTooltip("%s view", handles[hoveredHandle].view);
    } else if (hoveredCenter || overLabel) {
        ImGui::SetTooltip("Switch to %s", ortho ? "perspective" : "orthographic");
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        if (hoveredHandle >= 0) {
            // Clicking +Y puts the camera above the pivot, looking down -Y.
            viewport.controller.lookAlong(camera, -handles[hoveredHandle].axis);
        } else if (hoveredCenter || overLabel) {
            viewport.controller.toggleProjection(camera);
        }
    }

    return overDisc || overLabel;
}

} // namespace engine::editor
