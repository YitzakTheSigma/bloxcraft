#include "Level.h"
#include "Tile.h"
#include "PerlinNoiseFilter.h"
#include <cmath>
#include <fstream>
#include <algorithm>
#include <cstdlib>
#include <queue>
#include <tuple>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
static const char* SAVE_DIR = "/save/";
#else
static const char* SAVE_DIR = "";
#endif

Level::Level(int w, int h, int d) : width(w), height(h), depth(d), waterLevel(h / 2) {
    blocks.resize(w * h * d, 0);
    lightDepths.resize(w * d, 0);

    if (hasSave(0)) {
        load(0);
    } else {
        generateMap();
    }
}

Level::~Level() {
}

void Level::floodFillLiquid(int startX, int startY, int startZ, int liquidId, int maxY, int maxBlocks) {
    if (startX < 1 || startY < 1 || startZ < 1 || startX >= width - 1 || startY >= height - 1 || startZ >= depth - 1) return;
    int startIdx = (startY * depth + startZ) * width + startX;
    if (blocks[startIdx] != 0) return;

    bool isLava = (liquidId == Tile::lava.id || liquidId == Tile::calmLava.id);

    std::queue<std::tuple<int, int, int>> q;
    blocks[startIdx] = (uint8_t)liquidId;
    q.emplace(startX, startY, startZ);
    int filled = 1;

    const int dirs[5][3] = {
        { 0, -1,  0 },
        {-1,  0,  0 },
        { 1,  0,  0 },
        { 0,  0, -1 },
        { 0,  0,  1 }
    };

    while (!q.empty() && filled < maxBlocks) {
        auto [x, y, z] = q.front();
        q.pop();

        for (int i = 0; i < 5 && filled < maxBlocks; i++) {
            int nx = x + dirs[i][0];
            int ny = y + dirs[i][1];
            int nz = z + dirs[i][2];
            if (nx >= 1 && ny >= 1 && nz >= 1 && nx < width - 1 && ny <= maxY && nz < depth - 1) {
                int idx = (ny * depth + nz) * width + nx;
                uint8_t existing = blocks[idx];
                if (existing == 0) {
                    blocks[idx] = (uint8_t)liquidId;
                    q.emplace(nx, ny, nz);
                    filled++;
                } else if (Tile::tiles[existing] != nullptr && Tile::tiles[existing]->isLiquid()) {
                    // Water next to lava produces stone during world generation
                    if (Tile::tiles[existing]->isLava() != isLava) {
                        blocks[idx] = (uint8_t)Tile::rock.id;
                    }
                }
            }
        }
    }
}

void Level::resize(int w, int h, int d) {
    width = w;
    height = h;
    depth = d;
    waterLevel = h / 2;
    blocks.assign(w * h * d, 0);
    lightDepths.assign(w * d, 0);
}

