#ifndef RENDERER_H
#define RENDERER_H

#include "../../external/GLAD/glad.h"
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <ctime>
#include <functional>
#include <memory>
#include <thread>

#include "tools/Buffer.h"
#include "state/Camera.h"
#include "apis/FrameBuffer.h"
#include "apis/GLFWCanvas.h"
#include "../Editor/GUI.h"
#include "../Editor/GUIComponent.h"
#include "apis/RenderAPI.h"
#include "state/ResourceManager.h"
#include "apis/Shader.h"
#include "systems/SystemManager.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"
#include <iostream>

namespace Graphics {

class Renderer {
public:
    Renderer();
    Renderer(std::shared_ptr<GLFWCanvas> canvas);

    template <typename T>
    Renderer(nlohmann::json projectPath,
        std::shared_ptr<GLFWCanvas> canvas,
        std::shared_ptr<Camera> camera,
        std::shared_ptr<Editor::GUI> gui,
        std::shared_ptr<SystemManager> systemManager,
        std::shared_ptr<ResourceManager> resourceManager,
        RenderAPI<T>& api)
        : PROJECT_PATH(projectPath["DirectoryPath"])
        , Canvas(canvas)
        , Camera(camera)
        , GUI(gui)
        , SystemManager(systemManager)
        , ResourceManager(resourceManager)
    {
        ResourceManager->initialize();

        api.loadShaders(ResourceManager->getShaderInfo());

        std::cout << "GUI INIT" << std::endl;
        GUI->initialize(Canvas->getWindow());
        std::cout << "STARTING" << std::endl;
        run(api);
    }

    std::string PROJECT_PATH;

    std::shared_ptr<Graphics::ResourceManager> getResourceManager();
    std::shared_ptr<GLFWCanvas> getCanvas();
    std::shared_ptr<Graphics::Camera> getCamera();
    std::shared_ptr<Editor::GUI> getGUI();

    void updateWindow(float width, float height);
    void shutdown();

    // API Dependent functions
    template <typename T>
    void draw(RenderAPI<T>& renderAPI)
    {
        auto& drawList = SystemManager->getDrawList();
        if (drawList.empty())
            return;

        auto shader = renderAPI.getShader("debug");
        shader->use();
        shader->setUniform("view", Camera->getViewMatrix());
        shader->setUniform("projection", Camera->getProjectionMatrix());

        renderAPI.drawFromDrawList(drawList);
        /*
    for (RenderBatch &batch : batches)
    {
        auto shader = renderAPI.getShader(batch.shader);
        shader->use();

        shader->setUniform("model", glm::mat4(1.0f));
        shader->setUniform("view", Camera->getViewMatrix());
        shader->setUniform("projection", Camera->getProjectionMatrix());

        renderAPI.loadData(batch);
        renderAPI.drawElements(batch.counts.size());
        renderAPI.flush(batch);
    }
    */
    }

