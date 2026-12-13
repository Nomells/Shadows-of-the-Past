#include "ShadowCaster.h"

static void computeShadowForEdge(Vector2 lightPos, float extension,
    Vector2 sp, Vector2 ep,
    std::vector<ShadowQuad>& out) {
    Vector2 spDir = Vector2Normalize(Vector2Subtract(sp, lightPos));
    Vector2 epDir = Vector2Normalize(Vector2Subtract(ep, lightPos));
    Vector2 spProj = Vector2Add(sp, Vector2Scale(spDir, extension));
    Vector2 epProj = Vector2Add(ep, Vector2Scale(epDir, extension));

    ShadowQuad q;
    q.v[0] = sp;
    q.v[1] = ep;
    q.v[2] = epProj;
    q.v[3] = spProj;
    out.push_back(q);
}

void ShadowCaster::compute(Vector2 lightPos, float radius,
    const std::vector<Rectangle>& obstacles) {
    quads.clear();

    float ext = radius * 2.0f;

    Rectangle lightBounds = {
        lightPos.x - radius,
        lightPos.y - radius,
        radius * 2,
        radius * 2
    };

    for (const auto& box : obstacles) {
        if (CheckCollisionPointRec(lightPos, box)) continue;
        if (!CheckCollisionRecs(lightBounds, box)) continue;

        Vector2 sp = { box.x, box.y };
        Vector2 ep = { box.x + box.width, box.y };
        if (lightPos.y > ep.y)
            computeShadowForEdge(lightPos, ext, sp, ep, quads);

        sp = ep;
        ep.y += box.height;
        if (lightPos.x < ep.x)
            computeShadowForEdge(lightPos, ext, sp, ep, quads);

        sp = ep;
        ep.x -= box.width;
        if (lightPos.y < ep.y)
            computeShadowForEdge(lightPos, ext, sp, ep, quads);

        sp = ep;
        ep.y -= box.height;
        if (lightPos.x > ep.x)
            computeShadowForEdge(lightPos, ext, sp, ep, quads);

        ShadowQuad q;
        q.v[0] = { box.x, box.y };
        q.v[1] = { box.x, box.y + box.height };
        q.v[2] = { box.x + box.width, box.y + box.height };
        q.v[3] = { box.x + box.width, box.y };
        quads.push_back(q);
    }
}

void ShadowCaster::drawToMask() const {
    for (const auto& q : quads) {
        DrawTriangleFan(q.v, 4, BLACK);
    }
}