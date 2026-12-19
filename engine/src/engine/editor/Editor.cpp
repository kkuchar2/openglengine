#include "engine/editor/Editor.h"

#include "engine/core/Paths.h"
#include "engine/editor/EditorStyle.h"
#include "engine/editor/ShaderPlayground.h"
#include "engine/editor/ViewGizmo.h"
#include "engine/editor/Widgets.h"
#include "engine/physics/PhysicsWorld.h"
#include "engine/platform/Window.h"
#include "engine/render/Mesh.h"
#include "engine/render/ParticleSystem.h"
#include "engine/scene/Scene.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h> // DockBuilder API

#include <glm/gtc/type_ptr.hpp>

#include <algorithm>
#include <array>
#include <cstdio>

namespace engine {

namespace {

constexpr const char* kHierarchyWindow = "Hierarchy";
constexpr const char* kInspectorWindow = "Inspector";
constexpr const char* kSettingsWindow = "Settings";
constexpr const char* kConsoleWindow = "Console";
constexpr const char* kStatsWindow = "Stats";
constexpr const char* kControlsWindow = "Controls";

void sectionHeader(const char* text) {
    ImGui::Spacing();
    ImGui::SeparatorText(text);
}

/// "250K", "1M", "1.5M" ...
std::string formatCount(std::uint32_t count) {
    char text[32];
    if (count >= 1'000'000) {
        std::snprintf(text, sizeof(text), "%gM", static_cast<double>(count) / 1e6);
    } else if (count >= 1'000) {
        std::snprintf(text, sizeof(text), "%gK", static_cast<double>(count) / 1e3);
    } else {
        std::snprintf(text, sizeof(text), "%u", count);
    }
    return text;
}

bool isWarning(spdlog::level::level_enum level) {
    return level == spdlog::level::warn;
}

bool isError(spdlog::level::level_enum level) {
    return level == spdlog::level::err || level == spdlog::level::critical;
}

} // namespace

Editor::Editor(Window& window) : m_window(window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    // Layout lives next to the executable, independent of the working directory.
    m_iniPath = (paths::executableDir() / "editor.ini").string();
    io.IniFilename = m_iniPath.c_str();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();
    editor::applyStyle();

    ImGui_ImplGlfw_InitForOpenGL(window.handle(), true);
    ImGui_ImplOpenGL3_Init("#version 450");

    m_shaderPlayground = std::make_unique<editor::ShaderPlayground>();
}

Editor::~Editor() {
    m_shaderPlayground.reset();
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Editor::beginFrame() {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
}

void Editor::draw(EditorContext& context) {
    drawMenuBar(context);
    if (m_resetLayout) {
        m_panels = Panels{};
        for (Viewport& viewport : context.viewports) {
            viewport.open = true;
        }
    }
    drawDockspace();

    for (std::size_t i = 0; i < context.viewports.size(); ++i) {
        drawViewport(context.viewports[i]);
        if (context.viewports[i].hovered || context.viewports[i].controller.dragging()) {
            m_keyboardViewport = i;
        }
    }
    // Keyboard navigation goes to the last viewport under the mouse, unless a text field is active.
    const bool typing = ImGui::GetIO().WantTextInput;
    for (std::size_t i = 0; i < context.viewports.size(); ++i) {
        context.viewports[i].keyboard = !typing && i == m_keyboardViewport && context.viewports[i].visible;
    }

    drawHierarchy(context);
    drawInspector(context);
    drawSettings(context);
    drawConsole();
    drawStats(context);
    drawControls();

    // Entering the playground scene opens its windows where the scene views / inspector /
    // console are docked (whatever the saved layout); leaving it closes them again.
    if (context.shaderPlaygroundScene != m_inPlaygroundScene) {
        m_inPlaygroundScene = context.shaderPlaygroundScene;
        m_panels.shaderPlayground = m_inPlaygroundScene;
        if (m_inPlaygroundScene) {
            const auto dockOf = [](const char* name) -> ImGuiID {
                const ImGuiWindow* window = ImGui::FindWindowByName(name);
                return window != nullptr ? window->DockId : 0;
            };
            const char* sceneView = context.viewports.empty() ? "" : context.viewports.front().name.c_str();
            m_shaderPlayground->dockInto(dockOf(sceneView), dockOf(kInspectorWindow), dockOf(kConsoleWindow));
        }
    }
    m_shaderPlayground->draw(&m_panels.shaderPlayground, context.frameSeconds);

    if (m_selectDefaultTabs > 0) {
        --m_selectDefaultTabs;
        for (const char* name : {kInspectorWindow, kConsoleWindow}) {
            ImGuiWindow* window = ImGui::FindWindowByName(name);
            if (window != nullptr && window->DockNode != nullptr && window->DockNode->TabBar != nullptr) {
                window->DockNode->TabBar->NextSelectedTabId = window->TabId;
            }
        }
        if (m_selectDefaultTabs == 0 && !context.viewports.empty()) {
            // Leave focus on the scene view; otherwise the last created panel keeps it and
            // its tab comes back to the front when the OS window is refocused.
            ImGui::SetWindowFocus(context.viewports.front().name.c_str());
        }
    }

    handleShortcuts(context);
    if (m_frameRequested) {
        frameSelection(context);
        m_frameRequested = false;
    }
}

void Editor::endFrame(glm::ivec2 framebufferSize) {
    ImGui::Render();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, framebufferSize.x, framebufferSize.y);
    glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    if ((ImGui::GetIO().ConfigFlags & ImGuiConfigFlags_ViewportsEnable) != 0) {
        GLFWwindow* context = glfwGetCurrentContext();
        ImGui::UpdatePlatformWindows();
        ImGui::RenderPlatformWindowsDefault();
        glfwMakeContextCurrent(context);
    }
}

void Editor::drawMenuBar(EditorContext& context) {
    if (!ImGui::BeginMainMenuBar()) {
        return;
    }

    if (ImGui::BeginMenu("File")) {
        if (ImGui::MenuItem("Reload scene", "Ctrl+R")) {
            context.requestedScene = context.activeScene;
        }
        ImGui::Separator();
        if (ImGui::MenuItem("Exit")) {
            m_window.requestClose();
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Scene")) {
        for (std::size_t i = 0; i < context.sceneNames.size(); ++i) {
            if (ImGui::MenuItem(context.sceneNames[i].c_str(), nullptr, i == context.activeScene)) {
                context.requestedScene = i;
            }
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Window")) {
        for (Viewport& viewport : context.viewports) {
            ImGui::MenuItem(viewport.name.c_str(), nullptr, &viewport.open);
        }
        ImGui::Separator();
        ImGui::MenuItem(kHierarchyWindow, nullptr, &m_panels.hierarchy);
        ImGui::MenuItem(kInspectorWindow, nullptr, &m_panels.inspector);
        ImGui::MenuItem(kSettingsWindow, nullptr, &m_panels.settings);
        ImGui::MenuItem(kConsoleWindow, nullptr, &m_panels.console);
        ImGui::MenuItem(kStatsWindow, nullptr, &m_panels.stats);
        ImGui::Separator();
        ImGui::MenuItem("Shader Playground", "F2", &m_panels.shaderPlayground);
        ImGui::Separator();
        if (ImGui::MenuItem("Reset layout")) {
            m_resetLayout = true;
        }
        ImGui::EndMenu();
    }

    if (ImGui::BeginMenu("Help")) {
        ImGui::MenuItem("Controls", "F1", &m_panels.controls);
        ImGui::EndMenu();
    }

    // Right-aligned status: scene name and frame rate.
    char status[160];
    const char* sceneName =
        context.activeScene < context.sceneNames.size() ? context.sceneNames[context.activeScene].c_str() : "";
    std::snprintf(status, sizeof(status), "%s   %.0f FPS", sceneName, static_cast<double>(ImGui::GetIO().Framerate));
    const float width = ImGui::CalcTextSize(status).x;
    ImGui::SameLine(ImGui::GetWindowWidth() - width - ImGui::GetStyle().ItemSpacing.x * 2.0f);
    ImGui::TextDisabled("%s", status);

    ImGui::EndMainMenuBar();
}

void Editor::drawDockspace() {
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
    const ImGuiID dockspace = ImGui::GetID("MainDockspace");

    // Default layout, in the arrangement most editors use:
    //   Hierarchy | Scene views | Inspector / Settings
    //             | Console / Stats  |
    if (m_resetLayout || ImGui::DockBuilderGetNode(dockspace) == nullptr) {
        m_resetLayout = false;
        ImGui::DockBuilderRemoveNode(dockspace);
        ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace, mainViewport->WorkSize);

        ImGuiID center = dockspace;
        const ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.16f, nullptr, &center);
        const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.24f, nullptr, &center);
        const ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.25f, nullptr, &center);
        ImGuiID centerLeft = 0;
        const ImGuiID centerRight = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.5f, nullptr, &centerLeft);

        ImGui::DockBuilderDockWindow("Scene", centerLeft);
        ImGui::DockBuilderDockWindow("Top", centerRight);
        ImGui::DockBuilderDockWindow(kHierarchyWindow, left);
        ImGui::DockBuilderDockWindow(kInspectorWindow, right);
        ImGui::DockBuilderDockWindow(kSettingsWindow, right);
        ImGui::DockBuilderDockWindow(kConsoleWindow, bottom);
        ImGui::DockBuilderDockWindow(kStatsWindow, bottom);
        // Shader playground (closed by default): preview in place of the Scene view, code with the
        // inspector, parameters with the console.
        ImGui::DockBuilderDockWindow(editor::ShaderPlayground::kPreviewWindow, centerLeft);
        ImGui::DockBuilderDockWindow(editor::ShaderPlayground::kEditorWindow, right);
        ImGui::DockBuilderDockWindow(editor::ShaderPlayground::kParamsWindow, bottom);
        ImGui::DockBuilderFinish(dockspace);
        // Tab bars appear a frame after the windows, and newly shown windows can grab the
        // selection for a few more frames, so keep choosing the defaults for a little while.
        m_selectDefaultTabs = 10;
    }

    ImGui::DockSpaceOverViewport(dockspace, mainViewport);
}

