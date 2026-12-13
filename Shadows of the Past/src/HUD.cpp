#include "HUD.h"
#include "Player.h"
#include "Config.h"
#include "raylib.h"

void HUD::drawBar(int x, int y, int w, int h,
    float value, float max, Color fill,
    const char* label) const {
    DrawRectangle(x, y, w, h, Color{ 20, 20, 25, 220 });

    float ratio = (max > 0) ? (value / max) : 0.0f;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;

    DrawRectangle(x, y, (int)(w * ratio), h, fill);
    DrawRectangleLines(x, y, w, h, Color{ 100, 100, 100, 255 });
    DrawText(label, x + 5, y + h + 2, 12, LIGHTGRAY);
}

void HUD::draw(const Player& p) const {
    int x = 20, w = 220, h = 14;
    drawBar(x, 30, w, h, p.hp, p.hpMax,
        Color{ 180, 50, 50, 255 }, "HP");
    drawBar(x, 70, w, h, p.sanity, p.sanityMax,
        Color{ 130, 180, 220, 255 }, "SANITY");
}