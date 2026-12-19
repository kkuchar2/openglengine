#pragma once

#include <imgui.h>

namespace engine {
struct Viewport;
}

namespace engine::editor {

/// Orientation gizmo drawn in the top-right corner of a viewport image:
///  - axis handles show the camera orientation; clicking one looks along that axis
///    (e.g. the green Y handle gives the top view)
///  - the centre square and the label below switch perspective / orthographic
///
/// Returns true while the mouse is over the gizmo, so the viewport does not also
/// start navigating.
bool viewGizmo(Viewport& viewport, ImVec2 imageMin, ImVec2 imageMax, bool imageHovered);

} // namespace engine::editor
