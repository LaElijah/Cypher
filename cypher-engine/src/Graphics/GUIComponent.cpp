#include "GUIComponent.h"

#include <cstdint>
#include <cstring>
#include <format>
#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json.hpp>
#include <regex>
#include <set>

#include "FileReader.h"
#include "IconsFontAwesome5.h"
#include "Primitives.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

Graphics::GUIComponent::GUIComponent(std::string name) : Name(name) {}

std::string Graphics::GUIComponent::getName() { return Name; }

Graphics::AssetManagerWindow::AssetManagerWindow(std::string name)
    : GUIComponent(name) {}

void Graphics::AssetManagerWindow::handleInput() {}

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
        stringState->insert_or_assign("selected_entity", name);
        entityState->insert_or_assign("selected_entity_id", id);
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

void Graphics::AssetManagerWindow::draw() {
  ImGui::Begin(Name.c_str());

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

  ImGui::End();
}

Graphics::TestWindow::TestWindow(std::string name) : GUIComponent(name) {
  Name = name;
}

void Graphics::TestWindow::draw() {
  ImGui::Begin(Name.c_str());

  ImGui::Text("HII");

  ImGui::End();
}

void Graphics::TestWindow::handleInput() {}
const char *getFileIcon(std::string extension) {
  if (!extension.empty() && extension[0] == '.') {
    extension.erase(0, 1);
  }

  std::transform(extension.begin(), extension.end(), extension.begin(),
                 [](unsigned char c) { return std::tolower(c); });

  // 4. Find and return the icon string macro
  auto it = Graphics::IconMap.find(extension);
  if (it != Graphics::IconMap.end()) {
    return it->second;
  }

  // Default fallback icon for unknown variants
  return ICON_FA_FILE;
}
int Graphics::FileExplorerWindow::windowCount = 0;
Graphics::FileExplorerWindow::FileExplorerWindow(
    std::string path, std::shared_ptr<char[]> pathResult,
    std::shared_ptr<bool> activeState,
    std::shared_ptr<std::vector<std::filesystem::directory_entry>> files,
    bool directoriesOnly = false)
    : GUIComponent("Explorer##" + std::to_string(windowCount)),
      path(path),
      pathResult(pathResult),
      activeState(activeState),
      directoriesOnly(directoriesOnly),
      files(files) {
  pathResult[0] = '/';
  pathResult[1] = '\0';
  *files =
      Graphics::FileReader::getDirectoryContents(std::string(pathResult.get()));
  fileNameBuffer = std::make_unique<char[]>(256);
  ++windowCount;
}

void Graphics::FileExplorerWindow::handleInput() {}

