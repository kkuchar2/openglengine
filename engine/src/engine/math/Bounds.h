#pragma once

#include <glm/glm.hpp>

#include <limits>

namespace engine {

/// Axis-aligned bounding box.
struct Aabb {
    glm::vec3 min{std::numeric_limits<float>::max()};
    glm::vec3 max{std::numeric_limits<float>::lowest()};

    [[nodiscard]] bool valid() const { return min.x <= max.x && min.y <= max.y && min.z <= max.z; }
    [[nodiscard]] glm::vec3 center() const { return (min + max) * 0.5f; }
    [[nodiscard]] glm::vec3 extents() const { return (max - min) * 0.5f; }
    [[nodiscard]] glm::vec3 size() const { return max - min; }

    void expand(const glm::vec3& point) {
        min = glm::min(min, point);
        max = glm::max(max, point);
    }

    /// Smallest AABB containing this box after an affine transform (Arvo's method).
    [[nodiscard]] Aabb transformed(const glm::mat4& matrix) const {
        const glm::vec3 c = glm::vec3(matrix * glm::vec4(center(), 1.0f));
        const glm::mat3 absolute{glm::abs(glm::vec3(matrix[0])), glm::abs(glm::vec3(matrix[1])),
                                 glm::abs(glm::vec3(matrix[2]))};
        const glm::vec3 e = absolute * extents();
        return Aabb{c - e, c + e};
    }
};

} // namespace engine
