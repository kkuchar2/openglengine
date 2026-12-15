#include "engine/assets/ObjLoader.h"

#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>

#include <spdlog/spdlog.h>

#include <stdexcept>
#include <unordered_map>

namespace engine {

namespace {

struct IndexKey {
    int position;
    int normal;
    int uv;
    bool operator==(const IndexKey&) const = default;
};

struct IndexKeyHash {
    std::size_t operator()(const IndexKey& key) const noexcept {
        std::size_t hash = std::hash<int>{}(key.position);
        hash = hash * 31 + std::hash<int>{}(key.normal);
        hash = hash * 31 + std::hash<int>{}(key.uv);
        return hash;
    }
};

} // namespace

MeshData loadObj(const std::filesystem::path& path) {
    tinyobj::ObjReaderConfig config;
    config.triangulate = true;
    config.vertex_color = false;
    config.mtl_search_path = path.parent_path().string();

    tinyobj::ObjReader reader;
    if (!reader.ParseFromFile(path.string(), config)) {
        throw std::runtime_error("Failed to load '" + path.string() + "': " + reader.Error());
    }
    if (!reader.Warning().empty()) {
        // Usually missing .mtl files; materials are not used, so keep it quiet.
        spdlog::debug("{}: {}", path.filename().string(), reader.Warning());
    }

    const tinyobj::attrib_t& attrib = reader.GetAttrib();
    const bool hasNormals = !attrib.normals.empty();

    MeshData mesh;
    std::unordered_map<IndexKey, std::uint32_t, IndexKeyHash> unique;

    for (const tinyobj::shape_t& shape : reader.GetShapes()) {
        for (const tinyobj::index_t& index : shape.mesh.indices) {
            const IndexKey key{index.vertex_index, hasNormals ? index.normal_index : -1, index.texcoord_index};

            const auto [it, inserted] = unique.try_emplace(key, static_cast<std::uint32_t>(mesh.vertices.size()));
            if (inserted) {
                Vertex vertex;
                const auto p = static_cast<std::size_t>(key.position) * 3;
                vertex.position = {attrib.vertices[p], attrib.vertices[p + 1], attrib.vertices[p + 2]};
                if (key.normal >= 0) {
                    const auto n = static_cast<std::size_t>(key.normal) * 3;
                    vertex.normal = {attrib.normals[n], attrib.normals[n + 1], attrib.normals[n + 2]};
                }
                if (key.uv >= 0) {
                    const auto t = static_cast<std::size_t>(key.uv) * 2;
                    vertex.uv = {attrib.texcoords[t], attrib.texcoords[t + 1]};
                }
                mesh.vertices.push_back(vertex);
            }
            mesh.indices.push_back(it->second);
        }
    }

    if (mesh.indices.empty()) {
        throw std::runtime_error("'" + path.string() + "' contains no faces");
    }
    if (!hasNormals) {
        mesh.computeNormals();
    }

    spdlog::debug("Loaded {} ({} vertices, {} triangles)", path.filename().string(), mesh.vertices.size(),
                  mesh.indices.size() / 3);
    return mesh;
}

} // namespace engine
