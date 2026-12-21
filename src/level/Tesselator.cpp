#include "Tesselator.h"

void Tesselator::init() {
    clear();
}

void Tesselator::clear() {
    vertices = 0;
    hasColor = false;
    hasTexture = false;
}

void Tesselator::tex(float u, float v) {
    this->hasTexture = true;
    this->u = u;
    this->v = v;
}

void Tesselator::color(float r, float g, float b) {
    this->hasColor = true;
    this->r = r;
    this->g = g;
    this->b = b;
}

void Tesselator::vertex(float x, float y, float z) {
    vertexBuffer[vertices * 3 + 0] = x;
    vertexBuffer[vertices * 3 + 1] = y;
    vertexBuffer[vertices * 3 + 2] = z;

    if (hasTexture) {
        texCoordBuffer[vertices * 2 + 0] = u;
        texCoordBuffer[vertices * 2 + 1] = v;
    }
    if (hasColor) {
        colorBuffer[vertices * 3 + 0] = r;
        colorBuffer[vertices * 3 + 1] = g;
        colorBuffer[vertices * 3 + 2] = b;
    }

    vertices++;
    if (vertices == MAX_VERTICES) {
        flush();
    }
}

void Tesselator::flush() {
    if (vertices == 0) return;

    glVertexPointer(3, GL_FLOAT, 0, vertexBuffer);
    glEnableClientState(GL_VERTEX_ARRAY);

    if (hasTexture) {
        glTexCoordPointer(2, GL_FLOAT, 0, texCoordBuffer);
        glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    }
    if (hasColor) {
        glColorPointer(3, GL_FLOAT, 0, colorBuffer);
        glEnableClientState(GL_COLOR_ARRAY);
    }

    glDrawArrays(GL_QUADS, 0, vertices);

    glDisableClientState(GL_VERTEX_ARRAY);
    if (hasTexture) glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    if (hasColor) {
        glDisableClientState(GL_COLOR_ARRAY);
        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    }

    clear();
}
