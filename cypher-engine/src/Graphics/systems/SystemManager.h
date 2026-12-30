#ifndef SYSTEM_MANAGER_H
#define SYSTEM_MANAGER_H

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <map>
#include <nlohmann/json.hpp>
#include <optional>

#include "../components/ComponentManager.h"
#include "EntityManager.h"
#include "../state/ModelLoader.h"
#include "../tools/Primitives.h"
#include "../state/SceneNode.h"

namespace Graphics {
template <typename T>
class System {
public:
    void update() { static_cast<T*>(this)->updateImpl(); }

    std::shared_ptr<ComponentManager> getComponentManager()
    {
        return componentManager;
    };

protected:
    static inline std::shared_ptr<ComponentManager> componentManager;
};

class RenderSystem : public System<RenderSystem> {
public:
    RenderSystem()
    {
        modelLoader = std::make_shared<ModelLoader<AssimpImporter>>();
        sceneGraph.emplace("ROOT", std::make_shared<SceneNode>());
        componentManager->template subscribe<Transform>(
            sceneGraph.at("ROOT")->signalResponse);
    }

    std::pair<bool, nlohmann::json> getJSONGraph() { return { true, jsonGraph }; }

    void updateImpl(std::map<std::string, RenderBatch>& RenderBatches)
    {
        drawData.clear();

        std::function<nlohmann::json(std::shared_ptr<SceneNode>, nlohmann::json)>
            handleNodeJson =
                [this](std::shared_ptr<SceneNode> node, nlohmann::json data) {
                    if (node->ENTITY == 0)
                        return nlohmann::json();

                    data["components"]["transform"] = componentManager->get<Transform>(node->ENTITY);
                    data["entity"]["identity"] = componentManager->get<Identity>(node->ENTITY);
                    data["entity"]["id"] = node->ENTITY;

                    return data;
                };

        // TODO: INDEX BATCHES IN AN ARRAY BY SHADER NAME

        std::function<bool(std::shared_ptr<SceneNode> node,
            glm::mat4 & parentTransform)>
            handleNode = [this, &RenderBatches](
                             std::shared_ptr<SceneNode> node,
                             glm::mat4& parentTransform) mutable {
                // LOAD DATA INTO BUFFERS

                Entity entity = node->ENTITY;

                if (entity == 0)
                    return true;
                // auto renderable =
                // componentManager->get<Renderable>(entity);
                auto transform = componentManager->get<Transform>(entity);

                glm::mat4 lMat = glm::translate(glm::mat4(1.0f), transform.position);
                node->globalTransform = parentTransform * lMat;
                transform.localTransform = node->globalTransform;
                componentManager->add<Transform>(entity, transform);
                return true;
            };

        // Searches for dirty nodes and
        // will update all children of dirty nodes
        if (sceneGraph.at("ROOT")->traverse_preorder(sceneGraph.at("ROOT"),
                handleNode)) {
            jsonGraph = sceneGraph.at("ROOT")->traverse_postorder(
                sceneGraph.at("ROOT"), handleNodeJson);
        }

        auto it = componentManager->getAllContainingMulti<
            Renderable, Transform, MaterialID>();

        while (it.next()) {
            auto val = it.get();

            auto& [renderable, transform, materialID] = *val;

            // std::cout << "CURRENT TRANSFORM: " << transform.position.x <<
            // std::endl;

            std::stringstream ss;

            ss << renderable.path << "-" << renderable.meshIndex;

            std::string meshKey = ss.str();
            auto [vertexRecord, indexRecord] = modelLoader->getMeshRecords(meshKey);

            Transform finalInstanceTransform = transform;

            finalInstanceTransform.position = glm::vec3(transform.localTransform[3]); // Extracts world position

            if (drawData.count(meshKey) == 0) {
                RenderDrawData data;
                data.vertexCount = vertexRecord->size;
                data.indexCount = indexRecord->size;
                data.startingVertex = vertexRecord->start;
                data.startingIndex = indexRecord->start;
                data.baseInstance = 0;
                data.instanceCount = 1;

                // Instance data
                data.transforms.push_back(finalInstanceTransform);
                data.materials.push_back(modelLoader->getMaterial(materialID));

                drawData.emplace(meshKey, data);
            } else {
                RenderDrawData& data = drawData.at(meshKey);
                ++data.instanceCount;

                // Instance data
                data.transforms.push_back(finalInstanceTransform);
                data.materials.push_back(modelLoader->getMaterial(materialID));
            }
        }

        drawList.clear();
        int baseInstance = 0;
        for (auto it : drawData) {
            auto data = it.second;
            data.baseInstance = baseInstance;
            baseInstance += data.instanceCount;
            drawList.push_back(data);
        }
    }

    std::shared_ptr<ModelLoader<AssimpImporter>> getResourceManager()
    {
        return modelLoader;
    }

    std::shared_ptr<ModelLoader<AssimpImporter>> modelLoader;
    void loadMesh(Entity entity, ModelInfo& info,
        MaterialID materialID, Entity parent);

    void loadModel(Entity entity, Entity parent, std::string name);

    std::unordered_map<std::string, std::shared_ptr<SceneNode>>
        sceneGraph;

    nlohmann::json jsonGraph;
    std::unordered_map<std::string, RenderDrawData> drawData;
    std::vector<RenderDrawData> drawList;
};

class SystemManager {
public:
    std::vector<RenderDrawData>& getDrawList()
    {
        return renderSystem.drawList;
    }

    std::shared_ptr<SceneNode> getSceneRoot()
    {
        return renderSystem.sceneGraph.at("ROOT");
    };

    std::pair<bool, nlohmann::json> getJSONGraph()
    {
        return renderSystem.getJSONGraph();
    };

    std::shared_ptr<ModelLoader<AssimpImporter>> getResourceManager()
    {
        return renderSystem.getResourceManager();
    };

    std::shared_ptr<ComponentManager> getComponentManager()
    {
        return renderSystem.getComponentManager();
    };

    void update();

    Entity createModel(std::string name, Entity parent);

    Entity createMesh(ModelInfo& info,
        MaterialID materialID,
        Entity parent);

    std::vector<RenderBatch>& getRenderBatches(
        std::vector<RenderBatch>& values)
    {
        values.clear();

        for (const auto& pair : m_RenderBatches) {
            values.push_back(pair.second);
        }
        return values;
    }

private:
    EntityManager entityManager;
    RenderSystem renderSystem;
    std::map<std::string, RenderBatch> m_RenderBatches;
};

} // namespace Graphics

#endif
