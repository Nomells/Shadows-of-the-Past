#include "Player.h"
#include "Config.h"
#include "World.h"
#include "raymath.h"
#include <cmath>

void Player::update(float dt, const World& world) {
    gameTime += dt;

    if (attackCooldown > 0.0f) attackCooldown -= dt;

    Vector2 input{ 0, 0 };
    if (IsKeyDown(KEY_W)) input.y -= 1.0f;
    if (IsKeyDown(KEY_S)) input.y += 1.0f;
    if (IsKeyDown(KEY_A)) input.x -= 1.0f;
    if (IsKeyDown(KEY_D)) input.x += 1.0f;

    moving = (input.x != 0 || input.y != 0);

    if (moving) {
        input = Vector2Normalize(input);
        float speed = IsKeyDown(KEY_LEFT_SHIFT)
            ? Config::PLAYER_RUN_SPEED
            : Config::PLAYER_SPEED;
        Vector2 delta = { input.x * speed * dt, input.y * speed * dt };
        tryMove(delta, world);
        walkPhase += dt * (speed / 40.0f);
    }
}

void Player::updateFacing(Vector2 mouseWorld) {
    Vector2 dir = { mouseWorld.x - position.x, mouseWorld.y - position.y };
    if (Vector2Length(dir) > 0.01f) facing = Vector2Normalize(dir);
}

void Player::tryMove(Vector2 delta, const World& world) {
    Vector2 np = position;
    np.x += delta.x;
    if (!world.collides(np, Config::PLAYER_RADIUS)) position.x = np.x;

    np = position;
    np.y += delta.y;
    if (!world.collides(np, Config::PLAYER_RADIUS)) position.y = np.y;
}

void Player::draw() const {
    float r = Config::PLAYER_RADIUS;
    float bob = moving ? sinf(walkPhase * 6.0f) * 1.5f : 0.0f;
    Vector2 p = { position.x, position.y + bob };

    float angle = atan2f(facing.y, facing.x) * RAD2DEG;
    Vector2 perp = { -facing.y, facing.x };

    float legSwing = moving ? sinf(walkPhase * 8.0f) * 6.0f : 0.0f;
    float armSwing = moving ? -sinf(walkPhase * 8.0f) * 5.0f : 0.0f;

    Color body = Config::PLAYER_COLOR;

    // Тень под игроком
    DrawEllipse((int)p.x, (int)(p.y + r * 0.9f),
        r * 0.9f, r * 0.35f, Color{ 0, 0, 0, 100 });

    // Ноги
    Vector2 legL = {
        p.x + perp.x * legSwing * 0.4f,
        p.y + r * 0.6f + legSwing
    };
    Vector2 legR = {
        p.x - perp.x * legSwing * 0.4f,
        p.y + r * 0.6f - legSwing
    };
    DrawRectanglePro(
        { legL.x, legL.y, r * 0.45f, r * 0.9f },
        { r * 0.22f, r * 0.45f }, angle, body);
    DrawRectanglePro(
        { legR.x, legR.y, r * 0.45f, r * 0.9f },
        { r * 0.22f, r * 0.45f }, angle, body);

    // Руки
    Vector2 armL = {
        p.x + perp.x * (r * 0.7f + armSwing * 0.3f),
        p.y + facing.x * armSwing * 0.2f
    };
    Vector2 armR = {
        p.x - perp.x * (r * 0.7f - armSwing * 0.3f),
        p.y - facing.x * armSwing * 0.2f
    };
    DrawCircleV(armL, r * 0.32f, body);
    DrawCircleV(armR, r * 0.32f, body);

    // Торс
    DrawRectanglePro(
        { p.x, p.y, r * 1.3f, r * 1.3f },
        { r * 0.65f, r * 0.5f }, angle, body);

    // Голова
    Vector2 headPos = {
        p.x + facing.x * r * 0.25f,
        p.y + facing.y * r * 0.25f - r * 0.15f
    };
    DrawCircleV(headPos, r * 0.72f, body);

    // Глаза
    Vector2 eyeCenter = {
        headPos.x + facing.x * r * 0.28f,
        headPos.y + facing.y * r * 0.28f
    };
    DrawCircleV({ eyeCenter.x + perp.x * r * 0.28f,
                  eyeCenter.y + perp.y * r * 0.28f },
        r * 0.11f, Config::EYE_COLOR);
    DrawCircleV({ eyeCenter.x - perp.x * r * 0.28f,
                  eyeCenter.y - perp.y * r * 0.28f },
        r * 0.11f, Config::EYE_COLOR);
}