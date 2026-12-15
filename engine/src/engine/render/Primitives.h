#pragma once

#include "engine/render/MeshData.h"

#include <functional>

namespace engine::primitives {

/// Unit cube centred at the origin, 24 vertices with flat normals and per-face UVs.
MeshData cube();

/// Unit cube outline (line list), centred at the origin.
MeshData wireCube();

/// Unit square in the XZ plane facing +Y.
MeshData plane();

/// UV sphere with radius 0.5.
MeshData sphere(int segments = 48, int rings = 24);

/// Heightfield over a `size` x `size` square in XZ, sampled `resolution` times per side.
MeshData heightField(int resolution, float size, const std::function<float(float x, float z)>& height);

} // namespace engine::primitives
