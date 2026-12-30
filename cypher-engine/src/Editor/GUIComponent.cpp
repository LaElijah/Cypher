#include "GUIComponent.h"

#include <cstdint>
#include <cstring>
#include <format>
#include <glm/gtc/matrix_transform.hpp>
#include <nlohmann/json.hpp>
#include <regex>
#include <set>

#include "IconsFontAwesome5.h"
#include "../Graphics/tools/Primitives.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

// GUI Component /////////////////////////
Editor::GUIComponent::GUIComponent(std::string name)
    : Name(name)
{
}

std::string Editor::GUIComponent::getName() { return Name; }

// Scene Window //////////////////////////
Editor::SceneWindow::SceneWindow(
    std::string name, Graphics::FrameBuffer* sceneBuffer,
    std::function<void(float, float)>& resizeFunction,
    std::vector<std::function<void()>>& functionStorage,
    std::function<Graphics::Entity(const char* path, Graphics::Entity parent)>& addModel)
    : resizeWindow(resizeFunction)
    , postRenderFunctions(functionStorage)
    , GUIComponent(name)
    , ADD_MODEL(addModel)
{
    Name = name;
    SceneBuffer = sceneBuffer;
}

void Editor::SceneWindow::draw()
{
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

    /*
    if (ImGui::BeginDragDropTarget())
    {

              if (const ImGuiPayload *payload =
                  ImGui::AcceptDragDropPayload("NEW_ASSET")) {
                    newEntity = ADD_MODEL(static_cast<const char
    *>(payload->Data), 0);
                  }
      ImGui::EndDragDropTarget();
    }

    */

    // I dont want to resize the buffer before im done
    // rendering so I want to defer it to my
    // post rendering queue, it has no params
    // because i have all the state i need
    // in each component
}

void Editor::SceneWindow::handleInput()
{
    std::cout << "CLICKED" << std::endl;
    // Add here the click and drag function
    // and other functions to make outside the gui
}

// Asset Manager /////////////////////////
Editor::AssetManagerWindow::AssetManagerWindow(
    std::string name, std::string projectPath,
    std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& addModel)
    : GUIComponent(name)
    , PROJECT_PATH(projectPath)
    , ADD_MODEL(addModel)
{
}

void Editor::AssetManagerWindow::handleInput() { }

std::vector<Editor::AssetManagerWindow::AssetEntry>
Editor::AssetManagerWindow::getProjectAssets(std::filesystem::path path)
{
    std::vector<Editor::AssetManagerWindow::AssetEntry> dirs;

    if (std::filesystem::is_directory(path)) {
        for (const auto& dirEntry :
            std::filesystem::recursive_directory_iterator(path)) {
            if (dirEntry.is_regular_file()) {
                AssetEntry asset;
                asset.path = dirEntry.path();

                asset.name = asset.path.stem();

                if (AssetTypes.count(asset.path.extension()) == 0) {
                    asset.type = Graphics::UNDEFINED;

                } else {
                    asset.type = AssetTypes.at(asset.path.extension());
                    dirs.push_back(asset);
                }
            }
        }
    }
    return dirs;
}

void Editor::AssetManagerWindow::drawProjectDirectory(
    std::filesystem::path path)
{
    if (std::filesystem::is_directory(path)) {
        for (const auto& dirEntry : std::filesystem::directory_iterator(path)) {
            if (dirEntry.is_directory()) {
                bool isOpen = ImGui::TreeNodeEx(
                    dirEntry.path().filename().c_str(),
                    ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth);

                if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen()) {
                    ASSETS.clear();

                    for (const auto& dirEntry :
                        std::filesystem::directory_iterator(dirEntry.path())) {
                        AssetEntry asset;
                        asset.path = dirEntry.path();
                        asset.name = asset.path.stem();

                        if (AssetTypes.count(asset.path.extension()) == 0) {
                            asset.type = Graphics::UNDEFINED;

                        } else {
                            asset.type = AssetTypes.at(asset.path.extension());
                        }

                        ASSETS.push_back(asset);

                        if (dirEntry.is_directory()) {
                            for (const auto& dirEntry :
                                std::filesystem::directory_iterator(dirEntry.path())) {
                                if (!dirEntry.is_regular_file())
                                    continue;
                                AssetEntry asset;
                                asset.path = dirEntry.path();
                                asset.name = asset.path.stem();

                                if (AssetTypes.count(asset.path.extension()) == 0) {
                                    asset.type = Graphics::UNDEFINED;

                                } else {
                                    asset.type = AssetTypes.at(asset.path.extension());
                                }

                                ASSETS.push_back(asset);
                            }
                        }
                    }
                }

                if (isOpen) {
                    drawProjectDirectory(dirEntry.path());
                    ImGui::TreePop();
                }
            }
        }
    }
}

