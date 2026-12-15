#pragma once

#include "engine/render/Renderer.h"
#include "engine/render/Viewport.h"

#include <entt/entity/entity.hpp>
#include <glm/vec2.hpp>

#include <cstddef>
#include <optional>
#include <span>
#include <string>

namespace engine {

class PhysicsWorld;
class Scene;
class Window;

/// Everything the editor reads or edits during a frame. The editor writes requests
/// (e.g. a scene switch) back into this struct; the application acts on them.
struct EditorContext {
    Scene& scene;
    PhysicsWorld& physics;
    RenderSettings& renderSettings;
    std::span<Viewport> viewports;
    std::span<const std::string> sceneNames;
    std::size_t activeScene = 0;
    bool& physicsPaused;
    float frameSeconds = 0.0f;

    std::optional<std::size_t> requestedScene; ///< Set by the editor.
};

/// Dear ImGui based editor UI.
class Editor {
public:
    explicit Editor(Window& window);
    ~Editor();

    Editor(const Editor&) = delete;
    Editor& operator=(const Editor&) = delete;

    void beginFrame();
    void draw(EditorContext& context);
    /// Renders the UI to the default framebuffer.
    void endFrame(glm::ivec2 framebufferSize);

    void clearSelection() { m_selected = entt::null; }

private:
    void drawDockspace();
    void drawViewport(Viewport& viewport);
    void drawSettings(EditorContext& context);
    void drawStats(const EditorContext& context);
    void drawHierarchy(EditorContext& context);
    void drawInspector(EditorContext& context);

    Window& m_window;
    entt::entity m_selected = entt::null;
};

} // namespace engine
