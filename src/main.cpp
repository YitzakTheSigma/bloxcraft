#define GL_GLEXT_PROTOTYPES
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <ctime>
#include <cstdlib>
#include <optional>
#include <vector>
#include <string>
#include <algorithm>
#include <filesystem>

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

#include "Timer.h"
#include "Textures.h"
#include "Player.h"
#include "HitResult.h"
#include "character/Zombie.h"
#include "level/Level.h"
#include "level/LevelRenderer.h"
#include "level/Tile.h"
#include "particle/ParticleEngine.h"
#include "gui/Font.h"
#include "net/Server.h"

void setPerspective(float fovY, float aspect, float zNear, float zFar) {
    float fH = std::tan(fovY / 360.0f * 3.14159265f) * zNear;
    float fW = fH * aspect;
    glFrustum(-fW, fW, -fH, fH, zNear, zFar);
}

void moveCameraToPlayer(Player& player, float a) {
    glTranslatef(0.0f, 0.0f, -0.3f);
    glRotatef(player.xRot, 1.0f, 0.0f, 0.0f);
    glRotatef(player.yRot, 0.0f, 1.0f, 0.0f);

    float x = player.xo + (player.x - player.xo) * a;
    float y = player.yo + (player.y - player.yo) * a;
    float z = player.zo + (player.z - player.zo) * a;
    glTranslatef(-x, -y, -z);
}

void setupFog(int i, int renderDistance, const Level& level, const Player& player) {
    float fogCol0[4] = { 14.0f / 255.0f, 11.0f / 255.0f, 10.0f / 255.0f, 1.0f };
    float fogCol1[4] = { 0.5f, 0.8f, 1.0f, 1.0f };
    float fogWater[4] = { 0.2f, 0.2f, 0.4f, 1.0f };
    float fogLava[4]  = { 0.6f, 0.1f, 0.0f, 1.0f };
    float distScale = (float)(1 << renderDistance);

    int headTile = level.getTile((int)std::floor(player.x), (int)std::floor(player.y), (int)std::floor(player.z));
    bool headInLava = (headTile == Tile::lava.id || headTile == Tile::calmLava.id);
    bool headInWater = (headTile == Tile::water.id || headTile == Tile::calmWater.id);

    if (headInLava) {
        glFogi(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 2.0f); // Thick red mist underneath lava
        glFogfv(GL_FOG_COLOR, fogLava);
        glDisable(GL_LIGHTING);
    } else if (headInWater) {
        glFogi(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 0.1f);
        glFogfv(GL_FOG_COLOR, fogWater);
        glDisable(GL_LIGHTING);
    } else if (i == 0) {
        glFogi(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 0.008f * distScale);
        glFogfv(GL_FOG_COLOR, fogCol1);
        glDisable(GL_LIGHTING);
    } else if (i == 1) {
        glFogi(GL_FOG_MODE, GL_EXP);
        glFogf(GL_FOG_DENSITY, 0.06f * distScale);
        glFogfv(GL_FOG_COLOR, fogCol0);
        glDisable(GL_LIGHTING);
    }
}



