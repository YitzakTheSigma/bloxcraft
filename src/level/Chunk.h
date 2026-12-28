#pragma once
#define GL_GLEXT_PROTOTYPES
#include <GLFW/glfw3.h>
#include <vector>
#include "../phys/AABB.h"
#include "Level.h"
#include "Tesselator.h"

class Chunk {
public:
    AABB aabb;
    Level* level;
    int x0, y0, z0;
    int x1, y1, z1;
    bool dirty = true;
    bool isEmpty[3] = { true, true, true };

    GLuint vbo[3] = { 0, 0, 0 };
    int vertexCount[3] = { 0, 0, 0 };

    static Tesselator t;
    static int rebuiltThisFrame;
    static int updates;

    Chunk(Level* level, int x0, int y0, int z0, int x1, int y1, int z1);
    ~Chunk();
    void rebuild(int layer);
    void render(int layer);
    void setDirty();
};
