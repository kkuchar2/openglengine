#pragma once

namespace engine {
class AssetManager;
class Scene;
} // namespace engine

namespace demos {

/// 64,000 spinning cubes sharing one mesh and material: a single instanced draw call.
void instancing(engine::Scene& scene, engine::AssetManager& assets);

/// Boxes and spheres falling onto the ground, simulated by Jolt.
void physics(engine::Scene& scene, engine::AssetManager& assets);

/// Loaded OBJ models, a textured cube, a procedural surface and a shader showcase.
void models(engine::Scene& scene, engine::AssetManager& assets);

} // namespace demos
