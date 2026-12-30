#include "SystemManager.h"

namespace Graphics {
void SystemManager::update()
{
    renderSystem.updateImpl(m_RenderBatches);
}

Entity SystemManager::createMesh(
    ModelInfo& info, MaterialID materialID,
    Entity parent)
{
    Entity entity = entityManager.createEntity();
    renderSystem.loadMesh(entity, info, materialID, parent);

    return entity;
}

void RenderSystem::loadMesh(Entity entity,
    ModelInfo& info,
    MaterialID materialID,
    Entity parent)
{
    std::stringstream name;
    name << "ENTITY-" << entity;

    Renderable renderable(
        info.path, std::filesystem::path(info.path).root_directory());
    renderable.meshIndex = info.meshIndex;
    componentManager->add<Renderable>(entity, renderable);

    componentManager->add<Transform>(
        entity, Transform(glm::vec3(1.0f)));

    componentManager->add<MaterialID>(entity, materialID);
    componentManager->add<Identity>(
        entity, Identity(info.name, OBJECT_TYPE::MESH));

    // TODO: Remove transform from scene node definition
    sceneGraph.at("ROOT")->insert(entity, glm::mat4(1.0f), parent);
}
Entity SystemManager::createModel(
    std::string name, Entity parent = 0)
{
    Entity entity = entityManager.createEntity();
    renderSystem.loadModel(entity, parent, name);

    return entity;
}

void RenderSystem::loadModel(Entity entity,
    Entity parent,
    std::string name)
{
    componentManager->add<Transform>(
        entity, Transform(glm::vec3(1.0f)));
    componentManager->add<Identity>(
        entity, Identity(name, OBJECT_TYPE::MODEL));

    sceneGraph.at("ROOT")->insert(entity, glm::mat4(1.0f), parent);
}
} // namespace Graphics