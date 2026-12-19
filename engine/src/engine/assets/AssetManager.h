#pragma once

#include "engine/gfx/ShaderProgram.h"
#include "engine/gfx/Texture.h"
#include "engine/render/Mesh.h"

#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace engine {

/// Loads assets once and hands out shared references. Paths are relative to `root`.
class AssetManager {
public:
    explicit AssetManager(std::filesystem::path root);

    [[nodiscard]] const std::filesystem::path& root() const { return m_root; }
    [[nodiscard]] std::filesystem::path resolve(const std::filesystem::path& relative) const;

    /// shaders/<vertex>.vert + shaders/<fragment>.frag
    std::shared_ptr<gfx::ShaderProgram> shader(const std::string& vertex, const std::string& fragment);
    std::shared_ptr<gfx::ShaderProgram> shader(const std::string& name) { return shader(name, name); }
    /// shaders/<name>.comp
    std::shared_ptr<gfx::ShaderProgram> computeShader(const std::string& name);

    std::shared_ptr<gfx::Texture> texture(const std::filesystem::path& relative);

    /// Six faces named right/left/top/bottom/front/back.<extension> inside `directory`.
    std::shared_ptr<gfx::Texture> cubemap(const std::filesystem::path& directory, const std::string& extension = ".jpg");

    std::shared_ptr<Mesh> model(const std::filesystem::path& relative);

    /// Caches a procedurally generated mesh under `key`.
    std::shared_ptr<Mesh> mesh(const std::string& key, const std::function<MeshData()>& build);

    // Built-in primitives.
    std::shared_ptr<Mesh> cube();
    std::shared_ptr<Mesh> sphere();
    std::shared_ptr<Mesh> plane();
    std::shared_ptr<Mesh> wireCube();

private:
    std::filesystem::path m_root;
    std::unordered_map<std::string, std::shared_ptr<gfx::ShaderProgram>> m_shaders;
    std::unordered_map<std::string, std::shared_ptr<gfx::Texture>> m_textures;
    std::unordered_map<std::string, std::shared_ptr<Mesh>> m_meshes;
};

} // namespace engine
