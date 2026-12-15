#include "engine/render/MeshData.h"

#include <cmath>

namespace engine {

Aabb MeshData::bounds() const {
    Aabb box;
    for (const Vertex& vertex : vertices) {
        box.expand(vertex.position);
    }
    return box;
}

void MeshData::computeNormals() {
    if (topology != Topology::Triangles) {
        return;
    }

    for (Vertex& vertex : vertices) {
        vertex.normal = glm::vec3(0.0f);
    }

    const auto cornerAngle = [](const glm::vec3& a, const glm::vec3& b) {
        const float lengths = glm::length(a) * glm::length(b);
        return lengths > 0.0f ? std::acos(glm::clamp(glm::dot(a, b) / lengths, -1.0f, 1.0f)) : 0.0f;
    };

    for (std::size_t i = 0; i + 2 < indices.size(); i += 3) {
        const std::uint32_t ia = indices[i], ib = indices[i + 1], ic = indices[i + 2];
        const glm::vec3& a = vertices[ia].position;
        const glm::vec3& b = vertices[ib].position;
        const glm::vec3& c = vertices[ic].position;

        const glm::vec3 faceNormal = glm::cross(b - a, c - a);
        if (glm::dot(faceNormal, faceNormal) == 0.0f) {
            continue; // degenerate triangle
        }
        const glm::vec3 n = glm::normalize(faceNormal);

        vertices[ia].normal += n * cornerAngle(b - a, c - a);
        vertices[ib].normal += n * cornerAngle(c - b, a - b);
        vertices[ic].normal += n * cornerAngle(a - c, b - c);
    }

    for (Vertex& vertex : vertices) {
        const float lengthSquared = glm::dot(vertex.normal, vertex.normal);
        vertex.normal = lengthSquared > 0.0f ? vertex.normal / std::sqrt(lengthSquared) : glm::vec3(0.0f, 1.0f, 0.0f);
    }
}

} // namespace engine