std::optional<HitResult> pickBlock(const Level& level, Player& player, float a) {
    float degToRad = 3.14159265f / 180.0f;
    float xRot = player.xRot * degToRad;
    float yRot = player.yRot * degToRad;

    float cosX = std::cos(xRot);
    float dx = std::sin(yRot) * cosX;
    float dy = -std::sin(xRot);
    float dz = -std::cos(yRot) * cosX;

    float px = player.xo + (player.x - player.xo) * a;
    float py = player.yo + (player.y - player.yo) * a;
    float pz = player.zo + (player.z - player.zo) * a;

    float reach = 4.5f;
    int x = (int)std::floor(px);
    int y = (int)std::floor(py);
    int z = (int)std::floor(pz);

    int stepX = (dx > 0) ? 1 : ((dx < 0) ? -1 : 0);
    int stepY = (dy > 0) ? 1 : ((dy < 0) ? -1 : 0);
    int stepZ = (dz > 0) ? 1 : ((dz < 0) ? -1 : 0);

    float tDeltaX = (stepX != 0) ? std::abs(1.0f / dx) : 1e30f;
    float tDeltaY = (stepY != 0) ? std::abs(1.0f / dy) : 1e30f;
    float tDeltaZ = (stepZ != 0) ? std::abs(1.0f / dz) : 1e30f;

    float tMaxX = (stepX > 0) ? ((std::floor(px) + 1.0f - px) * tDeltaX) : ((px - std::floor(px)) * tDeltaX);
    float tMaxY = (stepY > 0) ? ((std::floor(py) + 1.0f - py) * tDeltaY) : ((py - std::floor(py)) * tDeltaY);
    float tMaxZ = (stepZ > 0) ? ((std::floor(pz) + 1.0f - pz) * tDeltaZ) : ((pz - std::floor(pz)) * tDeltaZ);

    int face = 1;
    float dist = 0.0f;

    while (dist <= reach) {
        if (dist >= 0.3f && level.isPickableTile(x, y, z)) {
            return HitResult(x, y, z, 0, face);
        }

        if (tMaxX < tMaxY) {
            if (tMaxX < tMaxZ) {
                dist = tMaxX;
                x += stepX;
                tMaxX += tDeltaX;
                face = (stepX > 0) ? 4 : 5;
            } else {
                dist = tMaxZ;
                z += stepZ;
                tMaxZ += tDeltaZ;
                face = (stepZ > 0) ? 2 : 3;
            }
        } else {
            if (tMaxY < tMaxZ) {
                dist = tMaxY;
                y += stepY;
                tMaxY += tDeltaY;
                face = (stepY > 0) ? 0 : 1;
            } else {
                dist = tMaxZ;
                z += stepZ;
                tMaxZ += tDeltaZ;
                face = (stepZ > 0) ? 2 : 3;
            }
        }
    }
    return std::nullopt;
}

void renderPlacementPreview(const HitResult& h, int paintTexture, GLuint terrainTex, const Level& level, const Player& player, Tesselator& t) {
    int x = h.x;
    int y = h.y;
    int z = h.z;
    if (h.f == 0) y--;
    if (h.f == 1) y++;
    if (h.f == 2) z--;
    if (h.f == 3) z++;
    if (h.f == 4) x--;
    if (h.f == 5) x++;

    if (x < 0 || y < 0 || z < 0 || x >= level.width || y >= level.height || z >= level.depth) return;

    Tile* toPlace = Tile::tiles[paintTexture];
    if (!toPlace) return;

    auto box = toPlace->getAABB(x, y, z);
    if (box.has_value() && player.bb.intersects(*box)) return;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, terrainTex);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);

    float alpha = (float)(std::sin(glfwGetTime() * 10.0) * 0.2 + 0.6);
    glColor4f(1.0f, 1.0f, 1.0f, alpha);

    t.init();
    if (paintTexture == Tile::bush.id) {
        toPlace->render(t, level, 0, x, y, z);
        toPlace->render(t, level, 1, x, y, z);
    } else {
        for (int face = 0; face < 6; face++) {
            toPlace->renderFace(t, x, y, z, face);
        }
    }
    t.flush();

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
}

void renderLoadingScreen(GLFWwindow* window, GLuint terrainTex, Font& font, Tesselator& t, const std::string& title, const std::string& subtitle, int progress = -1) {
    int width = 0, height = 0;
    glfwGetFramebufferSize(window, &width, &height);
    if (width == 0 || height == 0) return;

    int screenWidth = width * 240 / height;
    int screenHeight = 240;

    glViewport(0, 0, width, height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)screenWidth, 0.0, (double)screenHeight, 100.0, 300.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -200.0f);

    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, terrainTex);

    float u0 = (2 % 16) / 16.0f;
    float u1 = u0 + (1.0f / 16.0f);
    float v0 = (2 / 16) / 16.0f;
    float v1 = v0 + (1.0f / 16.0f);

    t.init();
    t.color(0.15f, 0.15f, 0.15f);
    for (int x = 0; x < screenWidth; x += 32) {
        for (int y = 0; y < screenHeight; y += 32) {
            t.tex(u0, v1); t.vertex((float)x, (float)y, 0.0f);
            t.tex(u1, v1); t.vertex((float)(x + 32), (float)y, 0.0f);
            t.tex(u1, v0); t.vertex((float)(x + 32), (float)(y + 32), 0.0f);
            t.tex(u0, v0); t.vertex((float)x, (float)(y + 32), 0.0f);
        }
    }
    t.flush();
    glDisable(GL_TEXTURE_2D);

    font.drawShadow(title, (screenWidth - font.width(title)) / 2, screenHeight / 2 + 16, 0xFFFFFF);
    font.drawShadow(subtitle, (screenWidth - font.width(subtitle)) / 2, screenHeight / 2 - 4, 0xA0A0A0);

    if (progress > -1) {
        int barW = 200;
        int barH = 2;
        int barX = (screenWidth - barW) / 2;
        int barY = screenHeight / 2 - 16;

        t.init();
        t.color(0.5f, 0.5f, 0.5f);
        t.vertex((float)barX, (float)barY, 0.0f);
        t.vertex((float)(barX + barW), (float)barY, 0.0f);
        t.vertex((float)(barX + barW), (float)(barY + barH), 0.0f);
        t.vertex((float)barX, (float)(barY + barH), 0.0f);

        t.color(0.5f, 1.0f, 0.5f);
        float fillW = (float)barW * (float)std::clamp(progress, 0, 100) / 100.0f;
        t.vertex((float)barX, (float)barY, 0.0f);
        t.vertex((float)barX + fillW, (float)barY, 0.0f);
        t.vertex((float)barX + fillW, (float)(barY + barH), 0.0f);
        t.vertex((float)barX, (float)(barY + barH), 0.0f);
        t.flush();
    }


    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glfwSwapBuffers(window);
    glfwPollEvents();
}





