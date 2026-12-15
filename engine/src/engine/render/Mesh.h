#pragma once

#include "engine/gfx/Buffer.h"
#include "engine/render/MeshData.h"

namespace engine {

/// Per-instance vertex data streamed by the renderer (attribute locations 3-7).
struct InstanceData {
    glm::mat4 model{1.0f};
    glm::vec4 color{1.0f};
};

/// Immutable GPU mesh. Instance data is bound per draw call at `kInstanceBinding`.
class Mesh {
public:
    static constexpr GLuint kVertexBinding = 0;
    static constexpr GLuint kInstanceBinding = 1;

    explicit Mesh(const MeshData& data);

    /// Points the instance attributes at `buffer` starting at `firstInstance`.
    void bindInstances(const gfx::Buffer& buffer, std::size_t firstInstance) const;
    void drawInstanced(GLsizei instanceCount) const;

    [[nodiscard]] const Aabb& bounds() const { return m_bounds; }
    [[nodiscard]] Topology topology() const { return m_topology; }
    [[nodiscard]] std::size_t indexCount() const { return static_cast<std::size_t>(m_indexCount); }

private:
    gfx::GlHandle<gfx::VertexArrayDeleter> m_vao;
    gfx::Buffer m_vertices;
    gfx::Buffer m_indices;
    GLsizei m_indexCount = 0;
    Topology m_topology = Topology::Triangles;
    Aabb m_bounds;
};

} // namespace engine
