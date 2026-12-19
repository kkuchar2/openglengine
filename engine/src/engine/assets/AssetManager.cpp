#include "engine/assets/AssetManager.h"

#include "engine/assets/ObjLoader.h"
#include "engine/render/Primitives.h"

#include <spdlog/spdlog.h>

#include <stdexcept>

namespace engine {

namespace {

template <typename T, typename Load>
std::shared_ptr<T> cached(std::unordered_map<std::string, std::shared_ptr<T>>& cache, const std::string& key,
                          Load&& load) {
    if (const auto it = cache.find(key); it != cache.end()) {
        return it->second;
    }
    auto asset = load();
    cache.emplace(key, asset);
    return asset;
}

} // namespace

AssetManager::AssetManager(std::filesystem::path root) : m_root(std::move(root)) {
    if (!std::filesystem::is_directory(m_root)) {
        throw std::runtime_error("Asset directory '" + m_root.string() + "' does not exist");
    }
    spdlog::info("Assets: {}", m_root.string());
}

std::filesystem::path AssetManager::resolve(const std::filesystem::path& relative) const {
    return m_root / relative;
}

std::shared_ptr<gfx::ShaderProgram> AssetManager::shader(const std::string& vertex, const std::string& fragment) {
    return cached(m_shaders, vertex + "|" + fragment, [&] {
        return std::make_shared<gfx::ShaderProgram>(resolve("shaders/" + vertex + ".vert"),
                                                    resolve("shaders/" + fragment + ".frag"));
    });
}

std::shared_ptr<gfx::ShaderProgram> AssetManager::computeShader(const std::string& name) {
    return cached(m_shaders, "compute|" + name,
                  [&] { return std::make_shared<gfx::ShaderProgram>(resolve("shaders/" + name + ".comp")); });
}

std::shared_ptr<gfx::Texture> AssetManager::texture(const std::filesystem::path& relative) {
    return cached(m_textures, relative.generic_string(),
                  [&] { return std::make_shared<gfx::Texture>(gfx::Texture::fromFile(resolve(relative))); });
}

std::shared_ptr<gfx::Texture> AssetManager::cubemap(const std::filesystem::path& directory,
                                                    const std::string& extension) {
    return cached(m_textures, "cubemap:" + directory.generic_string(), [&] {
        const std::filesystem::path dir = resolve(directory);
        return std::make_shared<gfx::Texture>(gfx::Texture::cubemapFromFiles({
            dir / ("right" + extension),
            dir / ("left" + extension),
            dir / ("top" + extension),
            dir / ("bottom" + extension),
            dir / ("front" + extension),
            dir / ("back" + extension),
        }));
    });
}

std::shared_ptr<Mesh> AssetManager::model(const std::filesystem::path& relative) {
    return cached(m_meshes, "model:" + relative.generic_string(),
                  [&] { return std::make_shared<Mesh>(loadObj(resolve(relative))); });
}

std::shared_ptr<Mesh> AssetManager::mesh(const std::string& key, const std::function<MeshData()>& build) {
    return cached(m_meshes, "mesh:" + key, [&] { return std::make_shared<Mesh>(build()); });
}

std::shared_ptr<Mesh> AssetManager::cube() {
    return mesh("cube", [] { return primitives::cube(); });
}

std::shared_ptr<Mesh> AssetManager::sphere() {
    return mesh("sphere", [] { return primitives::sphere(); });
}

std::shared_ptr<Mesh> AssetManager::plane() {
    return mesh("plane", [] { return primitives::plane(); });
}

std::shared_ptr<Mesh> AssetManager::wireCube() {
    return mesh("wireCube", [] { return primitives::wireCube(); });
}

} // namespace engine
