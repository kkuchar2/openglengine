#include "Demos.h"

#include <engine/assets/AssetManager.h>
#include <engine/render/Material.h>
#include <engine/render/ParticleSystem.h>
#include <engine/render/Primitives.h>
#include <engine/scene/Scene.h>

#include <glm/gtc/constants.hpp>

#include <cmath>
#include <random>
#include <string>

using namespace engine;

namespace demos {

namespace {

std::shared_ptr<Material> makeMaterial(std::shared_ptr<gfx::ShaderProgram> shader, glm::vec4 color = glm::vec4(1.0f),
                                       std::shared_ptr<gfx::Texture> texture = nullptr) {
    auto material = std::make_shared<Material>();
    material->shader = std::move(shader);
    material->color = color;
    material->texture = std::move(texture);
    return material;
}

void setupEnvironment(Scene& scene, AssetManager& assets) {
    scene.environment.skybox = assets.cubemap("textures/skybox");
}

/// Places a model on the ground (y = 0) scaled to `height`, whatever units the file uses.
Transform fitOnGround(const Mesh& mesh, glm::vec3 position, float height) {
    const Aabb bounds = mesh.bounds();
    const float scale = height / std::max(bounds.size().y, 1e-4f);
    Transform transform;
    transform.scale = glm::vec3(scale);
    transform.position = position - glm::vec3(bounds.center().x, bounds.min.y, bounds.center().z) * scale;
    return transform;
}

} // namespace

void instancing(Scene& scene, AssetManager& assets) {
    setupEnvironment(scene, assets);
    scene.initialView = {.position = {45.0f, 35.0f, 65.0f}, .target = {0.0f, 18.0f, 0.0f}, .topViewHeight = 60.0f};

    auto cube = assets.cube();
    auto material = makeMaterial(assets.shader("lit"));

    std::mt19937 rng(1234);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    constexpr int kSide = 40;
    constexpr float kSpread = 40.0f;
    int index = 0;
    for (int x = 0; x < kSide; ++x) {
        for (int y = 0; y < kSide; ++y) {
            for (int z = 0; z < kSide; ++z) {
                const glm::vec3 random(unit(rng), unit(rng), unit(rng));

                Transform transform;
                transform.position = (random - 0.5f) * kSpread + glm::vec3(0.0f, kSpread * 0.5f + 1.0f, 0.0f);
                transform.setEulerDegrees(random * 360.0f);
                transform.scale = glm::vec3(0.15f + 0.15f * unit(rng));

                const entt::entity entity = scene.create("Cube " + std::to_string(index++), transform);
                scene.registry().emplace<MeshRenderer>(entity, cube, material, glm::vec4(random, 1.0f));
                scene.registry().emplace<Spin>(entity, glm::normalize(random - 0.5f + glm::vec3(0.0f, 0.01f, 0.0f)),
                                               0.5f + 2.0f * unit(rng));
            }
        }
    }
}

void physics(Scene& scene, AssetManager& assets) {
    setupEnvironment(scene, assets);
    scene.initialView = {.position = {22.0f, 16.0f, 32.0f}, .target = {0.0f, 3.0f, 0.0f}, .topViewHeight = 50.0f};

    auto cube = assets.cube();
    auto sphere = assets.sphere();
    auto lit = assets.shader("lit");
    auto groundMaterial = makeMaterial(lit, glm::vec4(0.45f, 0.47f, 0.5f, 1.0f));
    auto bodyMaterial = makeMaterial(lit);

    auto& registry = scene.registry();

    // Static ground and a ramp.
    {
        Transform transform;
        transform.position = {0.0f, -0.5f, 0.0f};
        transform.scale = {60.0f, 1.0f, 60.0f};
        const auto ground = scene.create("Ground", transform);
        registry.emplace<MeshRenderer>(ground, cube, groundMaterial);
        registry.emplace<RigidBody>(ground, RigidBody{.type = BodyType::Static, .halfExtents = transform.scale * 0.5f});
    }
    {
        Transform transform;
        transform.position = {0.0f, 4.0f, 0.0f};
        transform.scale = {14.0f, 0.5f, 8.0f};
        transform.setEulerDegrees({0.0f, 0.0f, 20.0f});
        const auto ramp = scene.create("Ramp", transform);
        registry.emplace<MeshRenderer>(ramp, cube, groundMaterial, glm::vec4(0.8f, 0.6f, 0.4f, 1.0f));
        registry.emplace<RigidBody>(ramp, RigidBody{.type = BodyType::Static, .halfExtents = transform.scale * 0.5f});
    }

    std::mt19937 rng(42);
    std::uniform_real_distribution<float> unit(0.0f, 1.0f);

    constexpr int kSide = 10;
    int index = 0;
    for (int layer = 0; layer < kSide; ++layer) {
        for (int x = 0; x < kSide; ++x) {
            for (int z = 0; z < kSide; ++z, ++index) {
                const bool isSphere = (index % 3) == 0;
                const float size = 0.6f + 0.5f * unit(rng);
                const glm::vec3 color(0.3f + 0.7f * unit(rng), 0.3f + 0.7f * unit(rng), 0.3f + 0.7f * unit(rng));

                Transform transform;
                transform.position = {(static_cast<float>(x) - kSide * 0.5f) * 1.6f + unit(rng) * 0.3f,
                                      12.0f + static_cast<float>(layer) * 1.8f,
                                      (static_cast<float>(z) - kSide * 0.5f) * 1.6f + unit(rng) * 0.3f};
                transform.setEulerDegrees(glm::vec3(unit(rng), unit(rng), unit(rng)) * 360.0f);
                transform.scale = glm::vec3(size);

                const auto entity = scene.create((isSphere ? "Sphere " : "Box ") + std::to_string(index), transform);
                registry.emplace<MeshRenderer>(entity, isSphere ? sphere : cube, bodyMaterial, glm::vec4(color, 1.0f));

                RigidBody body;
                body.shape = isSphere ? ColliderShape::Sphere : ColliderShape::Box;
                body.halfExtents = glm::vec3(size * 0.5f);
                body.radius = size * 0.5f;
                body.mass = size * size * size;
                body.restitution = isSphere ? 0.5f : 0.1f;
                registry.emplace<RigidBody>(entity, body);
            }
        }
    }
}

void models(Scene& scene, AssetManager& assets) {
    setupEnvironment(scene, assets);
    scene.environment.lightPosition = {6.0f, 10.0f, 8.0f};
    scene.initialView = {.position = {0.0f, 7.0f, 22.0f}, .target = {0.0f, 1.5f, -4.0f}, .topViewHeight = 40.0f};

    auto& registry = scene.registry();
    auto lit = assets.shader("lit");
    auto white = makeMaterial(lit, glm::vec4(0.9f, 0.9f, 0.9f, 1.0f));

    struct Model {
        const char* name;
        const char* path;
        float height;
        glm::vec4 tint;
    };
    const Model models[] = {
        {"Bunny", "models/bunny.obj", 2.0f, {0.95f, 0.85f, 0.75f, 1.0f}},
        {"Suzanne", "models/suzanne.obj", 1.8f, {0.6f, 0.75f, 1.0f, 1.0f}},
        {"Teapot", "models/teapot.obj", 1.5f, {1.0f, 0.55f, 0.45f, 1.0f}},
        {"Cone", "models/cone.obj", 2.0f, {0.6f, 1.0f, 0.6f, 1.0f}},
        {"Sphere", "models/sphere.obj", 1.8f, {1.0f, 1.0f, 0.6f, 1.0f}},
    };

    float x = -8.0f;
    for (const Model& model : models) {
        auto mesh = assets.model(model.path);
        const auto entity = scene.create(model.name, fitOnGround(*mesh, {x, 0.0f, 0.0f}, model.height));
        registry.emplace<MeshRenderer>(entity, mesh, white, model.tint);
        registry.emplace<Spin>(entity, glm::vec3(0.0f, 1.0f, 0.0f), 0.4f);
        x += 4.0f;
    }

    // Textured cube.
    {
        Transform transform;
        transform.position = {-4.0f, 1.0f, -5.0f};
        transform.scale = glm::vec3(2.0f);
        const auto entity = scene.create("Textured cube", transform);
        registry.emplace<MeshRenderer>(entity, assets.cube(), makeMaterial(lit, glm::vec4(1.0f), assets.texture("textures/sample.jpg")));
        registry.emplace<Spin>(entity, glm::vec3(0.3f, 1.0f, 0.0f), 0.5f);
    }

    // Procedural wave surface (the original engine's Surface mesh).
    {
        auto surface = assets.mesh("waves", [] {
            return primitives::heightField(200, 28.0f, [](float px, float pz) { return std::cos(px * 0.5f) * std::sin(pz * 0.5f); });
        });
        Transform transform;
        transform.position = {0.0f, 1.0f, -22.0f};
        const auto entity = scene.create("Wave surface", transform);
        registry.emplace<MeshRenderer>(entity, surface, makeMaterial(lit, glm::vec4(0.35f, 0.6f, 0.95f, 1.0f)));
    }

    // Mandelbrot shader on a vertical panel.
    {
        Transform transform;
        transform.position = {6.0f, 3.5f, -6.0f};
        transform.scale = {6.0f, 1.0f, 6.0f};
        transform.setEulerDegrees({90.0f, 0.0f, 0.0f});
        const auto entity = scene.create("Mandelbrot panel", transform);
        registry.emplace<MeshRenderer>(entity, assets.plane(), makeMaterial(assets.shader("lit", "mandelbrot")));
    }

    // Small unlit sphere marking the light.
    {
        Transform transform;
        transform.position = scene.environment.lightPosition;
        transform.scale = glm::vec3(0.4f);
        const auto entity = scene.create("Light", transform);
        registry.emplace<MeshRenderer>(entity, assets.sphere(), makeMaterial(assets.shader("unlit"), glm::vec4(1.0f, 0.95f, 0.7f, 1.0f)));
    }
}

void particles(Scene& scene, AssetManager& assets) {
    // Dark, empty stage so the additive glow reads well.
    scene.environment.clearColor = {0.01f, 0.01f, 0.02f};
    scene.initialView = {
        .position = {0.0f, 55.0f, 140.0f}, .target = {0.0f, 0.0f, 0.0f}, .topViewHeight = 200.0f, .singleView = true};

    const auto entity = scene.create("Particles");
    scene.registry().emplace<ParticleEmitter>(entity, std::make_shared<ParticleSystem>(assets, 1'000'000));
}

void shaderPlayground(Scene& scene, AssetManager& /*assets*/) {
    scene.initialView.shaderPlayground = true;
}

} // namespace demos
