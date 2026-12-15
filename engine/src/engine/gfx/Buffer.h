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

    /// Replaces the contents, reallocating (orphaning) the storage when it grows.
    void upload(std::span<const std::byte> bytes);

    [[nodiscard]] GLuint id() const { return m_handle.get(); }
    [[nodiscard]] std::size_t capacity() const { return m_capacity; }

private:
    GlHandle<BufferDeleter> m_handle;
    std::size_t m_capacity = 0;
};

} // namespace engine::gfx
