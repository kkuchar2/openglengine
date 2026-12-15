#include "engine/gfx/GlDebug.h"

#include <glad/glad.h>
#include <spdlog/spdlog.h>

namespace engine::gfx {

namespace {

void GLAPIENTRY onDebugMessage(GLenum, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* message,
                               const void*) {
    if (type == GL_DEBUG_TYPE_PERFORMANCE) {
        spdlog::debug("GL [perf:{}] {}", id, message); // driver hints, e.g. shader recompiles
        return;
    }

    switch (severity) {
        case GL_DEBUG_SEVERITY_HIGH:
            spdlog::error("GL [{}:{}] {}", type, id, message);
            break;
        case GL_DEBUG_SEVERITY_MEDIUM:
            spdlog::warn("GL [{}:{}] {}", type, id, message);
            break;
        case GL_DEBUG_SEVERITY_LOW:
            spdlog::info("GL [{}:{}] {}", type, id, message);
            break;
        default:
            break; // notifications are too noisy
    }
}

} // namespace

void enableDebugOutput() {
    GLint flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if ((flags & GL_CONTEXT_FLAG_DEBUG_BIT) == 0) {
        return;
    }

    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(onDebugMessage, nullptr);
    spdlog::debug("OpenGL debug output enabled");
}

} // namespace engine::gfx
