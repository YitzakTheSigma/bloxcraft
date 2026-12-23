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
        if (cx * cx + cz * cz > maxDistSq) continue;

        if (frustum.cubeInFrustum(chunk->aabb)) {
            chunk->render(layer);
        }
    }
}

void LevelRenderer::renderSurroundingGround() {
    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);

    int s = 128;  // Extend 128 blocks past each map edge
    int step = 1; // 8x8 block quads: crisp tiling while staying well under WebGL vertex limits

    // 1. Surrounding Bedrock ground plane at y = waterLevel - 1
    int bedTex = Tile::bedrock.tex;
    float bu0 = (bedTex % 16) / 16.0f;
    float bu1 = bu0 + (1.0f / 16.0f);
    float bv0 = (bedTex / 16) / 16.0f;
    float bv1 = bv0 + (1.0f / 16.0f);
    float groundY = (float)(level->waterLevel - 1);

    t.init();
    t.color(0.8f, 0.8f, 0.8f);
    for (int x = -s; x < level->width + s; x += step) {
        for (int z = -s; z < level->depth + s; z += step) {
            if (x >= 0 && z >= 0 && x < level->width && z < level->depth) continue;
            float x0 = (float)x, x1 = (float)(x + step);
            float z0 = (float)z, z1 = (float)(z + step);
            t.tex(bu0, bv1); t.vertex(x0, groundY, z1);
            t.tex(bu1, bv1); t.vertex(x1, groundY, z1);
            t.tex(bu1, bv0); t.vertex(x1, groundY, z0);
            t.tex(bu0, bv0); t.vertex(x0, groundY, z0);
        }
    }
    t.flush();

    // 2. Translucent Infinite Ocean plane at y = waterLevel + 0.88f
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    int waterTex = Tile::water.tex;
    float wu0 = (waterTex % 16) / 16.0f;
    float wu1 = wu0 + (1.0f / 16.0f);
    float wv0 = (waterTex / 16) / 16.0f;
    float wv1 = wv0 + (1.0f / 16.0f);
    float oceanY = (float)level->waterLevel + 0.88f;

    t.init();
    t.color(1.0f, 1.0f, 1.0f);
    for (int x = -s; x < level->width + s; x += step) {
        for (int z = -s; z < level->depth + s; z += step) {
            if (x >= 0 && z >= 0 && x < level->width && z < level->depth) continue;
            float x0 = (float)x, x1 = (float)(x + step);
            float z0 = (float)z, z1 = (float)(z + step);
            t.tex(wu0, wv1); t.vertex(x0, oceanY, z1);
            t.tex(wu1, wv1); t.vertex(x1, oceanY, z1);
            t.tex(wu1, wv0); t.vertex(x1, oceanY, z0);
            t.tex(wu0, wv0); t.vertex(x0, oceanY, z0);
        }
    }
    t.flush();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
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
