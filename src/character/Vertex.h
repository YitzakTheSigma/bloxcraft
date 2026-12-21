#pragma once
#include "Vec3.h"

class Vertex {
public:
    Vec3 pos;
    float u, v;

    Vertex(float x, float y, float z, float u, float v) : pos(x, y, z), u(u), v(v) {}
    Vertex(const Vec3& pos, float u, float v) : pos(pos), u(u), v(v) {}

    Vertex remap(float u, float v) const {
        return Vertex(pos, u, v);
    }
};
