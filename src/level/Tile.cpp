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
Bush Tile::bush(6, 15); // Oak Sapling at index 15 (top-right slot of row 0)

Tile::Tile(int id, int tex) : tex(tex), id(id) {
    tiles[id] = this;
}

int Tile::getTexture(int face) const {
    return tex;
}

void Tile::tick(Level& level, int x, int y, int z) {}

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

    if (!level.isSolidTile(x, y - 1, z)) {
        float br = level.getBrightness(x, y - 1, z) * c1;
        if ((br == c1) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 0);
        }
    }
    if (!level.isSolidTile(x, y + 1, z)) {
        float br = level.getBrightness(x, y + 1, z) * c1;
        if ((br == c1) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 1);
        }
    }
    if (!level.isSolidTile(x, y, z - 1)) {
        float br = level.getBrightness(x, y, z - 1) * c2;
        if ((br == c2) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 2);
        }
    }
    if (!level.isSolidTile(x, y, z + 1)) {
        float br = level.getBrightness(x, y, z + 1) * c2;
        if ((br == c2) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 3);
        }
    }
    if (!level.isSolidTile(x - 1, y, z)) {
        float br = level.getBrightness(x - 1, y, z) * c3;
        if ((br == c3) ^ (layer == 1)) {
            t.color(br, br, br);
            renderFace(t, x, y, z, 4);
        }
    }
    if (!level.isSolidTile(x + 1, y, z)) {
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
    if (!level.isLit(x, y, z) || (below != Tile::dirt.id && below != Tile::grass.id)) {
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
