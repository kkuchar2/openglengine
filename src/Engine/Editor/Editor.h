#pragma once

#include <Rose/Observable.h>

#include <glad/glad.h>

#include <imgui.h>
#include <imgui_internal.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#include <glm/glm.hpp>
#include <Rose/Property/BooleanProperty.h>
#include <Engine/EngineInternal/Settings.h>
#include "EditorStyle.h"

#include "../Window/Window.h"

class Editor {

    private:
        
        ImGuiIO * io_ptr;

    public:
        
        std::shared_ptr<Observable<glm::vec2>> sceneLeftSizeProperty;
        std::shared_ptr<Observable<glm::vec2>> sceneRightSizeProperty;

        std::shared_ptr<BooleanProperty> enableBoundingBoxesProperty;
        std::shared_ptr<BooleanProperty> enableVsyncProperty;

        Editor(const std::shared_ptr<Window> & window);

        static void DockSpaceBegin();

        static ImGuiID createView(ImGuiID & node_id, ImGuiDir split_dir, float ratio);

        void DockSpaceEnd();

        void renderConsoleWindow();
        
        void renderSettingsWindow();
        
        void renderInfoWindow();

        void renderSceneWindow(const std::string & name, float texWidth, float texHeight, GLuint texture,
                               const std::shared_ptr<Observable<glm::vec2>> & sizeProperty);

        void ToggleButton(const char * str_id, const std::shared_ptr<Observable<bool>> & property);

        void renderFrame(std::shared_ptr<Window> & window, double widths[], double heights[], GLuint textures[]);

        void terminate();
};