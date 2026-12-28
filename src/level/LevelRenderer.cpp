#include "LevelRenderer.h"
#include "Frustum.h"
#include "../Textures.h"
#include "stb_image.h" // <--- Add this
#include <algorithm>
#include "Tile.h"
#include <cmath>

LevelRenderer::LevelRenderer(Level* level) : level(level) {
    level->addListener(this);
    resetChunks();
}

LevelRenderer::~LevelRenderer() {
    for (Chunk* c : chunks) {
        delete c;
    }
}

void LevelRenderer::resetChunks() {
    for (Chunk* c : chunks) {
        delete c;
    }
    chunks.clear();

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
                int x1 = std::min((x + 1) * 16, level->width);
                int y1 = std::min((y + 1) * 16, level->height);
                int z1 = std::min((z + 1) * 16, level->depth);

                chunks[(x + y * xChunks) * zChunks + z] = new Chunk(level, x0, y0, z0, x1, y1, z1);
            }
        }
    }
}

void LevelRenderer::render(Player& player, int layer) {
    if (layer == 0) {
        Chunk::rebuiltThisFrame = 0;
    }
    Frustum& frustum = Frustum::getFrustum();

    float maxDist = 512.0f / (float)(1 << renderDistance);
    float maxDistSq = maxDist * maxDist;

    GLuint texture = Textures::loadTexture("terrain.png", GL_NEAREST);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, texture);
    if (layer != 2) {
        glEnable(GL_ALPHA_TEST);
        glAlphaFunc(GL_GREATER, 0.5f);
    }

    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    for (Chunk* chunk : chunks) {
        float cx = (chunk->aabb.x0 + chunk->aabb.x1) * 0.5f - player.x;
        float cz = (chunk->aabb.z0 + chunk->aabb.z1) * 0.5f - player.z;
        float distSq = cx * cx + cz * cz;
        if (distSq > maxDistSq) continue;

        // Only skip frustum check for the immediate chunk the player is standing inside
        if (distSq < 256.0f || frustum.cubeInFrustum(chunk->aabb)) {
            chunk->render(layer);
        }
    }

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    if (layer != 2) {
        glDisable(GL_ALPHA_TEST);
    }
    glDisable(GL_TEXTURE_2D);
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
    static int builtWidth = -1;
    static int builtDepth = -1;
    static GLuint bedTexId = 0;
    static GLuint waterTexId = 0;
    static std::vector<float> bedVerts, bedTexCoords, bedColors;
    static std::vector<float> waterVerts, waterTexCoords, waterColors;

    // Create dedicated 16x16 repeating textures for bedrock & water once
    if (bedTexId == 0 || waterTexId == 0) {
        GLuint atlas = Textures::loadTexture("terrain.png", GL_NEAREST);
        glBindTexture(GL_TEXTURE_2D, atlas);

        int atlasW = 0, atlasH = 0;
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_WIDTH, &atlasW);
        glGetTexLevelParameteriv(GL_TEXTURE_2D, 0, GL_TEXTURE_HEIGHT, &atlasH);

        if (atlasW > 0 && atlasH > 0) {
            std::vector<unsigned char> pixels(atlasW * atlasH * 4);
            glGetTexImage(GL_TEXTURE_2D, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels.data());

            int tileW = atlasW / 16;
            int tileH = atlasH / 16;

            auto createSubTexture = [&](int tileIndex) -> GLuint {
                int tx = (tileIndex % 16) * tileW;
                int ty = (tileIndex / 16) * tileH;
                std::vector<unsigned char> sub(tileW * tileH * 4);
                for (int y = 0; y < tileH; y++) {
                    for (int x = 0; x < tileW; x++) {
                        int srcIdx = ((ty + y) * atlasW + (tx + x)) * 4;
                        int dstIdx = (y * tileW + x) * 4;
                        for (int c = 0; c < 4; c++) sub[dstIdx + c] = pixels[srcIdx + c];
                    }
                }
                GLuint id;
                glGenTextures(1, &id);
                glBindTexture(GL_TEXTURE_2D, id);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tileW, tileH, 0, GL_RGBA, GL_UNSIGNED_BYTE, sub.data());
                return id;
            };

            bedTexId = createSubTexture(Tile::bedrock.tex);
            waterTexId = createSubTexture(Tile::water.tex);
        }
    }

    // Create dedicated 16x16 repeating textures for bedrock & water once
    if (bedTexId == 0 || waterTexId == 0) {
        int atlasW = 0, atlasH = 0, channels = 0;
        unsigned char* pixels = stbi_load("terrain.png", &atlasW, &atlasH, &channels, 4);

        if (pixels && atlasW > 0 && atlasH > 0) {
            int tileW = atlasW / 16;
            int tileH = atlasH / 16;

            auto createSubTexture = [&](int tileIndex) -> GLuint {
                int tx = (tileIndex % 16) * tileW;
                int ty = (tileIndex / 16) * tileH;
                std::vector<unsigned char> sub(tileW * tileH * 4);
                for (int y = 0; y < tileH; y++) {
                    for (int x = 0; x < tileW; x++) {
                        int srcIdx = ((ty + y) * atlasW + (tx + x)) * 4;
                        int dstIdx = (y * tileW + x) * 4;
                        for (int c = 0; c < 4; c++) sub[dstIdx + c] = pixels[srcIdx + c];
                    }
                }
                GLuint id;
                glGenTextures(1, &id);
                glBindTexture(GL_TEXTURE_2D, id);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
                glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
                glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, tileW, tileH, 0, GL_RGBA, GL_UNSIGNED_BYTE, sub.data());
                return id;
            };

            bedTexId = createSubTexture(Tile::bedrock.tex);
            waterTexId = createSubTexture(Tile::water.tex);
            stbi_image_free(pixels);
        }
    }

    glEnable(GL_TEXTURE_2D);
    glEnableClientState(GL_VERTEX_ARRAY);
    glEnableClientState(GL_TEXTURE_COORD_ARRAY);
    glEnableClientState(GL_COLOR_ARRAY);

    glBindTexture(GL_TEXTURE_2D, bedTexId);
    glVertexPointer(3, GL_FLOAT, 0, bedVerts.data());
    glTexCoordPointer(2, GL_FLOAT, 0, bedTexCoords.data());
    glColorPointer(3, GL_FLOAT, 0, bedColors.data());
    glDrawArrays(GL_QUADS, 0, (int)(bedVerts.size() / 3));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);

    glBindTexture(GL_TEXTURE_2D, waterTexId);
    glVertexPointer(3, GL_FLOAT, 0, waterVerts.data());
    glTexCoordPointer(2, GL_FLOAT, 0, waterTexCoords.data());
    glColorPointer(3, GL_FLOAT, 0, waterColors.data());
    glDrawArrays(GL_QUADS, 0, (int)(waterVerts.size() / 3));

    glDisableClientState(GL_VERTEX_ARRAY);
    glDisableClientState(GL_TEXTURE_COORD_ARRAY);
    glDisableClientState(GL_COLOR_ARRAY);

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
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(0.0f, 0.0f, 0.0f, 0.4f);
    glLineWidth(1.5f);

    float pad = 0.002f;
    float x0 = (float)h.x - pad, x1 = (float)h.x + 1.0f + pad;
    float y0 = (float)h.y - pad, y1 = (float)h.y + 1.0f + pad;
    float z0 = (float)h.z - pad, z1 = (float)h.z + 1.0f + pad;

    glBegin(GL_LINES);
    // Bottom loop
    glVertex3f(x0, y0, z0); glVertex3f(x1, y0, z0);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y0, z1);
    glVertex3f(x1, y0, z1); glVertex3f(x0, y0, z1);
    glVertex3f(x0, y0, z1); glVertex3f(x0, y0, z0);
    // Top loop
    glVertex3f(x0, y1, z0); glVertex3f(x1, y1, z0);
    glVertex3f(x1, y1, z0); glVertex3f(x1, y1, z1);
    glVertex3f(x1, y1, z1); glVertex3f(x0, y1, z1);
    glVertex3f(x0, y1, z1); glVertex3f(x0, y1, z0);
    // Vertical edges
    glVertex3f(x0, y0, z0); glVertex3f(x0, y1, z0);
    glVertex3f(x1, y0, z0); glVertex3f(x1, y1, z0);
    glVertex3f(x1, y0, z1); glVertex3f(x1, y1, z1);
    glVertex3f(x0, y0, z1); glVertex3f(x0, y1, z1);
    glEnd();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_BLEND);
}


