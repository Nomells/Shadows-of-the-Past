#pragma once
#include "raylib.h"

namespace Utils {
    void DrawCircleOnImage(Image* img, int cx, int cy, int r, Color col);

    void DrawTextureTiled(Texture2D texture, Rectangle source, Rectangle dest,
        Vector2 origin, float rotation,
        float scale, Color tint);
}