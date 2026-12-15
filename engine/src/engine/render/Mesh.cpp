#include "engine/render/Mesh.h"

#include <cstddef>
#include <stdexcept>

namespace engine {

namespace {

GLenum toGl(Topology topology) {
    switch (topology) {
        case Topology::Lines:
            return GL_LINES;
        case Topology::Points:
            return GL_POINTS;
        case Topology::Triangles:
            break;
    }
    return GL_TRIANGLES;
}

const MeshData& validated(const MeshData& data) {
    if (data.vertices.empty() || data.indices.empty()) {
        throw std::runtime_error("Cannot create a mesh without vertices and indices");
    }
    return data;
}

} // namespace

Mesh::Mesh(const MeshData& data)
    : m_vertices(gfx::Buffer::immutable(std::as_bytes(std::span(validated(data).vertices)))),
      m_indices(gfx::Buffer::immutable(std::as_bytes(std::span(data.indices)))),
      m_indexCount(static_cast<GLsizei>(data.indices.size())),
      m_topology(data.topology),
      m_bounds(data.bounds()) {
    GLuint vao = 0;
    glCreateVertexArrays(1, &vao);
    m_vao.reset(vao);

    glVertexArrayVertexBuffer(vao, kVertexBinding, m_vertices.id(), 0, sizeof(Vertex));
    glVertexArrayElementBuffer(vao, m_indices.id());

    const auto vertexAttribute = [vao](GLuint location, GLint components, std::size_t offset) {
        glEnableVertexArrayAttrib(vao, location);
        glVertexArrayAttribFormat(vao, location, components, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offset));
        glVertexArrayAttribBinding(vao, location, kVertexBinding);
    };
    vertexAttribute(0, 3, offsetof(Vertex, position));
    vertexAttribute(1, 3, offsetof(Vertex, normal));
    vertexAttribute(2, 2, offsetof(Vertex, uv));

    // mat4 model occupies locations 3..6 (one vec4 column each), color is location 7.
    for (GLuint column = 0; column < 4; ++column) {
        const GLuint location = 3 + column;
        glEnableVertexArrayAttrib(vao, location);
        glVertexArrayAttribFormat(vao, location, 4, GL_FLOAT, GL_FALSE,
                                  static_cast<GLuint>(offsetof(InstanceData, model) + sizeof(glm::vec4) * column));
        glVertexArrayAttribBinding(vao, location, kInstanceBinding);
    }
    glEnableVertexArrayAttrib(vao, 7);
    glVertexArrayAttribFormat(vao, 7, 4, GL_FLOAT, GL_FALSE, static_cast<GLuint>(offsetof(InstanceData, color)));
    glVertexArrayAttribBinding(vao, 7, kInstanceBinding);
    glVertexArrayBindingDivisor(vao, kInstanceBinding, 1);
}

void Mesh::bindInstances(const gfx::Buffer& buffer, std::size_t firstInstance) const {
    glVertexArrayVertexBuffer(m_vao.get(), kInstanceBinding, buffer.id(),
                              static_cast<GLintptr>(firstInstance * sizeof(InstanceData)), sizeof(InstanceData));
}

void Mesh::drawInstanced(GLsizei instanceCount) const {
    glBindVertexArray(m_vao.get());
    glDrawElementsInstanced(toGl(m_topology), m_indexCount, GL_UNSIGNED_INT, nullptr, instanceCount);
}

} // namespace engine
