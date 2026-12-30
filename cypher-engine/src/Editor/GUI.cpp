#include "GUI.h"

#include <GLFW/glfw3.h>

#include "../../external/GLAD/glad.h"
#include "../Graphics/state/Camera.h"
#include "../Graphics/apis/GLFWCanvas.h"
#include "IconsFontAwesome5.h"
#include "../Graphics/state/ResourceManager.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"
#include "imgui_internal.h"
#include <sstream>

Editor::GUI::GUI() { }

Editor::GUI::GUI(GLFWwindow* window) { initialize(window); }

void Editor::GUI::disable() { GUI_ENABLED = false; }

void Editor::GUI::enable() { GUI_ENABLED = true; }

ImGuiIO& Editor::GUI::getIO() { return ImGui::GetIO(); }

bool Editor::GUI::isEnabled() { return GUI_ENABLED; }

void Editor::GUI::initialize(GLFWwindow* window)
{
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    // ImGui::DockSpaceOverViewport(ImGui::GetMainViewport(),
    // ImGuiDockNodeFlags_PassthruCentralNode);

    // Font setup
    io.Fonts->AddFontDefault();
    float baseFontSize = 13.0f; // 13.0f is the size of the default font. Change
                                // to the font size you use.
    float iconFontSize = baseFontSize * 2.0f / 3.0f; // FontAwesome fonts need to have their sizes reduced by 2.0f/3.0f
                                                     // in order to align correctly

    // merge in icons from Font Awesome
    static const ImWchar icons_ranges[] = { ICON_MIN_FA, ICON_MAX_16_FA, 0 };
    ImFontConfig icons_config;
    icons_config.MergeMode = true;
    icons_config.PixelSnapH = true;
    icons_config.GlyphMinAdvanceX = iconFontSize;

    auto exeDir = std::filesystem::canonical("/proc/self/exe").parent_path();
    auto fontPath = exeDir / "external/IconFontCppHeaders" / FONT_ICON_FILE_NAME_FAS;

    io.Fonts->AddFontFromFileTTF(fontPath.c_str(), iconFontSize, &icons_config,
        icons_ranges);
}

void Editor::GUI::drawDockSpace()
{
    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGuiID dockspace = ImGui::GetID("EditorDockSpace");

    // Only build the default layout if there isn't a saved one in imgui.ini
    if (ImGui::DockBuilderGetNode(dockspace) == nullptr) {
        ImGui::DockBuilderAddNode(dockspace, ImGuiDockNodeFlags_DockSpace);
        ImGui::DockBuilderSetNodeSize(dockspace, viewport->WorkSize);

        ImGuiID center = dockspace;
        ImGuiID left = ImGui::DockBuilderSplitNode(center, ImGuiDir_Left, 0.20f,
            nullptr, &center);
        ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.25f,
            nullptr, &center);
        ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.30f,
            nullptr, &center);

        // Names must match the ones passed to addEditorComponent()
        ImGui::DockBuilderDockWindow("Hierarchy View", left);
        ImGui::DockBuilderDockWindow("Inspector", right);
        ImGui::DockBuilderDockWindow("Asset Manager", bottom);
        ImGui::DockBuilderDockWindow("Scene", center);
        ImGui::DockBuilderFinish(dockspace);
    }

    ImGui::DockSpaceOverViewport(dockspace, viewport);
}

void Editor::GUI::drawGUI()
{
    // Change so that it checks if fullscreen isnt enabled and gui enabled
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    // Seperate into full screen components vs
    // editor components

    if (WINDOWED) {
        drawDockSpace();
        for (std::pair<std::string, Editor::GUIComponent*> component :
            EditorComponents) {
            component.second->draw();
            // Add if focused handle input
        }
    }

    if (GUI_ENABLED && !WINDOWED) {
        for (std::pair<std::string, Editor::GUIComponent*> component :
            Components) {
            component.second->draw();
            // Add if focused handle input
        }
    }

    ImGui::Render();

    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    // handleInputs();

    // Set the draw target buffer after any changes to content are updated and
    // screen is rendered with scene buffer
}

bool Editor::GUI::isWithinWindow(ImVec2 mousePos, ImVec2 windowPos,
    ImVec2 windowSize)
{
    return (mousePos.x >= windowPos.x && mousePos.x < windowPos.x + windowSize.x && mousePos.y >= windowPos.y && mousePos.y < windowPos.y + windowSize.y);
}

bool Editor::GUI::isWithinContentRegion(ImVec2 mousePos,
    ImVec2 contentRegionMin,
    ImVec2 contentRegionMax)
{
    return (mousePos.x >= contentRegionMin.x && mousePos.x <= contentRegionMax.x && mousePos.y >= contentRegionMin.y && mousePos.y <= contentRegionMax.y);
}

// Potential param
// IsMouseClicked(ImGuiMouseButton button, bool repeat = false);
void Editor::GUI::handleClick()
{
    ImVec2 mousePos = ImGui::GetMousePos();

    for (auto it = ImGui::GetCurrentContext()->Windows.end();
        it != ImGui::GetCurrentContext()->Windows.begin();) {
        --it;

        ImGuiWindow* window = *it;

        ImVec2 windowPos = window->Pos;

        if (isWithinWindow(mousePos, windowPos, window->Size)) {
            ImVec2 contentRegionMin = ImVec2(window->ContentRegionRect.Min.x,
                window->ContentRegionRect.Min.y);

            ImVec2 contentRegionMax = ImVec2(window->ContentRegionRect.Max.x,
                window->ContentRegionRect.Max.y);

            ImVec2 localMousePos = ImVec2(mousePos.x - windowPos.x, mousePos.y - windowPos.y);

            if (isWithinContentRegion(mousePos, contentRegionMin, contentRegionMax) && (loggedComponents.find(window->Name) != loggedComponents.end())) {
                std::cout << "NAME: " << window->Name << std::endl;

                if (getIO().WantCaptureMouse) {
                    if (WINDOWED)
                        EditorComponents[window->Name];
                    else if (!WINDOWED && GUI_ENABLED)
                        Components[window->Name];
                }
                // End for loop
                return;
            }
        }
    }
}

void Editor::GUI::handleInputs()
{
    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left))
        handleClick();
}

/*
void Editor::GUI::render()
{

}
*/

void Editor::GUI::toggleWindow() { WINDOWED = !WINDOWED; }

bool Editor::GUI::isWindowed() { return WINDOWED; }
void Editor::GUI::shutdown()
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
}

void Editor::GUI::addEditorComponent(Editor::GUIComponent* component)
{
    EditorComponents[component->getName()] = component;
    loggedComponents.insert(component->getName());
}

void Editor::GUI::addComponent(Editor::GUIComponent* component)
{
    Components[component->getName()] = component;
    loggedComponents.insert(component->getName());
}
