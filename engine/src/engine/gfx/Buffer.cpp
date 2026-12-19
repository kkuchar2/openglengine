#include "engine/gfx/Buffer.h"

namespace engine::gfx {

Buffer::Buffer() {
    GLuint id = 0;
    glCreateBuffers(1, &id);
    m_handle.reset(id);
}

Buffer Buffer::immutable(std::span<const std::byte> bytes) {
    Buffer buffer;
    glNamedBufferStorage(buffer.id(), static_cast<GLsizeiptr>(bytes.size()), bytes.data(), 0);
    buffer.m_capacity = bytes.size();
    return buffer;
}

Buffer Buffer::storage(std::size_t size) {
    Buffer buffer;
    glNamedBufferStorage(buffer.id(), static_cast<GLsizeiptr>(size), nullptr, 0);
    buffer.m_capacity = size;
    return buffer;
}

void Buffer::upload(std::span<const std::byte> bytes) {
    if (bytes.empty()) {
        return;
    }
    if (bytes.size() > m_capacity) {
        m_capacity = bytes.size() + bytes.size() / 2;
        glNamedBufferData(id(), static_cast<GLsizeiptr>(m_capacity), nullptr, GL_DYNAMIC_DRAW);
    }
    glNamedBufferSubData(id(), 0, static_cast<GLsizeiptr>(bytes.size()), bytes.data());
}

} // namespace engine::gfx
