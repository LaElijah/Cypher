#include "Renderer.h"

#include <GLFW/glfw3.h>

#include <functional>

#include "../../external/GLAD/glad.h"
#include "./apis/FrameBuffer.h"
#include "../Editor/GUI.h"
#include "../Editor/GUIComponent.h"
#include "./apis/RenderAPI.h"
#include "./state/ResourceManager.h"
#include "./apis/Shader.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "imgui.h"

namespace Graphics {
void Renderer::updateWindow(float width, float height)
{
    Canvas->resizeViewport(width, height);
    Camera->setAspectRatio(width / height);
}

std::shared_ptr<ResourceManager>
Renderer::getResourceManager()
{
    return ResourceManager;
}

std::shared_ptr<GLFWCanvas> Renderer::getCanvas()
{
    return Canvas;
}

std::shared_ptr<Camera> Renderer::getCamera()
{
    return Camera;
}

std::shared_ptr<Editor::GUI> Renderer::getGUI() { return GUI; }

// have different "modes" under some identifier key
// like a string naming it, or ma
// into a map and have that map be keys with values
// of function objects that each have their own implementation of
// the processing of inputs since a person can only have 1 "mode"
// active at a time (theoretically) and pass in the associated key
// and press type, then

// Move to canvas
bool toggleWindowPressed = false;

void Renderer::processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        Canvas->releaseMouse();
        GUI->enable();
        Camera->disableCamera();
    }

    if (glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS && !toggleWindowPressed) {
        int width;
        int height;

        glfwGetWindowSize(window, &width, &height);

        GUI->toggleWindow();
        // Canvas->toggleDecoration();
        if (!GUI->isWindowed()) {
            updateWindow(width, height);

            Canvas->captureMouse();
            GUI->disable();
            Camera->enableCamera();
        } else {
            Canvas->releaseMouse();
            GUI->enable();
            Camera->disableCamera();
        }

        toggleWindowPressed = true;
    } else if (glfwGetKey(window, GLFW_KEY_F) == GLFW_RELEASE) {
        toggleWindowPressed = false;
    }

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS)
        Camera->resetPosition();

    if (glfwGetKey(window, GLFW_KEY_C) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        Camera->processKeyboard(Direction::FORWARDS,
            Canvas->getDeltaTime());

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        Camera->processKeyboard(Direction::LEFT, Canvas->getDeltaTime());

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        Camera->processKeyboard(Direction::BACKWARDS,
            Canvas->getDeltaTime());

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        Camera->processKeyboard(Direction::RIGHT, Canvas->getDeltaTime());

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
        Camera->processKeyboard(Direction::UP, Canvas->getDeltaTime());

    if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
        Camera->processKeyboard(Direction::DOWN, Canvas->getDeltaTime());
}

} // namespace Graphics