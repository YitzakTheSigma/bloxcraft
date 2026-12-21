#pragma once
#include "../phys/AABB.h"

class Frustum {
public:
    float m_Frustum[6][4]; // 6 camera planes (Right, Left, Bottom, Top, Far, Near)

    static Frustum& getFrustum();
    void calculateFrustum();
    bool cubeInFrustum(float x1, float y1, float z1, float x2, float y2, float z2) const;
    bool cubeInFrustum(const AABB& aabb) const;

private:
    void normalizePlane(int side);
};
