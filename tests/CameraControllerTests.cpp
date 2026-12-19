#include "TestHelpers.h"

#include <engine/render/CameraController.h>

#include <GLFW/glfw3.h>

#include <cmath>

using engine::Camera;
using engine::CameraController;
using engine::Input;
using engine::Projection;
using engine::ViewportInput;

namespace {

constexpr ViewportInput kHovered{.hovered = true, .keyboard = true, .heightPixels = 600.0f};
constexpr ViewportInput kElsewhere{.hovered = false, .keyboard = false, .heightPixels = 600.0f};

struct Rig {
    Camera camera;
    CameraController controller;
    Input input;

    Rig() {
        camera.position = {0.0f, 0.0f, 10.0f};
        camera.lookAt({0.0f, 0.0f, 0.0f});
        controller.setPivot(camera, {0.0f, 0.0f, 0.0f}, 10.0f);
        input.onCursorMoved(100.0, 100.0);
    }

    // One frame: events happen, then the controller runs.
    template <typename Events>
    void frame(Events&& events, const ViewportInput& viewport = kHovered, float dt = 0.1f) {
        input.newFrame();
        events(input);
        controller.update(camera, input, dt, viewport);
    }
    void frame(const ViewportInput& viewport = kHovered, float dt = 0.1f) {
        frame([](Input&) {}, viewport, dt);
    }
    void settle() {
        for (int i = 0; i < 20; ++i) frame(kElsewhere);
    }
};

} // namespace

TEST_CASE("WASD moves a focused viewport without holding a mouse button") {
    Rig rig;
    rig.frame([](Input& input) { input.onKey(GLFW_KEY_W, GLFW_PRESS); });
    CHECK(rig.camera.position.z < 10.0f);
    CHECK(rig.controller.mode() == CameraController::Mode::None);
}

TEST_CASE("Keys are ignored without keyboard focus") {
    Rig rig;
    rig.frame([](Input& input) { input.onKey(GLFW_KEY_W, GLFW_PRESS); }, kElsewhere);
    checkNear(rig.camera.position, {0.0f, 0.0f, 10.0f});
}

TEST_CASE("Right drag looks around and ends on release") {
    Rig rig;
    rig.frame([](Input& input) { input.onMouseButton(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS); });
    CHECK(rig.controller.mode() == CameraController::Mode::Look);

    const float yaw = rig.camera.yaw;
    rig.frame([](Input& input) { input.onCursorMoved(140.0, 100.0); }, kElsewhere); // keeps going outside
    CHECK(rig.camera.yaw > yaw);

    rig.frame([](Input& input) { input.onMouseButton(GLFW_MOUSE_BUTTON_RIGHT, GLFW_RELEASE); });
    CHECK(rig.controller.mode() == CameraController::Mode::None);
}

TEST_CASE("A drag only starts over the viewport") {
    Rig rig;
    rig.frame([](Input& input) { input.onMouseButton(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS); }, kElsewhere);
    CHECK(rig.controller.mode() == CameraController::Mode::None);
}

TEST_CASE("Alt + left drag orbits around the pivot") {
    Rig rig;
    rig.frame([](Input& input) {
        input.onKey(GLFW_KEY_LEFT_ALT, GLFW_PRESS);
        input.onMouseButton(GLFW_MOUSE_BUTTON_LEFT, GLFW_PRESS);
    });
    CHECK(rig.controller.mode() == CameraController::Mode::Orbit);
    rig.frame([](Input& input) { input.onCursorMoved(160.0, 80.0); });

    checkNear(rig.controller.pivot(rig.camera), {0.0f, 0.0f, 0.0f});
    CHECK(glm::length(rig.camera.position) == doctest::Approx(10.0f).epsilon(1e-4));
    CHECK(rig.camera.position.x != doctest::Approx(0.0f));
}

TEST_CASE("Middle drag pans camera and pivot together") {
    Rig rig;
    rig.frame([](Input& input) { input.onMouseButton(GLFW_MOUSE_BUTTON_MIDDLE, GLFW_PRESS); });
    rig.frame([](Input& input) { input.onCursorMoved(50.0, 100.0); }); // drag left: content follows, camera goes right
    CHECK(rig.camera.position.x > 0.0f);
    CHECK(rig.controller.distance() == doctest::Approx(10.0f));
}

TEST_CASE("Wheel zooms towards the pivot") {
    Rig rig;
    rig.frame([](Input& input) { input.onScroll(1.0); });
    CHECK(rig.controller.distance() < 10.0f);
    checkNear(rig.controller.pivot(rig.camera), {0.0f, 0.0f, 0.0f});
}

TEST_CASE("Wheel while looking changes fly speed instead") {
    Rig rig;
    const float speed = rig.controller.moveSpeed;
    rig.frame([](Input& input) { input.onMouseButton(GLFW_MOUSE_BUTTON_RIGHT, GLFW_PRESS); });
    rig.frame([](Input& input) { input.onScroll(2.0); });
    CHECK(rig.controller.moveSpeed > speed);
    CHECK(rig.controller.distance() == doctest::Approx(10.0f));
}

TEST_CASE("Switching projection keeps the framing at the pivot") {
    Rig rig;
    rig.controller.setProjection(rig.camera, Projection::Orthographic);
    const float expected = 2.0f * 10.0f * std::tan(glm::radians(rig.camera.fovY) * 0.5f);
    CHECK(rig.camera.orthoHeight == doctest::Approx(expected));

    rig.frame([](Input& input) { input.onScroll(1.0); }); // zoom in ortho shrinks the view
    CHECK(rig.camera.orthoHeight < expected);

    rig.controller.toggleProjection(rig.camera);
    CHECK(rig.camera.projection == Projection::Perspective);
    checkNear(rig.controller.pivot(rig.camera), {0.0f, 0.0f, 0.0f});
}

TEST_CASE("lookAlong animates to an axis view around the pivot") {
    Rig rig;
    rig.controller.lookAlong(rig.camera, {0.0f, -1.0f, 0.0f}); // top view
    CHECK(rig.controller.animating());
    rig.settle();
    CHECK_FALSE(rig.controller.animating());
    CHECK(rig.camera.forward().y < -0.999f);
    checkNear(rig.controller.pivot(rig.camera), {0.0f, 0.0f, 0.0f}, 1e-3f);
}

TEST_CASE("frame centres the target and fits its radius") {
    Rig rig;
    rig.controller.frame(rig.camera, {5.0f, 1.0f, -3.0f}, 2.0f);
    rig.settle();
    checkNear(rig.controller.pivot(rig.camera), {5.0f, 1.0f, -3.0f}, 1e-3f);
    CHECK(rig.controller.distance() > 2.0f);
}