void renderPauseMenu(GLFWwindow* window, int screenWidth, int screenHeight, Font& font, const Level& level, int pauseMenuState) {
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_QUADS);
    glColor4f(0.02f, 0.02f, 0.02f, 0.65f);
    glVertex2f(0.0f, (float)screenHeight);
    glVertex2f((float)screenWidth, (float)screenHeight);
    glColor4f(0.08f, 0.08f, 0.12f, 0.85f);
    glVertex2f((float)screenWidth, 0.0f);
    glVertex2f(0.0f, 0.0f);
    glEnd();

    double mx, my;
    glfwGetCursorPos(window, &mx, &my);
    int winW, winH;
    glfwGetWindowSize(window, &winW, &winH);
    float guiX = (float)(mx * screenWidth / std::max(1, winW));
    float guiY = (float)((winH - my) * screenHeight / std::max(1, winH));

    struct Button {
        std::string label;
        int y;
        bool enabled;
    };

    std::vector<Button> buttons;
    bool canSaveLoad = true;

    if (pauseMenuState == 0) {
        buttons = {
            { "Generate new level...", screenHeight / 2 + 24, true },
            { "Save level..",          screenHeight / 2,      canSaveLoad },
            { "Load level..",          screenHeight / 2 - 24, canSaveLoad },
            { "Back to game",          screenHeight / 2 - 60, true }
        };
    } else {
        for (int i = 0; i < 5; i++) {
            bool exists = level.hasSave(i);
            std::string label = "Slot " + std::to_string(i + 1) + (exists ? "" : " (Empty)");
            bool enabled = (pauseMenuState == 1) ? true : exists;
            buttons.push_back({ label, screenHeight / 2 + 48 - i * 24, enabled });
        }
        buttons.push_back({ "Cancel", screenHeight / 2 - 84, true });
    }

    int btnW = 200;
    int btnH = 20;
    int btnX = (screenWidth - btnW) / 2;

    for (const auto& b : buttons) {
        bool hovered = b.enabled && (guiX >= btnX && guiX <= btnX + btnW && guiY >= b.y && guiY <= b.y + btnH);

        glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
        glBegin(GL_QUADS);
        glVertex2f((float)btnX, (float)b.y);
        glVertex2f((float)(btnX + btnW), (float)b.y);
        glVertex2f((float)(btnX + btnW), (float)(b.y + btnH));
        glVertex2f((float)btnX, (float)(b.y + btnH));
        glEnd();

        if (!b.enabled) glColor4f(0.25f, 0.25f, 0.25f, 1.0f);
        else if (hovered) glColor4f(0.45f, 0.50f, 0.65f, 1.0f);
        else glColor4f(0.42f, 0.42f, 0.42f, 1.0f);

        glBegin(GL_QUADS);
        glVertex2f((float)(btnX + 1), (float)(b.y + 1));
        glVertex2f((float)(btnX + btnW - 1), (float)(b.y + 1));
        glVertex2f((float)(btnX + btnW - 1), (float)(b.y + btnH - 1));
        glVertex2f((float)(btnX + 1), (float)(b.y + btnH - 1));
        glEnd();

        int textColor = !b.enabled ? 0x808080 : (hovered ? 0xFFFFA0 : 0xE0E0E0);
        font.drawShadow(b.label, btnX + (btnW - font.width(b.label)) / 2, b.y + 6, textColor);
    }

    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
    glDisable(GL_BLEND);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}


