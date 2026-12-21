#pragma once
#include "phys/AABB.h"
#include "level/Level.h"

class Entity {
public:
    Level* level;
    float xo = 0.0f, yo = 0.0f, zo = 0.0f;
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float xd = 0.0f, yd = 0.0f, zd = 0.0f;
    float yRot = 0.0f, xRot = 0.0f;
    AABB bb;
    bool onGround = false;
    float heightOffset = 0.0f;
    float bbWidth = 0.6f;
    float bbHeight = 1.8f;

    Entity(Level* level);
    virtual ~Entity() = default;

    void resetPos();
    void setSize(float w, float h);
    void setPos(float x, float y, float z);
    void turn(float xo, float yo);
    virtual void tick();
    void move(float xa, float ya, float za);
    void moveRelative(float xa, float za, float speed);
    bool isLit() const;
    bool removed = false;
    void remove() { removed = true; }
};
