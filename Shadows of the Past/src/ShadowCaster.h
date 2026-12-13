#pragma once
#include "raylib.h"
#include "raymath.h"
#include <vector>

struct ShadowQuad {
    Vector2 v[4];
};

class ShadowCaster {
public:
    void compute(Vector2 lightPos, float radius,
        const std::vector<Rectangle>& obstacles);
    void drawToMask() const;

private:
    std::vector<ShadowQuad> quads;
};