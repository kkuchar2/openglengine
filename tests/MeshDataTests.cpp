#include "TestHelpers.h"

#include <engine/render/Primitives.h>

#include <cmath>

using engine::MeshData;
using engine::Topology;

namespace {

/// Every triangle must wind counter-clockwise when seen from the side its vertex normals face.
void checkWindingMatchesNormals(const MeshData& mesh) {
    REQUIRE(mesh.topology == Topology::Triangles);
    REQUIRE(mesh.indices.size() % 3 == 0);

    std::size_t checked = 0;
    for (std::size_t i = 0; i < mesh.indices.size(); i += 3) {
        const auto& a = mesh.vertices[mesh.indices[i]];
        const auto& b = mesh.vertices[mesh.indices[i + 1]];
        const auto& c = mesh.vertices[mesh.indices[i + 2]];
        const glm::vec3 face = glm::cross(b.position - a.position, c.position - a.position);
        if (glm::length(face) < 1e-8f) {
            continue; // degenerate (sphere poles)
        }
        const glm::vec3 averageNormal = a.normal + b.normal + c.normal;
        CHECK(glm::dot(face, averageNormal) > 0.0f);
        ++checked;
    }
    CHECK(checked > 0);
}

void checkUnitNormals(const MeshData& mesh) {
    for (const auto& vertex : mesh.vertices) {
        CHECK(glm::length(vertex.normal) == doctest::Approx(1.0f).epsilon(1e-4));
    }
}

} // namespace

TEST_CASE("Cube primitive") {
    const MeshData cube = engine::primitives::cube();
    CHECK(cube.vertices.size() == 24);
    CHECK(cube.indices.size() == 36);
    checkNear(cube.bounds().min, glm::vec3(-0.5f));
    checkNear(cube.bounds().max, glm::vec3(0.5f));
    checkWindingMatchesNormals(cube);
    checkUnitNormals(cube);
}

TEST_CASE("Sphere primitive") {
    const MeshData sphere = engine::primitives::sphere(16, 8);
    checkWindingMatchesNormals(sphere);
    checkUnitNormals(sphere);
    for (const auto& vertex : sphere.vertices) {
        CHECK(glm::length(vertex.position) == doctest::Approx(0.5f).epsilon(1e-4));
    }
}

TEST_CASE("Plane primitive faces +Y") {
    const MeshData plane = engine::primitives::plane();
    checkWindingMatchesNormals(plane);
    for (const auto& vertex : plane.vertices) {
        checkNear(vertex.normal, {0.0f, 1.0f, 0.0f});
    }
}

TEST_CASE("Wire cube has 12 edges") {
    const MeshData wire = engine::primitives::wireCube();
    CHECK(wire.topology == Topology::Lines);
    CHECK(wire.vertices.size() == 8);
    CHECK(wire.indices.size() == 24);
}

TEST_CASE("Flat height field gets +Y normals") {
    const MeshData field = engine::primitives::heightField(8, 4.0f, [](float, float) { return 0.0f; });
    CHECK(field.vertices.size() == 64);
    CHECK(field.indices.size() == 7 * 7 * 6);
    checkWindingMatchesNormals(field);
    for (const auto& vertex : field.vertices) {
        checkNear(vertex.normal, {0.0f, 1.0f, 0.0f});
    }
}

TEST_CASE("Wavy height field keeps consistent winding") {
    const MeshData field =
        engine::primitives::heightField(32, 10.0f, [](float x, float z) { return std::sin(x) * std::cos(z); });
    checkWindingMatchesNormals(field);
    checkUnitNormals(field);
}
