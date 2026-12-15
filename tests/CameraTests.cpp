#include "TestHelpers.h"

#include <engine/render/Camera.h>

using engine::Camera;

TEST_CASE("Default orientation looks down -Z") {
    Camera camera;
    camera.yaw = 0.0f;
    camera.pitch = 0.0f;
    checkNear(camera.forward(), {0.0f, 0.0f, -1.0f});
    checkNear(camera.right(), {1.0f, 0.0f, 0.0f});
    checkNear(camera.up(), {0.0f, 1.0f, 0.0f});
}

TEST_CASE("lookAt points the camera at the target") {
    Camera camera;
    camera.position = {3.0f, 4.0f, 5.0f};
    const glm::vec3 target{-2.0f, 1.0f, 0.0f};

    camera.lookAt(target);
    checkNear(camera.forward(), glm::normalize(target - camera.position));
}

TEST_CASE("Pitch is clamped short of the poles") {
    Camera camera;
    camera.position = {0.0f, 10.0f, 0.0f};
    camera.lookAt({0.0f, 0.0f, 0.0f});
    CHECK(camera.pitch > -90.0f);
    CHECK(camera.pitch < -89.0f);
}

TEST_CASE("View matrix maps the camera to the origin") {
    Camera camera;
    camera.position = {1.0f, 2.0f, 3.0f};
    camera.lookAt({0.0f, 0.0f, 0.0f});
    const glm::vec4 origin = camera.view() * glm::vec4(camera.position, 1.0f);
    checkNear(glm::vec3(origin), glm::vec3(0.0f));
}
