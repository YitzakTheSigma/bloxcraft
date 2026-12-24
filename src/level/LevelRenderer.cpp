#include "LevelRenderer.h"
#include "Frustum.h"
#include "../Textures.h"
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

    float maxDist = 512.0f / (float)(1 << renderDistance);
    float maxDistSq = maxDist * maxDist;

    for (Chunk* chunk : chunks) {
        float cx = (chunk->aabb.x0 + chunk->aabb.x1) * 0.5f - player.x;
        float cz = (chunk->aabb.z0 + chunk->aabb.z1) * 0.5f - player.z;
        float distSq = cx * cx + cz * cz;
        if (distSq > maxDistSq) continue;

        if (distSq < 16384.0f || frustum.cubeInFrustum(chunk->aabb)) {
            chunk->render(layer);
        }
    }

}

void LevelRenderer::rebuildAll(Player& player) {
    (void)player;
    for (Chunk* chunk : chunks) {
        if (!chunk->dirty) continue;
        chunk->dirty = false;
        chunk->rebuild(0);
        chunk->rebuild(1);
        chunk->rebuild(2);
    }
}



void LevelRenderer::renderSurroundingGround() {
    static bool built = false;
    static std::vector<float> bedVerts, bedTexCoords, bedColors;
    static std::vector<float> waterVerts, waterTexCoords, waterColors;

    if (!built) {
        built = true;
        int s = 64;

        // 1. Build Bedrock floor once
        int bedTex = Tile::bedrock.tex;
        float bu0 = (bedTex % 16) / 16.0f;
        float bu1 = bu0 + (1.0f / 16.0f);
        float bv0 = (bedTex / 16) / 16.0f;
        float bv1 = bv0 + (1.0f / 16.0f);
        float groundY = (float)(level->waterLevel - 1);

        for (int x = -s; x < level->width + s; x++) {
            for (int z = -s; z < level->depth + s; z++) {
                if (x >= 0 && z >= 0 && x < level->width && z < level->depth) continue;
                float x0 = (float)x, x1 = (float)(x + 1);
                float z0 = (float)z, z1 = (float)(z + 1);

                float vx[4] = { x0, x1, x1, x0 };
                float vz[4] = { z1, z1, z0, z0 };
                float uu[4] = { bu0, bu1, bu1, bu0 };
                float vv[4] = { bv1, bv1, bv0, bv0 };

                for (int i = 0; i < 4; i++) {
                    bedVerts.push_back(vx[i]);
                    bedVerts.push_back(groundY);
                    bedVerts.push_back(vz[i]);
                    bedTexCoords.push_back(uu[i]);
                    bedTexCoords.push_back(vv[i]);
                    bedColors.push_back(0.8f);
                    bedColors.push_back(0.8f);
                    bedColors.push_back(0.8f);
                }
            }
        }

        // 2. Build Ocean surface once
        int waterTex = Tile::water.tex;
        float wu0 = (waterTex % 16) / 16.0f;
        float wu1 = wu0 + (1.0f / 16.0f);
        float wv0 = (waterTex / 16) / 16.0f;
        float wv1 = wv0 + (1.0f / 16.0f);
        float oceanY = (float)level->waterLevel + 0.9f;

        for (int x = -s; x < level->width + s; x++) {
            for (int z = -s; z < level->depth + s; z++) {
                if (x >= 0 && z >= 0 && x < level->width && z < level->depth) continue;
                float x0 = (float)x, x1 = (float)(x + 1);
                float z0 = (float)z, z1 = (float)(z + 1);

                float vx[4] = { x0, x1, x1, x0 };
                float vz[4] = { z1, z1, z0, z0 };
                float uu[4] = { wu0, wu1, wu1, wu0 };
                float vv[4] = { wv1, wv1, wv0, wv0 };

                for (int i = 0; i < 4; i++) {
                    waterVerts.push_back(vx[i]);
                    waterVerts.push_back(oceanY);
                    waterVerts.push_back(vz[i]);
                    waterTexCoords.push_back(uu[i]);
                    waterTexCoords.push_back(vv[i]);
                    waterColors.push_back(1.0f);
                    waterColors.push_back(1.0f);
                    waterColors.push_back(1.0f);
                }
            }
        }
    }

    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    // Draw Bedrock in chunks of <= 32768 vertices so WebGL 16-bit indices never overflow
    int bedCount = (int)(bedVerts.size() / 3);
    for (int offset = 0; offset < bedCount; offset += 32768) {
        int batch = std::min(32768, bedCount - offset);
        glVertexPointer(3, GL_FLOAT, 0, bedVerts.data() + offset * 3);
        glTexCoordPointer(2, GL_FLOAT, 0, bedTexCoords.data() + offset * 2);
        glColorPointer(3, GL_FLOAT, 0, bedColors.data() + offset * 3);
        glDrawArrays(GL_QUADS, 0, batch);
    }

    // Draw Translucent Ocean in chunks of <= 32768 vertices
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    int waterCount = (int)(waterVerts.size() / 3);
    for (int offset = 0; offset < waterCount; offset += 32768) {
        int batch = std::min(32768, waterCount - offset);
        glVertexPointer(3, GL_FLOAT, 0, waterVerts.data() + offset * 3);
        glTexCoordPointer(2, GL_FLOAT, 0, waterTexCoords.data() + offset * 2);
        glColorPointer(3, GL_FLOAT, 0, waterColors.data() + offset * 3);
        glDrawArrays(GL_QUADS, 0, batch);
    }

    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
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
    float r = 3.0f;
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
                if (level->isPickableTile(x, y, z)) {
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
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_ALPHA_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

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

