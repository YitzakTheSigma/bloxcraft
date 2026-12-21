#include "Textures.h"
#include <iostream>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

std::unordered_map<std::string, GLuint> Textures::idMap;

GLuint Textures::loadTexture(const std::string& resourceName, int mode) {
    auto it = idMap.find(resourceName);
    if (it != idMap.end()) {
        return it->second;
    }

    int width, height, channels;
    unsigned char* pixels = stbi_load(resourceName.c_str(), &width, &height, &channels, 4);

    if (!pixels) {
        std::cout << "ERROR: Could not find texture file: " << resourceName << "\n";
        idMap[resourceName] = 0;
        return 0;
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mode);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    stbi_image_free(pixels);

    idMap[resourceName] = id;
    return id;
}
