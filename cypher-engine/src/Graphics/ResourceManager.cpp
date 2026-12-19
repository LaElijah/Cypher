#include <stdexcept>
#include <iostream>
#include "FileReader.h"
#include "ResourceManager.h"
#include "Shader.h"

std::map<std::string, Graphics::ShaderInfo>&
Graphics::ResourceManager::getShaderInfo() {
  return m_LoadedShaderInfo;
}

void Graphics::ResourceManager::loadModelInfo() {
  std::string modelDirectory = projectDir + "/models";
  std::cout << "Resource Manager modelDirectory: " << modelDirectory
            << std::endl;
  // Get full paths of files in this directory
  std::vector<std::string> models =
      Graphics::FileReader::getFiles(modelDirectory);

  for (std::string model : models) {
    Graphics::ModelInfo modelInfo;

    // Search for main model file, support OBJ, GLTF, FBX
    std::vector<std::string> modelFiles =
        Graphics::FileReader::getFiles(model, {"gltf"});

    for (std::string filename : modelFiles) {
      std::pair<std::string, std::string> fileInfo =
          Graphics::FileReader::getFileExtension(
              Graphics::FileReader::getFileName(filename));

      modelInfo.name = fileInfo.first;
      modelInfo.extension = fileInfo.second;
      modelInfo.path = filename;

      m_ModelInfo.push_back(modelInfo);
    }
  }
}

// TODO: Create a function of this
// but for a single given path
void Graphics::ResourceManager::loadShaderInfo() {
  std::string directory = projectDir + "/shaders";

  std::vector<std::string> shaders =
      Graphics::FileReader::getFolders(directory);

  for (std::string shaderDir : shaders) {
    std::vector<std::string> shaderFiles;  // fresh list for each shader folder

    for (const auto& [extension, value] :
         Graphics::ShaderInfo::extensionEnums) {
      auto search = Graphics::FileReader::getFile(shaderDir, {extension});

      std::cout << "-EXTENSION CHECK: " << extension << std::endl;
      std::cout << "-SEARCH CHECK: " << search.second << std::endl;
      switch (value) {
        case Graphics::SHADER_FILE_TYPE::VERTEX:
        case Graphics::SHADER_FILE_TYPE::FRAGMENT:

          if (!search.first)
            throw std::invalid_argument(
                "MISSING CRITICAL SHADER FILE, MISSING: " + extension);
          else {
            shaderFiles.push_back(search.second);
            break;
          }

        default:
          if (search.first) {
            std::cout << "+Extension: " << extension
                      << "\n+Path: " << search.second << std::endl;
            shaderFiles.push_back(search.second);
          }
          break;
      }
    }

    // Register once, after all files are collected, under the folder name
    std::string name = Graphics::FileReader::getFileName(shaderDir);  // "debug"
    m_LoadedShaderInfo.emplace(name, Graphics::ShaderInfo(name, shaderFiles));
  }
}

void Graphics::ResourceManager::initialize() {
  std::cout << "RESOURCE MANAGER: " << "ONLY LOADING DEBUG IN INIT"
            << std::endl;
  loadModelInfo();
  loadShaderInfo();
}
