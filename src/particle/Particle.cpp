#include "Particle.h"
#include <cmath>
#include <cstdlib>

Particle::Particle(Level* level, float x, float y, float z, float xa, float ya, float za, int tex)
    : Entity(level), tex(tex) {
    setSize(0.2f, 0.2f);
    this->heightOffset = this->bbHeight / 2.0f;
    setPos(x, y, z);

    auto randFloat = []() { return (float)std::rand() / (float)RAND_MAX; };

    this->xd = xa + (randFloat() * 2.0f - 1.0f) * 0.4f;
    this->yd = ya + (randFloat() * 2.0f - 1.0f) * 0.4f;
    this->zd = za + (randFloat() * 2.0f - 1.0f) * 0.4f;

    float speed = (randFloat() + randFloat() + 1.0f) * 0.15f;
    float dd = std::sqrt(this->xd * this->xd + this->yd * this->yd + this->zd * this->zd);
    if (dd > 0.0f) {
        this->xd = this->xd / dd * speed * 0.4f;
        this->yd = this->yd / dd * speed * 0.4f + 0.1f;
        this->zd = this->zd / dd * speed * 0.4f;
    }

    this->uo = randFloat() * 3.0f;
    this->vo = randFloat() * 3.0f;
    this->size = randFloat() * 0.5f + 0.5f;
    this->lifetime = (int)(4.0f / (randFloat() * 0.9f + 0.1f));
    this->age = 0;
}

void Particle::tick() {
    this->xo = this->x;
    this->yo = this->y;
    this->zo = this->z;

    if (this->age++ >= this->lifetime) {
        remove();
    }

    this->yd -= 0.04f;
    move(this->xd, this->yd, this->zd);

    this->xd *= 0.98f;
    this->yd *= 0.98f;
    this->zd *= 0.98f;

    if (this->onGround) {
        this->xd *= 0.7f;
        this->zd *= 0.7f;
    }
}

void Particle::render(Tesselator& t, float a, float xa, float ya, float za, float xa2, float za2) const {
    float u0 = ((float)(this->tex % 16) + this->uo / 4.0f) / 16.0f;
    float u1 = u0 + 0.015609375f; // 1/64th of atlas (4x4 pixels on a 256x256 terrain.png)
    float v0 = ((float)(this->tex / 16) + this->vo / 4.0f) / 16.0f;
    float v1 = v0 + 0.015609375f;

    float r = 0.1f * this->size;
    float x = this->xo + (this->x - this->xo) * a;
    float y = this->yo + (this->y - this->yo) * a;
    float z = this->zo + (this->z - this->zo) * a;

    t.tex(u0, v1);
    t.vertex(x - xa * r - xa2 * r, y - ya * r, z - za * r - za2 * r);
    t.tex(u0, v0);
    t.vertex(x - xa * r + xa2 * r, y + ya * r, z - za * r + za2 * r);
    t.tex(u1, v0);
    t.vertex(x + xa * r + xa2 * r, y + ya * r, z + za * r + za2 * r);
    t.tex(u1, v1);
    t.vertex(x + xa * r - xa2 * r, y - ya * r, z + za * r - za2 * r);
}
