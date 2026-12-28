#pragma once
#include <vector>
#include <cstdint>
#include <string>
#include "../phys/AABB.h"
#include "LevelListener.h"
#include <functional>

class Level {
public:
    int width;
    int height;
    int depth;
    int waterLevel;

private:
    std::vector<uint8_t> blocks;
    std::vector<int> lightDepths;
    std::vector<LevelListener*> levelListeners;
    int unprocessed = 0;

    void floodFillLiquid(int startX, int startY, int startZ, int liquidId, int maxY, int maxBlocks);


public:
    Level(int w, int h, int d);
    ~Level();

    void resize(int w, int h, int d);
    void generateMap(std::function<void(const std::string&, int)> progressCallback = nullptr);
    void load(int slot = 0);
    void save(int slot = 0);
    bool hasSave(int slot) const;
    void calcLightDepths(int x0, int z0, int x1, int z1);
    void addListener(LevelListener* listener);
    void removeListener(LevelListener* listener);

    bool isTile(int x, int y, int z) const;
    bool isPickableTile(int x, int y, int z) const;
    int getTile(int x, int y, int z) const;
    bool isSolidTile(int x, int y, int z) const;
    bool isLightBlocker(int x, int y, int z) const;
    bool isInWater(const AABB& box) const;
    bool isInLava(const AABB& box) const;

    void getCubes(const AABB& aABB, std::vector<AABB>& outCubes) const;
    float getBrightness(int x, int y, int z) const;
    bool isLit(int x, int y, int z) const;
    void setTile(int x, int y, int z, int type);
    void tick();
};
