#pragma once
#include <GLFW/glfw3.h>

class Tesselator {
public:
    // Max vertices per batch (100,000 vertices = 25,000 square block faces)
    static constexpr int MAX_VERTICES = 100000;

    float vertexBuffer[MAX_VERTICES * 3];   // X, Y, Z for every vertex
    float texCoordBuffer[MAX_VERTICES * 2]; // U, V texture coords for every vertex
    float colorBuffer[MAX_VERTICES * 3];    // R, G, B shading for every vertex

    int vertices = 0;
    float u = 0.0f, v = 0.0f;
    float r = 1.0f, g = 1.0f, b = 1.0f;
    bool hasColor = false;
    bool hasTexture = false;

    void init();
    void clear();
    void tex(float u, float v);
    void color(float r, float g, float b);
    void vertex(float x, float y, float z);
    void flush(); // Sends everything collected to the GPU to be drawn!
};
