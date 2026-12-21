#include "Font.h"
#include <GLFW/glfw3.h>
#include "stb_image.h"
#include <iostream>

Font::Font(const std::string& name, Textures& textures) {
    for (int i = 0; i < 256; i++) {
        charWidths[i] = 8;
    }

    int w = 0, h = 0, channels = 0;
    unsigned char* rawPixels = stbi_load(name.c_str(), &w, &h, &channels, 4);
    if (rawPixels) {
        for (int i = 0; i < 128; i++) {
            int xt = i % 16;
            int yt = i / 16;
            int x = 0;
            bool emptyColumn = false;

            for (; x < 8 && !emptyColumn; x++) {
                int xPixel = xt * 8 + x;
                emptyColumn = true;
                for (int y = 0; y < 8 && emptyColumn; y++) {
                    int yPixel = (yt * 8 + y) * w;
                    unsigned char alpha = rawPixels[(xPixel + yPixel) * 4 + 3];
                    if (alpha > 128) {
                        emptyColumn = false;
                    }
                }
            }

            if (i == 32) {
                x = 4; // Space character width
            }
            charWidths[i] = x;
        }
        stbi_image_free(rawPixels);
    } else {
        std::cerr << "WARNING: Could not read glyph widths from " << name << "\n";
    }

    fontTexture = textures.loadTexture(name, GL_NEAREST);
}

void Font::drawShadow(const std::string& str, int x, int y, int color) {
    draw(str, x + 1, y - 1, color, true);
    draw(str, x, y, color, false);
}

void Font::draw(const std::string& str, int x, int y, int color, bool darken) {
    if (str.empty()) return;

    if (darken) {
        color = (color & 0xFCFCFC) >> 2;
    }

    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, fontTexture);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);

    static Tesselator* t = new Tesselator();
    t->init();

    float r = (float)((color >> 16) & 0xFF) / 255.0f;
    float g = (float)((color >> 8) & 0xFF) / 255.0f;
    float b = (float)(color & 0xFF) / 255.0f;
    t->color(r, g, b);

    int xo = 0;
    for (size_t i = 0; i < str.size(); i++) {
        unsigned char ch = (unsigned char)str[i];
        int ix = (ch % 16) * 8;
        int iy = (ch / 16) * 8;

        float u0 = (float)ix / 128.0f;
        float u1 = (float)(ix + 8) / 128.0f;
        float v0 = (float)iy / 128.0f;
        float v1 = (float)(iy + 8) / 128.0f;

        float x0 = (float)(x + xo);
        float x1 = x0 + 8.0f;
        float y0 = (float)y;
        float y1 = y0 + 8.0f;

        // Counter-clockwise winding for OpenGL bottom-up ortho
        t->tex(u0, v1); t->vertex(x0, y0, 0.0f);
        t->tex(u0, v0); t->vertex(x0, y1, 0.0f);
        t->tex(u1, v0); t->vertex(x1, y1, 0.0f);
        t->tex(u1, v1); t->vertex(x1, y0, 0.0f);

        xo += charWidths[ch];
    }

    t->flush();
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_CULL_FACE);
}


int Font::width(const std::string& str) const {
    int len = 0;
    for (size_t i = 0; i < str.size(); i++) {
        len += charWidths[(unsigned char)str[i]];
    }
    return len;
}
