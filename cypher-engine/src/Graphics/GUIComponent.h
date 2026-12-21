#ifndef GUICOMPONENT_H
#define GUICOMPONENT_H

#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>
#include <set>
#include <string>

#include "ComponentManager.h"
#include "FileReader.h"
#include "FrameBuffer.h"
#include "GUIChildComponent.h"
#include "imgui.h"
// abstract class

namespace Graphics {

/**
 * This class provides an interface for subclasses
 * to inherit, providing GUI windows with specific
 * functionality to easily be renderable to the GUI.
 *
 */

class GUIComponent {
 public:
  GUIComponent(std::string name);
  std::string getName();
  // virtual ~GUIComponent();
  virtual void draw() = 0;
  virtual void handleInput() = 0;

  template <typename T, typename Owner>
  std::shared_ptr<std::unordered_map<std::string, T>> getState() {
    std::string requestedType = std::type_index(typeid(T)).name();
    std::string requestedOwner = std::type_index(typeid(Owner)).name();

    auto state =
        std::static_pointer_cast<
            std::unordered_map<std::string, std::shared_ptr<void>>>(
            managed_state)
            ->try_emplace(
                requestedType,
                std::make_shared<std::unordered_map<
                    std::string,
                    std::shared_ptr<std::unordered_map<std::string, T>>>>())
            .first->second;

    return std::static_pointer_cast<std::unordered_map<
        std::string, std::shared_ptr<std::unordered_map<std::string, T>>>>(
               state)
        ->try_emplace(requestedOwner,
                      std::make_shared<std::unordered_map<std::string, T>>())
        .first->second;
  }

  template <typename T>
  std::shared_ptr<std::unordered_map<std::string, T>> getState() {
    std::string requestedType = std::type_index(typeid(T)).name();
    std::string requestedOwner = std::type_index(typeid(*this)).name();

    auto state =
        std::static_pointer_cast<
            std::unordered_map<std::string, std::shared_ptr<void>>>(
            managed_state)
            ->try_emplace(
                requestedType,
                std::make_shared<std::unordered_map<
                    std::string,
                    std::shared_ptr<std::unordered_map<std::string, T>>>>())
            .first->second;

    return std::static_pointer_cast<std::unordered_map<
        std::string, std::shared_ptr<std::unordered_map<std::string, T>>>>(
               state)
        ->try_emplace(requestedOwner,
                      std::make_shared<std::unordered_map<std::string, T>>())
        .first->second;
  }

 protected:
  std::string Name;

  // Memory functions:

 private:
  inline static std::shared_ptr<void> managed_state = std::make_shared<
      std::unordered_map<std::string, std::shared_ptr<void>>>();
};

/**
 * Inspector Components
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */

template <typename T>
class InspectorComponentView : public GUIComponent {
 public:
  InspectorComponentView(std::string name) : GUIComponent(name) {};

  void setComponent(const T &comp) { component = comp; }
  void handleInput() override {};
  void draw() {
    std::string type = std::type_index(typeid(T)).name();

    ImGui::Text(("couldn't draw component view for: " + type).c_str());
  };

  T component{};
};

template <>
class InspectorComponentView<Graphics::Transform> : public GUIComponent {
 public:
  InspectorComponentView(std::string name) : GUIComponent(name) {};

  // void setComponent(Graphics::Transform &comp) { component = comp; }

  void handleInput() override {};
  void draw() override {};
  bool draw(Graphics::Transform &component) {
    bool changed = false;
    ImGui::Text("Transform");
    ImGui::Text(std::to_string(component.position.x).c_str());
    if (ImGui::Button("MOVE")) {
      component.position.x += 1;
      changed = true;
    }

    return changed;
  }
};

template <>
class InspectorComponentView<Graphics::Identity> : public GUIComponent {
 public:
  InspectorComponentView(std::string name) : GUIComponent(name) {};

  //  void setComponent(Graphics::Identity &comp) { component = comp; }

  void handleInput() override {};
  void draw() override {};

  bool draw(Graphics::Identity &component) {
    ImGui::Text("IDENTITY");
    ImGui::Text(component.name.c_str());

    return false;
  }
};

/**
 * Inspector Window
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 *
 */

class InspectorWindow : public GUIComponent {
 public:
  InspectorWindow(std::string name,
                  std::shared_ptr<Graphics::ComponentManager> componentManager);
  void handleInput() override;
  void draw() override;