void renderGui(GLFWwindow* window, int width, int height, int paintTexture, GLuint terrainTex, const Level& level, Tesselator& t, Font& font, const std::string& fpsText, bool paused, int pauseMenuState) {

    int screenWidth = width * 240 / height;
    int screenHeight = 240;

    glClear(GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0.0, (double)screenWidth, 0.0, (double)screenHeight, 100.0, 300.0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -200.0f);

    // 1. Top-right 3D block preview
    glPushMatrix();
    glTranslatef((float)(screenWidth - 20), (float)(screenHeight - 20), 0.0f);
    glScalef(16.0f, 16.0f, 16.0f);
    glRotatef(30.0f, 1.0f, 0.0f, 0.0f);
    glRotatef(-45.0f, 0.0f, 1.0f, 0.0f);
    glTranslatef(-0.5f, -0.5f, -0.5f);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, terrainTex);
    glEnable(GL_ALPHA_TEST);
    glAlphaFunc(GL_GREATER, 0.5f);

    t.init();
    Tile* selectedTile = Tile::tiles[paintTexture];
    if (selectedTile) {
        if (paintTexture == Tile::bush.id) {
            selectedTile->render(t, level, 1, 0, 0, 0);
        } else {
            for (int face = 0; face < 6; face++) {
                float shade = (face == 0 || face == 1) ? 1.0f : ((face == 2 || face == 3) ? 0.8f : 0.6f);
                t.color(shade, shade, shade);
                selectedTile->renderFace(t, 0, 0, 0, face);
            }
        }
    }


    t.flush();

    glDisable(GL_ALPHA_TEST);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();

    // 2. Classic 0.0.11a Top-Left Debug Text (kept as 0.0.11a in 0.0.12a-dev1)
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    glPushMatrix();
    glTranslatef(2.0f, (float)(screenHeight - 18), 0.0f);
    glScalef(1.0f, 1.0f, 1.0f);
    font.drawShadow("0.0.13a_03", 0, 0, 0xFFFFFF); // <--- UPDATE VERSION STRING
    glPopMatrix();

    font.drawShadow(fpsText, 2, screenHeight - 28, 0xFFFFFF);

    if (paused) {
        renderPauseMenu(window, screenWidth, screenHeight, font, level, pauseMenuState);
    } else {
        // 3. Guaranteed pixel-symmetrical Crosshair (+) via GL_QUADS
        glDisable(GL_TEXTURE_2D);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, (double)width, 0.0, (double)height, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        int cx = width / 2;
        int cy = height / 2;
        int halfT = std::max(2, height / 384);
        int armLen = halfT * 6;

        glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
        glBegin(GL_QUADS);
        glVertex2i(cx - halfT, cy - armLen);
        glVertex2i(cx + halfT, cy - armLen);
        glVertex2i(cx + halfT, cy + armLen);
        glVertex2i(cx - halfT, cy + armLen);
        glVertex2i(cx - armLen, cy - halfT);
        glVertex2i(cx + armLen, cy - halfT);
        glVertex2i(cx + armLen, cy + halfT);
        glVertex2i(cx - armLen, cy + halfT);
        glEnd();
    }

    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
}

struct GameState {
    GLFWwindow* window = nullptr;
    Level* level = nullptr;
    LevelRenderer* levelRenderer = nullptr;
    ParticleEngine* particleEngine = nullptr;
    Player* player = nullptr;
    std::vector<Zombie*>* zombies = nullptr;
    Server* server = nullptr;
    GLuint charTex = 0;
    GLuint terrainTex = 0;
    Font* font = nullptr;
    Tesselator* mobTesselator = nullptr;
    Timer* timer = nullptr;
    bool wasFDown = false;
    bool wasF11Down = false;
    bool wasNDown = false;


    int frames = 0;
    double lastTime = 0.0;
    std::string fpsText = "0 fps, 0 chunk updates";

