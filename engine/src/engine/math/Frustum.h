#pragma once

#include "engine/math/Bounds.h"

#include <glm/glm.hpp>

#include <array>

namespace engine {

struct Plane {
    glm::vec3 normal{0.0f, 1.0f, 0.0f};
    float distance = 0.0f;

    [[nodiscard]] float signedDistance(const glm::vec3& point) const { return glm::dot(normal, point) + distance; }
};

/// View frustum extracted from a view-projection matrix (Gribb/Hartmann).
/// Plane normals point inwards.
class Frustum {
public:
    enum Side { Left, Right, Bottom, Top, Near, Far };

    static Frustum fromMatrix(const glm::mat4& viewProjection) {
        const auto row = [&](int i) {
            return glm::vec4(viewProjection[0][i], viewProjection[1][i], viewProjection[2][i], viewProjection[3][i]);
        };
        const glm::vec4 r0 = row(0), r1 = row(1), r2 = row(2), r3 = row(3);

        Frustum frustum;
        const std::array<glm::vec4, 6> raw{r3 + r0, r3 - r0, r3 + r1, r3 - r1, r3 + r2, r3 - r2};
        for (std::size_t i = 0; i < raw.size(); ++i) {
            const float length = glm::length(glm::vec3(raw[i]));
            frustum.m_planes[i] = Plane{glm::vec3(raw[i]) / length, raw[i].w / length};
        }
        return frustum;
    }

    [[nodiscard]] bool intersectsSphere(const glm::vec3& center, float radius) const {
        for (const Plane& plane : m_planes) {
            if (plane.signedDistance(center) < -radius) {
                return false;
            }
        }
        return true;
    }

    /// Conservative test: may report boxes near frustum corners as visible.
    [[nodiscard]] bool intersectsAabb(const glm::vec3& center, const glm::vec3& extents) const {
        for (const Plane& plane : m_planes) {
            const float radius = glm::dot(extents, glm::abs(plane.normal));
            if (plane.signedDistance(center) < -radius) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]] const std::array<Plane, 6>& planes() const { return m_planes; }

private:
    std::array<Plane, 6> m_planes{};
};

} // namespace engine
