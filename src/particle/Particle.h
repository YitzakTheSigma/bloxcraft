#pragma once
#include "../Entity.h"
#include "../level/Tesselator.h"

class Particle : public Entity {
public:
    float xd, yd, zd;
    int tex;
    float uo, vo;
    int age = 0;
    int lifetime = 0;
    float size;

    Particle(Level* level, float x, float y, float z, float xa, float ya, float za, int tex);
    void tick() override;
    void render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) const;
};
