#pragma once

#include <GLFW/glfw3.h>
#include <cstdlib>
#include <functional>
#include <glm/glm.hpp>
#include <glad/glad.h>


#include <Rose/Observer.h>


#include "../EngineException.h"

class Window {

    public:

        GLFWwindow * window { nullptr };

        glm::vec2 size = glm::vec2(0.0);

        bool vSyncEnabled = false;

        Window(const int & resX, const int & resY);

        void setKeyCallback(GLFWkeyfun callback);

        void setMouseButtonCallback(GLFWmousebuttonfun callback);

        void setScrollCallback(GLFWscrollfun callback);

        void setCursorPositionCallback(GLFWcursorposfun callback);

        bool shouldBeOpened();

        void setVSyncEnabled(bool & v);

        void glfwSetWindowCenter();

        ~Window();
};