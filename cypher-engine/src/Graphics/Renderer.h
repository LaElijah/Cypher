#ifndef RENDERER_H
#define RENDERER_H

#include "../../external/GLAD/glad.h"
#include <GLFW/glfw3.h>

#include <cstdlib>
#include <ctime>
#include <functional>
#include <memory>
#include <thread>

#include "Buffer.h"
#include "Camera.h"
#include "FrameBuffer.h"
#include "GLFWCanvas.h"
#include "GUI.h"
#include "GUIComponent.h"
#include "RenderAPI.h"
#include "ResourceManager.h"
#include "Shader.h"
#include "SystemManager.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"
#include <iostream>

namespace Graphics {

class Renderer {
 public:
  Renderer();
  Renderer(std::shared_ptr<Graphics::GLFWCanvas> canvas);

  template <typename T>
  Renderer(std::shared_ptr<Graphics::GLFWCanvas> canvas,
           std::shared_ptr<Graphics::Camera> camera,
           std::shared_ptr<Graphics::GUI> gui,
           std::shared_ptr<Graphics::SystemManager> systemManager,
           std::shared_ptr<Graphics::ResourceManager> resourceManager,
           Graphics::RenderAPI<T> &api)
      : Canvas(canvas),
        Camera(camera),
        GUI(gui),
        SystemManager(systemManager),
        ResourceManager(resourceManager) {
    ResourceManager->initialize();

    api.loadShaders(ResourceManager->getShaderInfo());

    std::cout << "GUI INIT" << std::endl;
    GUI->initialize(Canvas->getWindow());
    std::cout << "STARTING" << std::endl;
    run(api);
  }

  std::shared_ptr<Graphics::ResourceManager> getResourceManager();
  std::shared_ptr<Graphics::GLFWCanvas> getCanvas();
  std::shared_ptr<Graphics::Camera> getCamera();
  std::shared_ptr<Graphics::GUI> getGUI();

  void updateWindow(float width, float height);
  void shutdown();