void Level::generateMap(std::function<void(const std::string&, int)> progressCallback) {
    std::fill(blocks.begin(), blocks.end(), 0);

    if (progressCallback) progressCallback("Raising..", 0);
    std::vector<int> heightMap1 = PerlinNoiseFilter(1).read(width, depth);
    std::vector<int> heightMap2 = PerlinNoiseFilter(2).read(width, depth);
    std::vector<int> cf = PerlinNoiseFilter(1).read(width, depth);
    std::vector<int> rockMap = PerlinNoiseFilter(2).read(width, depth);

    if (progressCallback) progressCallback("Eroding..", 25);
    for (int x = 0; x < width; x++) {
        for (int z = 0; z < depth; z++) {
            int dh1 = heightMap1[x + z * width];
            int dh2 = heightMap2[x + z * width];
            int cfh = cf[x + z * width];

            if (cfh < 128) dh2 = dh1;
            int dh = (dh2 > dh1) ? dh2 : dh1;
            dh = dh / 8 + waterLevel;

            if (dh < 2) dh = 2;
            if (dh >= height - 1) dh = height - 2;

            // Uniform dirt thickness; always at least a single block of dirt between grass and stone
            int dirtThickness = rockMap[x + z * width] / 64 + 1;
            if (dirtThickness < 1) dirtThickness = 1;
            int rh = dh - 1 - dirtThickness;
            if (rh < 1) rh = 1;

            for (int y = 0; y < height; y++) {
                int i = (y * depth + z) * width + x;
                int id = 0;

                if (y == 0) {
                    id = Tile::bedrock.id;
                } else if (y == dh) {
                    id = (dh >= waterLevel) ? Tile::grass.id : Tile::dirt.id;
                } else if (y < dh && y > rh) {
                    id = Tile::dirt.id;
                } else if (y <= rh) {
                    id = Tile::rock.id;
                }
                blocks[i] = (uint8_t)id;
            }
        }
    }

    if (progressCallback) progressCallback("Carving..", 50);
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

    if (progressCallback) progressCallback("Watering..", 75);
    for (int i = 0; i < width * depth / 128; i++) {
        int wx = 1 + std::rand() % (width - 2);
        int wz = 1 + std::rand() % (depth - 2);
        for (int wy = waterLevel - 1; wy >= 1; wy--) {
            if (getTile(wx, wy, wz) == 0) {
                floodFillLiquid(wx, wy, wz, Tile::water.id, waterLevel - 1, width * height * depth);
                break;
            }
        }
    }

    if (progressCallback) progressCallback("Melting..", 90);
    int lavaLakes = 0;
    int targetLakes = std::max(1, width * depth / 512);
    for (int attempts = 0; attempts < 10000 && lavaLakes < targetLakes; attempts++) {
        int lx = 1 + std::rand() % (width - 2);
        int ly = 1 + std::rand() % std::max(1, waterLevel - 8); // Keep lava deep underground
        int lz = 1 + std::rand() % (depth - 2);

        // Only spawn inside enclosed caves/pockets, never in open air
        if (getTile(lx, ly, lz) == 0 && getTile(lx, ly + 1, lz) != 0) {
            floodFillLiquid(lx, ly, lz, Tile::lava.id, ly, 400); // Smaller pool size
            lavaLakes++;
        }
    }


    if (progressCallback) progressCallback("Lighting..", 100);
    calcLightDepths(0, 0, width, depth);
    for (auto* listener : levelListeners) {
        listener->allChanged();
    }
}


static std::string getSlotFilename(int slot) {
    std::string dir(SAVE_DIR);
    if (slot == 0) {
        std::ifstream f(dir + "level_0.dat", std::ios::binary);
        if (!f.is_open()) {
            std::ifstream legacy(dir + "level.dat", std::ios::binary);
            if (legacy.is_open()) return dir + "level.dat";
        }
    }
    return dir + "level_" + std::to_string(slot) + ".dat";
}

bool Level::hasSave(int slot) const {
    std::ifstream file(getSlotFilename(slot), std::ios::binary);
    return file.is_open();
}

void Level::load(int slot) {
    std::ifstream file(getSlotFilename(slot), std::ios::binary);
    if (!file.is_open()) return;
    file.read(reinterpret_cast<char*>(blocks.data()), blocks.size());

    // Upgrade worlds made before 0.0.12a with a bottom bedrock layer and surrounding ocean
    bool hasBedrockFloor = true;
    for (int x = 0; x < width && hasBedrockFloor; x++) {
        for (int z = 0; z < depth; z++) {
            if (getTile(x, 0, z) != Tile::bedrock.id) {
                hasBedrockFloor = false;
                break;
            }
        }
    }

    if (!hasBedrockFloor) {
        for (int x = 0; x < width; x++) {
            for (int z = 0; z < depth; z++) {
                blocks[(0 * depth + z) * width + x] = (uint8_t)Tile::bedrock.id;
                bool isBorder = (x == 0 || x == width - 1 || z == 0 || z == depth - 1);
                if (isBorder) {
                    for (int y = 1; y <= waterLevel - 2; y++) {
                        blocks[(y * depth + z) * width + x] = (uint8_t)Tile::bedrock.id;
                    }
                    for (int y = waterLevel - 1; y <= waterLevel; y++) {
                        if (getTile(x, y, z) == 0) {
                            floodFillLiquid(x, y, z, Tile::water.id, waterLevel, width * height * depth);
                        }
                    }
                }
            }
        }
    }

    calcLightDepths(0, 0, width, depth);
    for (auto* listener : levelListeners) {
        listener->allChanged();
    }
}

void Level::save(int slot) {
    std::string dir(SAVE_DIR);
    std::string filename = (slot == 0) ? (dir + "level.dat") : (dir + "level_" + std::to_string(slot) + ".dat");
    {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) return;
        file.write(reinterpret_cast<const char*>(blocks.data()), blocks.size());
    }
#ifdef __EMSCRIPTEN__
    EM_ASM({ FS.syncfs(function (err) {}); });
#endif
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