void Editor::drawViewport(Viewport& viewport) {
    viewport.hovered = false;
    viewport.visible = false;
    if (!viewport.open) {
        return;
    }

    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    const bool expanded = ImGui::Begin(viewport.name.c_str(), &viewport.open,
                                       ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
    ImGui::PopStyleVar();

    const ImVec2 available = ImGui::GetContentRegionAvail();
    const glm::ivec2 size(static_cast<int>(available.x), static_cast<int>(available.y));
    if (expanded && size.x > 0 && size.y > 0) {
        viewport.visible = true;
        // Docked windows ignore size callbacks, so resize from the measured area.
        viewport.framebuffer.resize(size);
        viewport.camera.aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

        // An invisible button owns the mouse over the image: clicks and drags navigate
        // the camera instead of moving the window.
        const ImVec2 min = ImGui::GetCursorScreenPos();
        const ImVec2 max(min.x + available.x, min.y + available.y);
        ImGui::InvisibleButton("##view", available,
                               ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight |
                                   ImGuiButtonFlags_MouseButtonMiddle);
        const bool imageHovered = ImGui::IsItemHovered();

        ImDrawList* draw = ImGui::GetWindowDrawList();
        draw->AddImage(static_cast<ImTextureID>(viewport.framebuffer.colorTexture()), min, max, ImVec2(0, 1),
                       ImVec2(1, 0));

        const bool overGizmo = editor::viewGizmo(viewport, min, max, imageHovered);
        viewport.hovered = imageHovered && !overGizmo;

        // Overlay: what the mouse does right now, and per-view stats.
        char help[160];
        switch (viewport.controller.mode()) {
            case CameraController::Mode::Look:
                std::snprintf(help, sizeof(help), "Fly: WASD move, Q/E down/up, Shift fast, Ctrl slow, wheel speed (%.1f)",
                              static_cast<double>(viewport.controller.moveSpeed));
                break;
            case CameraController::Mode::Pan: std::snprintf(help, sizeof(help), "Pan"); break;
            case CameraController::Mode::Orbit: std::snprintf(help, sizeof(help), "Orbit"); break;
            case CameraController::Mode::Zoom: std::snprintf(help, sizeof(help), "Zoom"); break;
            case CameraController::Mode::None:
                std::snprintf(help, sizeof(help), "RMB look + WASD fly | MMB pan | Alt+LMB orbit | Wheel zoom | F1 help");
                break;
        }
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 6.0f), IM_COL32(220, 220, 220, 200), help);

        char line[160];
        const RenderStats& stats = viewport.stats;
        if (stats.particles > 0) {
            std::snprintf(line, sizeof(line), "%u draws | %u instances | %s particles", stats.drawCalls, stats.instances,
                          formatCount(stats.particles).c_str());
        } else {
            std::snprintf(line, sizeof(line), "%u draws | %u instances | %u culled", stats.drawCalls, stats.instances,
                          stats.culled);
        }
        draw->AddText(ImVec2(min.x + 8.0f, min.y + 22.0f), IM_COL32(220, 220, 220, 160), line);
    }
    ImGui::End();
}

