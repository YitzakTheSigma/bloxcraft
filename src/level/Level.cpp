#include "Level.h"
#include "Tile.h"
#include "PerlinNoiseFilter.h"
#include <cmath>
#include <fstream>
#include <algorithm>
#include <cstdlib>

Level::Level(int w, int h, int d) : width(w), height(h), depth(d) {
    blocks.resize(w * h * d, 0);
    lightDepths.resize(w * d, 0);

    std::ifstream file("level.dat", std::ios::binary);
    if (file.is_open()) {
        file.close();
        load();
    } else {
        generateMap();
    }
}

Level::~Level() {
}

void Level::generateMap() {
    std::vector<int> heightMap1 = PerlinNoiseFilter(0).read(width, depth);
    std::vector<int> heightMap2 = PerlinNoiseFilter(0).read(width, depth);
    std::vector<int> cf = PerlinNoiseFilter(1).read(width, depth);
    std::vector<int> rockMap = PerlinNoiseFilter(1).read(width, depth);

    for (int x = 0; x < width; x++) {
        for (int z = 0; z < depth; z++) {
            int dh1 = heightMap1[x + z * width];
            int dh2 = heightMap2[x + z * width];
            int cfh = cf[x + z * width];

            if (cfh < 128) dh2 = dh1;
            int dh = (dh2 > dh1) ? dh2 : dh1;
            dh = dh / 8 + height / 3;

            int rh = rockMap[x + z * width] / 8 + height / 3;
            if (rh > dh - 2) rh = dh - 2;

            for (int y = 0; y < height; y++) {
                int i = (y * depth + z) * width + x;
                int id = 0;
                if (y == dh) id = Tile::grass.id;
                else if (y < dh && y > rh) id = Tile::dirt.id;
                else if (y <= rh) id = Tile::rock.id;
                blocks[i] = (uint8_t)id;
            }
        }
    }

    // Classic 0.0.3a: Carve random winding caves underneath the ground
    auto randFloat = []() { return (float)std::rand() / (float)RAND_MAX; };
    int count = width * height * depth / 256 / 64;

    for (int i = 0; i < count; i++) {
        float x = randFloat() * (float)width;
        float y = randFloat() * (float)height;
        float z = randFloat() * (float)depth;

        int length = (int)(randFloat() + randFloat()) * 200;
        float dir1 = randFloat() * 3.14159265f * 2.0f;
        float dira1 = 0.0f;
        float dir2 = randFloat() * 3.14159265f * 2.0f;
        float dira2 = 0.0f;

        for (int l = 0; l < length; l++) {
            x += std::sin(dir1) * std::cos(dir2);
            z += std::cos(dir1) * std::cos(dir2);
            y += std::sin(dir2);

            dir1 += dira1 * 0.2f;
            dira1 *= 0.9f;
            dira1 += randFloat() - randFloat();

            dir2 += dira2 * 0.5f;
            dir2 *= 0.5f;
            dira2 *= 0.9f;
            dira2 += randFloat() - randFloat();

            float size = std::sin((float)l * 3.14159265f / (float)length) * 2.5f + 1.0f;

            int x0 = (int)(x - size);
            int x1 = (int)(x + size);
            int y0 = (int)(y - size);
            int y1 = (int)(y + size);
            int z0 = (int)(z - size);
            int z1 = (int)(z + size);

            for (int xx = x0; xx <= x1; xx++) {
                for (int yy = y0; yy <= y1; yy++) {
                    for (int zz = z0; zz <= z1; zz++) {
                        float xd = (float)xx - x;
                        float yd = (float)yy - y;
                        float zd = (float)zz - z;
                        float dd = xd * xd + yd * yd * 2.0f + zd * zd;

                        if (dd < size * size && xx >= 1 && yy >= 1 && zz >= 1 &&
                            xx < width - 1 && yy < height - 1 && zz < depth - 1) {
                            int idx = (yy * depth + zz) * width + xx;
                            if (blocks[idx] == Tile::rock.id) {
                                blocks[idx] = 0;
                            }
                        }
                    }
                }
            }
        }
    }

    calcLightDepths(0, 0, width, depth);
}


