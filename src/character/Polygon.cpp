#include "Polygon.h"
#include <cmath>

Polygon::Polygon(const std::vector<Vertex>& vertices) : vertices(vertices) {}

Polygon::Polygon(std::vector<Vertex> verts, int u0, int v0, int u1, int v1) {
    verts[0] = verts[0].remap((float)u1 / 64.0f, (float)v0 / 32.0f);
    verts[1] = verts[1].remap((float)u0 / 64.0f, (float)v0 / 32.0f);
    verts[2] = verts[2].remap((float)u0 / 64.0f, (float)v1 / 32.0f);
    verts[3] = verts[3].remap((float)u1 / 64.0f, (float)v1 / 32.0f);
    this->vertices = verts;
}

void Polygon::render(Tesselator& t, float px, float py, float pz, float xRot, float yRot, float zRot, float bodyRot, float scale, float yy, float brightness) const {
    float cx = std::cos(xRot), sx = std::sin(xRot);
    float cy = std::cos(yRot), sy = std::sin(yRot);
    float cz = std::cos(zRot), sz = std::sin(zRot);
    float cb = std::cos(bodyRot), sb = std::sin(bodyRot);

    t.color(brightness, brightness, brightness);
    for (int i = 0; i < 4; i++) {
        const Vertex& v = vertices[i];
        float vx = v.pos.x;
        float vy = v.pos.y;
        float vz = v.pos.z;

        // Local limb rotation (X -> Y -> Z)
        float y1 = vy * cx - vz * sx;
        float z1 = vy * sx + vz * cx;
        float x2 = vx * cy + z1 * sy;
        float z2 = -vx * sy + z1 * cy;
        float x3 = x2 * cz - y1 * sz;
        float y3 = x2 * sz + y1 * cz;

        // Translate to limb pivot + body height offset, then scale to world units
        float bx = (x3 + px) * scale;
        float by = -(y3 + py + yy) * scale;
        float bz = (z2 + pz) * scale;

        // Rotate whole character by body yaw (rot + PI)
        float wx = bx * cb + bz * sb;
        float wz = -bx * sb + bz * cb;

        t.tex(v.u, v.v);
        t.vertex(wx, by, wz);
    }
}
