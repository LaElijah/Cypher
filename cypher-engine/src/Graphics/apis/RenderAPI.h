#ifndef RENDER_API_H
#define RENDER_API_H

#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "../tools/Buffer.h"
#include "../tools/Primitives.h"
#include "../state/ResourceManager.h"
#include "Shader.h"

namespace Graphics {

struct ElementDrawCall {
    unsigned int count;
    unsigned int instanceCount;
    unsigned int firstIndex;
    unsigned int baseVertex;
    unsigned int baseInstance;
};

/**
 * This class dispatches commands according to the interface
 * it provides onto its instances subclass that its type
 * has (CRTP)
 */
template <typename T>
class RenderAPI {
public:
    // TEMP
    //

    void setupVAO(std::string shaderName)
    {
        static_cast<T*>(this)->setupVAOImpl(shaderName);
    }

    void drawFromDrawList(std::vector<RenderDrawData>& drawList)
    {
        static_cast<T*>(this)->drawFromDrawListImpl(drawList);
    }
    ///////////////////////////////
    void clear() { static_cast<T*>(this)->clearImpl(); }

    void loadData(RenderBatch& batch)
    {
        static_cast<T*>(this)->loadDataImpl(batch);
    }

    void loadTextures(std::vector<TextureInfo>& textures)
    {
        static_cast<T*>(this)->loadTexturesImpl(textures);
    }

    // void drawElements(int count, bool unbind = false)
    void drawElements(int numCalls, bool unbind = false)
    {
        static_cast<T*>(this)->drawElementsImpl(numCalls, unbind);
    }

    std::shared_ptr<OpenGLShader> getShader(std::string name)
    {
        return static_cast<T*>(this)->getShaderImpl(name);
    }

    void loadShader(ShaderInfo& info)
    {
        static_cast<T*>(this)->loadShaderImpl(info);
    }

    void loadShaders(std::map<std::string, ShaderInfo>& infoArray)
    {
        static_cast<T*>(this)->loadShadersImpl(infoArray);
    }

    int flush(RenderBatch& batch)
    {
        return static_cast<T*>(this)->flushImpl(batch);
    }

    unsigned int getBufferID(std::string name)
    {
        return static_cast<T*>(this)->getBufferIDImpl(name);
    }

    std::shared_ptr<BufferRecord> insert(void* data, int byteSize,
        std::string name)
    {
        return static_cast<T*>(this)->insertImpl(data, byteSize, name);
    }
    bool createNamedBuffer(int byteSize, std::string name)
    {
        return static_cast<T*>(this)->createNamedBufferImpl(byteSize, name);
    }
};

////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////
////////  OPENGL API  //////////////////////////////////////////
////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////

/**
 * This struct provides all the information necessary for
 * openGL to render at the basic level, containing
 * buffer location ids, shader names, and a format
 * key for performance.
 */
struct RenderConfig {
    size_t format;
    std::string shaderName;
    unsigned int VAO;
    unsigned int VBO;
    unsigned int EBO;
    unsigned int IBO[2];
    unsigned int SSBO[2];
};

class OpenGLBuffer {
public:
    OpenGLBuffer(int size, std::string name)
    {
        buffer = std::make_unique<Buffer>(size, name);

        glCreateBuffers(1, &id);
        glNamedBufferData(id, size, NULL, GL_DYNAMIC_DRAW);
    }
    std::unique_ptr<Buffer> buffer = nullptr;

    bool load(void* data, std::shared_ptr<BufferRecord> record)
    {
        glNamedBufferSubData(id, record->start, record->size, data);
        return true;
        /*
        void* ptr = glMapNamedBuffer(id, GL_WRITE_ONLY);
        if (ptr)
        {
            memcpy((char*)ptr + record->start, data, record->size);
            glUnmapNamedBuffer(id);
            return true;
        }

        return false;
    */
    }

    unsigned int getID() { return id; }

    void clear() { return buffer->clear(); }

private:
    unsigned int id;
};

/**
 * This class inherits and passes its type to its parent
 * and provides direct graphics api control and management
 * working with graphics primitives in general with
 * required implementations.
 */
class OpenGLRenderAPI : public RenderAPI<OpenGLRenderAPI> {
public:
    // TEMP
    //
    //
    //

    TextureHandle getTextureHandle(TextureInfo& textureInfo);
    void setupVAOImpl(std::string shaderName);
    void drawFromDrawListImpl(std::vector<RenderDrawData>& drawList);
    //////////////////////////////////////////////////
    bool clearBuffer(std::string name);
    bool createNamedBufferImpl(int byteSize, std::string name);

    unsigned int getBufferIDImpl(std::string name);
    std::shared_ptr<BufferRecord> insertImpl(void* data, int byteSize,
        std::string name);
    // Defined methods that align with render api implementation
    void clearImpl();
    void loadDataImpl(RenderBatch& batch);

    unsigned int loadTextureImpl(TextureInfo& info);

    // TODO: rename to bindTexturesImpl
    void loadTexturesImpl(std::vector<TextureInfo>& textures);
    void drawElementsImpl(int numCalls, bool unbind);
    void loadShaderImpl(ShaderInfo& info);
    void replaceShaderImpl(ShaderInfo& info);
    void loadShadersImpl(std::map<std::string, ShaderInfo>& infoData);
    std::shared_ptr<OpenGLShader> getShaderImpl(std::string name);
    int flushImpl(RenderBatch& batch);
    unsigned int loadFileTexture(TextureInfo& texture);

private:
    std::map<std::string, std::shared_ptr<OpenGLBuffer>> buffers;
    size_t CURRENT_FORMAT;
    std::map<std::string, unsigned int> loadedTextureData;
    std::set<uint64_t> residentHandles;

    unsigned int loadTextureData(TextureInfo& info);
    std::vector<GLuint64> loadTextureHandles(
        std::vector<TextureInfo>& textureInfo);

    std::map<unsigned int, uint64_t> loadedTextureHandles;
    void offloadTextureHandles(RenderBatch& batch);

    std::map<std::string, RenderConfig> m_RenderConfigs;

    std::map<std::string, std::shared_ptr<OpenGLShader>> m_Shaders;

    RenderConfig& generateRenderConfig(size_t format,
        std::string shaderName);

    RenderConfig& getRenderConfig(size_t format,
        std::string shaderName);

    void resetFormat();
};
} // namespace Graphics

#endif