void Editor::drawHierarchy(EditorContext& context) {
    if (!m_panels.hierarchy) {
        return;
    }
    if (ImGui::Begin(kHierarchyWindow, &m_panels.hierarchy)) {
        entt::registry& registry = context.scene.registry();
        if (m_selected != entt::null && !registry.valid(m_selected)) {
            m_selected = entt::null;
        }

        const auto view = registry.view<const Name>();
        std::vector<entt::entity> entities(view.begin(), view.end());

        // Clipper only submits the visible rows: fine for 64k+ entities.
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(entities.size()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const entt::entity entity = entities[static_cast<std::size_t>(row)];
                const auto& name = view.get<const Name>(entity);
                ImGui::PushID(static_cast<int>(entt::to_integral(entity)));
                if (ImGui::Selectable(name.value.c_str(), entity == m_selected)) {
                    m_selected = entity;
                }
                if (ImGui::IsItemHovered() && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                    m_frameRequested = true; // double-click frames the entity, like F
                }
                ImGui::PopID();
            }
        }
    }
    ImGui::End();
}

void Editor::drawInspector(EditorContext& context) {
    if (!m_panels.inspector) {
        return;
    }
    if (!ImGui::Begin(kInspectorWindow, &m_panels.inspector)) {
        ImGui::End();
        return;
    }

    entt::registry& registry = context.scene.registry();
    if (m_selected == entt::null || !registry.valid(m_selected)) {
        ImGui::TextDisabled("Select an entity in the hierarchy.");
        ImGui::End();
        return;
    }

    if (auto* name = registry.try_get<Name>(m_selected)) {
        ImGui::TextUnformatted(name->value.c_str());
    }
    ImGui::TextDisabled("Entity #%u", static_cast<unsigned>(entt::to_integral(m_selected)));

    if (auto* transform = registry.try_get<Transform>(m_selected)) {
        sectionHeader("Transform");
        bool changed = ImGui::DragFloat3("Position", glm::value_ptr(transform->position), 0.05f);
        glm::vec3 euler = transform->eulerDegrees();
        if (ImGui::DragFloat3("Rotation", glm::value_ptr(euler), 0.5f)) {
            transform->setEulerDegrees(euler);
            changed = true;
        }
        ImGui::DragFloat3("Scale", glm::value_ptr(transform->scale), 0.01f, 0.001f, 1000.0f);

        if (changed) {
            if (const auto* body = registry.try_get<RigidBody>(m_selected)) {
                context.physics.teleport(*body, *transform);
            }
        }
    }

    if (auto* renderer = registry.try_get<MeshRenderer>(m_selected)) {
        sectionHeader("Mesh Renderer");
        ImGui::ColorEdit4("Tint", glm::value_ptr(renderer->tint));
        ImGui::Checkbox("Frustum cull", &renderer->frustumCull);
        if (renderer->material && renderer->material->shader) {
            ImGui::TextDisabled("Shader: %s", renderer->material->shader->name().c_str());
        }
    }

    if (auto* spin = registry.try_get<Spin>(m_selected)) {
        sectionHeader("Spin");
        ImGui::DragFloat3("Axis", glm::value_ptr(spin->axis), 0.01f);
        ImGui::DragFloat("Speed (rad/s)", &spin->radiansPerSecond, 0.01f);
    }

    if (const auto* body = registry.try_get<RigidBody>(m_selected)) {
        sectionHeader("Rigid Body");
        static constexpr const char* kTypes[] = {"Static", "Kinematic", "Dynamic"};
        ImGui::Text("Type: %s", kTypes[static_cast<int>(body->type)]);
        ImGui::Text("Shape: %s", body->shape == ColliderShape::Box ? "Box" : "Sphere");
        ImGui::Text("Mass: %.2f", static_cast<double>(body->mass));
    }

    if (auto* emitter = registry.try_get<ParticleEmitter>(m_selected); emitter != nullptr && emitter->system) {
        sectionHeader("Particle Emitter");
        ParticleSystem& system = *emitter->system;

        static constexpr std::array<std::uint32_t, 8> kCounts{250'000,   500'000,   1'000'000, 2'000'000,
                                                              4'000'000, 8'000'000, 12'000'000, 16'000'000};
        // Presets on the left, exact number on the right (applied on Enter).
        const float spacing = ImGui::GetStyle().ItemInnerSpacing.x;
        const float field = editor::numberFieldWidth() * 1.4f;
        ImGui::SetNextItemWidth(ImGui::CalcItemWidth() - field - spacing);
        if (ImGui::BeginCombo("##countPresets", formatCount(system.count()).c_str())) {
            for (const std::uint32_t count : kCounts) {
                if (ImGui::Selectable(formatCount(count).c_str(), count == system.count())) {
                    system.resize(count);
                }
            }
            ImGui::EndCombo();
        }
        ImGui::SameLine(0.0f, spacing);
        ImGui::SetNextItemWidth(field);
        int typedCount = static_cast<int>(system.count());
        if (ImGui::InputInt("Count", &typedCount, 0, 0, ImGuiInputTextFlags_EnterReturnsTrue)) {
            system.resize(static_cast<std::uint32_t>(
                std::clamp<int>(typedCount, 1, static_cast<int>(ParticleSystem::kMaxCount))));
        }
        ImGui::TextDisabled("GPU memory: %.0f MB", static_cast<double>(system.count()) * 32.0 / (1024.0 * 1024.0));

        ParticleSettings& settings = system.settings;
        editor::toggle("Paused", &settings.paused);
        editor::sliderInput("Point size", &settings.pointSize, 1.0f, 16.0f, 1.0f, 64.0f, "%.1f");
        editor::sliderInput("Brightness", &settings.brightness, 0.01f, 2.0f, 0.001f, 10.0f, "%.3f",
                            ImGuiSliderFlags_Logarithmic);
        editor::sliderInput("Attraction", &settings.attraction, 0.0f, 4.0f, 0.0f, 50.0f);
        editor::sliderInput("Swirl", &settings.swirl, 0.0f, 2.0f, 0.0f, 20.0f);
        editor::sliderInput("Turbulence", &settings.turbulence, 0.0f, 3.0f, 0.0f, 30.0f);
        editor::sliderInput("Damping", &settings.damping, 0.0f, 2.0f, 0.0f, 20.0f);
        editor::sliderInput("Time scale", &settings.timeScale, 0.0f, 4.0f, 0.0f, 20.0f);
        if (ImGui::Button("Reset particles", ImVec2(-1.0f, 0.0f))) {
            system.reset();
        }
    }
    ImGui::End();
}

