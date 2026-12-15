#include "engine/render/Primitives.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>

namespace engine::primitives {

namespace {

/// Appends a quad facing `normal`; `u` x `v` must equal `normal` so the winding is CCW.
void addFace(MeshData& mesh, const glm::vec3& normal, const glm::vec3& u, const glm::vec3& v) {
    const auto base = static_cast<std::uint32_t>(mesh.vertices.size());
    const glm::vec3 center = normal * 0.5f;

    mesh.vertices.push_back({center - u * 0.5f - v * 0.5f, normal, {0.0f, 0.0f}});
    mesh.vertices.push_back({center + u * 0.5f - v * 0.5f, normal, {1.0f, 0.0f}});
    mesh.vertices.push_back({center + u * 0.5f + v * 0.5f, normal, {1.0f, 1.0f}});
    mesh.vertices.push_back({center - u * 0.5f + v * 0.5f, normal, {0.0f, 1.0f}});

    mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
}

} // namespace

MeshData cube() {
    MeshData mesh;
    addFace(mesh, {1, 0, 0}, {0, 0, -1}, {0, 1, 0});
    addFace(mesh, {-1, 0, 0}, {0, 0, 1}, {0, 1, 0});
    addFace(mesh, {0, 1, 0}, {1, 0, 0}, {0, 0, -1});
    addFace(mesh, {0, -1, 0}, {1, 0, 0}, {0, 0, 1});
    addFace(mesh, {0, 0, 1}, {1, 0, 0}, {0, 1, 0});
    addFace(mesh, {0, 0, -1}, {-1, 0, 0}, {0, 1, 0});
    return mesh;
}

MeshData wireCube() {
    MeshData mesh;
    mesh.topology = Topology::Lines;
    for (int i = 0; i < 8; ++i) {
        const glm::vec3 corner((i & 1) ? 0.5f : -0.5f, (i & 2) ? 0.5f : -0.5f, (i & 4) ? 0.5f : -0.5f);
        mesh.vertices.push_back({corner, glm::vec3(0.0f), glm::vec2(0.0f)});
    }
    mesh.indices = {0, 1, 2, 3, 4, 5, 6, 7,  // edges along X
                    0, 2, 1, 3, 4, 6, 5, 7,  // edges along Y
                    0, 4, 1, 5, 2, 6, 3, 7}; // edges along Z
    return mesh;
}

MeshData plane() {
    MeshData mesh;
    const glm::vec3 normal(0.0f, 1.0f, 0.0f);
    const glm::vec3 u(1.0f, 0.0f, 0.0f);
    const glm::vec3 v(0.0f, 0.0f, -1.0f);

    mesh.vertices.push_back({-u * 0.5f - v * 0.5f, normal, {0.0f, 0.0f}});
    mesh.vertices.push_back({u * 0.5f - v * 0.5f, normal, {1.0f, 0.0f}});
    mesh.vertices.push_back({u * 0.5f + v * 0.5f, normal, {1.0f, 1.0f}});
    mesh.vertices.push_back({-u * 0.5f + v * 0.5f, normal, {0.0f, 1.0f}});
    mesh.indices = {0, 1, 2, 0, 2, 3};
    return mesh;
}

MeshData sphere(int segments, int rings) {
    segments = std::max(segments, 3);
    rings = std::max(rings, 2);

    MeshData mesh;
    for (int ring = 0; ring <= rings; ++ring) {
        const float v = static_cast<float>(ring) / static_cast<float>(rings);
        const float theta = v * glm::pi<float>();
        for (int segment = 0; segment <= segments; ++segment) {
            const float u = static_cast<float>(segment) / static_cast<float>(segments);
            const float phi = u * glm::two_pi<float>();
            const glm::vec3 normal(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
            mesh.vertices.push_back({normal * 0.5f, normal, {u, 1.0f - v}});
        }
    }

    const auto stride = static_cast<std::uint32_t>(segments + 1);
    for (std::uint32_t ring = 0; ring < static_cast<std::uint32_t>(rings); ++ring) {
        for (std::uint32_t segment = 0; segment < static_cast<std::uint32_t>(segments); ++segment) {
            const std::uint32_t current = ring * stride + segment;
            const std::uint32_t below = current + stride;
            mesh.indices.insert(mesh.indices.end(), {current, current + 1, below, current + 1, below + 1, below});
        }
    }
    return mesh;
}

MeshData heightField(int resolution, float size, const std::function<float(float, float)>& height) {
    resolution = std::max(resolution, 2);

    MeshData mesh;
    const float step = size / static_cast<float>(resolution - 1);
    const float half = size * 0.5f;

    for (int row = 0; row < resolution; ++row) {
        for (int column = 0; column < resolution; ++column) {
            const float x = -half + static_cast<float>(column) * step;
            const float z = -half + static_cast<float>(row) * step;
            const glm::vec2 uv(static_cast<float>(column) / static_cast<float>(resolution - 1),
                               static_cast<float>(row) / static_cast<float>(resolution - 1));
            mesh.vertices.push_back({{x, height(x, z), z}, glm::vec3(0.0f), uv});
        }
    }

    const auto n = static_cast<std::uint32_t>(resolution);
    for (std::uint32_t row = 0; row + 1 < n; ++row) {
        for (std::uint32_t column = 0; column + 1 < n; ++column) {
            const std::uint32_t topLeft = row * n + column;      // (x-, z-)
            const std::uint32_t topRight = topLeft + 1;          // (x+, z-)
            const std::uint32_t bottomLeft = topLeft + n;        // (x-, z+)
            const std::uint32_t bottomRight = bottomLeft + 1;    // (x+, z+)
            mesh.indices.insert(mesh.indices.end(),
                                {bottomLeft, bottomRight, topRight, bottomLeft, topRight, topLeft});
        }
    }

    mesh.computeNormals();
    return mesh;
}

} // namespace engine::primitives