bool Level::isPickableTile(int x, int y, int z) const {
    int id = getTile(x, y, z);
    return id > 0 && Tile::tiles[id] != nullptr && Tile::tiles[id]->mayPick();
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

bool Level::isInWater(const AABB& box) const {
    int x0 = std::max(0, (int)std::floor(box.x0));
    int x1 = std::min(width, (int)std::floor(box.x1 + 1.0f));
    int y0 = std::max(0, (int)std::floor(box.y0));
    int y1 = std::min(height, (int)std::floor(box.y1 + 1.0f));
    int z0 = std::max(0, (int)std::floor(box.z0));
    int z1 = std::min(depth, (int)std::floor(box.z1 + 1.0f));

    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            for (int z = z0; z < z1; z++) {
int id = getTile(x, y, z);
                if (id > 0 && Tile::tiles[id] != nullptr && Tile::tiles[id]->isLiquid() && !Tile::tiles[id]->isLava()) {
                    return true;
                }

}
}
}
return false;
}

bool Level::isInLava(const AABB& box) const {
    int x0 = std::max(0, (int)std::floor(box.x0));
    int x1 = std::min(width, (int)std::floor(box.x1 + 1.0f));
    int y0 = std::max(0, (int)std::floor(box.y0));
    int y1 = std::min(height, (int)std::floor(box.y1 + 1.0f));
    int z0 = std::max(0, (int)std::floor(box.z0));
    int z1 = std::min(depth, (int)std::floor(box.z1 + 1.0f));

    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            for (int z = z0; z < z1; z++) {
                int id = getTile(x, y, z);
                if (id > 0 && Tile::tiles[id] != nullptr && Tile::tiles[id]->isLava()) {
                    return true;
                }
            }
        }
    }
    return false;
}

void Level::getCubes(const AABB& aABB, std::vector<AABB>& aABBs) const {
    aABBs.clear();
    int x0 = (int)std::floor(aABB.x0);
    int x1 = (int)std::floor(aABB.x1 + 1.0f);
    int y0 = (int)std::floor(aABB.y0);
    int y1 = (int)std::floor(aABB.y1 + 1.0f);
    int z0 = (int)std::floor(aABB.z0);
    int z1 = (int)std::floor(aABB.z1 + 1.0f);

    for (int x = x0; x < x1; x++) {
        for (int y = y0; y < y1; y++) {
            for (int z = z0; z < z1; z++) {
                if (x < 0 || z < 0 || x >= width || z >= depth || y < 0) {
                    aABBs.emplace_back((float)x, (float)y, (float)z, x + 1.0f, y + 1.0f, z + 1.0f);
                    continue;
                }
                if (y >= height) continue;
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
}

float Level::getBrightness(int x, int y, int z) const {
    float dark = 0.8f;
    float light = 1.0f;
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return light;
    // Bedrock (y == 0) and the layer directly above it (y == 1) are always dark even under open sky
    if (y <= 1) return dark;
    if (y < lightDepths[x + z * width]) return dark;
    return light;
}

void Level::setTile(int x, int y, int z, int type) {
    if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return;
    if (blocks[(y * depth + z) * width + x] == (uint8_t)type) return;

    blocks[(y * depth + z) * width + x] = (uint8_t)type;
    calcLightDepths(x, z, 1, 1);
    for (auto* listener : levelListeners) {
        listener->tileChanged(x, y, z);
    }

    // Only wake up CalmLiquid tiles so they convert back to active LiquidTile
    // without triggering recursive flood-fill stack overflows
    if (type == 0) {
        const int dirs[5][3] = {
            { 0,  1,  0 },
            {-1,  0,  0 },
            { 1,  0,  0 },
            { 0,  0, -1 },
            { 0,  0,  1 }
        };
        for (int i = 0; i < 5; i++) {
            int nx = x + dirs[i][0];
            int ny = y + dirs[i][1];
            int nz = z + dirs[i][2];
            int nid = getTile(nx, ny, nz);
            if (nid == Tile::calmWater.id) {
                blocks[(ny * depth + nz) * width + nx] = (uint8_t)Tile::water.id;
            } else if (nid == Tile::calmLava.id) {
                blocks[(ny * depth + nz) * width + nx] = (uint8_t)Tile::lava.id;
            }
        }
    }
}

bool Level::isLit(int x, int y, int z) const {
if (x < 0 || y < 0 || z < 0 || x >= width || y >= height || z >= depth) return true;
return y >= lightDepths[x + z * width];
}
void Level::tick() {
    int ticks = (width * height * depth) / 100;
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