void Graphics::FileExplorerWindow::draw() {
  auto windowMin = ImVec2(290.0f, 200.0f);
  auto windowMax = ImVec2(FLT_MAX, FLT_MAX);
  ImGui::SetNextWindowSizeConstraints(windowMin, windowMax);
  ImGui::Begin(Name.c_str());
  if (ImGui::Button(ICON_FA_ARROW_UP
                    // directoryFilter(std::string(directoryBuffer.get()))
                    )) {
    char *lastSlash = std::strrchr(pathResult.get(), '/');

    if (lastSlash != nullptr) {
      if (lastSlash == pathResult.get())
        *(lastSlash + 1) = '\0';
      else
        *lastSlash = '\0';
    }

    *files = Graphics::FileReader::getDirectoryContents(
        std::string(pathResult.get()));
  }

  ImGui::SameLine();
  ImGui::InputText(("##" + Name).c_str(), pathResult.get(), 256
                   // directoryFilter(std::string(directoryBuffer.get()))
  );

  ImGui::SameLine();
  if (ImGui::Button(ICON_FA_REDO)) {
    *files = Graphics::FileReader::getDirectoryContents(
        std::string(pathResult.get()));
  }

  float buttonWidth = 80.0f;
  float availableWidth = ImGui::GetContentRegionAvail().x;
  float spacingX = ImGui::GetStyle().ItemSpacing.x;
  float spacingY = ImGui::GetStyle().ItemSpacing.y;
  float inputTextWidth = availableWidth - (buttonWidth * 3) - (spacingX * 2);
  bool wrapFooter = false;
  float frameHeight = ImGui::GetFrameHeight();

  if (inputTextWidth < 50.0f) {
    inputTextWidth = 50.0f;
    wrapFooter = true;
  }

  inputTextWidth = wrapFooter
                       ? (availableWidth - (buttonWidth - (spacingX / 4)))
                       : (availableWidth - (buttonWidth * 3) - (spacingX * 2));

  float footerHeight = !wrapFooter ? (frameHeight + spacingY * 2)
                                   : (frameHeight * 2 + spacingY * 3);
  // float footerHeight = ImGui::GetStyle().ItemSpacing.y +
  // ImGui::GetFrameHeightWithSpacing();
  if (ImGui::BeginChild("ScrollingContentRegion", ImVec2(0, -footerHeight),
                        ImGuiChildFlags_None)) {
    for (std::filesystem::directory_entry file : *files.get()) {
      std::string filestring = file.path().generic_string();
      std::string filename = file.path().filename().generic_string();
      std::string label =
          (file.is_directory()
               ? std::string(ICON_FA_FOLDER)
               : std::string(getFileIcon(file.path().extension().string()))) +
          " " + filename;

      if (file.is_directory() || !directoriesOnly)
        if (ImGui::Selectable(label.c_str(), false)) {
          if (file.is_directory()) {
            std::memcpy(pathResult.get(), filestring.data(),
                        filestring.size() + 1);

            *files = Graphics::FileReader::getDirectoryContents(
                std::string(pathResult.get()));
            break;
          } else {
            std::memcpy(pathResult.get(), filestring.data(),
                        filestring.size() + 1);
          }
        }
    }
  }

  ImGui::EndChild();

  ImGui::Separator();

  std::string resultFilename =
      std::filesystem::path(std::string(pathResult.get())).filename().string();
  std::memcpy(fileNameBuffer.get(), resultFilename.data(),
              resultFilename.size() + 1);

  ImGui::Text("Filename: ");
  ImGui::SameLine();
  ImGui::SetNextItemWidth(inputTextWidth);
  ImGui::InputText(("##FileName" + Name).c_str(), fileNameBuffer.get(), 256
                   // directoryFilter(std::string(directoryBuffer.get()))
  );
  if (!wrapFooter)
    ImGui::SameLine();
  else {
    float totalButtonsWidth = (buttonWidth * 2) + spacingX;
    float alignmentIndent =
        ImGui::GetContentRegionAvail().x - totalButtonsWidth;

    if (alignmentIndent > 0.0f)
      ImGui::SetCursorPosX(ImGui::GetCursorPosX() + alignmentIndent);
  }

  // ImGui::SetCursorPosX(ImGui::GetWindowWidth() - (buttonWidth * 2) -
  // (ImGui::GetStyle().ItemSpacing.x * 2));
  if (ImGui::Button("Open", ImVec2(buttonWidth, 0))) {
    *activeState.get() = false;
  }
  // ImGui::SetCursorPosX(ImGui::GetWindowWidth() - buttonWidth -
  // ImGui::GetStyle().ItemSpacing.x);

  ImGui::SameLine();
  if (ImGui::Button("Cancel", ImVec2(buttonWidth, 0))) {
    std::memcpy(pathResult.get(), "/\0", 2);
    *activeState.get() = false;
  }
  ImGui::End();
}

