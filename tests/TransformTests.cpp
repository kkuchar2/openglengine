#include "TestHelpers.h"

#include <engine/scene/Components.h>

#include <glm/gtc/matrix_transform.hpp>

using engine::Transform;

TEST_CASE("Transform::matrix equals translate * rotate * scale") {
    Transform transform;
    transform.position = {1.0f, -2.0f, 3.0f};
    transform.setEulerDegrees({10.0f, 20.0f, 30.0f});
    transform.scale = {2.0f, 3.0f, 4.0f};

    const glm::mat4 expected = glm::translate(glm::mat4(1.0f), transform.position) *
                               glm::mat4_cast(transform.rotation) * glm::scale(glm::mat4(1.0f), transform.scale);
    const glm::mat4 actual = transform.matrix();

    for (int column = 0; column < 4; ++column) {
        for (int row = 0; row < 4; ++row) {
            CHECK(actual[column][row] == doctest::Approx(expected[column][row]).epsilon(1e-5));
        }
    }
}

TEST_CASE("Euler angles round-trip") {
    Transform transform;
    const glm::vec3 angles{15.0f, -40.0f, 70.0f};
    transform.setEulerDegrees(angles);
    checkNear(transform.eulerDegrees(), angles, 1e-3f);
}
