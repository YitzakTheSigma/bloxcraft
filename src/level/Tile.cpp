#include <cmath>
#include "Tile.h"
#include "Level.h"
#include "particle/Particle.h"
#include "particle/ParticleEngine.h"
#include <cstdlib>

Tile* Tile::tiles[256] = { nullptr };

Tile Tile::rock(1, 1);
GrassTile Tile::grass(2);
DirtTile Tile::dirt(3, 2);
Tile Tile::stoneBrick(4, 16); // Cobblestone
Tile Tile::wood(5, 4);        // Oak Planks
Bush Tile::bush(6, 15);       // Oak Sapling
UnbreakableTile Tile::bedrock(7, 17);
LiquidTile Tile::water(8, 14, 9, false);
CalmLiquidTile Tile::calmWater(9, 14, 8, false);
LiquidTile Tile::lava(10, 30, 11, true);
CalmLiquidTile Tile::calmLava(11, 30, 10, true);


Tile::Tile(int id, int tex) : tex(tex), id(id) {
    tiles[id] = this;
}

int Tile::getTexture(int face) const {
    return tex;
}

void Tile::tick(Level& level, int x, int y, int z) {}

bool Tile::shouldRenderFace(const Level& level, int x, int y, int z, int layer, int face) const {
    if (x < 0 || y < 0 || z < 0 || x >= level.width || y >= level.height || z >= level.depth) {
        return true;
    }
    return !level.isSolidTile(x, y, z);
}

GrassTile::GrassTile(int id) : Tile(id, 3) {}

int GrassTile::getTexture(int face) const {
    if (face == 1) return 0; // Top: Grass
    if (face == 0) return 2; // Bottom: Dirt
    return 3;                // Sides: Grass Side
}

void GrassTile::tick(Level& level, int x, int y, int z) {
    if (!level.isLit(x, y, z)) {
        level.setTile(x, y, z, Tile::dirt.id);
    } else {
        for (int i = 0; i < 4; i++) {
            int xt = x + (std::rand() % 3) - 1;
            int yt = y + (std::rand() % 5) - 3;
            int zt = z + (std::rand() % 3) - 1;
            if (level.getTile(xt, yt, zt) == Tile::dirt.id && level.isLit(xt, yt, zt)) {
                level.setTile(xt, yt, zt, Tile::grass.id);
            }
        }
    }
}

DirtTile::DirtTile(int id, int tex) : Tile(id, tex) {}

void Tile::render(Tesselator& t, const Level& level, int layer, int x, int y, int z) {
    float c1 = 1.0f;
    float c2 = 0.8f;
    float c3 = 0.6f;

    if (shouldRenderFace(level, x, y - 1, z, layer, 0)) {
        float br = level.getBrightness(x, y - 1, z) * c1;
        if ((br == c1) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 0);
        }
    }
    if (shouldRenderFace(level, x, y + 1, z, layer, 1)) {
        float br = level.getBrightness(x, y + 1, z) * c1;
        if ((br == c1) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 1);
        }
    }
    if (shouldRenderFace(level, x, y, z - 1, layer, 2)) {
        float br = level.getBrightness(x, y, z - 1) * c2;
        if ((br == c2) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 2);
        }
    }
    if (shouldRenderFace(level, x, y, z + 1, layer, 3)) {
        float br = level.getBrightness(x, y, z + 1) * c2;
        if ((br == c2) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 3);
        }
    }
    if (shouldRenderFace(level, x - 1, y, z, layer, 4)) {
        float br = level.getBrightness(x - 1, y, z) * c3;
        if ((br == c3) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 4);
        }
    }
    if (shouldRenderFace(level, x + 1, y, z, layer, 5)) {
        float br = level.getBrightness(x + 1, y, z) * c3;
        if ((br == c3) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 5);
        }
    }
}

