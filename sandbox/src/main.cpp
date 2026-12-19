#include "Demos.h"

#include <engine/core/Application.h>
#include <engine/core/Log.h>

#include <spdlog/spdlog.h>

#include <cstdlib>
#include <exception>

int main() {
    engine::log::init();

    try {
        engine::Application app({.title = "openglengine sandbox"});
        app.addScene("Instancing (64k cubes)", demos::instancing);
        app.addScene("Physics (Jolt)", demos::physics);
        app.addScene("Models & materials", demos::models);
        app.addScene("GPU particles (1M)", demos::particles);
        app.addScene("Shader playground", demos::shaderPlayground);
        app.run();
    } catch (const std::exception& error) {
        spdlog::critical("{}", error.what());
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
