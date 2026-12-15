#pragma once

#include <doctest/doctest.h>
#include <glm/glm.hpp>

inline void checkNear(const glm::vec3& actual, const glm::vec3& expected, float epsilon = 1e-4f) {
    CHECK(actual.x == doctest::Approx(expected.x).epsilon(epsilon));
    CHECK(actual.y == doctest::Approx(expected.y).epsilon(epsilon));
    CHECK(actual.z == doctest::Approx(expected.z).epsilon(epsilon));
}