    template <typename T>
    void run(RenderAPI<T>& renderAPI)
    {
        // Initialize

        GLFWwindow* window = Canvas->getWindow();

        renderAPI.createNamedBuffer(1000000 * 10 * sizeof(Vertex),
            "vertices");
        renderAPI.createNamedBuffer(1000000 * 10 * sizeof(Vertex),
            "indices");
        renderAPI.createNamedBuffer(10000 * sizeof(Transform),
            "transforms");
        renderAPI.createNamedBuffer(10000 * sizeof(TextureHandle),
            "textureHandles");
        renderAPI.createNamedBuffer(10000 * sizeof(MaterialData),
            "materials");
        renderAPI.createNamedBuffer(10000 * sizeof(ElementDrawCall),
            "indirect");

        renderAPI.setupVAO("debug");

        std::function<std::pair<bool, nlohmann::json>()> getJSON = [this]() {
            return SystemManager->getJSONGraph();
        };

        std::function<Entity(const char* path, Entity parent)>
            addModel = [&renderAPI, this](const char* path,
                           Entity parent = 0) {
                // TODO: Rename to meshInfo and
                // create modelInfo as a struct with a
                // vector of meshInfo
                ModelInfo info;
                info.path = path;

                Entity modelEntity;

                std::vector<ModelInfo> meshInfoList;
                auto modelLoader = SystemManager->getResourceManager();
                // Is there a model? if not, load vertices into buffe
                // Basic setup for a model

                int meshIndex = 0;

                if (!modelLoader->isModelLoaded(info.path)) {
                    auto model = modelLoader->load(info);
                    modelEntity = SystemManager->createModel(model->info.name, parent);
                    std::cout << "Model Name: " << model->info.name << std::endl;
                    for (Mesh& mesh : model->meshes) {
                        std::shared_ptr<BufferRecord> vRecord = renderAPI.insert(
                            mesh.vertices.data(),
                            mesh.vertices.size() * sizeof(Vertex),
                            "vertices");

                        std::shared_ptr<BufferRecord> iRecord = renderAPI.insert(mesh.indices.data(),
                            mesh.indices.size() * sizeof(unsigned int),
                            "indices");
                        ModelInfo meshInfo = ModelInfo();

                        meshInfo.meshIndex = meshIndex;
                        meshInfo.name = mesh.name;
                        meshInfo.path = path;

                        std::stringstream ss;

                        ss << info.path << "-" << meshIndex;

                        Material material;

                        for (auto texture : mesh.textureInfo) {
                            // TODO: Switch texture info
                            // type to enum
                            if (texture.type == "texture_diffuse") {
                                material.diffuseMap = texture;
                            }
                            /*
                        switch (texture.type)
                            case "diffuse":
                                material->diffuseMap = texture;
                                break;
                                */
                        }

                        MaterialID materialID = modelLoader->saveMaterial(material);

                        modelLoader->saveDefaultMaterial(ss.str(), material);

                        modelLoader->storeMeshRecords(ss.str(), vRecord, iRecord);

                        meshInfoList.push_back(meshInfo);

                        ++meshIndex;
                        SystemManager->createMesh(meshInfo, materialID, modelEntity);
                    }

                    modelLoader->storeModelInfo(info.path, meshInfoList);
                } else {
                    for (ModelInfo savedInfo :
                        modelLoader->getModelInfo(path)) {
                        modelEntity = SystemManager->createModel(
                            modelLoader->load(info)->info.name, parent);
                        std::stringstream currentss;
                        currentss << info.path << "-" << info.meshIndex;

                        MaterialID materialID = modelLoader->saveMaterial(
                            modelLoader->getDefaultMaterial(currentss.str()));
                        SystemManager->createMesh(savedInfo, materialID, modelEntity);
                    }
                }

                return modelEntity;
            };

        FrameBuffer* sceneBuffer = new FrameBuffer(1920, 1080);

        std::function<void(float, float)> resizeFunction =
            [this, sceneBuffer](float width, float height) {
                sceneBuffer->updateWindowSize(width, height);
                updateWindow(width, height);
            };

        GUI->addEditorComponent(new Editor::SceneWindow(
            std::string("Scene"), sceneBuffer, resizeFunction, PostRenderFunctions,
            addModel));

        GUI->addEditorComponent(new Editor::AssetManagerWindow(
            "Asset Manager", PROJECT_PATH, addModel));
        GUI->addEditorComponent(new Editor::HierarchyWindow(
            "Hierarchy View", getJSON, SystemManager->getSceneRoot(), addModel));
        GUI->addEditorComponent(new Editor::InspectorWindow(
            "Inspector", SystemManager->getComponentManager()));

        GUI->addComponent(new Editor::TestWindow(std::string("WOAAH")));
        // MOVE TO GUI INITIALIZE
        // Initialize End
        while (!glfwWindowShouldClose(window)) {
            SystemManager->update();
            SystemManager->getRenderBatches(batches);

            processInput(window);

            renderAPI.clear();

            // For drawing to scene window
            // within gui

            if (GUI->isWindowed())
                sceneBuffer->Bind();

            renderAPI.clear();
            draw(renderAPI);

            if (GUI->isWindowed())
                sceneBuffer->Unbind();

            GUI->drawGUI();

            glfwPollEvents();
            glfwSwapBuffers(window);

            // Handle post render duties
            while (PostRenderFunctions.size() > 0) {
                PostRenderFunctions.back()();
                PostRenderFunctions.pop_back();
            }
            Canvas->updateDeltaTime();
        }

        GUI->shutdown();
        glfwTerminate();
    }

private:
    float SCREEN_WIDTH = 1920;
    float SCREEN_HEIGHT = 1080;

    std::shared_ptr<Editor::GUI> GUI;
    std::shared_ptr<Graphics::Camera> Camera;
    std::shared_ptr<GLFWCanvas> Canvas;
    std::shared_ptr<Graphics::ResourceManager> ResourceManager;
    std::shared_ptr<Graphics::SystemManager> SystemManager;

    std::vector<std::function<void()>> PostRenderFunctions;

    void processInput(GLFWwindow* window);
    std::vector<RenderBatch> batches;
    std::map<std::string, std::vector<std::shared_ptr<BufferRecord>>>
        modelRecords;

    // TODO: TEMP MOVE TO RESOURCE MANAGER
};
} // namespace Graphics

#endif
