#include "../../external/GLAD/glad.h"
#include "RenderAPI.h"
#include <iostream>
#include <memory>
#include "../../external/STB_IMAGE/stb_image.h"

namespace Graphics {
// Rewires the VAO's vertex/element bindings to point at your
// named persistent GPU buffers using DSA — call once after all
// createNamedBuffer calls have finished.
void OpenGLRenderAPI::setupVAOImpl(std::string shaderName)
{
    RenderConfig& config = getRenderConfig(0, shaderName);

    unsigned int vertexBufferID = getBufferIDImpl("vertices");
    unsigned int indexBufferID = getBufferIDImpl("indices");

    // Point the VAO at the named persistent buffers (DSA — no bind/unbind)
    glVertexArrayVertexBuffer(config.VAO, 0, vertexBufferID, 0,
        sizeof(Vertex));
    glVertexArrayElementBuffer(config.VAO, indexBufferID);

    // Redo attrib format declarations against binding index 0
    glEnableVertexArrayAttrib(config.VAO, 0);
    glVertexArrayAttribFormat(config.VAO, 0, 3, GL_FLOAT, GL_FALSE,
        offsetof(Vertex, Position));
    glVertexArrayAttribBinding(config.VAO, 0, 0);

    glEnableVertexArrayAttrib(config.VAO, 1);
    glVertexArrayAttribFormat(config.VAO, 1, 3, GL_FLOAT, GL_FALSE,
        offsetof(Vertex, Normal));
    glVertexArrayAttribBinding(config.VAO, 1, 0);

    glEnableVertexArrayAttrib(config.VAO, 2);
    glVertexArrayAttribFormat(config.VAO, 2, 2, GL_FLOAT, GL_FALSE,
        offsetof(Vertex, TexCoords));
    glVertexArrayAttribBinding(config.VAO, 2, 0);
    std::cout << "FINISHED VAO" << std::endl;
}

void OpenGLRenderAPI::drawFromDrawListImpl(
    std::vector<RenderDrawData>& drawList)
{
    if (drawList.empty())
        return;

    std::vector<ElementDrawCall> commands;
    std::vector<glm::mat4> allTransforms;
    std::vector<MaterialData> allMaterials;

    for (auto& data : drawList) {
        ElementDrawCall cmd;
        // startingIndex/startingVertex are byte offsets — convert to element units
        cmd.count = data.indexCount / sizeof(unsigned int);
        cmd.instanceCount = data.instanceCount;
        cmd.firstIndex = data.startingIndex / sizeof(unsigned int);
        cmd.baseVertex = data.startingVertex / sizeof(Vertex);
        cmd.baseInstance = data.baseInstance;
        commands.push_back(cmd);

        for (auto& t : data.transforms)
            allTransforms.push_back(t.localTransform);

        for (auto& m : data.materials) {
            MaterialData mData;
            mData.diffuseMap = getTextureHandle(m->diffuseMap);
            allMaterials.push_back(mData);
        }
    }

    // Upload indirect commands into the named "indirect" buffer
    clearBuffer("indirect");
    auto indirectRecord = insertImpl(
        commands.data(), commands.size() * sizeof(ElementDrawCall),
        "indirect");

    // Upload flat per-instance transforms into the named "transforms" buffer
    clearBuffer("transforms");
    clearBuffer("materials");
    insertImpl(allTransforms.data(), allTransforms.size() * sizeof(glm::mat4),
        "transforms");

    insertImpl(allMaterials.data(),
        allMaterials.size() * sizeof(MaterialData), "materials");

    // Bind transform SSBO at slot 0 — matches shader layout(binding = 0)
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, getBufferIDImpl("transforms"));
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, getBufferIDImpl("materials"));

    // Bind the VAO (vertex + element buffers already wired in setupVAO)
    RenderConfig& config = getRenderConfig(0, "debug");
    glBindVertexArray(config.VAO);

    // Bind indirect buffer and issue the multi-draw
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, getBufferIDImpl("indirect"));
    glMultiDrawElementsIndirect(
        GL_TRIANGLES, GL_UNSIGNED_INT,
        reinterpret_cast<void*>(static_cast<uintptr_t>(indirectRecord->start)),
        static_cast<GLsizei>(commands.size()),
        0); // stride 0 = tightly packed commands

    glBindVertexArray(0);
    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, 0);
}