void Tile::renderFace(Tesselator& t, int x, int y, int z, int face) {
    int faceTex = getTexture(face);
    float u0 = (faceTex % 16) / 16.0f;
    float u1 = u0 + (1.0f / 16.0f);
    float v0 = (faceTex / 16) / 16.0f;
    float v1 = v0 + (1.0f / 16.0f);

    float x0 = (float)x, x1 = x + 1.0f;
    float y0 = (float)y, y1 = y + 1.0f;
    float z0 = (float)z, z1 = z + 1.0f;

    if (face == 0) {
        t.tex(u0, v1); t.vertex(x0, y0, z1);
        t.tex(u0, v0); t.vertex(x0, y0, z0);
        t.tex(u1, v0); t.vertex(x1, y0, z0);
        t.tex(u1, v1); t.vertex(x1, y0, z1);
    }
    if (face == 1) {
        t.tex(u1, v1); t.vertex(x1, y1, z1);
        t.tex(u1, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v1); t.vertex(x0, y1, z1);
    }
    if (face == 2) {
        t.tex(u1, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v1); t.vertex(x1, y0, z0);
        t.tex(u1, v1); t.vertex(x0, y0, z0);
    }
    if (face == 3) {
        t.tex(u0, v0); t.vertex(x0, y1, z1);
        t.tex(u0, v1); t.vertex(x0, y0, z1);
        t.tex(u1, v1); t.vertex(x1, y0, z1);
        t.tex(u1, v0); t.vertex(x1, y1, z1);
    }
    if (face == 4) {
        t.tex(u0, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v1); t.vertex(x0, y0, z0);
        t.tex(u1, v1); t.vertex(x0, y0, z1);
        t.tex(u1, v0); t.vertex(x0, y1, z1);
    }
    if (face == 5) {
        t.tex(u0, v1); t.vertex(x1, y0, z1);
        t.tex(u1, v1); t.vertex(x1, y0, z0);
        t.tex(u1, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v0); t.vertex(x1, y1, z1);
    }
}

void Tile::destroy(Level& level, int x, int y, int z, ParticleEngine& particleEngine) {
    int SD = 4; // 4x4x4 = 64 particles
    for (int xx = 0; xx < SD; xx++) {
        for (int yy = 0; yy < SD; yy++) {
            for (int zz = 0; zz < SD; zz++) {
                float xp = (float)x + ((float)xx + 0.5f) / (float)SD;
                float yp = (float)y + ((float)yy + 0.5f) / (float)SD;
                float zp = (float)z + ((float)zz + 0.5f) / (float)SD;
                particleEngine.add(new Particle(
                    &level,
                    xp, yp, zp,
                    xp - (float)x - 0.5f,
                    yp - (float)y - 0.5f,
                    zp - (float)z - 0.5f,
                    this->tex
                ));
            }
        }
    }
}

Bush::Bush(int id, int tex) : Tile(id, tex) {}

void Bush::tick(Level& level, int x, int y, int z) {
    int below = level.getTile(x, y - 1, z);
    // Decay if unlit, not on dirt/grass, or submerged/adjacent to water or lava
    bool nearLiquid =
        (Tile::tiles[level.getTile(x - 1, y, z)] && Tile::tiles[level.getTile(x - 1, y, z)]->isLiquid()) ||
        (Tile::tiles[level.getTile(x + 1, y, z)] && Tile::tiles[level.getTile(x + 1, y, z)]->isLiquid()) ||
        (Tile::tiles[level.getTile(x, y, z - 1)] && Tile::tiles[level.getTile(x, y, z - 1)]->isLiquid()) ||
        (Tile::tiles[level.getTile(x, y, z + 1)] && Tile::tiles[level.getTile(x, y, z + 1)]->isLiquid()) ||
        (Tile::tiles[level.getTile(x, y + 1, z)] && Tile::tiles[level.getTile(x, y + 1, z)]->isLiquid());

    if (!level.isLit(x, y, z) || (below != Tile::dirt.id && below != Tile::grass.id) || nearLiquid) {
        level.setTile(x, y, z, 0);
    }
}


