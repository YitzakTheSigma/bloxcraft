#pragma once
#ifdef _WIN32
    #ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
    #define NOMINMAX
    #endif
    #include <windows.h>
    #include <cstddef>
#else
    #define GL_GLEXT_PROTOTYPES
#endif

#include <GLFW/glfw3.h>
#include <vector>
#include "../phys/AABB.h"
#include "Level.h"
#include "Tesselator.h"

#ifdef _WIN32
    #ifndef GL_ARRAY_BUFFER
    #define GL_ARRAY_BUFFER 0x8892
    #endif
    #ifndef GL_STATIC_DRAW
    #define GL_STATIC_DRAW 0x88E4
    #endif
    typedef ptrdiff_t GLsizeiptr;
typedef void (APIENTRY *PFNGLGENBUFFERSPROC)(GLsizei n, GLuint *buffers);
typedef void (APIENTRY *PFNGLDELETEBUFFERSPROC)(GLsizei n, const GLuint *buffers);
typedef void (APIENTRY *PFNGLBINDBUFFERPROC)(GLenum target, GLuint buffer);
typedef void (APIENTRY *PFNGLBUFFERDATAPROC)(GLenum target, GLsizeiptr size, const void *data, GLenum usage);
#endif

class Chunk {
public:
    AABB aabb;
    Level* level;
    int x0, y0, z0;
    int x1, y1, z1;
    bool dirty = true;
    bool isEmpty[3] = { true, true, true };

    GLuint vbo[3] = { 0, 0, 0 };
    int vertexCount[3] = { 0, 0, 0 };

    static Tesselator t;
    static int rebuiltThisFrame;
    static int updates;

    static void initVBO();

    Chunk(Level* level, int x0, int y0, int z0, int x1, int y1, int z1);
    ~Chunk();
    void rebuild(int layer);
    void render(int layer);
    void setDirty();
};
