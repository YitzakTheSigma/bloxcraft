#include "Player.h"

Player::Player(Level* level) : Entity(level) {
    this->heightOffset = 1.62f;
}

void Player::tick(GLFWwindow* window) {
    this->xo = this->x;
    this->yo = this->y;
    this->zo = this->z;

    float xa = 0.0f;
    float ya = 0.0f;

    if (glfwGetKey(window, GLFW_KEY_R) == GLFW_PRESS) {
        resetPos();
    }

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) ya -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) ya += 1.0f;
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) xa -= 1.0f;
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) xa += 1.0f;

    bool inWater = level->isInWater(this->bb);
    bool inLava = level->isInLava(this->bb);

    if (inWater || inLava) {
        moveRelative(xa, ya, 0.02f);

        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) {
            this->yd += 0.04f;
        }

        this->yd -= 0.02f;
        move(this->xd, this->yd, this->zd);

        float drag = inLava ? 0.5f : 0.8f;
        this->xd *= drag;
        this->yd *= drag;
        this->zd *= drag;
    } else {
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS && this->onGround) {
            this->yd = 0.58f;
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
}