//////////////////////////////////////////////

std::shared_ptr<BufferRecord> OpenGLRenderAPI::insertImpl(
    void* data, int byteSize, std::string name)
{
    if (buffers.count(name) == 0)
        return nullptr;

    auto record = buffers.at(name)->buffer->allocate(byteSize);

    if (record == nullptr)
        return nullptr;

    buffers.at(name)->load(data, record);

    return record;
}

bool OpenGLRenderAPI::clearBuffer(std::string name)
{
    if (buffers.count(name) == 0)
        return false;

    buffers.at(name)->clear();

    return true;
}

unsigned int OpenGLRenderAPI::getBufferIDImpl(std::string name)
{
    if (buffers.count(name) == 0)
        return -1;

    return buffers.at(name)->getID();
}
bool OpenGLRenderAPI::createNamedBufferImpl(int byteSize,
    std::string name)
{
    if (buffers.count(name) != 0)
        return false;

    buffers.emplace(name,
        std::make_shared<OpenGLBuffer>(byteSize, name));

    return true;
}

std::shared_ptr<OpenGLShader>
OpenGLRenderAPI::getShaderImpl(std::string name)
{
    return (m_Shaders.at(name));
}

void OpenGLRenderAPI::loadShaderImpl(ShaderInfo& info)
{
    m_Shaders.emplace(info.name, std::shared_ptr<OpenGLShader>(new OpenGLShader(info)));
}

void OpenGLRenderAPI::loadShadersImpl(
    std::map<std::string, ShaderInfo>& infoData)
{
    for (std::pair<std::string, ShaderInfo> pair : infoData) {
        loadShaderImpl(pair.second);
    }
}

int OpenGLRenderAPI::flushImpl(RenderBatch& batch)
{
    offloadTextureHandles(batch);
    return 0;
}

void OpenGLRenderAPI::loadTexturesImpl(
    std::vector<TextureInfo>& textures)
{
    unsigned int diffuseN = 1;
    unsigned int specularN = 1;
    unsigned int ambientN = 1;
    unsigned int lightmapN = 1;
    unsigned int reflectionN = 1;

    for (unsigned int i = 0; i < textures.size(); i++) {
        glActiveTexture(GL_TEXTURE0 + i);

        std::string number;
        std::string name = textures[i].type;

        if (name == "texture_diffuse")
            number = std::to_string(diffuseN++);

        else if (name == "texture_specular")
            number = std::to_string(specularN++);

        else if (name == "texture_ambient")
            number = std::to_string(ambientN++);

        else if (name == "texture_lightmap")
            number = std::to_string(lightmapN++);

        else if (name == "texture_reflection")
            number = std::to_string(reflectionN++);

        // shader.setInt(("material." + name + number).c_str(), i);
        // glBindTexture(GL_TEXTURE_2D, textures[i].id);
    }
    glActiveTexture(GL_TEXTURE0);
}

void OpenGLRenderAPI::drawElementsImpl(int callNums, bool unbind)
{
    glMultiDrawElementsIndirect(GL_TRIANGLES, GL_UNSIGNED_INT, nullptr, callNums,
        0);

    if (unbind)
        resetFormat();
}

void OpenGLRenderAPI::resetFormat()
{
    glBindVertexArray(0);
    CURRENT_FORMAT = -1;
}

