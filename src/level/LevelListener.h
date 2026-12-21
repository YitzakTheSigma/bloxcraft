#pragma once

// '= 0' makes these "pure virtual" functions—any class that inherits from
// LevelListener MUST provide its own implementation of these three functions.
class LevelListener {
public:
    virtual ~LevelListener() = default;
    virtual void tileChanged(int x, int y, int z) = 0;
    virtual void lightColumnChanged(int x, int z, int y0, int y1) = 0;
    virtual void allChanged() = 0;
};
