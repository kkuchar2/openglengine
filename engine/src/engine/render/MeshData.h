#pragma once

#include "engine/math/Bounds.h"

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

namespace engine {

struct Vertex {
    glm::vec3 position{0.0f};
    glm::vec3 normal{0.0f};
    glm::vec2 uv{0.0f};
};

enum class Topology { Triangles, Lines, Points };

/// CPU-side mesh: interleaved vertices + 32-bit indices.
struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<std::uint32_t> indices;
    Topology topology = Topology::Triangles;

    [[nodiscard]] Aabb bounds() const;

    /// Recomputes smooth normals, weighting each face by its corner angle.
    void computeNormals();
};

} // namespace engine
