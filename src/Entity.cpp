#include "Entity.h"
#include <cmath>
#include <cstdlib>

Entity::Entity(Level* level) : level(level) {
    setSize(0.6f, 1.8f);
    resetPos();
}

void Entity::resetPos() {
    float rx = ((float)std::rand() / RAND_MAX) * (float)level->width;
    float rz = ((float)std::rand() / RAND_MAX) * (float)level->depth;
    setPos(rx, (float)(level->height + 10), rz);
}

void Entity::setSize(float w, float h) {
    this->bbWidth = w;
    this->bbHeight = h;
}

void Entity::setPos(float x, float y, float z) {
    this->x = x;
    this->y = y;
    this->z = z;
    float w = bbWidth / 2.0f;
    float h = bbHeight / 2.0f;
    this->bb = AABB(x - w, y - h, z - w, x + w, y + h, z + w);
}

void Entity::turn(float xo, float yo) {
    this->yRot += xo * 0.35f;
    this->xRot -= yo * 0.35f;
    if (this->xRot < -90.0f) this->xRot = -90.0f;
    if (this->xRot > 90.0f) this->xRot = 90.0f;
}

void Entity::tick() {
    this->xo = this->x;
    this->yo = this->y;
    this->zo = this->z;
}

void Entity::move(float xa, float ya, float za) {
    float xaOrg = xa;
    float yaOrg = ya;
    float zaOrg = za;

static std::vector<AABB> aABBs;
    level->getCubes(this->bb.expand(xa, ya, za), aABBs);

    for (size_t i = 0; i != aABBs.size(); i++) {
        ya = aABBs[i].clipYCollide(this->bb, ya);
    }
    this->bb.move(0.0f, ya, 0.0f);

    for (size_t i = 0; i != aABBs.size(); i++) {
        xa = aABBs[i].clipXCollide(this->bb, xa);
    }
    this->bb.move(xa, 0.0f, 0.0f);

    for (size_t i = 0; i != aABBs.size(); i++) {
        za = aABBs[i].clipZCollide(this->bb, za);
    }
    this->bb.move(0.0f, 0.0f, za);

    this->onGround = (yaOrg != ya && yaOrg < 0.0f);

    if (xaOrg != xa) this->xd = 0.0f;
    if (yaOrg != ya) this->yd = 0.0f;
    if (zaOrg != za) this->zd = 0.0f;

    this->x = (this->bb.x0 + this->bb.x1) / 2.0f;
    this->y = this->bb.y0 + this->heightOffset;
    this->z = (this->bb.z0 + this->bb.z1) / 2.0f;
}

void Entity::moveRelative(float xa, float za, float speed) {
    float dist = xa * xa + za * za;
    if (dist < 0.01f) return;

    dist = speed / std::sqrt(dist);
    xa *= dist;
    za *= dist;

    float sinYaw = std::sin(this->yRot * 3.14159265f / 180.0f);
    float cosYaw = std::cos(this->yRot * 3.14159265f / 180.0f);

    this->xd += xa * cosYaw - za * sinYaw;
    this->zd += za * cosYaw + xa * sinYaw;
}

bool Entity::isLit() const {
    int xTile = (int)this->x;
    int yTile = (int)this->y;
    int zTile = (int)this->z;
    return level->isLit(xTile, yTile, zTile);
}