    int paintTexture = 1;
    int editMode = 0; // 0 = Destroy mode, 1 = Place mode
    bool wasLeftDown = false;
    bool wasRightDown = false;
    bool wasEnterDown = false;
    bool wasEscapeDown = false;
    bool wasGDown = false;
    bool wasYDown = false;
    bool yAxisInverted = false;
    bool isFullscreen = false;
    bool paused = false;
    int pauseMenuState = 0; // 0 = Main pause menu, 1 = Save slots, 2 = Load slots
    bool mouseLocked = false;
    bool firstMouse = true;
    double lastMouseX = 0.0;
    double lastMouseY = 0.0;
};

void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    GameState* s = static_cast<GameState*>(glfwGetWindowUserPointer(window));
    if (!s || button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;

    if (s->paused) {
        int fbW, fbH, winW, winH;
        glfwGetFramebufferSize(window, &fbW, &fbH);
        glfwGetWindowSize(window, &winW, &winH);
        if (fbH <= 0 || winW <= 0 || winH <= 0) return;

        int screenWidth = fbW * 240 / fbH;
        int screenHeight = 240;

        double mx, my;
        glfwGetCursorPos(window, &mx, &my);
        float guiX = (float)(mx * screenWidth / winW);
        float guiY = (float)((winH - my) * screenHeight / winH);

        int btnW = 200;
        int btnH = 20;
        int btnX = (screenWidth - btnW) / 2;

        auto resumeGame = [&]() {
            s->paused = false;
            s->pauseMenuState = 0;
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
#ifndef __EMSCRIPTEN__
            if (glfwRawMouseMotionSupported()) glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
#endif
            s->mouseLocked = true;
            s->firstMouse = true;
            s->wasLeftDown = true;
        };

        if (guiX >= btnX && guiX <= btnX + btnW) {
            if (s->pauseMenuState == 0) {
                if (guiY >= screenHeight / 2 + 24 && guiY <= screenHeight / 2 + 24 + btnH) {
                    s->level->resize(512, 64, 512);
                    s->levelRenderer->resetChunks();
                    s->level->generateMap([&](const std::string& stage, int progress) {
                        renderLoadingScreen(window, s->terrainTex, *s->font, *s->mobTesselator, "Generating level", stage, progress);
                    });
                    s->player->resetPos();
                    s->levelRenderer->rebuildAll(*s->player);

                    for (Zombie* z : *s->zombies) delete z;
                    s->zombies->clear();
                    for (int i = 0; i < 10; i++) {
                        float zx = (float)(std::rand() % s->level->width);
                        float zz = (float)(std::rand() % s->level->depth);
                        s->zombies->push_back(new Zombie(s->level, zx, 74.0f, zz));
                    }
                    resumeGame();
                }
                else if (guiY >= screenHeight / 2 && guiY <= screenHeight / 2 + btnH) {
                    s->pauseMenuState = 1; // Save level..
                }
                else if (guiY >= screenHeight / 2 - 24 && guiY <= screenHeight / 2 - 24 + btnH) {
                    s->pauseMenuState = 2; // Load level..
                }
                else if (guiY >= screenHeight / 2 - 60 && guiY <= screenHeight / 2 - 60 + btnH) {
                    resumeGame();
                }
            } else {
                for (int i = 0; i < 5; i++) {
                    int by = screenHeight / 2 + 48 - i * 24;
                    if (guiY >= by && guiY <= by + btnH) {
                        if (s->pauseMenuState == 1) {
                            s->level->save(i);
                            resumeGame();
                        } else if (s->pauseMenuState == 2 && s->level->hasSave(i)) {
                            s->level->load(i);
                            s->player->resetPos();
                            s->levelRenderer->rebuildAll(*s->player);
                            resumeGame();
                        }
                        break;
                    }
                }
                if (guiY >= screenHeight / 2 - 84 && guiY <= screenHeight / 2 - 84 + btnH) {
                    s->pauseMenuState = 0; // Cancel
                }
            }
        }
        return;
    }

    if (!s->mouseLocked) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
#ifndef __EMSCRIPTEN__
        if (glfwRawMouseMotionSupported()) {
            glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
        }
#endif
        s->mouseLocked = true;
        s->firstMouse = true;
        s->wasLeftDown = true;
    }
}



void cursorPosCallback(GLFWwindow* window, double xpos, double ypos) {
    GameState* s = static_cast<GameState*>(glfwGetWindowUserPointer(window));
    if (!s || !s->mouseLocked) return;

    if (s->firstMouse) {
        s->lastMouseX = xpos;
        s->lastMouseY = ypos;
        s->firstMouse = false;
        return;
    }

    float xDelta = (float)(xpos - s->lastMouseX);
    float yDelta = -(float)(ypos - s->lastMouseY) * (s->yAxisInverted ? -1.0f : 1.0f);
    s->player->turn(xDelta, yDelta);

    s->lastMouseX = xpos;
    s->lastMouseY = ypos;
}

