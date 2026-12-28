#include "Chunk.h"
#include "Tile.h"
#include "../Textures.h"
#include <vector>

#ifdef _WIN32
static PFNGLGENBUFFERSPROC glGenBuffers = nullptr;
static PFNGLDELETEBUFFERSPROC glDeleteBuffers = nullptr;
static PFNGLBINDBUFFERPROC glBindBuffer = nullptr;
static PFNGLBUFFERDATAPROC glBufferData = nullptr;
#endif

Tesselator Chunk::t;
int Chunk::rebuiltThisFrame = 0;
int Chunk::updates = 0;

void Chunk::initVBO() {
#ifdef _WIN32
    if (!glGenBuffers) {
        glGenBuffers = (PFNGLGENBUFFERSPROC)glfwGetProcAddress("glGenBuffers");
        glDeleteBuffers = (PFNGLDELETEBUFFERSPROC)glfwGetProcAddress("glDeleteBuffers");
        glBindBuffer = (PFNGLBINDBUFFERPROC)glfwGetProcAddress("glBindBuffer");
        glBufferData = (PFNGLBUFFERDATAPROC)glfwGetProcAddress("glBufferData");
    }
#endif
}

Chunk::Chunk(Level* level, int x0, int y0, int z0, int x1, int y1, int z1)
    : aabb((float)x0, (float)y0, (float)z0, (float)x1, (float)y1, (float)z1),
      level(level), x0(x0), y0(y0), z0(z0), x1(x1), y1(y1), z1(z1) {
    initVBO();
    glGenBuffers(3, vbo);
}

Chunk::~Chunk() {
    glDeleteBuffers(3, vbo);
}

void Chunk::rebuild(int layer) {
    t.init();
    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            for (int z = z0; z < z1; z++) {
                int tileId = level->getTile(x, y, z);
                if (tileId > 0 && Tile::tiles[tileId] != nullptr) {
                    Tile::tiles[tileId]->render(t, *level, layer, x, y, z);
                }
            }
        }
    }

    int count = t.vertices;
    vertexCount[layer] = count;
    isEmpty[layer] = (count == 0);

    if (count > 0) {
        // Interleave Pos(3) + UV(2) + Color(3) = 8 floats per vertex
        std::vector<float> interleaved(count * 8);
        for (int i = 0; i < count; i++) {
            interleaved[i * 8 + 0] = t.vertexBuffer[i * 3 + 0];
            interleaved[i * 8 + 1] = t.vertexBuffer[i * 3 + 1];
            interleaved[i * 8 + 2] = t.vertexBuffer[i * 3 + 2];
            interleaved[i * 8 + 3] = t.texCoordBuffer[i * 2 + 0];
            interleaved[i * 8 + 4] = t.texCoordBuffer[i * 2 + 1];
            interleaved[i * 8 + 5] = t.colorBuffer[i * 3 + 0];
            interleaved[i * 8 + 6] = t.colorBuffer[i * 3 + 1];
            interleaved[i * 8 + 7] = t.colorBuffer[i * 3 + 2];
        }
        glBindBuffer(GL_ARRAY_BUFFER, vbo[layer]);
        glBufferData(GL_ARRAY_BUFFER, interleaved.size() * sizeof(float), interleaved.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ARRAY_BUFFER, 0);
    }
    t.clear();
}

void Chunk::render(int layer) {
    if (dirty && layer == 0 && rebuiltThisFrame < 64) {
        dirty = false;
        updates++;
        rebuiltThisFrame++;
        rebuild(0);
        rebuild(1);
        rebuild(2);
    }

    if (isEmpty[layer] || vertexCount[layer] == 0) return;

    glBindBuffer(GL_ARRAY_BUFFER, vbo[layer]);
    int stride = 8 * sizeof(float);
    glVertexPointer(3, GL_FLOAT, stride, (void*)0);
    glTexCoordPointer(2, GL_FLOAT, stride, (void*)(3 * sizeof(float)));
    glColorPointer(3, GL_FLOAT, stride, (void*)(5 * sizeof(float)));

    glDrawArrays(GL_QUADS, 0, vertexCount[layer]);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void Chunk::setDirty() {
    dirty = true;
}
