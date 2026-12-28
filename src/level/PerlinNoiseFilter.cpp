#include "PerlinNoiseFilter.h"
#include <cstdlib>
#include <algorithm>

PerlinNoiseFilter::PerlinNoiseFilter(int levels) : levels(levels) {}

std::vector<int> PerlinNoiseFilter::read(int width, int height) {
    std::vector<int> tmp(width * height, 0);
    int level = levels;
    int baseDim = std::min(width, height);
    int step = std::max(2, baseDim >> level);

    for (int y = 0; y < height; y += step) {
        for (int x = 0; x < width; x += step) {
            tmp[x + y * width] = (std::rand() % 256 - 128) * fuzz;
        }
    }

    for (; step > 1; step /= 2) {
        int val = 256 * (step << level);
        int ss = step / 2;

        for (int y = 0; y < height; y += step) {
            for (int x = 0; x < width; x += step) {
                int ul = tmp[(x + 0) % width + (y + 0) % height * width];
                int ur = tmp[(x + step) % width + (y + 0) % height * width];
                int dl = tmp[(x + 0) % width + (y + step) % height * width];
                int dr = tmp[(x + step) % width + (y + step) % height * width];
                int m = (ul + dl + ur + dr) / 4 + (std::rand() % 256 - 128) * val / 256;
                tmp[((x + ss) % width) + ((y + ss) % height) * width] = m;
            }
        }

        for (int y = 0; y < height; y += step) {
            for (int x = 0; x < width; x += step) {
                int c = tmp[x + y * width];
                int r = tmp[(x + step) % width + y * width];
                int d = tmp[x + (y + step) % height * width];
                int mu = tmp[(x + ss) % width + (y + ss - step + height) % height * width];
                int ml = tmp[(x + ss - step + width) % width + (y + ss) % height * width];
                int m = tmp[(x + ss) % width + (y + ss) % height * width];

                int u = (c + r + m + mu) / 4 + (std::rand() % 256 - 128) * val / 256;
                int l = (c + d + m + ml) / 4 + (std::rand() % 256 - 128) * val / 256;

                tmp[((x + ss) % width) + y * width] = u;
                tmp[x + ((y + ss) % height) * width] = l;
            }
        }
    }

    std::vector<int> result(width * height);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            result[x + y * width] = tmp[x % width + y % height * width] / 512 + 128;
        }
    }
    return result;
}
