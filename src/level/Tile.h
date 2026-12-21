#pragma once
#include "Tesselator.h"
#include "../phys/AABB.h"
#include <optional>

class Level;
class ParticleEngine;
class GrassTile;
class DirtTile;
class Bush;

class Tile {
public:
    static Tile* tiles[256];
    static Tile rock;
    static GrassTile grass;
    static DirtTile dirt;
    static Tile stoneBrick;
    static Tile wood;
    static Bush bush;

    int tex;
    const int id;

    Tile(int id, int tex);
    virtual ~Tile() = default;

    virtual int getTexture(int face) const;
    virtual void tick(Level& level, int x, int y, int z);
    virtual void render(Tesselator& t, const Level& level, int layer, int x, int y, int z);
    void renderFace(Tesselator& t, int x, int y, int z, int face);
    void destroy(Level& level, int x, int y, int z, ParticleEngine& particleEngine);

    virtual bool isSolid() const { return true; }
    virtual bool blocksLight() const { return true; }
    virtual std::optional<AABB> getAABB(int x, int y, int z) const {
        return AABB((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f);
    }
};

class GrassTile : public Tile {
public:
    GrassTile(int id);
    int getTexture(int face) const override;
    void tick(Level& level, int x, int y, int z) override;
};

class DirtTile : public Tile {
public:
    DirtTile(int id, int tex);
};

class Bush : public Tile {
public:
    Bush(int id, int tex);
    void tick(Level& level, int x, int y, int z) override;
    void render(Tesselator& t, const Level& level, int layer, int x, int y, int z) override;
    bool isSolid() const override { return false; }
    bool blocksLight() const override { return false; }
    std::optional<AABB> getAABB(int x, int y, int z) const override { return std::nullopt; }
};
