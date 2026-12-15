#pragma once

#include "engine/render/MeshData.h"

#include <filesystem>

namespace engine {

/// Loads a Wavefront OBJ as a single indexed mesh (all shapes merged, faces triangulated).
/// Normals are generated when the file has none. Throws on failure.
MeshData loadObj(const std::filesystem::path& path);

} // namespace engine
