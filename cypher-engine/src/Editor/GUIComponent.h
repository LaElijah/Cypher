#ifndef GUICOMPONENT_H
#define GUICOMPONENT_H

#include <functional>
#include <iostream>
#include <nlohmann/json.hpp>
#include <set>
#include <string>

#include "../Graphics/components/ComponentManager.h"
#include "../Graphics/apis/FrameBuffer.h"
#include "imgui.h"
#include "../Graphics/state/SceneNode.h"
// abstract class

namespace Editor {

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

    template <typename Owner, typename T>
    bool setState(std::string key, T component)
    {
        auto state = std::static_pointer_cast<std::unordered_map<std::string, T>>(
            getState<T, Owner>());

        state->insert_or_assign(key, component);
        return true;
    }
    template <typename T, typename Owner = GUIComponent>
    std::shared_ptr<std::unordered_map<std::string, T>> getState()
    {
        std::string requestedType = std::type_index(typeid(T)).name();

        std::string requestedOwner = std::type_index((typeid(Owner))).name();

        auto state = std::static_pointer_cast<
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
 */

template <typename T>
class InspectorComponentView : public GUIComponent {
public:
    InspectorComponentView(std::string name)
        : GUIComponent(name) { };

    void setComponent(const T& comp) { component = comp; }
    void handleInput() override { };
    void draw()
    {
        std::string type = std::type_index(typeid(T)).name();

        ImGui::Text(("couldn't draw component view for: " + type).c_str());
    };

    T component {};
};

template <>
class InspectorComponentView<Graphics::Transform> : public GUIComponent {
public:
    InspectorComponentView(std::string name)
        : GUIComponent(name) { };

    // void setComponent(Graphics::Transform &comp) { component = comp; }

    void handleInput() override { };
    void draw() override { };
    bool draw(Graphics::Transform& component)
    {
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
    InspectorComponentView(std::string name)
        : GUIComponent(name) { };

    //  void setComponent(Graphics::Identity &comp) { component = comp; }

    void handleInput() override { };
    void draw() override { };

    bool draw(Graphics::Identity& component)
    {
        ImGui::Text("IDENTITY");
        ImGui::Text(component.name.c_str());

        return false;
    }
};

/**
 * Inspector Window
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
    void drawModule(Graphics::Entity selected, T& component);

    std::shared_ptr<Graphics::ComponentManager> COMPONENT_MANAGER;

    static inline std::unordered_map<std::string, std::shared_ptr<void>>
        componentViews = std::unordered_map<std::string, std::shared_ptr<void>>();
};

/**
 * Asset Manager
 */
class AssetManagerWindow : public GUIComponent {
public:
    AssetManagerWindow(
        std::string name, std::string projectPath,
        std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& addModel);
    void draw() override;
    void handleInput() override;

private:
    enum DISPLAY { LINE,
        SMALL,
        MEDIUM,
        BIG };
    DISPLAY displaySetting = LINE;
    void drawResults();
    std::string PROJECT_PATH;
    struct AssetEntry {
        std::filesystem::path path;
        Graphics::OBJECT_TYPE type;
        std::filesystem::path name;
    };

    std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& ADD_MODEL;
    std::vector<AssetEntry> ASSETS;
    void drawProjectDirectory(std::filesystem::path path);

    std::string selectedPath;

    std::unordered_map<std::string, Graphics::OBJECT_TYPE> AssetTypes {
        { ".obj", Graphics::MODEL }, { ".gltf", Graphics::MODEL }
    };
    std::vector<AssetEntry> getProjectAssets(std::filesystem::path path);

    std::vector<std::filesystem::path> queryResults;
};

/**
 * Hierarchy View
 */
class HierarchyWindow : public GUIComponent {
public:
    HierarchyWindow(
        std::string name,
        std::function<std::pair<bool, nlohmann::json>()>& getJSON,
        std::shared_ptr<Graphics::SceneNode> root,
        std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& addModel);
    void draw() override;
    void handleInput() override;

    std::shared_ptr<Graphics::SceneNode> SCENE_ROOT;

private:
    void drawNode();
    void iterateGraph(const nlohmann::json& json);
    void rootDrop();

    std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& ADD_MODEL;
    std::function<std::pair<bool, nlohmann::json>()>& GET_JSON;
    std::vector<std::function<void(std::string)>> selectListeners;
};

/**
 * Scene Window
 */
class SceneWindow : public GUIComponent {
public:
    SceneWindow(
        std::string name, Graphics::FrameBuffer* sceneBuffer,
        std::function<void(float, float)>& resizeFunction,
        std::vector<std::function<void()>>& functionStorage,
        std::function<Graphics::Entity(const char* path, Graphics::Entity parent)>& addModel);

    void draw() override;
    void handleInput() override;

private:
    Graphics::FrameBuffer* SceneBuffer;
    std::function<void(float, float)>& resizeWindow;
    std::vector<std::function<void()>>& postRenderFunctions;
    std::function<Graphics::Entity(const char* path, Graphics::Entity entity)>& ADD_MODEL;
};

class TestWindow : public GUIComponent {
public:
    TestWindow(std::string name)
        : GUIComponent(name) { };
    void draw() override;
    void handleInput() override { };
};

} // namespace Editor

#endif