Graphics::ModelWindow::ModelWindow(
    std::string name,
    std::shared_ptr<Graphics::ComponentManager> componentManager,
    std::function<std::pair<bool, nlohmann::json>()> &getJSON,
    std::function<void(const char *string)> &addModel,
    std::shared_ptr<std::vector<std::filesystem::directory_entry>> files)
    : GUIComponent(name),
      GET_JSON(getJSON),
      ADD_MODEL(addModel),
      explorer(Graphics::FileExplorerWindow("", directoryBuffer, drawExplorer,
                                            files, true)),
      modelView(files) {
  Name = name;
  auto pair = getJSON();
  sceneChanged = pair.first;
  jsonSceneGraph = pair.second;
  COMPONENT_MANAGER = componentManager;
};

void Graphics::ModelWindow::draw() {
  // std::vector<std::string> files =
  // Graphics::FileReader::getFolders(Directory);

  if (*drawExplorer.get()) explorer.draw();

  ImGui::Begin(Name.c_str());

  if (ImGui::Button(ICON_FA_FOLDER)) *drawExplorer = true;

  ImGui::SameLine();
  ImGui::InputText("Directory", directoryBuffer.get() + 1, 256
                   // directoryFilter(std::string(directoryBuffer.get()))
  );

  ImGui::SameLine();
  if (ImGui::Button(ICON_FA_REDO)) {
    *files = Graphics::FileReader::getDirectoryContents(
        std::string(directoryBuffer.get()));
  }

  modelView.draw();

  /*
      if (ImGui::Button("Load Models"))
          if (std::string(directoryBuffer.get()) != lastDirectory)
          {
              lastDirectory = std::string(directoryBuffer.get());
              files = Graphics::FileReader::getFolders(lastDirectory);
          }



      ImGui::Text("Loaded Models");

      for (std::string file : files)
      {
          ImGui::Text(file.c_str());

          // Change so scene file type is searched for and then loaded
          // into function ADD_MODEL
          if (ImGui::Button(("SPAWN MODEL##" + file).c_str()))
          {
              ADD_MODEL((file + "/scene.gltf").c_str());
          }
      }
  */
  auto pair = GET_JSON();

  // std::cout << pair.second.dump(4) << std::endl;
  /*
    if (ImGui::TreeNode("Scene"))
    {
        iterateGraph(pair.second);
        ImGui::TreePop();
    }
    // TODO: OPTIMIZE POINTER CREATION AND DELETION


    for (auto pointer : floatPointers)
    {
        if (!usedPointers.contains(pointer.first))
        {

            floatPointers.erase(pointer.first);
        }
    }
    */
  usedPointers.clear();
  floatPointers.clear();
  ImGui::End();
}

int Graphics::ModelWindow::directoryFilter(std::string string) { return 0; }