void mainLoop(void* arg) {
    GameState* s = static_cast<GameState*>(arg);
    GLFWwindow* window = s->window;

    if (!s->paused) {
#ifndef __EMSCRIPTEN__
        bool enterDown = glfwGetKey(window, GLFW_KEY_ENTER) == GLFW_PRESS ||
                         glfwGetKey(window, GLFW_KEY_KP_ENTER) == GLFW_PRESS;
        if (enterDown && !s->wasEnterDown) {
            s->level->save();
        }
        s->wasEnterDown = enterDown;
#endif

        if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) s->paintTexture = 1;
        if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) s->paintTexture = 3;
        if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) s->paintTexture = 4;
        if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS) s->paintTexture = 5;
        if (glfwGetKey(window, GLFW_KEY_6) == GLFW_PRESS) s->paintTexture = 6;

        bool yDown = glfwGetKey(window, GLFW_KEY_Y) == GLFW_PRESS;
        if (yDown && !s->wasYDown) {
            s->yAxisInverted = !s->yAxisInverted;
        }
        s->wasYDown = yDown;

        bool gDown = glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS;
        if (gDown && !s->wasGDown) {
            s->zombies->push_back(new Zombie(s->level, s->player->x, s->player->y, s->player->z));
        }
        s->wasGDown = gDown;

        bool fDown = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
        if (fDown && !s->wasFDown) {
            s->levelRenderer->renderDistance = (s->levelRenderer->renderDistance + 1) % 4;
        }
        s->wasFDown = fDown;

        bool nDown = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;
        if (nDown && !s->wasNDown) {
            s->level->resize(512, 64, 512);
            s->levelRenderer->resetChunks();
            s->level->generateMap([&](const std::string& stage, int progress) {
                renderLoadingScreen(window, s->terrainTex, *s->font, *s->mobTesselator, "Generating level", stage, progress);
            });
            s->player->resetPos();
            s->levelRenderer->rebuildAll(*s->player);

            for (Zombie* z : *s->zombies) {
                delete z;
            }
            s->zombies->clear();
        }
        s->wasNDown = nDown;

    }

#ifndef __EMSCRIPTEN__
    bool f11Down = glfwGetKey(window, GLFW_KEY_F11) == GLFW_PRESS;
    if (f11Down && !s->wasF11Down) {
        s->isFullscreen = !s->isFullscreen;
        GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (s->isFullscreen) {
            glfwSetWindowMonitor(window, monitor, 0, 0, mode->width, mode->height, mode->refreshRate);
        } else {
            glfwSetWindowMonitor(window, nullptr, 100, 100, 854, 480, 0);
        }
    }
    s->wasF11Down = f11Down;
#endif

    bool escapeDown = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;

    if (escapeDown && !s->wasEscapeDown) {
        if (!s->paused) {
            // Open pause menu
            s->paused = true;
            s->pauseMenuState = 0;
            s->mouseLocked = false;

            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        }
        else if (s->pauseMenuState != 0) {
            // Exit save/load submenu
            s->pauseMenuState = 0;
        }
        else {
            // Exit pause menu and return to gameplay
            s->paused = false;
            s->pauseMenuState = 0;

            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

#ifndef __EMSCRIPTEN__
            if (glfwRawMouseMotionSupported()) {
                glfwSetInputMode(window, GLFW_RAW_MOUSE_MOTION, GLFW_TRUE);
            }
#endif

            s->mouseLocked = true;
            s->firstMouse = true;
            s->wasLeftDown = true;
        }
    }

    s->wasEscapeDown = escapeDown;
    if (s->mouseLocked && glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS) {
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        s->mouseLocked = false;
    }

#ifdef __EMSCRIPTEN__
    // Sync state if the user exits Pointer Lock via browser Esc
    if (s->mouseLocked && glfwGetInputMode(window, GLFW_CURSOR) != GLFW_CURSOR_DISABLED) {
        s->mouseLocked = false;
    }
