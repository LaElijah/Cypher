#include "GUIComponent.h"

#include <cstdint>
#include <cstring>
#include <format>
#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json.hpp>
#include <regex>
#include <set>

#include "IconsFontAwesome5.h"
#include "Primitives.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

// GUI Component /////////////////////////
Graphics::GUIComponent::GUIComponent(std::string name) : Name(name) {}

std::string Graphics::GUIComponent::getName() { return Name; }

// Scene Window //////////////////////////
Graphics::SceneWindow::SceneWindow(
    std::string name, Graphics::FrameBuffer *sceneBuffer,
    std::function<void(float, float)> &resizeFunction,
    std::vector<std::function<void()>> &functionStorage)
    : resizeWindow(resizeFunction),
      postRenderFunctions(functionStorage),
      GUIComponent(name) {
  Name = name;
  SceneBuffer = sceneBuffer;
  resizeWindow = resizeFunction;
  postRenderFunctions = functionStorage;
}

void Graphics::SceneWindow::draw() {
  ImGui::Begin(Name.c_str());

  ImVec2 windowSize = ImGui::GetContentRegionAvail();
  ImGui::Image((ImTextureID)(uintptr_t)(SceneBuffer->getFrameTexture()),
               windowSize, ImVec2(0, 1), ImVec2(1, 0));

  resizeWindow(windowSize.x, windowSize.y);

  std::function<void()> resizeBufferWindow = [this]() {
    SceneBuffer->RescaleFrameBuffer();
  };

  postRenderFunctions.push_back(resizeBufferWindow);

  ImGui::End();

  // I dont want to resize the buffer before im done
  // rendering so I want to defer it to my
  // post rendering queue, it has no params
  // because i have all the state i need
  // in each component
}

void Graphics::SceneWindow::handleInput() {
  std::cout << "CLICKED" << std::endl;
  // Add here the click and drag function
  // and other functions to make outside the gui
}

// Asset Manager /////////////////////////
Graphics::AssetManagerWindow::AssetManagerWindow(std::string name)
    : GUIComponent(name) {}

void Graphics::AssetManagerWindow::handleInput() {}

