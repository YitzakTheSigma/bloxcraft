#include "Chunk.h"
#include "Tile.h"
#include "../Textures.h"
#include <cstring>

Tesselator Chunk::t;
int Chunk::rebuiltThisFrame = 0;
int Chunk::updates = 0;

Chunk::Chunk(Level* level, int x0, int y0, int z0, int x1, int y1, int z1)
    : aabb((float)x0, (float)y0, (float)z0, (float)x1, (float)y1, (float)z1),
      level(level), x0(x0), y0(y0), z0(z0), x1(x1), y1(y1), z1(z1) {
#ifndef __EMSCRIPTEN__
    lists = glGenLists(3);
#endif
}

void Chunk::rebuild(int layer) {
#ifdef __EMSCRIPTEN__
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
    isEmpty[layer] = (count == 0);
    cachedVerts[layer].resize(count * 3);
    cachedTex[layer].resize(count * 2);
    cachedColors[layer].resize(count * 3);

    if (count > 0) {
        std::memcpy(cachedVerts[layer].data(), t.vertexBuffer, count * 3 * sizeof(float));
        std::memcpy(cachedTex[layer].data(), t.texCoordBuffer, count * 2 * sizeof(float));
        std::memcpy(cachedColors[layer].data(), t.colorBuffer, count * 3 * sizeof(float));
    }
    t.clear();
#else
    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);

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

    isEmpty[layer] = (t.vertices == 0);
    if (isEmpty[layer]) {
        t.clear();
        return;
    }

    glNewList(lists + layer, GL_COMPILE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);

    if (layer != 2) {
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.5f);
    }
    t.flush();
    if (layer != 2) {
        glDisable(GL_ALPHA_TEST);
    }

    glDisable(GL_TEXTURE_2D);
    glEndList();
#endif
}

void Chunk::render(int layer) {
    if (dirty) {
        if (rebuiltThisFrame >= 16) return;
        dirty = false;
        updates++;
        rebuiltThisFrame++;
        rebuild(0);
        rebuild(1);
        rebuild(2);
    }

    if (isEmpty[layer]) return;

#ifdef __EMSCRIPTEN__
    int count = (int)(cachedVerts[layer].size() / 3);
    if (count == 0) return;

    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    if (layer != 2) {
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.5f);
    }

    glVertexPointer(3, GL_FLOAT, 0, cachedVerts[layer].data());
    glEnableClientState(GL_VERTEX_ARRAY);

    glTexCoordPointer(2, GL_FLOAT, 0, cachedTex[layer].data());
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);

    glColorPointer(3, GL_FLOAT, 0, cachedColors[layer].data());
    glEnableClientState(GL_COLOR_ARRAY);

    glDrawArrays(GL_QUADS, 0, count);

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    if (layer != 2) {
        glDisable(GL_ALPHA_TEST);
    }
    glDisable(GL_TEXTURE_2D);
#else
    glCallList(lists + layer);
#endif
}

void Chunk::setDirty() {
    dirty = true;
}

