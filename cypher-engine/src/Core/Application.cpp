#include "Application.h"

#include <filesystem>
#include <iostream>
#include <nlohmann/json.hpp>
#include <string>

#include "../Graphics/Camera.h"
#include "../Graphics/GLFWCanvas.h"
#include "../Graphics/RenderAPI.h"
#include "../Graphics/Renderer.h"
#include "../Graphics/ResourceManager.h"
#include "../Graphics/SystemManager.h"
#include "../Graphics/World.h"

/// @brief GLFW APPLICATION ///////////////////////////
void Core::GLFWApplication::initImpl() {}

void Core::GLFWApplication::startImpl(std::string path) {
  std::cout << path << std::endl;
  std::ifstream projectFile{path};

  if (!projectFile.is_open())
    throw std::invalid_argument("Couldn't load project file");

  nlohmann::json projectData = nlohmann::json::parse(projectFile);

  projectFile.close();

  std::cout << "START PATH: " << path << std::endl;
  std::pair<float, float> resolution = std::make_pair(
      1920, 1080);  // TODO: Replace with getResolution and some defaults
                    // Should be the default for most games not for the editor

  // Initializing required resources
  Graphics::OpenGLRenderAPI renderAPI = Graphics::OpenGLRenderAPI();
  std::shared_ptr<Graphics::Camera> Camera =
      std::make_shared<Graphics::Camera>(resolution);
  std::shared_ptr<Graphics::GUI> GUI = std::make_shared<Graphics::GUI>();
  std::shared_ptr<Graphics::SystemManager> SystemManager =
      std::make_shared<Graphics::SystemManager>();
  std::shared_ptr<Graphics::ResourceManager> ResourceManager =
      std::make_shared<Graphics::ResourceManager>(projectData);

  std::shared_ptr<Graphics::GLFWCanvas> Canvas =
      std::shared_ptr<Graphics::GLFWCanvas>(
          new Graphics::GLFWCanvas(resolution, Camera, GUI));

  // Starts renderer on construction
  Graphics::Renderer renderer =
      Graphics::Renderer(projectData, Canvas, Camera, GUI, SystemManager,
                         ResourceManager, renderAPI);

  Graphics::World world;
}