  // API Dependent functions
  template <typename T>
  void draw(Graphics::RenderAPI<T> &renderAPI) {
    auto &drawList = SystemManager->getDrawList();
    if (drawList.empty()) return;

    auto shader = renderAPI.getShader("debug");
    shader->use();
    shader->setUniform("view", Camera->getViewMatrix());
    shader->setUniform("projection", Camera->getProjectionMatrix());

    renderAPI.drawFromDrawList(drawList);
    /*
for (Graphics::RenderBatch &batch : batches)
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
  void run(Graphics::RenderAPI<T> &renderAPI) {
    // Initialize

    GLFWwindow *window = Canvas->getWindow();

    renderAPI.createNamedBuffer(1000000 * 10 * sizeof(Graphics::Vertex),
                                "vertices");
    renderAPI.createNamedBuffer(1000000 * 10 * sizeof(Graphics::Vertex),
                                "indices");
    renderAPI.createNamedBuffer(10000 * sizeof(Graphics::Transform),
                                "transforms");
    renderAPI.createNamedBuffer(10000 * sizeof(Graphics::TextureHandle),
                                "textureHandles");
    renderAPI.createNamedBuffer(10000 * sizeof(Graphics::MaterialData),
                                "materials");
    renderAPI.createNamedBuffer(10000 * sizeof(Graphics::ElementDrawCall),
                                "indirect");

    renderAPI.setupVAO("debug");

    std::function<std::pair<bool, nlohmann::json>()> getJSON = [this]() {
      return SystemManager->getJSONGraph();
    };

    std::function<void(const char *path)> addModel = [&renderAPI,
                                                      this](const char *path) {
      // TODO: Rename to meshInfo and
      // create modelInfo as a struct with a
      // vector of meshInfo
      Graphics::ModelInfo info;
      info.path = path;

      Graphics::Entity modelEntity;

      std::vector<Graphics::ModelInfo> meshInfoList;
      auto modelLoader = SystemManager->getResourceManager();
      // Is there a model? if not, load vertices into buffe
      // Basic setup for a model

      int meshIndex = 0;

      Graphics::Entity parent = 0;

      if (!modelLoader->isModelLoaded(info.path)) {
        auto model = modelLoader->load(info);
        modelEntity = SystemManager->createModel(model->info.name, parent);
        std::cout << "Model Name: " << model->info.name << std::endl;
        for (Graphics::Mesh &mesh : model->meshes) {
          std::shared_ptr<Graphics::BufferRecord> vRecord = renderAPI.insert(
              mesh.vertices.data(),
              mesh.vertices.size() * sizeof(Graphics::Vertex), "vertices");

          std::shared_ptr<Graphics::BufferRecord> iRecord = renderAPI.insert(
              mesh.indices.data(), mesh.indices.size() * sizeof(unsigned int),
              "indices");
          ModelInfo meshInfo = ModelInfo();

          meshInfo.meshIndex = meshIndex;
          meshInfo.name = mesh.name;
          meshInfo.path = path;

          std::stringstream ss;

          ss << info.path << "-" << meshIndex;

          Graphics::Material material;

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

          Graphics::MaterialID materialID = modelLoader->saveMaterial(material);

          modelLoader->saveDefaultMaterial(ss.str(), material);

          modelLoader->storeMeshRecords(ss.str(), vRecord, iRecord);

          meshInfoList.push_back(meshInfo);

          ++meshIndex;
          SystemManager->createMesh(meshInfo, materialID, modelEntity);
        }

        modelLoader->storeModelInfo(info.path, meshInfoList);
      } else {
        for (Graphics::ModelInfo savedInfo : modelLoader->getModelInfo(path)) {
          modelEntity = SystemManager->createModel(
              modelLoader->load(info)->info.name, parent);
          std::stringstream currentss;
          currentss << info.path << "-" << info.meshIndex;

          Graphics::MaterialID materialID = modelLoader->saveMaterial(
              modelLoader->getDefaultMaterial(currentss.str()));
          SystemManager->createMesh(savedInfo, materialID, modelEntity);
        }
      }
    };

    // TODO: Remove and also addModel should search given dir for the gltf file
    addModel(
        "/home/personal/Projects/Cypher/cypher-launcher/Projects/default/"
        "models/mic/scene.gltf");
    addModel(
        "/home/personal/Projects/Cypher/cypher-launcher/Projects/default/"
        "models/Duck/scene.gltf");
    // modelRecords.insert(info.path, meshes);
    // modelCount.at(info.path) = modelCount.at(info.path) + 1;

    // ImGuiIO &io = GUI->getIO();
    Graphics::FrameBuffer *sceneBuffer = new Graphics::FrameBuffer(1920, 1080);

    std::function<void(float, float)> resizeFunction =
        [this, sceneBuffer](float width, float height) {
          sceneBuffer->updateWindowSize(width, height);
          updateWindow(width, height);
        };

    GUI->addEditorComponent(
        new Graphics::SceneWindow(std::string("Scene"), sceneBuffer,
                                  resizeFunction, PostRenderFunctions));

    /*
GUI->addEditorComponent(new Graphics::ModelWindow(
std::string("MODELS"), SystemManager->getComponentManager(), getJSON,
addModel,
std::make_shared<std::vector<std::filesystem::directory_entry>>(
Graphics::FileReader::getDirectoryContents(std::string("")))));
*/
    GUI->addEditorComponent(new Graphics::AssetManagerWindow("Asset Manager"));
    GUI->addEditorComponent(
        new Graphics::HierarchyWindow("Hierarchy View", getJSON));
    GUI->addEditorComponent(new Graphics::InspectorWindow(
        "Inspector", SystemManager->getComponentManager()));

    GUI->addComponent(new Graphics::TestWindow(std::string("WOAAH")));
    // Initialize End
    while (!glfwWindowShouldClose(window)) {
      SystemManager->update();
      SystemManager->getRenderBatches(batches);

      processInput(window);

      renderAPI.clear();

      // For drawing to scene window
      // within gui

      if (GUI->isWindowed()) sceneBuffer->Bind();

      renderAPI.clear();
      draw(renderAPI);

      if (GUI->isWindowed()) sceneBuffer->Unbind();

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

  std::shared_ptr<Graphics::GUI> GUI;
  std::shared_ptr<Graphics::Camera> Camera;
  std::shared_ptr<Graphics::GLFWCanvas> Canvas;
  std::shared_ptr<Graphics::ResourceManager> ResourceManager;
  std::shared_ptr<Graphics::SystemManager> SystemManager;

  std::vector<std::function<void()>> PostRenderFunctions;

  void processInput(GLFWwindow *window);
  std::vector<Graphics::RenderBatch> batches;
  std::map<std::string, std::vector<std::shared_ptr<Graphics::BufferRecord>>>
      modelRecords;

  // TODO: TEMP MOVE TO RESOURCE MANAGER
};
}  // namespace Graphics

#endif
