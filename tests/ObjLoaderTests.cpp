#include "TestHelpers.h"

#include <engine/assets/ObjLoader.h>

#include <stdexcept>

namespace {
const std::filesystem::path kResources{ENGINE_TEST_RESOURCES};
} // namespace

TEST_CASE("Loads every bundled model with valid indices and unit normals") {
    for (const char* file : {"cube.obj", "sphere.obj", "suzanne.obj", "teapot.obj", "bunny.obj", "cone.obj"}) {
        CAPTURE(file);
        const engine::MeshData mesh = engine::loadObj(kResources / "models" / file);

        REQUIRE_FALSE(mesh.vertices.empty());
        REQUIRE(mesh.indices.size() % 3 == 0);
        for (const auto index : mesh.indices) {
            REQUIRE(index < mesh.vertices.size());
        }
        for (const auto& vertex : mesh.vertices) {
            CHECK(glm::length(vertex.normal) == doctest::Approx(1.0f).epsilon(1e-2));
        }
        CHECK(mesh.bounds().valid());
    }
}

TEST_CASE("Missing file throws") {
    CHECK_THROWS_AS(engine::loadObj(kResources / "models" / "does_not_exist.obj"), std::runtime_error);
}
