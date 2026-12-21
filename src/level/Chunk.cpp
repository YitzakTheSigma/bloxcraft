#include "Chunk.h"
#include "Tile.h"
#include "../Textures.h"

Tesselator Chunk::t;
int Chunk::rebuiltThisFrame = 0;
int Chunk::updates = 0;

Chunk::Chunk(Level* level, int x0, int y0, int z0, int x1, int y1, int z1)
    : aabb((float)x0, (float)y0, (float)z0, (float)x1, (float)y1, (float)z1),
      level(level), x0(x0), y0(y0), z0(z0), x1(x1), y1(y1), z1(z1) {
#ifndef __EMSCRIPTEN__
    lists = glGenLists(2); // 2 display lists per chunk: layer 0 (sunlit) and layer 1 (shadowed)
#endif
}

void Chunk::rebuild(int layer) {
    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);

#ifndef __EMSCRIPTEN__
    glNewList(lists + layer, GL_COMPILE);
#endif
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);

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

    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    t.flush();
    glDisable(GL_ALPHA_TEST);

    glDisable(GL_TEXTURE_2D);
#ifndef __EMSCRIPTEN__
    glEndList();
#endif
}

void Chunk::render(int layer) {
#ifdef __EMSCRIPTEN__
    if (dirty) {
        dirty = false;
        updates++;
    }
    rebuild(layer);
#else
    if (dirty) {
        if (rebuiltThisFrame >= 2) return;
        dirty = false;
        updates++;
        rebuiltThisFrame++;
        rebuild(0);
        rebuild(1);
    }
    glCallList(lists + layer);
#endif
}

void Chunk::setDirty() {
    dirty = true;
}
