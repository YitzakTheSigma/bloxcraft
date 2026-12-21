#pragma once
#include <vector>
#include <cstdint>
#include "../phys/AABB.h"
#include "LevelListener.h"

class Level {
public:
    int width;
    int height;
    int depth;

private:
    std::vector<uint8_t> blocks;
    std::vector<int> lightDepths;
    std::vector<LevelListener*> levelListeners;
    int unprocessed = 0;

public:
    Level(int w, int h, int d);
    ~Level();

    void generateMap();
    void load();
    void save();
    void calcLightDepths(int x0, int z0, int x1, int z1);
    void addListener(LevelListener* listener);
    void removeListener(LevelListener* listener);

    bool isTile(int x, int y, int z) const;
    int getTile(int x, int y, int z) const;
    bool isSolidTile(int x, int y, int z) const;
    bool isLightBlocker(int x, int y, int z) const;

    std::vector<AABB> getCubes(const AABB& aABB) const;
    float getBrightness(int x, int y, int z) const;
    bool isLit(int x, int y, int z) const;
    void setTile(int x, int y, int z, int type);
    void tick();
};