 private:
  template <typename T>
  void drawModule(Graphics::Entity selected, T &component);

  std::shared_ptr<Graphics::ComponentManager> COMPONENT_MANAGER;

  static inline std::unordered_map<std::string, std::shared_ptr<void>>
      componentViews = std::unordered_map<std::string, std::shared_ptr<void>>();
};

class AssetManagerWindow : public GUIComponent {
 public:
  AssetManagerWindow(std::string name);
  void draw() override;
  void handleInput() override;
};

class HierarchyWindow : public GUIComponent {
 public:
  HierarchyWindow(std::string name,
                  std::function<std::pair<bool, nlohmann::json>()> &getJSON);
  void draw() override;
  void handleInput() override;

 private:
  void drawNode();
  void iterateGraph(const nlohmann::json &json);
  void handleSelectListeners();
  std::function<std::pair<bool, nlohmann::json>()> &GET_JSON;
  std::vector<std::function<void(std::string)>> selectListeners;
};

class TestWindow : public GUIComponent {
 public:
  TestWindow(std::string name);
  void draw() override;
  void handleInput() override;
};

class FileExplorerWindow : public GUIComponent {
 public:
  FileExplorerWindow(
      std::string path, std::shared_ptr<char[]> pathResult,
      std::shared_ptr<bool> activeState,
      std::shared_ptr<std::vector<std::filesystem::directory_entry>> files,
      bool directoriesOnly);

  void draw() override;
  void handleInput() override;

 private:
  std::string path;
  std::shared_ptr<char[]> pathResult;
  std::unique_ptr<char[]> fileNameBuffer;
  static int windowCount;
  std::shared_ptr<bool> activeState;
  std::shared_ptr<std::vector<std::filesystem::directory_entry>> files;
  bool directoriesOnly;
};

class ModelWindow : public GUIComponent {
 public:
  ModelWindow(
      std::string name,
      std::shared_ptr<Graphics::ComponentManager> componentManager,
      std::function<std::pair<bool, nlohmann::json>()> &getJSON,
      std::function<void(const char *string)> &addModel,
      std::shared_ptr<std::vector<std::filesystem::directory_entry>> files);

  void draw() override;
  void handleInput() override;

 private:
  Graphics::ModelView modelView;
  std::shared_ptr<std::vector<std::filesystem::directory_entry>> files =
      std::make_shared<std::vector<std::filesystem::directory_entry>>();
  std::shared_ptr<char[]> directoryBuffer = std::make_unique<char[]>(256);
  std::function<void(const char *string)> ADD_MODEL;
  std::function<std::pair<bool, nlohmann::json>()> GET_JSON;
  int directoryFilter(std::string string);
  std::shared_ptr<bool> drawExplorer = std::make_shared<bool>(false);
  Graphics::FileExplorerWindow explorer;

  void drawNodeTransforms(Graphics::Entity entity, std::string key);
  void iterateGraph(const nlohmann::json &json);
  nlohmann::json jsonSceneGraph;
  bool sceneChanged = true;
  std::unordered_map<std::string, std::shared_ptr<float>> floatPointers;
  std::set<std::string> usedPointers;
  std::shared_ptr<Graphics::ComponentManager> COMPONENT_MANAGER;
};

class SceneWindow : public GUIComponent {
 public:
  SceneWindow(std::string name, Graphics::FrameBuffer *sceneBuffer,
              std::function<void(float, float)> &resizeFunction,
              std::vector<std::function<void()>> &functionStorage);

  void draw() override;
  void handleInput() override;

 private:
  Graphics::FrameBuffer *SceneBuffer;
  std::function<void(float, float)> &resizeWindow;
  std::vector<std::function<void()>> &postRenderFunctions;
};

/*
Project window shows all the loaded assets
(models, materials, bones, etc) with a folder tree for each asset
allow for the creation of new folders that represent each model
and a file explorer window to load new models
the folder created will be the place where models
can be loaded from to create new entities

in wide panel mode:
left hand, the asset folder directory tree
center, grid list of assets for given model

in grid list
*/
// class ProjectWindow

/*
Inspector Window
*/
}  // namespace Graphics

#endif
