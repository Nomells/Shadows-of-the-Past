#pragma once
#include "raylib.h"

struct Player;

struct HUD {
    void drawBar(int x, int y, int w, int h,
        float value, float max, Color fill,
        const char* label) const;

    void draw(const Player& p) const;
};