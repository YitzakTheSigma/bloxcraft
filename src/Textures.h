#pragma once
#include <GLFW/glfw3.h>
#include <string>
#include <unordered_map>

// 'std::unordered_map' is a dictionary/lookup table (like a Python dict).
// It maps a filename ("terrain.png") to its OpenGL texture ID number.
class Textures {
public:
    static std::unordered_map<std::string, GLuint> idMap;

    // 'static' means we can call Textures::loadTexture(...) directly without
    // having to create a Textures object first.
    static GLuint loadTexture(const std::string& resourceName, int mode);
};
