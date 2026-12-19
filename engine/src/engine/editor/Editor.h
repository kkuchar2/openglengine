#pragma once

#include "engine/core/Log.h"
#include "engine/render/Renderer.h"
#include "engine/render/Viewport.h"

#include <entt/entity/entity.hpp>
#include <glm/vec2.hpp>
#include <imgui.h>

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace engine {

class PhysicsWorld;
class Scene;
class Window;

namespace editor {
class ShaderPlayground;
}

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
    bool shaderPlaygroundScene = false; ///< Active scene shows the shader playground instead of 3D views.

    std::optional<std::size_t> requestedScene; ///< Set by the editor.
};

/// Dear ImGui based editor UI: main menu, dockable (closable) panels and the scene viewports.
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
    /// Which tool panels are open (viewports keep their own flag). Toggled from the Window menu.
    struct Panels {
        bool hierarchy = true;
        bool inspector = true;
        bool settings = true;
        bool console = true;
        bool stats = true;
        bool controls = false;
        bool shaderPlayground = false;
    };

    void drawMenuBar(EditorContext& context);
    void drawDockspace();
    void drawViewport(Viewport& viewport);
    void drawHierarchy(EditorContext& context);
    void drawInspector(EditorContext& context);
    void drawSettings(EditorContext& context);
    void drawConsole();
    void drawStats(const EditorContext& context);
    void drawControls();
    void handleShortcuts(EditorContext& context);
    void frameSelection(EditorContext& context);

    Window& m_window;
    std::string m_iniPath;
    Panels m_panels;
    bool m_resetLayout = false;
    int m_selectDefaultTabs = 0; ///< Frames left to bring the default tabs to the front after a layout build.

    std::unique_ptr<editor::ShaderPlayground> m_shaderPlayground;
    bool m_inPlaygroundScene = false;

    entt::entity m_selected = entt::null;
    std::size_t m_keyboardViewport = 0; ///< Last viewport under the mouse; gets WASD and F.
    bool m_frameRequested = false;

    // Console state.
    std::vector<log::Entry> m_logEntries;
    std::vector<int> m_logVisible;
    std::uint64_t m_logVersion = 0;
    ImGuiTextFilter m_logFilter;
    bool m_logAutoScroll = true;
    bool m_logShowInfo = true;
    bool m_logShowWarnings = true;
    bool m_logShowErrors = true;
};

} // namespace engine
