#include "Textures.h"
#include <iostream>

// This macro tells stb_image.h to generate the actual PNG-decoding C code here
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

std::unordered_map<std::string, GLuint> Textures::idMap;

GLuint Textures::loadTexture(const std::string& resourceName, int mode) {
    // 1. Check if we already loaded this texture before; if so, return its saved ID
    if (idMap.find(resourceName) != idMap.end()) {
        return idMap[resourceName];
    }

    // 2. Ask OpenGL to generate 1 new texture slot and store its ID in 'id'
    GLuint id;
    glGenTextures(1, &id); // '&id' passes the memory address of 'id' so OpenGL can write to it


    // 3. Tell OpenGL: "All texture commands right now apply to THIS texture ID"
    glBindTexture(GL_TEXTURE_2D, id);

    // 4. Set pixel filtering (GL_NEAREST keeps pixels crisp and blocky instead of blurry!)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, mode);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, mode);

    // 5. Load the PNG file from disk into an array of bytes (unsigned char*)
    int width, height, channels;
    // Force 4 channels (Red, Green, Blue, Alpha)
    unsigned char* pixels = stbi_load(resourceName.c_str(), &width, &height, &channels, 4);

    if (!pixels) {
        std::cout << "ERROR: Could not find texture file: " << resourceName << "\n";
        idMap[resourceName] = 0; // Cache failure so we never spam disk reads!
        return 0;
    }


    // 6. Upload the raw pixel array from CPU RAM to the Graphics Card (GPU)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

    // 7. Free the CPU RAM copy now that the GPU has it
    stbi_image_free(pixels);

    return id;
}