void OpenGLRenderAPI::clearImpl()
{
    // Move implememntation to api
    glClearColor(0, 0.01f, 0.01f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

bool print = true;

TextureHandle OpenGLRenderAPI::getTextureHandle(
    TextureInfo& textureInfo)
{
    unsigned int id = loadTextureData(textureInfo);

    // Retrieve the texture handle after we finish creating the texture

    TextureHandle handle;
    auto it = loadedTextureHandles.find(id);

    if (it == loadedTextureHandles.end())
        handle = glGetTextureHandleARB(id);
    else
        handle = it->second;

    if (handle == 0) {
        std::cerr << "Error! Handle returned null" << std::endl;
        exit(-1);
    }

    if (residentHandles.find(handle) == residentHandles.end()) {
        glMakeTextureHandleResidentARB(handle);
    }

    return handle;
}
std::vector<uint64_t> OpenGLRenderAPI::loadTextureHandles(
    std::vector<TextureInfo>& textureInfo)
{
    // std::cout << "Working" << std::endl;
    //  TODO: Add support for any texture type
    std::vector<uint64_t> handles;
    for (TextureInfo info : textureInfo) {
        // std::cout << "Working loop" << std::endl;
        unsigned int id = loadTextureData(info);

        // Retrieve the texture handle after we finish creating the texture

        uint64_t handle;
        auto it = loadedTextureHandles.find(id);

        if (it == loadedTextureHandles.end())
            handle = glGetTextureHandleARB(id);
        else
            handle = it->second;

        if (handle == 0) {
            std::cerr << "Error! Handle returned null" << std::endl;
            exit(-1);
        }

        /*
        unsigned int handle = glGetTextureHandleARB(id);
        std::cout << "handle" << std::endl;
        */

        if (residentHandles.find(handle) == residentHandles.end()) {
            glMakeTextureHandleResidentARB(handle);
        }
        handles.push_back(handle);

        // std::cout << "Done working loop" << std::endl;
    }

    int id = 0;
    if (print)
        for (unsigned int handle : handles) {
            id++;
        }

    print = false;
    // std::cout << "Returning: " << handles.size() << " handles" << std::endl;
    return handles;
}

void OpenGLRenderAPI::offloadTextureHandles(
    RenderBatch& batch)
{
    /*
  for (TextureInfo info : batch.textureInfo["diffuse"])
  {
    unsigned int id = loadTextureData(info);
    glMakeTextureHandleNonResidentARB(id);
    residentHandles.erase(id);
  }
  */
    for (auto handle : residentHandles) {
        glMakeTextureHandleNonResidentARB(handle);
    }

    residentHandles.clear();
}

unsigned int OpenGLRenderAPI::loadTextureData(
    TextureInfo& info)
{
    // TODO: Add support for embedded textures
    if (loadedTextureData.find(info.path) != loadedTextureData.end()) {
        // std::cout << loadedTextureData.size() << std::endl;
        return loadedTextureData[info.path];
    }
    std::string filename = info.directory + '/' + info.path;

    unsigned int textureID;
    glGenTextures(1, &textureID);

    stbi_set_flip_vertically_on_load(true);
    int width, height, nrComponents;
    // std::cout << filename << std::endl;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (data) {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
            GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
            GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }

    else {
        std::cout << "Texture failed to load at path: " << filename << std::endl;
        stbi_image_free(data);
    }

    loadedTextureData.emplace(info.path, textureID);
    // std::cout << "STORED" << std::endl;
    return textureID;
}

RenderConfig& OpenGLRenderAPI::generateRenderConfig(
    size_t format, std::string shaderName)
{
    std::cout << "GENERATING NEW RENDER CONFIG FOR: " << shaderName << std::endl;
    RenderConfig config;

    config.format = format;

    glGenVertexArrays(1, &config.VAO);
    glBindVertexArray(config.VAO);

    glGenBuffers(1, &config.VBO);
    glGenBuffers(1, &config.EBO);
    glGenBuffers(1, &config.IBO[0]);
    glGenBuffers(1, &config.IBO[1]);
    glGenBuffers(1, &config.SSBO[0]);
    glGenBuffers(1, &config.SSBO[1]);

    glBindBuffer(GL_ARRAY_BUFFER, config.VBO);

    std::vector<OpenGLVertexAttribute> attributes = m_Shaders[shaderName]->getFormat().second;

    for (int i = 0; i < attributes.size(); i++) {
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i, attributes[i].size, attributes[i].type,
            attributes[i].normalize, sizeof(Vertex),
            // ONLY REINTERPRETING TO PASS TO API
            reinterpret_cast<void*>(attributes[i].offset));
    }

    m_RenderConfigs[shaderName] = std::move(config);
    return getRenderConfig(format, shaderName);
}

