#pragma once
#include <vector>

class PerlinNoiseFilter {
public:
    int levels;
    int fuzz = 16;

    PerlinNoiseFilter(int levels);
    std::vector<int> read(int width, int height);
};
