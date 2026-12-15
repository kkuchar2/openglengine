#include "engine/core/Application.h"

#include "engine/assets/AssetManager.h"
#include "engine/core/Paths.h"
#include "engine/editor/Editor.h"
#include "engine/physics/PhysicsWorld.h"
#include "engine/scene/Systems.h"

#include <spdlog/spdlog.h>

#include <algorithm>
#include <chrono>
#include <stdexcept>

namespace engine {

namespace {

Viewport makePerspectiveViewport() {
    Viewport viewport;
    viewport.name = "Perspective";
    return viewport;
}

Viewport makeTopViewport() {
    Viewport viewport;
    viewport.name = "Top";
    viewport.camera.projection = Projection::Orthographic;
    viewport.camera.position = {0.0f, 200.0f, 0.0f};
    viewport.camera.pitch = -89.5f;
    viewport.camera.orthoHeight = 70.0f;
    viewport.camera.farPlane = 1000.0f;
    return viewport;
}

} // namespace

Application::Application(const WindowConfig& config)
    : m_window(config),
      m_assets(std::make_unique<AssetManager>(paths::executableDir() / "resources")),
      m_renderer(std::make_unique<Renderer>(*m_assets)),
      m_physics(std::make_unique<PhysicsWorld>()),
      m_editor(std::make_unique<Editor>(m_window)) {
    m_viewports.push_back(makePerspectiveViewport());
    m_viewports.push_back(makeTopViewport());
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

    for (Viewport& viewport : m_viewports) {
        Camera& camera = viewport.camera;
        if (camera.projection == Projection::Perspective) {
            camera.position = m_scene.initialView.position;
            camera.lookAt(m_scene.initialView.target);
        } else {
            const glm::vec3& target = m_scene.initialView.target;
            camera.position = {target.x, camera.position.y, target.z};
            camera.orthoHeight = m_scene.initialView.topViewHeight;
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
        .requestedScene = std::nullopt,
    };
    m_editor->draw(context);
    m_pendingScene = context.requestedScene;

    for (Viewport& viewport : m_viewports) {
        viewport.controller.update(viewport.camera, m_window.input(), dt, viewport.hovered);
    }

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

    m_renderer->prepare(m_scene);
    for (Viewport& viewport : m_viewports) {
        if (viewport.visible) {
            viewport.stats = m_renderer->render(m_scene, viewport.camera, viewport.framebuffer, m_renderSettings, time);
        }
    }

    m_editor->endFrame(m_window.framebufferSize());
}

} // namespace engine