#endif

    s->timer->advanceTime();
    for (int i = 0; i != s->timer->ticks; i++) {
        if (s->server) s->server->tick();
        s->level->tick();
        if (!s->paused) {
            s->player->tick(window);
        }
        s->particleEngine->tick();
        for (size_t j = 0; j < s->zombies->size(); ) {
            (*s->zombies)[j]->tick();
            if ((*s->zombies)[j]->removed) {
                delete (*s->zombies)[j];
                s->zombies->erase(s->zombies->begin() + j);
            } else {
                j++;
            }
        }
    }

    int width, height;
    glfwGetFramebufferSize(window, &width, &height);
    if (width <= 0 || height <= 0) {
        glfwPollEvents();
        return;
    }

    auto hit = pickBlock(*s->level, *s->player, s->timer->a);
    bool leftDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
    bool rightDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS;

    if (!s->paused) {
        // Right-click toggles between Destroy (0) and Place (1) modes
        if (rightDown && !s->wasRightDown && s->mouseLocked) {
            s->editMode = (s->editMode + 1) % 2;
        }
        // Left-click executes the current mode (Destroy or Place)
        if (leftDown && !s->wasLeftDown && hit.has_value() && s->mouseLocked) {
            if (s->editMode == 0) {
                int oldId = s->level->getTile(hit->x, hit->y, hit->z);
                s->level->setTile(hit->x, hit->y, hit->z, 0);
                if (oldId > 0 && Tile::tiles[oldId] != nullptr) {
                    Tile::tiles[oldId]->destroy(*s->level, hit->x, hit->y, hit->z, *(s->particleEngine));
                }
            } else {
                int x = hit->x;
                int y = hit->y;
                int z = hit->z;
                if (hit->f == 0) y--;
                if (hit->f == 1) y++;
                if (hit->f == 2) z--;
                if (hit->f == 3) z++;
                if (hit->f == 4) x--;
                if (hit->f == 5) x++;
                Tile* toPlace = Tile::tiles[s->paintTexture];
                bool blockedByPlayer = false;
                if (toPlace != nullptr) {
                    auto box = toPlace->getAABB(x, y, z);
                    if (box.has_value() && s->player->bb.intersects(*box)) {
                        blockedByPlayer = true;
                    }
                }
                if (!blockedByPlayer) {
                    s->level->setTile(x, y, z, s->paintTexture);
                }
            }
        }
    }
    s->wasLeftDown = leftDown;
    s->wasRightDown = rightDown;

    glViewport(0, 0, width, height);

    int headTile = s->level->getTile((int)std::floor(s->player->x), (int)std::floor(s->player->y), (int)std::floor(s->player->z));
    if (headTile == Tile::lava.id || headTile == Tile::calmLava.id) {
        glClearColor(0.6f, 0.1f, 0.0f, 1.0f);
    } else if (headTile == Tile::water.id || headTile == Tile::calmWater.id) {
        glClearColor(0.2f, 0.2f, 0.4f, 1.0f);
    } else {
        glClearColor(0.5f, 0.8f, 1.0f, 1.0f);
    }
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float zFar = 512.0f / (float)(1 << s->levelRenderer->renderDistance);
    setPerspective(70.0f, (float)width / (float)height, 0.05f, zFar);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    moveCameraToPlayer(*s->player, s->timer->a);

    glEnable(GL_FOG);
    setupFog(0, s->levelRenderer->renderDistance, *s->level, *s->player);
    s->levelRenderer->render(*s->player, 0);
    s->levelRenderer->renderSurroundingGround();

    setupFog(1, s->levelRenderer->renderDistance, *s->level, *s->player);
    s->levelRenderer->render(*s->player, 1);

    // Layer 2: Translucent Water (Lava now renders on Layer 0)
    setupFog(0, s->levelRenderer->renderDistance, *s->level, *s->player);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    glDisable(GL_CULL_FACE);
    s->levelRenderer->render(*s->player, 2);
    glEnable(GL_CULL_FACE);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    glDisable(GL_FOG);
    glDisable(GL_LIGHTING);

    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, s->charTex);
    s->mobTesselator->init();
    for (size_t i = 0; i < s->zombies->size(); i++) {
        (*s->zombies)[i]->render(*s->mobTesselator, s->timer->a);
        if ((i + 1) % 10 == 0) {
            s->mobTesselator->flush();
            s->mobTesselator->init();
        }
    }
    s->mobTesselator->flush();
    glDisable(GL_TEXTURE_2D);

    s->particleEngine->render(*s->player, s->timer->a, 0);
    s->particleEngine->render(*s->player, s->timer->a, 1);

    if (!s->paused && hit.has_value()) {
        if (s->editMode == 0) {
            s->levelRenderer->renderHit(*hit);
        } else {
            renderPlacementPreview(*hit, s->paintTexture, s->terrainTex, *s->level, *s->player, *s->mobTesselator);
        }
    }

    renderGui(window, width, height, s->paintTexture, s->terrainTex, *s->level, *s->mobTesselator, *s->font, s->fpsText, s->paused, s->pauseMenuState);

    glfwSwapBuffers(window);
    glfwPollEvents();

    s->frames++;
    while (glfwGetTime() - s->lastTime >= 1.0) {
        s->fpsText = std::to_string(s->frames) + " fps, " + std::to_string(Chunk::updates) + " chunk updates";
        Chunk::updates = 0;
        s->frames = 0;
        s->lastTime += 1.0;
    }
}


