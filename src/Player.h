#pragma once
#include <GLFW/glfw3.h>
#include "Entity.h"

class Player : public Entity {
public:
    Player(Level* level);
    void tick(GLFWwindow* window);
};
