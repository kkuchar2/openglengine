#include "TestHelpers.h"

#include <engine/math/Frustum.h>
#include <engine/render/Camera.h>

using engine::Camera;
using engine::Frustum;

namespace {

Camera cameraLookingDownNegativeZ() {
    Camera camera;
    camera.position = {0.0f, 0.0f, 0.0f};
    camera.yaw = 0.0f;
    camera.pitch = 0.0f;
    camera.fovY = 60.0f;
    camera.aspect = 1.0f;
    camera.nearPlane = 0.1f;
    camera.farPlane = 100.0f;
    return camera;
}

} // namespace

TEST_CASE("Frustum planes point inwards and are normalized") {
    const Frustum frustum = Frustum::fromMatrix(cameraLookingDownNegativeZ().viewProjection());
    for (const auto& plane : frustum.planes()) {
        CHECK(glm::length(plane.normal) == doctest::Approx(1.0f));
        CHECK(plane.signedDistance({0.0f, 0.0f, -10.0f}) > 0.0f);
    }
}

TEST_CASE("Frustum keeps visible objects and rejects hidden ones") {
    const Frustum frustum = Frustum::fromMatrix(cameraLookingDownNegativeZ().viewProjection());

    SUBCASE("in front") {
        CHECK(frustum.intersectsSphere({0.0f, 0.0f, -10.0f}, 1.0f));
        CHECK(frustum.intersectsAabb({0.0f, 0.0f, -10.0f}, glm::vec3(1.0f)));
    }
    SUBCASE("behind the camera") {
        CHECK_FALSE(frustum.intersectsSphere({0.0f, 0.0f, 10.0f}, 1.0f));
        CHECK_FALSE(frustum.intersectsAabb({0.0f, 0.0f, 10.0f}, glm::vec3(1.0f)));
    }
    SUBCASE("beyond the far plane") {
        CHECK_FALSE(frustum.intersectsAabb({0.0f, 0.0f, -150.0f}, glm::vec3(1.0f)));
    }
    SUBCASE("far to the side") {
        CHECK_FALSE(frustum.intersectsAabb({100.0f, 0.0f, -10.0f}, glm::vec3(1.0f)));
    }
    SUBCASE("straddling the left plane") {
        // At z = -10 the half-width is tan(30deg) * 10 ~= 5.77.
        CHECK(frustum.intersectsAabb({-6.5f, 0.0f, -10.0f}, glm::vec3(1.0f)));
    }
}

TEST_CASE("Orthographic frustum") {
    Camera camera = cameraLookingDownNegativeZ();
    camera.projection = engine::Projection::Orthographic;
    camera.orthoHeight = 10.0f;

    const Frustum frustum = Frustum::fromMatrix(camera.viewProjection());
    CHECK(frustum.intersectsAabb({4.0f, 4.0f, -50.0f}, glm::vec3(0.5f)));
    CHECK_FALSE(frustum.intersectsAabb({7.0f, 0.0f, -50.0f}, glm::vec3(0.5f)));
}
