#include "SystemManager.h"

void Graphics::SystemManager::update() {
  renderSystem.updateImpl(m_RenderBatches);
}

Graphics::Entity Graphics::SystemManager::createMesh(
    Graphics::ModelInfo &info, Graphics::MaterialID materialID,
    Graphics::Entity parent) {
  Graphics::Entity entity = entityManager.createEntity();
  renderSystem.loadMesh(entity, info, materialID, parent);

  return entity;
}

void Graphics::RenderSystem::loadMesh(Graphics::Entity entity,
                                      Graphics::ModelInfo &info,
                                      Graphics::MaterialID materialID,
                                      Graphics::Entity parent) {
  std::stringstream name;
  name << "ENTITY-" << entity;

  Graphics::Renderable renderable(
      info.path, std::filesystem::path(info.path).root_directory());
  renderable.meshIndex = info.meshIndex;
  componentManager->add<Graphics::Renderable>(entity, renderable);

  componentManager->add<Graphics::Transform>(
      entity, Graphics::Transform(glm::vec3(1.0f)));

  componentManager->add<Graphics::MaterialID>(entity, materialID);
  componentManager->add<Graphics::Identity>(
      entity, Graphics::Identity(info.name, Graphics::OBJECT_TYPE::MESH));

  // TODO: Remove transform from scene node definition
  sceneGraph.at("ROOT")->insert(entity, glm::mat4(1.0f), parent);
}
Graphics::Entity Graphics::SystemManager::createModel(
    std::string name, Graphics::Entity parent = 0) {
  Graphics::Entity entity = entityManager.createEntity();
  renderSystem.loadModel(entity, parent, name);

  return entity;
}

void Graphics::RenderSystem::loadModel(Graphics::Entity entity,
                                       Graphics::Entity parent,
                                       std::string name) {
  componentManager->add<Graphics::Transform>(
      entity, Graphics::Transform(glm::vec3(1.0f)));
  componentManager->add<Graphics::Identity>(
      entity, Graphics::Identity(name, Graphics::OBJECT_TYPE::MODEL));

  sceneGraph.at("ROOT")->insert(entity, glm::mat4(1.0f), parent);
}
