#include "LevelRenderer.h"
#include "Frustum.h"
#include <algorithm>
#include "Tile.h"
#include <cmath>

LevelRenderer::LevelRenderer(Level* level) : level(level) {
    level->addListener(this);

    xChunks = level->width / 16;
    yChunks = level->height / 16;
    zChunks = level->depth / 16;

    chunks.resize(xChunks * yChunks * zChunks, nullptr);

    for (int x = 0; x < xChunks; x++) {
        for (int y = 0; y < yChunks; y++) {
            for (int z = 0; z < zChunks; z++) {
                int x0 = x * 16;
                int y0 = y * 16;
                int z0 = z * 16;
                int x1 = (x + 1) * 16;
                int y1 = (y + 1) * 16;
                int z1 = (z + 1) * 16;
                if (x1 > level->width) x1 = level->width;
                if (y1 > level->height) y1 = level->height;
                if (z1 > level->depth) z1 = level->depth;

                chunks[(x + y * xChunks) * zChunks + z] = new Chunk(level, x0, y0, z0, x1, y1, z1);
            }
        }
    }
}

LevelRenderer::~LevelRenderer() {
    for (Chunk* c : chunks) {
        delete c;
    }
}

void LevelRenderer::render(Player& player, int layer) {
    Chunk::rebuiltThisFrame = 0;
    Frustum& frustum = Frustum::getFrustum();

    for (Chunk* chunk : chunks) {
        if (frustum.cubeInFrustum(chunk->aabb)) {
            chunk->render(layer);
        }
    }
}

void LevelRenderer::setDirty(int x0, int y0, int z0, int x1, int y1, int z1) {
    x0 /= 16; x1 /= 16;
    y0 /= 16; y1 /= 16;
    z0 /= 16; z1 /= 16;

    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (z0 < 0) z0 = 0;
    if (x1 >= xChunks) x1 = xChunks - 1;
    if (y1 >= yChunks) y1 = yChunks - 1;
    if (z1 >= zChunks) z1 = zChunks - 1;

    for (int x = x0; x <= x1; x++) {
        for (int y = y0; y <= y1; y++) {
            for (int z = z0; z <= z1; z++) {
                chunks[(x + y * xChunks) * zChunks + z]->setDirty();
            }
        }
    }
}

void LevelRenderer::tileChanged(int x, int y, int z) {
    setDirty(x - 1, y - 1, z - 1, x + 1, y + 1, z + 1);
}

void LevelRenderer::lightColumnChanged(int x, int z, int y0, int y1) {
    setDirty(x - 1, y0 - 1, z - 1, x + 1, y1 + 1, z + 1);
}

void LevelRenderer::allChanged() {
    setDirty(0, 0, 0, level->width, level->height, level->depth);
}

void LevelRenderer::pick(Player& player) {
    float r = 3.0f; // 3-block reach radius
    AABB box = player.bb.grow(r, r, r);
    int x0 = (int)std::floor(box.x0);
    int x1 = (int)std::floor(box.x1 + 1.0f);
    int y0 = (int)std::floor(box.y0);
    int y1 = (int)std::floor(box.y1 + 1.0f);
    int z0 = (int)std::floor(box.z0);
    int z1 = (int)std::floor(box.z1 + 1.0f);

    glDisable(GL_CULL_FACE);
    glInitNames();
    for (int x = x0; x < x1; x++) {
        glPushName(x);
        for (int y = y0; y < y1; y++) {
            glPushName(y);
            for (int z = z0; z < z1; z++) {
                glPushName(z);
                if (level->isTile(x, y, z)) {
                    glPushName(0);
                    for (int i = 0; i != 6; i++) {
                        glPushName(i);
                        t.init();
                        Tile::rock.renderFace(t, x, y, z, i);
                        t.flush();
                        glPopName();
                    }
                    glPopName();
                }
                glPopName();
            }
            glPopName();
        }
        glPopName();
    }
    glEnable(GL_CULL_FACE);
}

void LevelRenderer::renderHit(const HitResult& h) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    // Classic 0.0.9a: Pulsing white overlay on ALL sides of the selected block
    float pulse = (float)(std::sin(glfwGetTime() * 10.0) * 0.2 + 0.4) * 0.5f;
    glColor4f(1.0f, 1.0f, 1.0f, pulse);

    t.init();
    for (int i = 0; i < 6; i++) {
        Tile::rock.renderFace(t, h.x, h.y, h.z, i);
    }
    t.flush();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_BLEND);
}