void Editor::drawSettings(EditorContext& context) {
    if (!m_panels.settings) {
        return;
    }
    if (ImGui::Begin(kSettingsWindow, &m_panels.settings)) {
        sectionHeader("Scene");
        const std::size_t active = context.activeScene;
        const char* preview = active < context.sceneNames.size() ? context.sceneNames[active].c_str() : "";
        ImGui::SetNextItemWidth(-1.0f);
        if (ImGui::BeginCombo("##scene", preview)) {
            for (std::size_t i = 0; i < context.sceneNames.size(); ++i) {
                if (ImGui::Selectable(context.sceneNames[i].c_str(), i == active)) {
                    context.requestedScene = i;
                }
            }
            ImGui::EndCombo();
        }
        if (ImGui::Button("Reload scene", ImVec2(-1.0f, 0.0f))) {
            context.requestedScene = active;
        }

        sectionHeader("Rendering");
        RenderSettings& settings = context.renderSettings;
        bool vsync = m_window.vsync();
        if (editor::toggle("VSync", &vsync)) {
            m_window.setVSync(vsync);
        }
        editor::toggle("Frustum culling", &settings.frustumCulling);
        editor::toggle("Backface culling", &settings.backfaceCulling);
        editor::toggle("Wireframe", &settings.wireframe);
        editor::toggle("Show bounds", &settings.showBounds);
        editor::toggle("Show normals", &settings.showNormals);
        editor::toggle("Grid", &settings.showGrid);
        editor::toggle("Skybox", &settings.showSkybox);

        sectionHeader("Environment");
        Environment& environment = context.scene.environment;
        ImGui::DragFloat3("Light position", glm::value_ptr(environment.lightPosition), 0.5f);
        ImGui::ColorEdit3("Light color", glm::value_ptr(environment.lightColor));
        ImGui::SliderFloat("Ambient", &environment.ambient, 0.0f, 1.0f);
        ImGui::ColorEdit3("Background", glm::value_ptr(environment.clearColor));

        sectionHeader("Physics");
        editor::toggle("Paused", &context.physicsPaused);
    }
    ImGui::End();
}

