#pragma once

#include "engine/platform/Window.h"
#include "engine/render/Renderer.h"
#include "engine/render/Viewport.h"
#include "engine/scene/Scene.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace engine {

class AssetManager;
class Editor;
class PhysicsWorld;

/// Populates an empty scene. Called again whenever the scene is (re)loaded.
using SceneBuilder = std::function<void(Scene& scene, AssetManager& assets)>;

/// Owns the engine subsystems and runs the main loop:
///   poll input -> editor UI -> cameras -> fixed-step physics -> systems -> render -> present
class Application {
public:
    explicit Application(const WindowConfig& config = {});
    ~Application();

    Application(const Application&) = delete;
    Application& operator=(const Application&) = delete;

    void addScene(std::string name, SceneBuilder builder);

    /// Runs until the window is closed. Throws if no scene was added.
    void run();

private:
    struct SceneEntry {
        std::string name;
        SceneBuilder build;
    };

    void loadScene(std::size_t index);
    void frame(float dt, float time);

    static constexpr float kFixedTimestep = 1.0f / 60.0f;
    static constexpr int kMaxStepsPerFrame = 4;

    // Declaration order matters: the window (and its GL context) must outlive every
    // object below that owns GPU resources.
    Window m_window;
    std::unique_ptr<AssetManager> m_assets;
    std::unique_ptr<Renderer> m_renderer;
    std::unique_ptr<PhysicsWorld> m_physics;
    std::unique_ptr<Editor> m_editor;
    std::vector<Viewport> m_viewports;
    Scene m_scene;

    RenderSettings m_renderSettings;
    bool m_physicsPaused = false;
    float m_physicsAccumulator = 0.0f;

    std::vector<SceneEntry> m_scenes;
    std::vector<std::string> m_sceneNames;
    std::size_t m_activeScene = 0;
    std::optional<std::size_t> m_pendingScene;
};

} // namespace engine
