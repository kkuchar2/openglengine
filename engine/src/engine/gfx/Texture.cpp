#include "engine/gfx/Texture.h"

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include <spdlog/spdlog.h>

#include <algorithm>
#include <bit>
#include <memory>
#include <stdexcept>

namespace engine::gfx {

namespace {

struct Image {
    std::unique_ptr<stbi_uc, decltype(&stbi_image_free)> pixels{nullptr, stbi_image_free};
    glm::ivec2 size{0};
};

Image loadRgba(const std::filesystem::path& path, bool flipVertically) {
    stbi_set_flip_vertically_on_load(flipVertically ? 1 : 0);

    Image image;
    int channels = 0;
    image.pixels.reset(stbi_load(path.string().c_str(), &image.size.x, &image.size.y, &channels, STBI_rgb_alpha));
    if (!image.pixels) {
        throw std::runtime_error("Failed to load image '" + path.string() + "': " + stbi_failure_reason());
    }
    return image;
}

GLsizei mipLevels(glm::ivec2 size) {
    const auto largest = static_cast<unsigned>(std::max(size.x, size.y));
    return static_cast<GLsizei>(std::bit_width(largest));
}

} // namespace

Texture Texture::fromFile(const std::filesystem::path& path) {
    const Image image = loadRgba(path, true);

    GLuint id = 0;
    glCreateTextures(GL_TEXTURE_2D, 1, &id);
    glTextureStorage2D(id, mipLevels(image.size), GL_RGBA8, image.size.x, image.size.y);
    glTextureSubImage2D(id, 0, 0, 0, image.size.x, image.size.y, GL_RGBA, GL_UNSIGNED_BYTE, image.pixels.get());
    glGenerateTextureMipmap(id);

    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_REPEAT);

    spdlog::debug("Loaded texture {} ({}x{})", path.string(), image.size.x, image.size.y);
    return Texture(id, Kind::Texture2D, image.size);
}

Texture Texture::cubemapFromFiles(const std::array<std::filesystem::path, 6>& faces) {
    std::array<Image, 6> images;
    for (std::size_t i = 0; i < faces.size(); ++i) {
        images[i] = loadRgba(faces[i], false);
        if (images[i].size != images[0].size) {
            throw std::runtime_error("Cubemap face '" + faces[i].string() + "' has a different size");
        }
    }

    const glm::ivec2 size = images[0].size;

    GLuint id = 0;
    glCreateTextures(GL_TEXTURE_CUBE_MAP, 1, &id);
    glTextureStorage2D(id, 1, GL_RGBA8, size.x, size.y);
    for (std::size_t face = 0; face < images.size(); ++face) {
        glTextureSubImage3D(id, 0, 0, 0, static_cast<GLint>(face), size.x, size.y, 1, GL_RGBA, GL_UNSIGNED_BYTE,
                            images[face].pixels.get());
    }

    glTextureParameteri(id, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTextureParameteri(id, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTextureParameteri(id, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    spdlog::debug("Loaded cubemap {} ({}x{})", faces[0].parent_path().string(), size.x, size.y);
    return Texture(id, Kind::Cubemap, size);
}

} // namespace engine::gfx