void Graphics::AssetManagerWindow::draw() {
  ImGui::Begin(
      Name.c_str(), 0,
      ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

  // --- LEFT PANE: SIDEBAR DIRECTORY TREE ---
  ImGui::BeginChild("SidebarTree", ImVec2(240, 0),
                    ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);

  /*
  // Root node
  ImGuiTreeNodeFlags rootFlags = ImGuiTreeNodeFlags_DefaultOpen |
  ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth; if
  (rootPath == selectedFolder) rootFlags |= ImGuiTreeNodeFlags_Selected;

  bool rootOpen = ImGui::TreeNodeEx(rootPath.string().c_str(), rootFlags, "%s",
  rootPath.filename().string().c_str()); if (ImGui::IsItemClicked() &&
  !ImGui::IsItemToggledOpen()) { SelectFolder(rootPath);
  }
  if (rootOpen) {
      DrawDirectoryTree(rootPath);
      ImGui::TreePop();
  }

  ImGui::EndChild();

  ImGui::SameLine();

  // --- RIGHT PANE: SELECTED FOLDER CONTENTS ---
  ImGui::BeginChild("FolderContents", ImVec2(0, 0), ImGuiChildFlags_Border);

  ImGui::TextDisabled("Path: %s", selectedFolder.string().c_str());
  ImGui::Separator();

  for (const auto& entry : folderContents) {
      std::string name = entry.path().filename().string();
      bool isDir = entry.is_directory();

      // Prefix or icon placeholder
      std::string label = (isDir ? "[DIR]  " : "[FILE] ") + name;

      if (ImGui::Selectable(label.c_str(), false,
  ImGuiSelectableFlags_AllowDoubleClick)) { if (isDir &&
  ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
              SelectFolder(entry.path());
              break; // Break immediately because folderContents was just
  cleared/rebuilt
          }
      }
  }


  */

  ImGui::EndChild();

  // Asset Query Contents
  ImGui::SameLine();

  ImGui::BeginChild("Assets");
  if (ImGui::Button("Line"))
    displaySetting = 0;  // TODO: Add enum to editor namespace
  if (ImGui::Button("Small")) displaySetting = 1;

  ImGui::Text("Context");

  drawResults();

  ImGui::EndChild();

  ImGui::End();
}

void Graphics::AssetManagerWindow::drawResults() {
  ImGui::BeginChild("Asset Query", ImVec2(0, 0), ImGuiChildFlags_Borders);

  switch (displaySetting) {
    case 1:
      if (ImGui::IsItemActive()) break;

    default:  // Default case, fall through to case 0 (Lines)
    case 0:
      ImGui::Text("File");
      if (ImGui::IsItemActive())
        setState<Graphics::GUIComponent>("dragging", "path");
      break;
  }

  ImGui::EndChild();
}

// Inspector ////////////////////////
Graphics::InspectorWindow::InspectorWindow(
    std::string name,
    std::shared_ptr<Graphics::ComponentManager> componentManager)
    : GUIComponent(name), COMPONENT_MANAGER(componentManager) {}

void Graphics::InspectorWindow::handleInput() {}

template <typename T>
void Graphics::InspectorWindow::drawModule(Graphics::Entity entity,
                                           T &component) {
  std::string type = std::type_index(typeid(T)).name();

  auto search = componentViews.find(type);
  if (search == componentViews.end())
    componentViews.emplace(type, std::make_shared<InspectorComponentView<T>>(
                                     std::string(Name + type)));

  auto view = std::static_pointer_cast<InspectorComponentView<T>>(
      componentViews.at(type));

  ImGui::Separator();
  if (view->draw(component)) COMPONENT_MANAGER->signal<T>(entity);
  ImGui::Separator();
}

void Graphics::InspectorWindow::draw() {
  ImGui::Begin(Name.c_str());

  auto stringState = getState<std::string, Graphics::HierarchyWindow>();
  auto entityState = getState<Graphics::Entity, Graphics::HierarchyWindow>();

  // TODO: GET ACTUAL DATA FROM JSON
  // Entity Name
  auto it = stringState->find("selected_entity");
  if (it != stringState->end() && !it->second.empty()) {
    if (it->second.compare("1000") != 0) {
      auto it = entityState->find("selected_entity_id");
      if (it != entityState->end() && it->second != 0) {
        Graphics::Entity selected = it->second;

        Graphics::ObjectInfo objectInfo =
            COMPONENT_MANAGER->getEntityComponentTypes(selected);

        for (std::string type : objectInfo.getTypes()) {
          if (std::type_index(typeid(Graphics::Identity)).name() == type)
            drawModule(selected,
                       COMPONENT_MANAGER->get<Graphics::Identity>(selected));
          else if (std::type_index(typeid(Graphics::Transform)).name() == type)
            drawModule(selected,
                       COMPONENT_MANAGER->get<Graphics::Transform>(selected));
        }
      }
    }
  }

  ImGui::End();
}

// Hierarchy Window ///////////////////////////////
Graphics::HierarchyWindow::HierarchyWindow(
    std::string name, std::function<std::pair<bool, nlohmann::json>()> &getJSON)
    : GUIComponent(name), GET_JSON(getJSON) {}

void Graphics::HierarchyWindow::handleInput() {}

bool first = true;

void Graphics::HierarchyWindow::iterateGraph(const nlohmann::json &json) {
  if (first) std::cout << json.dump(4) << std::endl;

  first = false;

  auto isEntityKey = [](const std::string &key) {
    return key.rfind("ENTITY-", 0) == 0;
  };

  for (const auto &[key, value] : json.items()) {
    if (!value.is_object()) continue;

    if (isEntityKey(key)) {
      if (!value.contains("children") || !value["children"].is_object())
        continue;

      const auto &children = value["children"];

      if (!children.contains("entity") || !children["entity"].is_object())
        continue;

      auto stringState = getState<std::string>();
      auto entityState = getState<Graphics::Entity>();

      const auto &entityJSON = children["entity"];

      auto identity = entityJSON.value("identity", nlohmann::json::object());
      std::string name = identity.value("name", "Unnamed");

      auto objectType = static_cast<Graphics::OBJECT_TYPE>(
          identity.value("objectType", Graphics::OBJECT_TYPE::UNDEFINED));

      Graphics::Entity id = entityJSON.value("id", 0);

      bool hasChildren = false;
      for (const auto &[childKey, childVal] : children.items())
        if (isEntityKey(childKey)) {
          hasChildren = true;
          break;
        }

      ImGuiTreeNodeFlags flags =
          ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

      if (!hasChildren)
        flags |= ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen;

      auto nameSearch = stringState->find("selected_entity");
      if (nameSearch == stringState->end())
        stringState->emplace("selected_entity", "");

      auto idSearch = entityState->find("selected_entity_id");
      if (idSearch == entityState->end())
        entityState->emplace("selected_entity_id", 0);

      auto nameIt = stringState->find("selected_entity");
      auto idIt = entityState->find("selected_entity_id");

      if ((name == nameIt->second) && (id == idIt->second))
        flags |= ImGuiTreeNodeFlags_Selected;

      std::string nodeLabel = name + "##" + std::to_string(id);

      std::string treeLabel = " " + nodeLabel;

      switch (objectType) {
        case Graphics::OBJECT_TYPE::MODEL:
          treeLabel = ICON_FA_CUBES + treeLabel;
          break;

        case Graphics::OBJECT_TYPE::MESH:
          treeLabel = ICON_FA_DRAW_POLYGON + treeLabel;
          break;

        default:
          treeLabel = ICON_FA_CUBE + treeLabel;
      }

      bool nodeOpen = ImGui::TreeNodeEx(treeLabel.c_str(), flags);

      if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
        setState<HierarchyWindow>("selected_entity", name);
        setState<HierarchyWindow>("selected_entity_id", id);
      }

      if (nodeOpen && hasChildren) {
        // Graphics::Entity entity = id;

        iterateGraph(children);
        ImGui::TreePop();
      }
    } else {
      iterateGraph(value);
    }
  }
}

void Graphics::HierarchyWindow::drawNode() {
  auto [isChanged, json] = GET_JSON();

  iterateGraph(json);
}

void Graphics::HierarchyWindow::draw() {
  ImGui::Begin(Name.c_str());

  if (ImGui::TreeNode("Scene")) {
    drawNode();
    ImGui::TreePop();
  }
  ImGui::End();
}
/**
 * Test Window
 */

void Graphics::TestWindow::draw() {
  ImGui::Begin(Name.c_str());

  ImGui::End();
}
