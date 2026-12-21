#pragma once

class AABB {
public:
    float epsilon = 0.0f; // Tiny safety margin to prevent floating-point rounding glitches
    float x0, y0, z0;     // Minimum corner (bottom-back-left)
    float x1, y1, z1;     // Maximum corner (top-front-right)

    AABB() = default;
    AABB(float x0, float y0, float z0, float x1, float y1, float z1);

    // Returns a bigger box stretched in the direction of movement (xa, ya, za)
    AABB expand(float xa, float ya, float za) const;

    // Grows the box outward on all sides by (xa, ya, za)
    AABB grow(float xa, float ya, float za) const;

    // Checks how far THIS box can move along X/Y/Z before hitting 'c' (another block box)
    float clipXCollide(const AABB& c, float xa) const;
    float clipYCollide(const AABB& c, float ya) const;
    float clipZCollide(const AABB& c, float za) const;

    // Returns true if two boxes overlap
    bool intersects(const AABB& c) const;

    // Shifts this box's coordinates by (xa, ya, za)
    void move(float xa, float ya, float za);
};
