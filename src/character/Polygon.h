#pragma once
#include <vector>
#include "Vertex.h"
#include "../level/Tesselator.h"

class Polygon {
public:
    std::vector<Vertex> vertices;

    Polygon() = default;
    Polygon(const std::vector<Vertex>& vertices);
    Polygon(std::vector<Vertex> vertices, int u0, int v0, int u1, int v1);

    void render(Tesselator& t, float x, float y, float z, float xRot, float yRot, float zRot, float bodyRot, float scale, float yy, float brightness) const;
};