void Level::load() {
    std::ifstream file("level.dat", std::ios::binary);
    if (!file.is_open()) return;
    file.read(reinterpret_cast<char*>(blocks.data()), blocks.size());
    calcLightDepths(0, 0, width, depth);
    for (auto* listener : levelListeners) {
        listener->allChanged();
    }
}

void Level::save() {
    std::ofstream file("level.dat", std::ios::binary);
    if (!file.is_open()) return;
    file.write(reinterpret_cast<const char*>(blocks.data()), blocks.size());
}

void Level::calcLightDepths(int x0, int z0, int x1, int z1) {
    int maxX = std::min(width, x0 + x1);
    int maxZ = std::min(depth, z0 + z1);
    for (int x = std::max(0, x0); x < maxX; x++) {
        for (int z = std::max(0, z0); z < maxZ; z++) {
            int oldDepth = lightDepths[x + z * width];
            int y = height - 1;
            while (y > 0 && !isLightBlocker(x, y, z)) {
                y--;
            }
            lightDepths[x + z * width] = y;

            if (oldDepth != y) {
                int yl0 = std::min(oldDepth, y);
                int yl1 = std::max(oldDepth, y);
                for (auto* listener : levelListeners) {
                    listener->lightColumnChanged(x, z, yl0, yl1);
                }
            }
        }
    }
}

void Level::addListener(LevelListener* listener) {
    levelListeners.push_back(listener);
}

void Level::removeListener(LevelListener* listener) {
    levelListeners.erase(std::remove(levelListeners.begin(), levelListeners.end(), listener), levelListeners.end());
}

bool Level::isTile(int x, int y, int z) const {
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return false;
    return blocks[(y * depth + z) * width + x] > 0;
}

int Level::getTile(int x, int y, int z) const {
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return 0;
    return blocks[(y * depth + z) * width + x];
}

bool Level::isSolidTile(int x, int y, int z) const {
    int id = getTile(x, y, z);
    return id > 0 && Tile::tiles[id] != nullptr && Tile::tiles[id]->isSolid();
}

bool Level::isLightBlocker(int x, int y, int z) const {
    int id = getTile(x, y, z);
    return id > 0 && Tile::tiles[id] != nullptr && Tile::tiles[id]->blocksLight();
}


std::vector<AABB> Level::getCubes(const AABB& aABB) const {
    std::vector<AABB> aABBs;
    int x0 = std::max(0, (int)std::floor(aABB.x0));
    int x1 = std::min(width, (int)std::floor(aABB.x1 + 1.0f));
    int y0 = std::max(0, (int)std::floor(aABB.y0));
    int y1 = std::min(height, (int)std::floor(aABB.y1 + 1.0f));
    int z0 = std::max(0, (int)std::floor(aABB.z0));
    int z1 = std::min(depth, (int)std::floor(aABB.z1 + 1.0f));

    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            for (int z = z0; z < z1; z++) {
                int id = getTile(x, y, z);
                if (id > 0 && Tile::tiles[id] != nullptr) {
                    auto box = Tile::tiles[id]->getAABB(x, y, z);
                    if (box.has_value()) {
                        aABBs.push_back(*box);
                    }
                }
            }
        }
    }
    return aABBs;
}

float Level::getBrightness(int x, int y, int z) const {
    float dark = 0.8f;
    float light = 1.0f;
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return light;
    if (y < lightDepths[x + z * width]) return dark;
    return light;
}

void Level::setTile(int x, int y, int z, int type) {
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return;
    blocks[(y * depth + z) * width + x] = (uint8_t)type;
    calcLightDepths(x, z, 1, 1);
    for (auto* listener : levelListeners) {
        listener->tileChanged(x, y, z);
    }
}

bool Level::isLit(int x, int y, int z) const {
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return true;
    return y >= lightDepths[x + z * width];
}

void Level::tick() {
    unprocessed += width * height * depth;
    int ticks = unprocessed / 400;
    unprocessed -= ticks * 400;

    for (int i = 0; i < ticks; i++) {
        int x = std::rand() % width;
        int y = std::rand() % height;
        int z = std::rand() % depth;
        int tileId = getTile(x, y, z);
        if (tileId > 0 && Tile::tiles[tileId] != nullptr) {
            Tile::tiles[tileId]->tick(*this, x, y, z);
        }
    }
}

