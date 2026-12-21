// #pragma once tells the compiler: "If multiple files ask to read this header,
// only read it once so we don't get duplicate definition errors."
#pragma once

// 'class' creates a custom data type that bundles variables and functions together.
class Timer {
public: // 'public:' means any other file in our game can read/use these variables & functions.

    // --- VARIABLES (Data stored inside every Timer object) ---
    float ticksPerSecond; // Set to 20.0f (20 ticks per second)
    double lastTime;      // Timestamp of the previous frame (double = high-precision decimal)
    int ticks;            // How many whole 1/20s ticks happened since the last frame
    float a;              // "Partial ticks" (0.0 to 0.99) - leftover time used for smooth camera movement
    float timeScale = 1.0f;  // Speed multiplier (1.0 = normal speed)
    float fps = 0.0f;        // Current frames per second
    float passedTime = 0.0f; // Accumulator that collects tiny fractions of ticks until they reach 1.0

    // --- FUNCTIONS (Actions a Timer can perform) ---
    // Constructor: Has the exact same name as the class and NO return type.
    // It runs automatically the moment you create a Timer.
    Timer(float ticksPerSecond);

    // 'void' means this function performs an action and returns no value.
    void advanceTime();
};

