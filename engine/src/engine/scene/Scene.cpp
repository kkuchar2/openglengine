#include "engine/scene/Scene.h"

namespace engine {

entt::entity Scene::create(std::string name, const Transform& transform) {
    const entt::entity entity = m_registry.create();
    m_registry.emplace<Name>(entity, std::move(name));
    m_registry.emplace<Transform>(entity, transform);
    return entity;
}

void Scene::clear() {
    m_registry.clear();
    environment = {};
    initialView = {};
}

} // namespace engine
