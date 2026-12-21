#include "Cube.h"

Cube::Cube(int xTexOffs, int yTexOffs) : xTexOffs(xTexOffs), yTexOffs(yTexOffs) {}

void Cube::setTexOffs(int xTexOffs, int yTexOffs) {
    this->xTexOffs = xTexOffs;
    this->yTexOffs = yTexOffs;
}

void Cube::addBox(float x0, float y0, float z0, int w, int h, int d) {
    float x1 = x0 + (float)w;
    float y1 = y0 + (float)h;
    float z1 = z0 + (float)d;

    Vertex u0(x0, y0, z0, 0.0f, 0.0f);
    Vertex u1(x1, y0, z0, 0.0f, 8.0f);
    Vertex u2(x1, y1, z0, 8.0f, 8.0f);
    Vertex u3(x0, y1, z0, 8.0f, 0.0f);
    Vertex l0(x0, y0, z1, 0.0f, 0.0f);
    Vertex l1(x1, y0, z1, 0.0f, 8.0f);
    Vertex l2(x1, y1, z1, 8.0f, 8.0f);
    Vertex l3(x0, y1, z1, 8.0f, 0.0f);

    polygons[0] = Polygon({ l1, u1, u2, l2 }, xTexOffs + d + w,     yTexOffs + d, xTexOffs + d + w + d,     yTexOffs + d + h);
    polygons[1] = Polygon({ u0, l0, l3, u3 }, xTexOffs + 0,         yTexOffs + d, xTexOffs + d,             yTexOffs + d + h);
    polygons[2] = Polygon({ l1, l0, u0, u1 }, xTexOffs + d,         yTexOffs + 0, xTexOffs + d + w,         yTexOffs + d);
    polygons[3] = Polygon({ u2, u3, l3, l2 }, xTexOffs + d + w,     yTexOffs + 0, xTexOffs + d + w + w,     yTexOffs + d);
    polygons[4] = Polygon({ u1, u0, u3, u2 }, xTexOffs + d,         yTexOffs + d, xTexOffs + d + w,         yTexOffs + d + h);
    polygons[5] = Polygon({ l0, l1, l2, l3 }, xTexOffs + d + w + d, yTexOffs + d, xTexOffs + d + w + d + w, yTexOffs + d + h);
}

void Cube::setPos(float x, float y, float z) {
    this->x = x;
    this->y = y;
    this->z = z;
}

void Cube::render(Tesselator& t, float worldX, float worldY, float worldZ, float bodyRot, float scale, float yy, float brightness) const {
    for (int i = 0; i != 6; i++) {
        // Offset vertices into world space after transforming
        int startVert = t.vertices;
        polygons[i].render(t, x, y, z, xRot, yRot, zRot, bodyRot, scale, yy, brightness);
        for (int v = startVert; v != t.vertices; v++) {
            t.vertexBuffer[v * 3 + 0] += worldX;
            t.vertexBuffer[v * 3 + 1] += worldY;
            t.vertexBuffer[v * 3 + 2] += worldZ;
        }
    }
}
