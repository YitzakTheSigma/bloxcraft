#pragma once
#include <vector>
#include <optional>
#include "Level.h"
#include "LevelListener.h"
#include "Chunk.h"
#include "Tesselator.h"
#include "../Player.h"
#include "../HitResult.h"

class LevelRenderer : public LevelListener {
public:
    Level* level;
    std::vector<Chunk*> chunks;
    int xChunks, yChunks, zChunks;
    int renderDistance = 0; // 0: Far, 1: Normal, 2: Short, 3: Tiny
    Tesselator t;

    LevelRenderer(Level* level);
    ~LevelRenderer();

    void resetChunks();
    void render(Player& player, int layer);
    void rebuildAll(Player& player);
    void renderSurroundingGround();
    void pick(Player& player);
    void renderHit(const HitResult& h);
    void setDirty(int x0, int y0, int z0, int x1, int y1, int z1);

    void tileChanged(int x, int y, int z) override;
    void lightColumnChanged(int x, int z, int y0, int y1) override;
    void allChanged() override;
};