void Editor::drawConsole() {
    if (!m_panels.console) {
        return;
    }
    if (!ImGui::Begin(kConsoleWindow, &m_panels.console)) {
        ImGui::End();
        return;
    }

    m_logVersion = log::history().copyIfChanged(m_logVersion, m_logEntries);

    int infos = 0;
    int warnings = 0;
    int errors = 0;
    for (const log::Entry& entry : m_logEntries) {
        if (isError(entry.level)) {
            ++errors;
        } else if (isWarning(entry.level)) {
            ++warnings;
        } else {
            ++infos;
        }
    }

    // Toolbar.
    if (ImGui::Button("Clear")) {
        log::history().clear();
    }
    ImGui::SameLine();
    ImGui::Checkbox("Auto-scroll", &m_logAutoScroll);
    ImGui::SameLine();
    char label[32];
    std::snprintf(label, sizeof(label), "Info %d", infos);
    ImGui::Checkbox(label, &m_logShowInfo);
    ImGui::SameLine();
    std::snprintf(label, sizeof(label), "Warnings %d", warnings);
    ImGui::Checkbox(label, &m_logShowWarnings);
    ImGui::SameLine();
    std::snprintf(label, sizeof(label), "Errors %d", errors);
    ImGui::Checkbox(label, &m_logShowErrors);
    ImGui::SameLine();
    m_logFilter.Draw("Filter", 180.0f);
    ImGui::Separator();

    m_logVisible.clear();
    for (std::size_t i = 0; i < m_logEntries.size(); ++i) {
        const log::Entry& entry = m_logEntries[i];
        const bool shown = isError(entry.level) ? m_logShowErrors
                           : isWarning(entry.level) ? m_logShowWarnings
                                                    : m_logShowInfo;
        if (shown && m_logFilter.PassFilter(entry.text.c_str())) {
            m_logVisible.push_back(static_cast<int>(i));
        }
    }

    if (ImGui::BeginChild("##log", ImVec2(0.0f, 0.0f), ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar)) {
        ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, ImVec2(4.0f, 1.0f));
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(m_logVisible.size()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; ++row) {
                const log::Entry& entry = m_logEntries[static_cast<std::size_t>(m_logVisible[static_cast<std::size_t>(row)])];
                ImVec4 color = ImGui::GetStyleColorVec4(ImGuiCol_Text);
                if (isError(entry.level)) {
                    color = ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
                } else if (isWarning(entry.level)) {
                    color = ImVec4(1.0f, 0.8f, 0.35f, 1.0f);
                } else if (entry.level <= spdlog::level::debug) {
                    color = ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled);
                }
                ImGui::PushStyleColor(ImGuiCol_Text, color);
                ImGui::TextUnformatted(entry.text.c_str());
                ImGui::PopStyleColor();
            }
        }
        ImGui::PopStyleVar();

        // Follow new messages while the view is scrolled to the bottom.
        if (m_logAutoScroll && ImGui::GetScrollY() >= ImGui::GetScrollMaxY()) {
            ImGui::SetScrollHereY(1.0f);
        }
    }
    ImGui::EndChild();
    ImGui::End();
}