void Bush::render(Tesselator& t, const Level& level, int layer, int x, int y, int z) {
    if (level.isLit(x, y, z) ^ (layer != 1)) return;

    int texId = getTexture(15);
    float u0 = (texId % 16) / 16.0f;
    float u1 = u0 + (1.0f / 16.0f);
    float v0 = (texId / 16) / 16.0f;
    float v1 = v0 + (1.0f / 16.0f);

    int rots = 2;
    t.color(1.0f, 1.0f, 1.0f);
    for (int r = 0; r < rots; r++) {
        float xa = (float)(std::sin((double)r * 3.141592653589793 / (double)rots + 0.7853981633974483) * 0.5);
        float za = (float)(std::cos((double)r * 3.141592653589793 / (double)rots + 0.7853981633974483) * 0.5);
        float x0 = (float)x + 0.5f - xa;
        float x1 = (float)x + 0.5f + xa;
        float y0 = (float)y + 0.0f;
        float y1 = (float)y + 1.0f;
        float z0 = (float)z + 0.5f - za;
        float z1 = (float)z + 0.5f + za;

        // Front side of diagonal quad
        t.tex(u1, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v0); t.vertex(x1, y1, z1);
        t.tex(u0, v1); t.vertex(x1, y0, z1);
        t.tex(u1, v1); t.vertex(x0, y0, z0);

        // Back side of diagonal quad (double-sided)
        t.tex(u1, v0); t.vertex(x1, y1, z1);
        t.tex(u0, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v1); t.vertex(x0, y0, z0);
        t.tex(u1, v1); t.vertex(x1, y0, z1);
    }
}

LiquidTile::LiquidTile(int id, int tex, int calmId, bool isLava)
    : Tile(id, tex), liquidId(id), calmLiquidId(calmId), lavaFlag(isLava) {}

void LiquidTile::tick(Level& level, int x, int y, int z) {
    // Lava spreads slower than water
    if (this->lavaFlag && (std::rand() % 4) != 0) {
        return;
    }

    bool hasSpread = false;
    const int dirs[5][3] = {
        { 0, -1,  0 },
        {-1,  0,  0 },
        { 1,  0,  0 },
        { 0,  0, -1 },
        { 0,  0,  1 }
    };

    for (int i = 0; i < 5; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        int nz = z + dirs[i][2];
        if (nx >= 0 && ny >= 0 && nz >= 0 && nx < level.width && ny < level.height && nz < level.depth) {
            int neighborId = level.getTile(nx, ny, nz);
            if (neighborId == 0) {
                level.setTile(nx, ny, nz, this->liquidId);
                hasSpread = true;
            } else if (neighborId == Tile::bush.id) {
                // Saplings decay if touched by water or lava
                level.setTile(nx, ny, nz, 0);
                level.setTile(nx, ny, nz, this->liquidId);
                hasSpread = true;
            } else if (Tile::tiles[neighborId] != nullptr && Tile::tiles[neighborId]->isLiquid()) {
                // Water next to lava produces stone
                bool neighborIsLava = Tile::tiles[neighborId]->isLava();
                if (this->lavaFlag != neighborIsLava) {
                    level.setTile(nx, ny, nz, Tile::rock.id);
                    hasSpread = true;
                }
            }
        }
    }

    if (!hasSpread && this->id == this->liquidId) {
        level.setTile(x, y, z, this->calmLiquidId);
    }
}



bool LiquidTile::shouldRenderFace(const Level& level, int x, int y, int z, int layer, int face) const {
    if (x < 0 || y < 0 || z < 0 || x >= level.width || y >= level.height || z >= level.depth) {
        return face != 1;
    }
    int neighbor = level.getTile(x, y, z);
    if (neighbor == this->liquidId || neighbor == this->calmLiquidId) return false;
    return !level.isSolidTile(x, y, z);
}

