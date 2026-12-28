#pragma once
#include <GLFW/glfw3.h>
#include "Entity.h"

class Player : public Entity {
public:
    bool wasRDown = false;
    bool wasSpaceDown = false;

    Player(Level* level);
    void tick(GLFWwindow* window);
};
