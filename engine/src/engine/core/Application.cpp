#include "engine/core/Application.h"

#include "engine/assets/AssetManager.h"
#include "engine/core/Paths.h"
#include "engine/editor/Editor.h"
#include "engine/physics/PhysicsWorld.h"
#include "engine/scene/Systems.h"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <stdexcept>

namespace engine {

namespace {

Viewport makeViewport(std::string name, bool startTopDown) {
    Viewport viewport;
    viewport.name = std::move(name);
    viewport.startTopDown = startTopDown;
    return viewport;
}

} // namespace

Application::Application(const WindowConfig& config)
    : m_window(config),
      m_assets(std::make_unique<AssetManager>(paths::executableDir() / "resources")),
      m_renderer(std::make_unique<Renderer>(*m_assets)),
      m_physics(std::make_unique<PhysicsWorld>()),
      m_editor(std::make_unique<Editor>(m_window)) {
    m_viewports.push_back(makeViewport("Scene", false));
    m_viewports.push_back(makeViewport("Top", true));
}

Application::~Application() {
    // Drop physics bodies and GPU resources referenced by the scene while the
    // context is still alive.
    m_physics->clear();
    m_scene.clear();
}

void Application::addScene(std::string name, SceneBuilder builder) {
    m_sceneNames.push_back(name);
    m_scenes.push_back({std::move(name), std::move(builder)});
}

void Application::loadScene(std::size_t index) {
    const SceneEntry& entry = m_scenes.at(index);
    const auto start = std::chrono::steady_clock::now();

    m_editor->clearSelection();
    m_physics->clear();
    m_scene.clear();
    m_physicsAccumulator = 0.0f;
    entry.build(m_scene, *m_assets);
    m_physics->sync(m_scene.registry());
    m_activeScene = index;

    const InitialView& view = m_scene.initialView;
    for (std::size_t i = 0; i < m_viewports.size(); ++i) {
        m_viewports[i].open = !view.shaderPlayground && (i == 0 || !view.singleView);
    }
    for (Viewport& viewport : m_viewports) {
        Camera& camera = viewport.camera;
        if (viewport.startTopDown) {
            camera.yaw = 0.0f;
            camera.pitch = -Camera::kMaxPitch;
            viewport.controller.setProjection(camera, Projection::Orthographic);
            // Distance whose orthographic size matches the requested visible height.
            const float distance = view.topViewHeight / (2.0f * std::tan(glm::radians(camera.fovY) * 0.5f));
            viewport.controller.setPivot(camera, view.target, distance);
        } else {
            camera.position = view.position;
            camera.lookAt(view.target);
            viewport.controller.setProjection(camera, Projection::Perspective);
            viewport.controller.setPivot(camera, view.target, glm::length(view.target - view.position));
        }
    }

    const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start);
    spdlog::info("Loaded scene '{}' ({} entities, {} bodies) in {:.0f} ms", entry.name,
                 m_scene.registry().view<const Name>().size(), m_physics->bodyCount(), elapsed.count());
}

void Application::run() {
    if (m_scenes.empty()) {
        throw std::logic_error("Application::run() needs at least one scene");
    }
    loadScene(0);

    double previous = m_window.time();
    while (!m_window.shouldClose()) {
        m_window.pollEvents();

        const double now = m_window.time();
        // Clamp long frames (breakpoints, window drags) so the simulation does not explode.
        const float dt = static_cast<float>(std::min(now - previous, 0.25));
        previous = now;

        if (m_pendingScene) {
            loadScene(*m_pendingScene);
            m_pendingScene.reset();
        }

        frame(dt, static_cast<float>(now));
        m_window.swapBuffers();
    }
}

void Application::frame(float dt, float time) {
    entt::registry& registry = m_scene.registry();

    // UI first: it measures the viewports and may edit the scene.
    m_editor->beginFrame();
    EditorContext context{
        .scene = m_scene,
        .physics = *m_physics,
        .renderSettings = m_renderSettings,
        .viewports = m_viewports,
        .sceneNames = m_sceneNames,
        .activeScene = m_activeScene,
        .physicsPaused = m_physicsPaused,
        .frameSeconds = dt,
        .shaderPlaygroundScene = m_scene.initialView.shaderPlayground,
        .requestedScene = std::nullopt,
    };
    m_editor->draw(context);
    m_pendingScene = context.requestedScene;

    bool captureCursor = false;
    for (Viewport& viewport : m_viewports) {
        const ViewportInput input{
            .hovered = viewport.hovered,
            .keyboard = viewport.keyboard,
            .heightPixels = static_cast<float>(viewport.framebuffer.size().y),
        };
        viewport.controller.update(viewport.camera, m_window.input(), dt, input);
        captureCursor = captureCursor || viewport.controller.dragging();
    }
    m_window.setCursorCaptured(captureCursor);

    // Physics runs at a fixed rate, independent of the frame rate.
    m_physics->sync(registry);
    if (!m_physicsPaused) {
        m_physicsAccumulator += dt;
        int steps = 0;
        while (m_physicsAccumulator >= kFixedTimestep && steps < kMaxStepsPerFrame) {
            m_physics->step(kFixedTimestep);
            m_physicsAccumulator -= kFixedTimestep;
            ++steps;
        }
        if (steps == kMaxStepsPerFrame) {
            m_physicsAccumulator = 0.0f; // falling behind: drop time instead of spiralling
        }
        m_physics->writeBack(registry);
        systems::updateSpin(registry, dt);
    }
    systems::updateParticles(registry, dt);

    m_renderer->prepare(m_scene);
    for (Viewport& viewport : m_viewports) {
        if (viewport.visible) {
            viewport.stats = m_renderer->render(m_scene, viewport.camera, viewport.framebuffer, m_renderSettings, time);
        }
    }

    m_editor->endFrame(m_window.framebufferSize());
}

} // namespace engine
