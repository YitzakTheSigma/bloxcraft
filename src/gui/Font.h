#pragma once
#include <string>
#include "../Textures.h"
#include "../level/Tesselator.h"

class Font {
private:
    int charWidths[256];
    GLuint fontTexture = 0;

public:
    Font(const std::string& name, Textures& textures);
    void drawShadow(const std::string& str, int x, int y, int color);
    void draw(const std::string& str, int x, int y, int color, bool darken);
    int width(const std::string& str) const;
};
