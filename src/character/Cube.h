#pragma once
#include "Polygon.h"
#include "../level/Tesselator.h"

class Cube {
public:
    Polygon polygons[6];
    int xTexOffs = 0;
    int yTexOffs = 0;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float xRot = 0.0f, yRot = 0.0f, zRot = 0.0f;

    Cube(int xTexOffs, int yTexOffs);
    void setTexOffs(int xTexOffs, int yTexOffs);
    void addBox(float x0, float y0, float z0, int w, int h, int d);
    void setPos(float x, float y, float z);
    void render(Tesselator& t, float worldX, float worldY, float worldZ, float bodyRot, float scale, float yy, float brightness) const;
};
