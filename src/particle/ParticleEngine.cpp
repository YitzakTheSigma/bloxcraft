#include "ParticleEngine.h"
#include "../Textures.h"
#include <GLFW/glfw3.h>
#include <cmath>

ParticleEngine::ParticleEngine(Level* level) : level(level) {}

ParticleEngine::~ParticleEngine() {
    for (Particle* p : particles) {
        delete p;
    }
}

void ParticleEngine::add(Particle* p) {
    particles.push_back(p);
}

void ParticleEngine::tick() {
    for (size_t i = 0; i < particles.size(); ) {
        Particle* p = particles[i];
        p->tick();
        if (p->removed) {
            delete p;
            particles.erase(particles.begin() + i);
        } else {
            i++;
        }
    }
}

void ParticleEngine::render(const Player& player, float a, int layer) {
    if (particles.empty()) return;

    glEnable(GL_TEXTURE_2D);
    GLuint id = Textures::loadTexture("terrain.png", GL_NEAREST);
    glBindTexture(GL_TEXTURE_2D, id);

    float degToRad = 3.14159265f / 180.0f;
    float xa = -std::cos(player.yRot * degToRad);
    float za = -std::sin(player.yRot * degToRad);
    float xa2 = -za * std::sin(player.xRot * degToRad);
    float za2 = xa * std::sin(player.xRot * degToRad);
    float ya = std::cos(player.xRot * degToRad);

    static Tesselator t;
    glColor4f(0.8f, 0.8f, 0.8f, 1.0f);
    t.init();

    for (const Particle* p : particles) {
        if (p->isLit() ^ (layer == 1)) {
            p->render(t, a, xa, ya, za, xa2, za2);
        }
    }

    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);
    t.flush();
    glDisable(GL_ALPHA_TEST);

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_TEXTURE_2D);
}