void startGame(GLFWwindow* window) {
    static Level level(512, 64, 512);
    static LevelRenderer levelRenderer(&level);
    static ParticleEngine particleEngine(&level);
    static Player player(&level);
    static std::vector<Zombie*> zombies;

    Textures textures;
    GLuint charTex = textures.loadTexture("char.png", GL_NEAREST);
    GLuint terrainTex = textures.loadTexture("terrain.png", GL_NEAREST);
    static Font font("default.gif", textures);
    static Tesselator* mobTesselator = new Tesselator();

    renderLoadingScreen(
        window, terrainTex, font, *mobTesselator,
        "Building terrain", "Meshing chunks.."
    );

    levelRenderer.rebuildAll(player);

    static Timer timer(20.0f);
    static Server server(25565);
    server.start();

    static GameState state;
    state.window = window;
    state.level = &level;
    state.levelRenderer = &levelRenderer;
    state.particleEngine = &particleEngine;
    state.player = &player;
    state.zombies = &zombies;
    state.server = &server;
    state.charTex = charTex;
    state.terrainTex = terrainTex;
    state.font = &font;
    state.mobTesselator = mobTesselator;
    state.timer = &timer;
    state.lastTime = glfwGetTime();

    glfwSetWindowUserPointer(window, &state);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);
    glfwSetCursorPosCallback(window, cursorPosCallback);

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(mainLoop, &state, 0, 1);
#else
    while (!glfwWindowShouldClose(window)) {
        mainLoop(&state);
    }

    server.stop();
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
    glfwPollEvents();

    for (Zombie* z : zombies) {
        delete z;
    }

    delete mobTesselator;
    level.save();
    glfwDestroyWindow(window);
    glfwTerminate();
#endif
}

#ifdef __EMSCRIPTEN__
extern "C" EMSCRIPTEN_KEEPALIVE void onIdbfsReady(void* winPtr) {
    startGame(static_cast<GLFWwindow*>(winPtr));
}
#endif

int main(int argc, char** argv) {
    std::srand((unsigned int)std::time(nullptr));
#ifndef __EMSCRIPTEN__
    glfwInitHint(GLFW_COCOA_CHDIR_RESOURCES, GLFW_FALSE);
#endif
    if (!glfwInit()) return -1;
#ifndef __EMSCRIPTEN__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
#endif
    GLFWwindow* window = glfwCreateWindow(854, 480, "Bloxcraft 0.0.13a_03", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
#ifndef __EMSCRIPTEN__
    if (argc > 0 && argv[0] != nullptr) {
        std::error_code ec;
        auto exeDir = std::filesystem::weakly_canonical(argv[0], ec).parent_path();
        if (!ec && !exeDir.empty()) {
            std::filesystem::current_path(exeDir, ec);
        }
    }
#endif
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    glEnable(GL_CULL_FACE);

#ifdef __EMSCRIPTEN__
    EM_ASM({
        try {
            if (!FS.analyzePath('/save').exists) FS.mkdir('/save');
            FS.mount(IDBFS, {}, '/save');
            FS.syncfs(true, function (err) {
                if (err) console.warn('Bloxcraft: IDBFS sync error:', err);
                _onIdbfsReady($0);
            });
        } catch (e) {
            console.warn('Bloxcraft: persistent saves unavailable:', e);
            _onIdbfsReady($0);
        }
    }, window);
#else
    startGame(window);
#endif
    return 0;
}
