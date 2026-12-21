#include "Timer.h"       // Bring in our blueprint so C++ knows what 'Timer' is
#include <GLFW/glfw3.h>  // Gives us glfwGetTime(), which returns seconds since the app started

// 'Timer::' means "this function belongs to the Timer class"
Timer::Timer(float ticksPerSecond) {
    // 'this->' refers to the variable belonging to THIS object, distinguishing it
    // from the input parameter that has the exact same name.
    this->ticksPerSecond = ticksPerSecond;
    this->lastTime = glfwGetTime();
}

void Timer::advanceTime() {
    double now = glfwGetTime();                 // Current time in seconds
    double passedSeconds = now - this->lastTime; // Time elapsed since last frame
    this->lastTime = now;                       // Save current time for next frame

    // Safety clamps: if you drag the window and freeze the game for 5 seconds,
    // we don't want the player to teleport through the floor when it unfreezes.
    if (passedSeconds < 0.0) passedSeconds = 0.0;
    if (passedSeconds > 1.0) passedSeconds = 1.0;

    // 1 second divided by seconds-per-frame = Frames Per Second
    // (float) converts a 'double' into a smaller 'float' decimal
    this->fps = (float)(1.0 / passedSeconds);

    // Convert elapsed seconds into elapsed ticks (e.g., 0.05s * 20 = 1.0 tick)
    this->passedTime += (float)passedSeconds * this->timeScale * this->ticksPerSecond;

    // (int) chops off the decimal part (e.g., 2.75 becomes 2 whole ticks)
    this->ticks = (int)this->passedTime;

    // Never process more than 100 physics ticks in a single frame
    if (this->ticks > 100) this->ticks = 100;

    // Subtract the whole ticks we're about to run, leaving only the decimal remainder (0.75)
    this->passedTime -= this->ticks;

    // Save that remainder as 'a' (partialTicks) so rendering can smoothly interpolate
    // between the player's old position and new position!
    this->a = this->passedTime;
}

