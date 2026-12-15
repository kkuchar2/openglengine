#include "engine/gfx/Framebuffer.h"

#include <glm/common.hpp>

#include <stdexcept>

namespace engine::gfx {

Framebuffer::Framebuffer(glm::ivec2 size) : m_size(glm::max(size, glm::ivec2(1))) {
    GLuint id = 0;
    glCreateFramebuffers(1, &id);
    m_framebuffer.reset(id);
    createAttachments();
}

void Framebuffer::resize(glm::ivec2 size) {
    size = glm::max(size, glm::ivec2(1));
    if (size == m_size) {
        return;
    }
    m_size = size;
    createAttachments();
}

void Framebuffer::bind() const {
    glBindFramebuffer(GL_FRAMEBUFFER, m_framebuffer.get());
    glViewport(0, 0, m_size.x, m_size.y);
}

void Framebuffer::createAttachments() {
    GLuint color = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &color);
    glTextureStorage2D(color, 1, GL_RGBA8, m_size.x, m_size.y);
    glTextureParameteri(color, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(color, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(color, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(color, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    m_color.reset(color);

    GLuint depth = 0;
    glCreateRenderbuffers(1, &depth);
    glNamedRenderbufferStorage(depth, GL_DEPTH24_STENCIL8, m_size.x, m_size.y);
    m_depth.reset(depth);

    const GLuint fbo = m_framebuffer.get();
    glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, color, 0);
    glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, depth);

    if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
        throw std::runtime_error("Framebuffer is incomplete");
    }
}

} // namespace engine::gfx