RenderConfig& OpenGLRenderAPI::getRenderConfig(
    size_t format, std::string shaderName)
{
    if (m_RenderConfigs.count(shaderName))
        return m_RenderConfigs[shaderName];
    else
        return generateRenderConfig(format, shaderName);
}

bool original = true;

// TODO: This function has inneficiencies where:
// draw calls vector is not made a member variable
// draw calls are remade even when a batch is unchanged
// The buffer sizes have to be recreated if
// the batch is changed.
void OpenGLRenderAPI::loadDataImpl(RenderBatch& batch)
{
    size_t format = m_Shaders[batch.shader]->getFormat().first;
    RenderConfig& config = getRenderConfig(format, batch.shader);

    std::vector<ElementDrawCall> drawCalls;

    unsigned int currentBaseIndex = 0;
    unsigned int currentBaseVertex = 0;
    unsigned int instanceIndex = 0;

    for (int i = 0; i < batch.counts.size(); i++) {
        ElementDrawCall drawCall;

        drawCall.count = batch.indexCounts[i];
        drawCall.instanceCount = batch.instanceCounts[i];
        drawCall.firstIndex = batch.startingIndices[i];
        drawCall.baseVertex = batch.startingVertices[i];
        drawCall.baseInstance = instanceIndex;

        currentBaseIndex += batch.indexCounts[i];
        currentBaseVertex += batch.counts[i];

        instanceIndex++;

        drawCalls.push_back(std::move(drawCall));
    }

    // std::cout << "BATCH VERTEX SIZE: " << std::endl;

    if (CURRENT_FORMAT != config.format && CURRENT_FORMAT != -1) {
        glBindVertexArray(config.VAO);
        // glBindVertexArray(config.VAO);

        glBindBuffer(GL_ARRAY_BUFFER, config.VBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, config.EBO);

        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, config.IBO[0]);

        glBufferData(GL_DRAW_INDIRECT_BUFFER,
            sizeof(ElementDrawCall) * drawCalls.size(), drawCalls.data(),
            GL_DYNAMIC_DRAW);

        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, config.IBO[1]);

        glBufferData(GL_DRAW_INDIRECT_BUFFER,
            sizeof(ElementDrawCall) * drawCalls.size(), drawCalls.data(),
            GL_DYNAMIC_DRAW);

        /*
        glBufferData(
            GL_ARRAY_BUFFER,
            sizeof(Vertex) * batch.vertexData.size(),
            &batch.vertexData[0],
            GL_DYNAMIC_DRAW);

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            sizeof(unsigned int) * batch.indexData.size(),
            &batch.indexData[0],
            GL_DYNAMIC_DRAW);

        glBindBuffer(GL_SHADER_STORAGE_BUFFER, config.SSBO[0]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, config.SSBO[0]);

        std::cout << "POSITION DATA" << std::endl;
        // Position vectors
        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            sizeof(glm::mat4) * batch.transforms.size(),
            batch.transforms.data(),
            GL_DYNAMIC_DRAW);
        glBindBuffer(GL_SHADER_STORAGE_BUFFER, config.SSBO[1]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, config.SSBO[1]);

        std::cout << "TEXTURE DATA" << std::endl;
        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            sizeof(GLuint64) * batch.textureInfo["diffuse"].size(),
            loadTextureHandles(batch.textureInfo.at("diffuse")).data(),
            GL_DYNAMIC_DRAW);

        std::cout << "TEXTURE DATA LOADED" << std::endl;
        CURRENT_FORMAT = config.format;
    */
    }

    glBufferData(GL_DRAW_INDIRECT_BUFFER,
        sizeof(ElementDrawCall) * drawCalls.size(), drawCalls.data(),
        GL_DYNAMIC_DRAW);

    glBindBuffer(GL_DRAW_INDIRECT_BUFFER, config.IBO[1]);

    glBufferData(GL_DRAW_INDIRECT_BUFFER,
        sizeof(ElementDrawCall) * drawCalls.size(), drawCalls.data(),
        GL_DYNAMIC_DRAW);

    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, getBufferIDImpl("vertices"));
    //       glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1,
    //       getBufferIDImpl("indices"));
    glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 2, getBufferIDImpl("transforms"));
    //      glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 3,
    //      getBufferIDImpl("textureHandles"));

    // TODO: Update to only change when buffers are dirty

    clearBuffer("transforms");
    // clearBuffer("textureHandles");
    // insert(batch.transforms.data(), batch.transforms.size() *
    // sizeof(Transform), "transforms");

    /*
            insert
            (
                loadTextureHandles(batch.textureInfo.at("diffuse")).data(),
                sizeof(GLuint64) * batch.textureInfo["diffuse"].size(),
                "textureHandles"
            );
    */

    /*
        glBufferData(
            GL_ARRAY_BUFFER,
            sizeof(Vertex) * batch.vertexData.size(),
            &batch.vertexData[0],
            GL_DYNAMIC_DRAW);

        glBufferData(
            GL_ELEMENT_ARRAY_BUFFER,
            sizeof(unsigned int) * batch.indexData.size(),
            &batch.indexData[0],
            GL_DYNAMIC_DRAW);

        glBindBuffer(GL_SHADER_STORAGE_BUFFER, config.SSBO[0]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 0, config.SSBO[0]);


        // Position vectors
        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            sizeof(glm::mat4) * batch.transforms.size(),
            batch.transforms.data(),
            GL_DYNAMIC_DRAW);

        glBindBuffer(GL_SHADER_STORAGE_BUFFER, config.SSBO[1]);
        glBindBufferBase(GL_SHADER_STORAGE_BUFFER, 1, config.SSBO[1]);

        glBufferData(
            GL_SHADER_STORAGE_BUFFER,
            sizeof(GLuint64) * batch.textureInfo["diffuse"].size(),
            loadTextureHandles(batch.textureInfo.at("diffuse")).data(),
            GL_DYNAMIC_DRAW);
    */

    if (original) {
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, config.IBO[0]);

        glBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0,
            sizeof(ElementDrawCall) * drawCalls.size(),
            drawCalls.data());
    } else {
        glBindBuffer(GL_DRAW_INDIRECT_BUFFER, config.IBO[1]);

        glBufferSubData(GL_DRAW_INDIRECT_BUFFER, 0,
            sizeof(ElementDrawCall) * drawCalls.size(),
            drawCalls.data());
    }

    original = !original;
}

unsigned int OpenGLRenderAPI::loadTextureImpl(
    TextureInfo& texture)
{
    if (true) {
        // return loadFileTexture(texture); //TODO:
        return 0;
    }
}

unsigned int OpenGLRenderAPI::loadFileTexture(
    TextureInfo& texture)
{
    std::string filename = std::string(texture.path);
    filename = texture.directory + '/' + filename;

    unsigned int textureID;
    glGenTextures(1, &textureID);

    stbi_set_flip_vertically_on_load(true);
    int width, height, nrComponents;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);

    if (data) {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format,
            GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER,
            GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }

    else {
        std::cout << "Texture failed to load at path: " << texture.path
                  << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}

} // namespace Graphics