void Editor::AssetManagerWindow::draw()
{
    // Get File Data

    std::vector<AssetEntry> data;

    ImGui::Begin(
        Name.c_str(), 0,
        ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

    ImGui::BeginChild("SidebarTree", ImVec2(240, 0),
        ImGuiChildFlags_Borders | ImGuiChildFlags_ResizeX);

    if (ImGui::Selectable("All Models")) {
        ASSETS.clear();
    }
    if (ImGui::Selectable("All Materials")) {
        ASSETS.clear();
    }

    // FILTER HERE

    ImGui::Separator();
    drawProjectDirectory(PROJECT_PATH);

    ImGui::EndChild();

    // Asset Query Contents
    ImGui::SameLine();

    ImGui::BeginChild("Assets");
    if (ImGui::Button("Line"))
        displaySetting = LINE; // TODO: Add enum to editor namespace
    if (ImGui::Button("Small"))
        displaySetting = SMALL;

    drawResults();

    ImGui::EndChild();

    ImGui::End();
}

void Editor::AssetManagerWindow::drawResults()
{
    ImGui::BeginChild("Asset Query", ImVec2(0, 0), ImGuiChildFlags_Borders);

    float iconSize = 0.0f;

    switch (displaySetting) {
    case 1:

    case 0: // Default case, fall through to (Lines)
    default:
        iconSize = 1.0f;

        for (AssetEntry asset : ASSETS) {
            if (asset.type == Graphics::UNDEFINED)
                continue;

            std::string assetPath = asset.path.string();
            std::string label;

            ImGui::PushID(assetPath.c_str());

            switch (asset.type) {
            case Graphics::MODEL:
            default:
                label = std::string(ICON_FA_CUBES) + " " + asset.name.string();

                ImGui::Selectable(label.c_str());
                if (ImGui::IsItemHovered()) {
                    ImGui::BeginTooltip();
                    ImGui::SetTooltip(asset.path.string().c_str());
                    ImGui::EndTooltip();
                }
            }
            if (ImGui::BeginDragDropSource()) {
                ImGui::SetDragDropPayload("NEW_ASSET", asset.path.c_str(),
                    asset.path.string().size() + 1);

                ImGui::TextUnformatted(asset.name.c_str());
                ImGui::EndDragDropSource();
            }
            ImGui::PopID();
        }
    }

    ImGui::EndChild();
}

// Inspector ////////////////////////
Editor::InspectorWindow::InspectorWindow(
    std::string name,
    std::shared_ptr<Graphics::ComponentManager> componentManager)
    : GUIComponent(name)
    , COMPONENT_MANAGER(componentManager)
{
}

void Editor::InspectorWindow::handleInput() { }

template <typename T>
void Editor::InspectorWindow::drawModule(Graphics::Entity entity,
    T& component)
{
    std::string type = std::type_index(typeid(T)).name();

    auto search = componentViews.find(type);
    if (search == componentViews.end())
        componentViews.emplace(type, std::make_shared<InspectorComponentView<T>>(std::string(Name + type)));

    auto view = std::static_pointer_cast<InspectorComponentView<T>>(
        componentViews.at(type));

    ImGui::Separator();
    if (view->draw(component))
        COMPONENT_MANAGER->signal<T>(entity);
    ImGui::Separator();
}

void Editor::InspectorWindow::draw()
{
    ImGui::Begin(Name.c_str());

    auto stringState = getState<std::string, Editor::HierarchyWindow>();
    auto entityState = getState<Graphics::Entity, Editor::HierarchyWindow>();

    // Entity Name
    auto it = stringState->find("selected_entity");
    if (it != stringState->end() && !it->second.empty()) {
        if (it->second.compare("0") != 0) {
            auto it = entityState->find("selected_entity_id");
            if (it != entityState->end() && it->second != 0) {
                Graphics::Entity selected = it->second;

                Graphics::ObjectInfo objectInfo = COMPONENT_MANAGER->getEntityComponentTypes(selected);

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
Editor::HierarchyWindow::HierarchyWindow(
    std::string name, std::function<std::pair<bool, nlohmann::json>()>& getJSON,
    std::shared_ptr<Graphics::SceneNode> root,
    std::function<Graphics::Entity(const char* path, Graphics::Entity parent)>& addModel)
    : GUIComponent(name)
    , GET_JSON(getJSON)
    , SCENE_ROOT(root)
    , ADD_MODEL(addModel)
{
}

void Editor::HierarchyWindow::handleInput() { }

bool first = true;

void Editor::HierarchyWindow::iterateGraph(const nlohmann::json& json)
{
    if (first)
        std::cout << json.dump(4) << std::endl;

    first = false;

    auto isEntityKey = [](const std::string& key) {
        return key.rfind("ENTITY-", 0) == 0;
    };

    for (const auto& [key, value] : json.items()) {
        if (!value.is_object())
            continue;

        if (isEntityKey(key)) {
            if (!value.contains("children") || !value["children"].is_object())
                continue;

            const auto& children = value["children"];

            if (!children.contains("entity") || !children["entity"].is_object())
                continue;

            auto stringState = getState<std::string, HierarchyWindow>();
            auto entityState = getState<Graphics::Entity, HierarchyWindow>();

            const auto& entityJSON = children["entity"];

            auto identity = entityJSON.value("identity", nlohmann::json::object());
            std::string name = identity.value("name", "Unnamed");

            auto objectType = static_cast<Graphics::OBJECT_TYPE>(
                identity.value("objectType", Graphics::OBJECT_TYPE::UNDEFINED));

            Graphics::Entity id = entityJSON.value("id", 0);

            bool hasChildren = false;
            for (const auto& [childKey, childVal] : children.items())
                if (isEntityKey(childKey)) {
                    hasChildren = true;
                    break;
                }

            ImGuiTreeNodeFlags flags = ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth | ImGuiTreeNodeFlags_DrawLinesToNodes;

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

            if (ImGui::BeginDragDropSource()) {
                ImGui::SetDragDropPayload("ENTITY", &id, sizeof(id));
                ImGui::Text("%s", name.c_str());
                ImGui::EndDragDropSource();
            }

            if (ImGui::BeginDragDropTarget()) {
                bool above = ImGui::GetMousePos().y < (ImGui::GetItemRectMin().y + ImGui::GetItemRectMax().y) * 0.5f;

                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY")) {
                    auto dropped = *static_cast<const Graphics::Entity*>(payload->Data);
                    SCENE_ROOT->reparent(dropped, id);
                }
                if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("NEW_ASSET")) {
                    Graphics::Entity newEntity;
                    std::cout << "DROPPED ASSET: "
                              << static_cast<const char*>(payload->Data)
                              << (above ? " ABOVE " : " BELOW ") << id << std::endl;

                    newEntity = ADD_MODEL(static_cast<const char*>(payload->Data), id);
                }
                ImGui::EndDragDropTarget();
            }

            /*
            if (ImGui::BeginDragDropTarget())
            {
              if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ASSET"))
              {

              }
              else if (const ImGuiPayload* payload =
            ImGui::AcceptDragDropPayload("ENTITY"))
              {
                Graphics::Entity droppedEntity = *static_cast<const
            Graphics::Entity*>(payload->Data);

              }
            }

            */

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

void Editor::HierarchyWindow::drawNode()
{
    auto [isChanged, json] = GET_JSON();

    iterateGraph(json);
}

void Editor::HierarchyWindow::rootDrop()
{
    if (!ImGui::BeginDragDropTarget())
        return;

    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("ENTITY")) {
        auto dropped = *static_cast<const Graphics::Entity*>(payload->Data);
        std::cout << "DROPPED ENTITY ON ROOT: " << dropped << std::endl;

        std::cout << "SCENE ROOT ENTITY: " << SCENE_ROOT->ENTITY << std::endl;
        SCENE_ROOT->reparent(dropped, 0);
    }
    if (const ImGuiPayload* payload = ImGui::AcceptDragDropPayload("NEW_ASSET")) {
        std::cout << "DROPPED ASSET ON ROOT: "
                  << static_cast<const char*>(payload->Data) << std::endl;
        ADD_MODEL(static_cast<const char*>(payload->Data), 0);
    }
    ImGui::EndDragDropTarget();
}

void Editor::HierarchyWindow::draw()
{
    ImGui::Begin(Name.c_str());

    bool isOpen = ImGui::TreeNodeEx("Scene", ImGuiTreeNodeFlags_DrawLinesToNodes);

    rootDrop();

    if (isOpen) {
        drawNode();
        ImGui::TreePop();
    }

    ImVec2 empty = ImGui::GetContentRegionAvail();
    empty.x = std::max(empty.x, 1.0f);
    empty.y = std::max(empty.y, ImGui::GetFrameHeight());
    ImGui::Dummy(empty);
    rootDrop();

    ImGui::End();
}

/**
 * Test Window
 */
void Editor::TestWindow::draw()
{
    ImGui::Begin(Name.c_str());

    ImGui::End();
}