void Graphics::ModelWindow::drawNodeTransforms(Graphics::Entity entity,
                                               std::string key) {
  bool changed = false;
  auto transform = COMPONENT_MANAGER->get<Graphics::Transform>(entity);

  std::stringstream entityIDss;
  entityIDss << "Entity ID: " << entity;
  ImGui::Text((entityIDss.str()).c_str());
  ImGui::Text("Position");

  std::string sliderKeyRoot = key + "-float" + "-";
  std::string floatKeyPositionX = sliderKeyRoot + "x";
  std::string floatKeyPositionY = sliderKeyRoot + "y";
  std::string floatKeyPositionZ = sliderKeyRoot + "z";

  if (floatPointers.count(floatKeyPositionX) == 0)
    floatPointers.emplace(floatKeyPositionX,
                          std::make_shared<float>(transform.position.x));

  if (floatPointers.count(floatKeyPositionY) == 0)
    floatPointers.emplace(floatKeyPositionY,
                          std::make_shared<float>(transform.position.y));

  if (floatPointers.count(floatKeyPositionZ) == 0)
    floatPointers.emplace(floatKeyPositionZ,
                          std::make_shared<float>(transform.position.z));

  usedPointers.insert(floatKeyPositionX);
  usedPointers.insert(floatKeyPositionY);
  usedPointers.insert(floatKeyPositionZ);

  float preFloatX = *floatPointers.at(floatKeyPositionX).get();
  float preFloatY = *floatPointers.at(floatKeyPositionY).get();
  float preFloatZ = *floatPointers.at(floatKeyPositionZ).get();
  auto m = transform.localTransform;
  /*
  std::string print = std::format(
          "[{:.2f}, {:.2f}, {:.2f}, {:.2f}]\n"
          "[{:.2f}, {:.2f}, {:.2f}, {:.2f}]\n"
          "[{:.2f}, {:.2f}, {:.2f}, {:.2f}]\n"
          "[{:.2f}, {:.2f}, {:.2f}, {:.2f}]",
          m[0][0], m[1][0], m[2][0], m[3][0],  // Row 1
          m[0][1], m[1][1], m[2][1], m[3][1],  // Row 2
          m[0][2], m[1][2], m[2][2], m[3][2],  // Row 3
          m[0][3], m[1][3], m[2][3], m[3][3]   // Row 4
      );

     ImGui::Text("TRANSFORM MATRIX");
     ImGui::Text(print.c_str());
         */

  ImGui::SliderFloat("X", floatPointers.at(floatKeyPositionX).get(), -100.0f,
                     100.0f);
  ImGui::SliderFloat("Y", floatPointers.at(floatKeyPositionY).get(), -100.0f,
                     100.0f);
  ImGui::SliderFloat("Z", floatPointers.at(floatKeyPositionZ).get(), -100.0f,
                     100.0f);

  if (preFloatX != *floatPointers.at(floatKeyPositionX).get()) {
    transform.position.x = *floatPointers.at(floatKeyPositionX).get();
    changed = true;
  }

  if (preFloatY != *floatPointers.at(floatKeyPositionY).get()) {
    transform.position.y = *floatPointers.at(floatKeyPositionY).get();
    changed = true;
  }

  if (preFloatZ != *floatPointers.at(floatKeyPositionZ).get()) {
    transform.position.z = *floatPointers.at(floatKeyPositionZ).get();
    changed = true;
  }

  if (changed) {
    transform.localTransform =
        glm::translate(glm::mat4(1.0f), transform.position);

    COMPONENT_MANAGER->add(entity, transform);
  }
}

void Graphics::ModelWindow::iterateGraph(const nlohmann::json &json) {
  std::regex self_regex("ENTITY-", std::regex_constants::ECMAScript |
                                       std::regex_constants::icase);

  // std::cout << json.dump(1) << std::endl;
  for (auto it = json.begin(); it != json.end(); ++it) {
    if (it->is_structured()) {
      if (std::regex_search(it.key(), self_regex)) {
        // std::cout << it.dump(2) << std::endl;
        // if (ImGui::TreeNodeEx(it.key().c_str()))
        std::string name = it.value()["children"]["entity"]["name"];
        std::string id = it.value()["children"]["entity"]["id"];
        name = name + "##" + id;
        if (ImGui::TreeNodeEx(name.c_str())) {
          std::string entityString = it.value()["children"]["entity"]["id"];
          Graphics::Entity entity;
          std::stringstream entityStream(entityString);
          entityStream >> entity;

          drawNodeTransforms(entity, it.key());
          if (ImGui::TreeNodeEx(("Children##" + it.key()).c_str())) {
            iterateGraph(*it);

            ImGui::TreePop();
          }
          ImGui::TreePop();
        }
      } else {
        iterateGraph(*it);
      }
    }
    /*
    else
    {
        if (std::regex_search(it.key(), self_regex))
        {
            if (ImGui::TreeNodeEx(it.key().c_str()))
            {
                ImGui::Text("Position");

                std::string entityString =
    it.value()["children"]["entity"]["id"];

                Graphics::Entity entity;
                std::stringstream entityStream(entityString);

                entityStream >> entity;

                drawNodeTransforms(entity, it.key());
                iterateGraph(*it);
                ImGui::TreePop();
            }
        }
    }
    */
  }
}

void Graphics::ModelWindow::handleInput() {}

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
