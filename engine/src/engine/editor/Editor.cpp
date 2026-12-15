#include "engine/editor/Editor.h"

#include "engine/editor/EditorStyle.h"
#include "engine/editor/Widgets.h"
#include "engine/physics/PhysicsWorld.h"
#include "engine/platform/Window.h"
#include "engine/scene/Scene.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <imgui_internal.h> // DockBuilder API

#include <glm/gtc/type_ptr.hpp>

#include <cstdint>
#include <cstdio>
#include <vector>

namespace engine {

namespace {

constexpr const char* kHierarchyWindow = "Hierarchy";
constexpr const char* kInspectorWindow = "Inspector";
constexpr const char* kSettingsWindow = "Settings";
constexpr const char* kStatsWindow = "Stats";

void sectionHeader(const char* text) {
    ImGui::Spacing();
    ImGui::SeparatorText(text);
}

} // namespace

Editor::Editor(Window& window) : m_window(window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();
    editor::applyStyle();

    ImGui_ImplGlfw_InitForOpenGL(window.handle(), true);
    ImGui_ImplOpenGL3_Init("#version 450");
}

Editor::~Editor() {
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
    drawDockspace();
    for (Viewport& viewport : context.viewports) {
        drawViewport(viewport);
    }
    drawHierarchy(context);
    drawInspector(context);
    drawSettings(context);
    drawStats(context);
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

void Editor::drawDockspace() {
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();
    const ImGuiID dockspace = ImGui::GetID("MainDockspace");

    // Build the default layout the first time (or whenever imgui.ini has none).
    if (ImGui::DockBuilderGetNode(dockspace) == nullptr) {
        ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace, mainViewport->WorkSize);

        ImGuiID center = dockspace;
        const ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.22f, nullptr, &center);
        ImGuiID rightBottom = 0;
        const ImGuiID rightTop = ImGui::DockBuilderSplitNode(right, ImGuiDir_Up, 0.45f, nullptr, &rightBottom);
        ImGuiID centerLeft = 0;
        const ImGuiID centerRight = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.5f, nullptr, &centerLeft);

        ImGui::DockBuilderDockWindow("Perspective", centerLeft);
        ImGui::DockBuilderDockWindow("Top", centerRight);
        ImGui::DockBuilderDockWindow(kHierarchyWindow, rightTop);
        ImGui::DockBuilderDockWindow(kInspectorWindow, rightBottom);
        ImGui::DockBuilderDockWindow(kSettingsWindow, rightBottom);
        ImGui::DockBuilderDockWindow(kStatsWindow, rightBottom);
        ImGui::DockBuilderFinish(dockspace);
    }

    ImGui::DockSpaceOverViewport(dockspace, mainViewport);
}

void Editor::drawViewport(Viewport& viewport) {
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0.0f, 0.0f));
    viewport.visible = ImGui::Begin(viewport.name.c_str());
    ImGui::PopStyleVar();

    viewport.hovered = false;
    if (viewport.visible) {
        const ImVec2 available = ImGui::GetContentRegionAvail();
        const glm::ivec2 size(static_cast<int>(available.x), static_cast<int>(available.y));

        if (size.x > 0 && size.y > 0) {
            // Docked windows ignore size callbacks, so resize from the measured area.
            viewport.framebuffer.resize(size);
            viewport.camera.aspect = static_cast<float>(size.x) / static_cast<float>(size.y);

            const ImVec2 origin = ImGui::GetCursorScreenPos();
            ImGui::Image(static_cast<ImTextureID>(viewport.framebuffer.colorTexture()), available, ImVec2(0, 1),
                         ImVec2(1, 0));
            viewport.hovered = ImGui::IsItemHovered();

            // Overlay with camera help and per-view stats.
            ImGui::GetWindowDrawList()->AddText(
                ImVec2(origin.x + 8.0f, origin.y + 6.0f), IM_COL32(220, 220, 220, 200),
                viewport.controller.active() ? "WASD/QE move - Shift fast - Ctrl slow"
                                             : "Hold RMB to navigate - wheel: speed/zoom");
            char line[128];
            std::snprintf(line, sizeof(line), "%u draws | %u instances | %u culled", viewport.stats.drawCalls,
                          viewport.stats.instances, viewport.stats.culled);
            ImGui::GetWindowDrawList()->AddText(ImVec2(origin.x + 8.0f, origin.y + 22.0f),
                                                IM_COL32(220, 220, 220, 160), line);
        } else {
            viewport.visible = false;
        }
    }
    ImGui::End();
}

void Editor::drawSettings(EditorContext& context) {
    if (ImGui::Begin(kSettingsWindow)) {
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

void Editor::drawStats(const EditorContext& context) {
    if (ImGui::Begin(kStatsWindow)) {
        const ImGuiIO& io = ImGui::GetIO();
        ImGui::Text("%.1f FPS (%.2f ms)", static_cast<double>(io.Framerate),
                    static_cast<double>(context.frameSeconds * 1000.0f));
        ImGui::Text("Entities: %zu", context.scene.registry().view<const Name>().size());
        ImGui::Text("Physics bodies: %zu", context.physics.bodyCount());

        for (const Viewport& viewport : context.viewports) {
            sectionHeader(viewport.name.c_str());
            if (!viewport.visible) {
                ImGui::TextDisabled("hidden");
                continue;
            }
            ImGui::Text("Draw calls: %u", viewport.stats.drawCalls);
            ImGui::Text("Instances:  %u", viewport.stats.instances);
            ImGui::Text("Culled:     %u", viewport.stats.culled);
        }
    }
    ImGui::End();
}

void Editor::drawHierarchy(EditorContext& context) {
    if (ImGui::Begin(kHierarchyWindow)) {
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
                ImGui::PopID();
            }
        }
    }
    ImGui::End();
}

void Editor::drawInspector(EditorContext& context) {
    if (ImGui::Begin(kInspectorWindow)) {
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
    }
    ImGui::End();
}

} // namespace engine
