#include "TestHelpers.h"

#include <engine/math/Bounds.h>

#include <glm/gtc/matrix_transform.hpp>

using engine::Aabb;

TEST_CASE("Aabb starts empty and grows to contain points") {
    Aabb box;
    CHECK_FALSE(box.valid());

    box.expand({1.0f, 2.0f, 3.0f});
    box.expand({-1.0f, 0.0f, 1.0f});
    CHECK(box.valid());
    checkNear(box.min, {-1.0f, 0.0f, 1.0f});
    checkNear(box.max, {1.0f, 2.0f, 3.0f});
    checkNear(box.center(), {0.0f, 1.0f, 2.0f});
    checkNear(box.extents(), {1.0f, 1.0f, 1.0f});
}

TEST_CASE("Aabb transformed by translation and scale") {
    const Aabb unit{glm::vec3(-0.5f), glm::vec3(0.5f)};
    glm::mat4 m = glm::translate(glm::mat4(1.0f), {10.0f, 0.0f, 0.0f});
    m = glm::scale(m, {2.0f, 4.0f, 6.0f});

    const Aabb result = unit.transformed(m);
    checkNear(result.center(), {10.0f, 0.0f, 0.0f});
    checkNear(result.extents(), {1.0f, 2.0f, 3.0f});
}

TEST_CASE("Aabb transformed by rotation encloses the rotated box") {
    const Aabb unit{glm::vec3(-0.5f), glm::vec3(0.5f)};
    const glm::mat4 rotation = glm::rotate(glm::mat4(1.0f), glm::radians(45.0f), {0.0f, 1.0f, 0.0f});

    const Aabb result = unit.transformed(rotation);
    const float halfDiagonal = std::sqrt(2.0f) * 0.5f;
    checkNear(result.extents(), {halfDiagonal, 0.5f, halfDiagonal});
}
