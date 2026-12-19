#pragma once

#include "engine/gfx/GlHandle.h"

#include <cstddef>
#include <span>

namespace engine::gfx {

/// GPU buffer. Static data uses immutable storage; dynamic data grows on demand.
class Buffer {
public:
    Buffer();

    /// Creates an immutable buffer initialised with `bytes`.
    static Buffer immutable(std::span<const std::byte> bytes);

    /// Creates GPU-only storage of `size` bytes (e.g. for compute shaders). Contents start undefined.
    static Buffer storage(std::size_t size);

    /// Binds the whole buffer to an indexed target such as GL_SHADER_STORAGE_BUFFER.
    void bindBase(GLenum target, GLuint index) const { glBindBufferBase(target, index, m_handle.get()); }

    /// Replaces the contents, reallocating (orphaning) the storage when it grows.
    void upload(std::span<const std::byte> bytes);

    [[nodiscard]] GLuint id() const { return m_handle.get(); }
    [[nodiscard]] std::size_t capacity() const { return m_capacity; }

private:
    GlHandle<BufferDeleter> m_handle;
    std::size_t m_capacity = 0;
};

} // namespace engine::gfx
