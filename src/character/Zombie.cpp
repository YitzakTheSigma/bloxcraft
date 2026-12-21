#include "Zombie.h"
#include <GLFW/glfw3.h>
#include <cmath>
#include <cstdlib>

Zombie::Zombie(Level* level, float x, float y, float z)
    : Entity(level),
      head(0, 0),
      body(16, 16),
      arm0(40, 16),
      arm1(40, 16),
      leg0(0, 16),
      leg1(0, 16) {

    head.addBox(-4.0f, -8.0f, -4.0f, 8, 8, 8);
    body.addBox(-4.0f, 0.0f, -2.0f, 8, 12, 4);
    arm0.addBox(-3.0f, -2.0f, -2.0f, 4, 12, 4);
    arm0.setPos(-5.0f, 2.0f, 0.0f);
    arm1.addBox(-1.0f, -2.0f, -2.0f, 4, 12, 4);
    arm1.setPos(5.0f, 2.0f, 0.0f);
    leg0.addBox(-2.0f, 0.0f, -2.0f, 4, 12, 4);
    leg0.setPos(-2.0f, 12.0f, 0.0f);
    leg1.addBox(-2.0f, 0.0f, -2.0f, 4, 12, 4);
    leg1.setPos(2.0f, 12.0f, 0.0f);

    rotA = (((float)std::rand() / RAND_MAX) + 1.0f) * 0.01f;
    setSize(0.6f, 1.8f);
    setPos(x, y, z);
    timeOffs = ((float)std::rand() / RAND_MAX) * 1239813.0f;
    rot = ((float)std::rand() / RAND_MAX) * 3.1415927f * 2.0f;
    speed = 1.0f;
}

void Zombie::tick() {
    this->xo = this->x;
    this->yo = this->y;
    this->zo = this->z;

    if (this->y < -100.0f) {
        remove();
    }

    rot += rotA;
    rotA = (float)((double)rotA * 0.99);
    rotA = (float)((double)rotA + (((double)std::rand() / RAND_MAX) - ((double)std::rand() / RAND_MAX)) *
                   ((double)std::rand() / RAND_MAX) * ((double)std::rand() / RAND_MAX) * 0.07999999821186066);

    float xa = std::sin(rot);
    float ya = std::cos(rot);

    if (this->onGround && ((double)std::rand() / RAND_MAX) < 0.08) {
        this->yd = 0.5f;
    }

    moveRelative(xa, ya, this->onGround ? 0.1f : 0.02f);

    this->yd -= 0.08f;
    move(this->xd, this->yd, this->zd);

    this->xd *= 0.91f;
    this->yd *= 0.98f;
    this->zd *= 0.91f;

    if (this->onGround) {
        this->xd *= 0.7f;
        this->zd *= 0.7f;
    }
}

void Zombie::render(Tesselator& t, float a) {
    double time = glfwGetTime() * 10.0 + (double)timeOffs;
    float size = 0.058333334f;
    float yy = (float)(-std::abs(std::sin(time * 0.6662)) * 5.0 - 23.0);

    float wx = xo + (x - xo) * a;
    float wy = yo + (y - yo) * a;
    float wz = zo + (z - zo) * a;
    float bodyRot = rot + 3.14159265f;
    float br = isLit() ? 1.0f : 0.6f;

    head.yRot = (float)std::sin(time * 0.23) * 1.0f;
    head.xRot = (float)std::sin(time * 0.1) * 0.8f;
    arm0.xRot = (float)std::sin(time * 0.6662 + 3.141592653589793) * 2.0f;
    arm0.zRot = (float)(std::sin(time * 0.2312) + 1.0) * 1.0f;
    arm1.xRot = (float)std::sin(time * 0.6662) * 2.0f;
    arm1.zRot = (float)(std::sin(time * 0.2812) - 1.0) * 1.0f;
    leg0.xRot = (float)std::sin(time * 0.6662) * 1.4f;
    leg1.xRot = (float)std::sin(time * 0.6662 + 3.141592653589793) * 1.4f;

    head.render(t, wx, wy, wz, bodyRot, size, yy, br);
    body.render(t, wx, wy, wz, bodyRot, size, yy, br);
    arm0.render(t, wx, wy, wz, bodyRot, size, yy, br);
    arm1.render(t, wx, wy, wz, bodyRot, size, yy, br);
    leg0.render(t, wx, wy, wz, bodyRot, size, yy, br);
    leg1.render(t, wx, wy, wz, bodyRot, size, yy, br);
}
