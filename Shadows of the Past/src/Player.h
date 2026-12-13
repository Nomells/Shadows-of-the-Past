#pragma once
#include "raylib.h"

class World;

struct Player {
    Vector2 position;
    Vector2 facing{ 1.0f, 0.0f };
    bool    moving = false;
    float   walkPhase = 0.0f;
    float   stepTimer = 0.0f;

    float sanity = 100.0f;
    float sanityMax = 100.0f;
    float hp = 100.0f;
    float hpMax = 100.0f;

    int   score = 0;
    float gameTime = 0.0f;

    float attackCooldown = 0.0f;

    Player() {}
    Player(Vector2 p) : position(p) {}

    void update(float dt, const World& world);
    void updateFacing(Vector2 mouseWorld);
    void tryMove(Vector2 delta, const World& world);
    void draw() const;
};