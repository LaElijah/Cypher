#include <stdexcept>
#include <iostream>
#include "ResourceManager.h"
#include "../apis/Shader.h"

namespace Graphics {
std::map<std::string, ShaderInfo>&
ResourceManager::getShaderInfo()
{
    return m_LoadedShaderInfo;
}

void ResourceManager::loadModelInfo()
{
    std::string modelDirectory = projectDir + "/models";
    std::cout << "Resource Manager modelDirectory: " << modelDirectory
              << std::endl;
    // Get full paths of files in this directory
    std::vector<std::string> models;

    for (const auto& file : std::filesystem::directory_iterator(modelDirectory)) {
        if (!file.is_regular_file())
            continue; // check the entry, not `path`

        models.push_back(file.path().string());
    }

    std::vector<std::string> extensions = { ".gltf", ".obj", ".fbx" };
    for (std::string model : models) {
        ModelInfo modelInfo;

        // Search for main model file, support OBJ, GLTF, FBX
        std::vector<std::string> modelFiles;

        for (const auto& file : std::filesystem::directory_iterator(model)) {
            if (!file.is_regular_file())
                continue; // check the entry, not `path`

            // No extensions given = return every file
            if (extensions.empty() || std::find(extensions.begin(), extensions.end(), file.path().extension().string()) != extensions.end())
                modelFiles.push_back(file.path().string());
        }

        for (std::string filename : modelFiles) {
            std::filesystem::path filePath = std::filesystem::path(filename);

            std::pair<std::string, std::string> fileInfo = { filePath.stem(),
                filePath.extension() };

            modelInfo.name = fileInfo.first;
            modelInfo.extension = fileInfo.second;
            modelInfo.path = filename;

            m_ModelInfo.push_back(modelInfo);
        }
    }
}

// TODO: Create a function of this
// but for a single given path
void ResourceManager::loadShaderInfo()
{
    std::string directory = projectDir + "/shaders";

    std::vector<std::string> shaders;
    for (const auto& file : std::filesystem::directory_iterator(directory))
        if (file.is_directory())
            shaders.push_back(file.path().string());

    for (std::string shaderDir : shaders) {
        std::vector<std::string> shaderFiles; // fresh list for each shader folder

        for (const auto& [extension, value] :
            ShaderInfo::extensionEnums) {
            auto search = std::pair<bool, std::string> { false, "" };

            for (const auto& file : std::filesystem::directory_iterator(shaderDir)) {
                if (std::filesystem::is_regular_file(std::filesystem::status(file)))
                    if (extension == std::filesystem::path(file).extension())
                        search = { true, file.path().string() };
            }

            switch (value) {
            case SHADER_FILE_TYPE::VERTEX:
            case SHADER_FILE_TYPE::FRAGMENT:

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
        std::filesystem::path filePath(shaderDir);
        std::string name = filePath.filename();
        m_LoadedShaderInfo.emplace(name, ShaderInfo(name, shaderFiles));
    }
}

void ResourceManager::initialize()
{
    std::cout << "RESOURCE MANAGER: " << "ONLY LOADING DEBUG IN INIT"
              << std::endl;
    loadModelInfo();
    loadShaderInfo();
}

} // namespace Graphics