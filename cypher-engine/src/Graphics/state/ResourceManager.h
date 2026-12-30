#ifndef RESOURCEMANAGER_H
#define RESOURCEMANAGER_H

#include <string>
#include <vector>
#include <map>
#include <memory>
#include <iostream>
#include "../tools/Primitives.h"
#include "../apis/Shader.h"
#include <nlohmann/json.hpp>

namespace Graphics {
/**
 * This class handles primitives and access to them
 *
 * Planned Features:
 * - Change the model pointer to shared_ptr
 *
 */
class ResourceManager {
public:
    ResourceManager(nlohmann::json data)
        : projectDir(data["DirectoryPath"])
    {
    }
    std::string projectDir;
    void initialize();
    void loadModelInfo();
    void loadShaderInfo();
    void loadModel(std::string& path);
    void loadModel(const char* path);
    std::vector<std::shared_ptr<Model>>& getLoadedModels();
    std::map<std::string, ShaderInfo>& getShaderInfo();

private:
    std::map<std::string, TextureInfo> loadedTextures;
    std::map<std::string, ShaderInfo> m_LoadedShaderInfo;

    std::vector<ModelInfo> m_ModelInfo;
};
} // namespace Graphics

#endif // !RESOURCEMANAGER_H
