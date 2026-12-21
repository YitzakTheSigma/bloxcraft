#pragma once
#include <vector>
#include "../level/Level.h"
#include "../level/Tesselator.h"
#include "../Player.h"
#include "Particle.h"

class ParticleEngine {
public:
    Level* level;
    std::vector<Particle*> particles;

    ParticleEngine(Level* level);
    ~ParticleEngine();

    void add(Particle* p);
    void tick();
    void render(const Player& player, float a, int layer);
};
