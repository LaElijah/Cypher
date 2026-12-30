#include "../../../external/GLAD/glad.h"
#include <GLFW/glfw3.h>
#include <assimp/material.h>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <assimp/Importer.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <iostream>
#include <string>

#include "../../../external/STB_IMAGE/stb_image.h"
#include "../tools/Primitives.h"
// #include "ModelLoader.h"

// TODO: Move id gen to render api
/*
// Check here for embedded or not and emply the right texture load function
if (str.length > 0 && str.data[0] == '*') // If embedded
    texture.id = TextureFromEmbedded(scene, std::stoi(&str.data[1]));
else
    texture.id = TextureFromFile(str.C_Str(), this->directory);
*/