void Editor::drawStats(const EditorContext& context) {
    if (!m_panels.stats) {
        return;
    }
    if (ImGui::Begin(kStatsWindow, &m_panels.stats)) {
        const ImGuiIO& io = ImGui::GetIO();
        ImGui::Text("%.1f FPS (%.2f ms)", static_cast<double>(io.Framerate),
                    static_cast<double>(context.frameSeconds * 1000.0f));
        ImGui::Text("Entities: %zu", context.scene.registry().view<const Name>().size());
        ImGui::Text("Physics bodies: %zu", context.physics.bodyCount());

        for (const Viewport& viewport : context.viewports) {
            sectionHeader(viewport.name.c_str());
            if (!viewport.visible) {
                ImGui::TextDisabled(viewport.open ? "hidden" : "closed");
                continue;
            }
            ImGui::Text("Draw calls: %u", viewport.stats.drawCalls);
            ImGui::Text("Instances:  %u", viewport.stats.instances);
            ImGui::Text("Culled:     %u", viewport.stats.culled);
            if (viewport.stats.particles > 0) {
                ImGui::Text("Particles:  %u", viewport.stats.particles);
            }
        }
    }
    ImGui::End();
}

void Editor::drawControls() {
    if (!m_panels.controls) {
        return;
    }
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(mainViewport->GetCenter(), ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    if (ImGui::Begin(kControlsWindow, &m_panels.controls,
                     ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoCollapse)) {
        static constexpr std::array<std::array<const char*, 2>, 14> kRows{{
            {"Right mouse drag", "Look around"},
            {"  + W A S D / Q E", "Fly / down, up"},
            {"  + mouse wheel", "Fly speed"},
            {"W A S D, arrows, Q E", "Move (viewport under the mouse)"},
            {"Shift / Ctrl", "Faster / slower"},
            {"Middle mouse drag", "Pan"},
            {"Alt + left drag", "Orbit around the pivot"},
            {"Mouse wheel, Alt + right drag", "Zoom"},
            {"F, double-click in Hierarchy", "Frame the selected entity"},
            {"Gizmo axis", "Look along that axis"},
            {"Gizmo centre / label", "Perspective <-> orthographic"},
            {"Ctrl+R", "Reload scene"},
            {"F1", "Show / hide this window"},
            {"F2", "Shader playground (F5 compiles)"},
        }};
        if (ImGui::BeginTable("##controls", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
            for (const auto& row : kRows) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(row[0]);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(row[1]);
            }
            ImGui::EndTable();
        }
        ImGui::TextDisabled("Closed panels can be reopened from the Window menu.");
    }
    ImGui::End();
}

void Editor::handleShortcuts(EditorContext& context) {
    if (ImGui::GetIO().WantTextInput) {
        return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F1, false)) {
        m_panels.controls = !m_panels.controls;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F2, false)) {
        m_panels.shaderPlayground = !m_panels.shaderPlayground;
    }
    if (ImGui::IsKeyChordPressed(ImGuiMod_Ctrl | ImGuiKey_R)) {
        context.requestedScene = context.activeScene;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_F, false) && !ImGui::GetIO().KeyCtrl) {
        m_frameRequested = true;
    }
}

void Editor::frameSelection(EditorContext& context) {
    entt::registry& registry = context.scene.registry();
    if (m_selected == entt::null || !registry.valid(m_selected) || m_keyboardViewport >= context.viewports.size()) {
        return;
    }
    const auto* transform = registry.try_get<Transform>(m_selected);
    if (transform == nullptr) {
        return;
    }

    glm::vec3 center = transform->position;
    float radius = 1.0f;
    if (const auto* renderer = registry.try_get<MeshRenderer>(m_selected);
        renderer != nullptr && renderer->mesh && renderer->mesh->bounds().valid()) {
        const Aabb bounds = renderer->mesh->bounds().transformed(transform->matrix());
        center = bounds.center();
        radius = glm::length(bounds.extents());
    } else if (registry.all_of<ParticleEmitter>(m_selected)) {
        radius = 60.0f;
    }

    Viewport& viewport = context.viewports[m_keyboardViewport];
    viewport.controller.frame(viewport.camera, center, radius);
}

} // namespace engine