void LiquidTile::render(Tesselator& t, const Level& level, int layer, int x, int y, int z) {
    // Lava renders on opaque layer 0; water renders on translucent layer 2
    int targetLayer = this->lavaFlag ? 0 : 2;
    if (layer != targetLayer) return;

    int faceTex = getTexture(0);
    float u0 = (faceTex % 16) / 16.0f;
    float u1 = u0 + (1.0f / 16.0f);
    float v0 = (faceTex / 16) / 16.0f + (0.1f / 16.0f);
    float v1 = v0 + (0.9f / 16.0f);

    int above = level.getTile(x, y + 1, z);
    bool liquidAbove = (above == this->liquidId || above == this->calmLiquidId);
    float x0 = (float)x, x1 = x + 1.0f;
    float y0 = (float)y - 0.002f;
    float y1 = liquidAbove ? (y + 1.0f) : (y + 0.9f);
    float z0 = (float)z, z1 = z + 1.0f;

    float c1 = 1.0f;
    float c2 = 0.8f;
    float c3 = 0.6f;

    if (shouldRenderFace(level, x, y - 1, z, layer, 0)) {
        t.color(c1, c1, c1);
        t.tex(u0, v1); t.vertex(x0, y0, z1);
        t.tex(u0, v0); t.vertex(x0, y0, z0);
        t.tex(u1, v0); t.vertex(x1, y0, z0);
        t.tex(u1, v1); t.vertex(x1, y0, z1);
    }
    if (shouldRenderFace(level, x, y + 1, z, layer, 1)) {
        t.color(c1, c1, c1);
        t.tex(u1, v1); t.vertex(x1, y1, z1);
        t.tex(u1, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v1); t.vertex(x0, y1, z1);
    }
    if (shouldRenderFace(level, x, y, z - 1, layer, 2)) {
        t.color(c2, c2, c2);
        t.tex(u1, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v1); t.vertex(x1, y0, z0);
        t.tex(u1, v1); t.vertex(x0, y0, z0);
    }
    if (shouldRenderFace(level, x, y, z + 1, layer, 3)) {
        t.color(c2, c2, c2);
        t.tex(u0, v0); t.vertex(x0, y1, z1);
        t.tex(u0, v1); t.vertex(x0, y0, z1);
        t.tex(u1, v1); t.vertex(x1, y0, z1);
        t.tex(u1, v0); t.vertex(x1, y1, z1);
    }
    if (shouldRenderFace(level, x - 1, y, z, layer, 4)) {
        t.color(c3, c3, c3);
        t.tex(u0, v0); t.vertex(x0, y1, z0);
        t.tex(u0, v1); t.vertex(x0, y0, z0);
        t.tex(u1, v1); t.vertex(x0, y0, z1);
        t.tex(u1, v0); t.vertex(x0, y1, z1);
    }
    if (shouldRenderFace(level, x + 1, y, z, layer, 5)) {
        t.color(c3, c3, c3);
        t.tex(u0, v1); t.vertex(x1, y0, z1);
        t.tex(u1, v1); t.vertex(x1, y0, z0);
        t.tex(u1, v0); t.vertex(x1, y1, z0);
        t.tex(u0, v0); t.vertex(x1, y1, z1);
    }
}

CalmLiquidTile::CalmLiquidTile(int id, int tex, int flowingId, bool isLava)
    : LiquidTile(id, tex, id, isLava) {
    this->liquidId = flowingId;
    this->calmLiquidId = id;
}

void CalmLiquidTile::tick(Level& level, int x, int y, int z) {
    // Wake up and convert back to flowing liquid if an adjacent block opens up
    const int dirs[5][3] = {
        { 0, -1,  0 },
        {-1,  0,  0 },
        { 1,  0,  0 },
        { 0,  0, -1 },
        { 0,  0,  1 }
    };
    for (int i = 0; i < 5; i++) {
        int nx = x + dirs[i][0];
        int ny = y + dirs[i][1];
        int nz = z + dirs[i][2];
        if (nx >= 0 && ny >= 0 && nz >= 0 && nx < level.width && ny < level.height && nz < level.depth) {
            if (level.getTile(nx, ny, nz) == 0) {
                level.setTile(x, y, z, this->liquidId);
                return;
            }
        }
    }
}



UnbreakableTile::UnbreakableTile(int id, int tex) : Tile(id, tex) {}
