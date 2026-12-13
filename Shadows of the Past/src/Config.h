#pragma once
#include "raylib.h"

namespace Config {
    inline constexpr int SCREEN_WIDTH = 1600;
    inline constexpr int SCREEN_HEIGHT = 900;
    inline constexpr int TARGET_FPS = 60;

    inline constexpr int OUTDOOR_W = 8000;
    inline constexpr int OUTDOOR_H = 8000;

    inline constexpr float PLAYER_SPEED = 180.0f;
    inline constexpr float PLAYER_RUN_SPEED = 300.0f;
    inline constexpr float PLAYER_RADIUS = 14.0f;
    inline constexpr float CAMERA_LERP_SPEED = 6.0f;
    inline constexpr float LIGHT_RADIUS = 130.0f;
    inline constexpr float CONE_LENGTH = 420.0f;
    inline constexpr float CONE_ANGLE = 70.0f;
    inline constexpr float INTERACT_RADIUS = 100.0f;

    inline constexpr float SANITY_MAX = 100.0f;
    inline constexpr float HP_MAX = 100.0f;
    inline constexpr float SANITY_DRAIN_DARK = 0.35f;
    inline constexpr float SANITY_DRAIN_ENEMY = 9.0f;
    inline constexpr float SANITY_REGEN_SAFE = 2.5f;
    inline constexpr float SANITY_REGEN_VILLAGE = 0.6f;

    inline constexpr float SHADOW_SIGHT = 380.0f;
    inline constexpr float SHADOW_HEAR = 200.0f;
    inline constexpr float SHADOW_PATROL_SPEED = 60.0f;
    inline constexpr float SHADOW_CHASE_SPEED = 130.0f;
    inline constexpr float SHADOW_DAMAGE_RANGE = 60.0f;
    inline constexpr float SHADOW_RADIUS = 18.0f;
    inline constexpr float SHADOW_HP_DAMAGE = 10.0f;

    inline constexpr float WOLF_SIGHT = 500.0f;
    inline constexpr float WOLF_CHASE_SPEED = 170.0f;
    inline constexpr float WOLF_RADIUS = 22.0f;
    inline constexpr int   WOLF_HP = 40;
    inline constexpr int   WOLF_DAMAGE = 18;
    inline constexpr float WOLF_ATTACK_COOLDOWN = 1.2f;
    inline constexpr float WOLF_ATTACK_RANGE = 48.0f;

    inline constexpr int SCORE_NOTE = 100;
    inline constexpr int SCORE_KEY = 500;
    inline constexpr int SCORE_WOLF = 200;
    inline constexpr int SCORE_FINALE = 1000;

    inline const Color FOG_COLOR = { 28, 32, 30, 255 };
    inline const Color GROUND_BASE = { 38, 42, 34, 255 };
    inline const Color GROUND_DARK = { 22, 25, 20, 255 };
    inline const Color PATH_BASE = { 62, 54, 42, 255 };
    inline const Color TREE_TRUNK = { 18, 15, 12, 255 };
    inline const Color TREE_LEAF = { 12, 20, 14, 255 };
    inline const Color SKY_TOP = { 45, 48, 52, 255 };
    inline const Color SKY_BOTTOM = { 90, 35, 30, 255 };
    inline const Color PLAYER_COLOR = { 5, 5, 8, 255 };
    inline const Color EYE_COLOR = { 200, 190, 170, 255 };

    inline const Color HOUSE_WALL = { 55, 45, 38, 255 };
    inline const Color HOUSE_ROOF = { 48, 30, 22, 255 };
    inline const Color HOUSE_ROOF_TOP = { 62, 40, 28, 255 };
    inline const Color HOUSE_DOOR = { 90, 65, 40, 255 };
    inline const Color HOUSE_WINDOW = { 100, 90, 60, 255 };
    inline const Color FENCE_COLOR = { 34, 28, 22, 255 };
    inline const Color WELL_COLOR = { 70, 65, 60, 255 };
    inline const Color WELL_DARK = { 30, 26, 22, 255 };
    inline const Color GATE_COLOR = { 105, 80, 45, 255 };
    inline const Color GATE_DARK = { 60, 45, 25, 255 };
    inline const Color GATE_LOCKED = { 60, 40, 30, 255 };

    inline const Color FLOOR_HOUSE = { 55, 42, 32, 255 };
    inline const Color FLOOR_SCHOOL = { 50, 44, 38, 255 };
    inline const Color FLOOR_SCHOOL2 = { 45, 40, 35, 255 };
    inline const Color FLOOR_HOSPITAL = { 60, 62, 66, 255 };
    inline const Color FLOOR_CHURCH = { 55, 48, 38, 255 };
    inline const Color FLOOR_HIDDEN = { 30, 22, 26, 255 };

    inline const Color WALL_INTERIOR = { 28, 22, 18, 255 };
    inline const Color WALL_INNER = { 62, 52, 42, 255 };
    inline const Color WALL_INNER_EDGE = { 25, 20, 15, 255 };
    inline const Color WALL_SCHOOL = { 70, 60, 50, 255 };
    inline const Color WALL_HOSPITAL = { 80, 82, 86, 255 };
    inline const Color WALL_CHURCH = { 60, 50, 40, 255 };
    inline const Color WALL_HIDDEN = { 40, 30, 45, 255 };

    inline const Color FURNITURE_WOOD = { 72, 50, 32, 255 };
    inline const Color FURNITURE_DARK = { 40, 30, 22, 255 };
    inline const Color FURNITURE_BED = { 90, 80, 70, 255 };
    inline const Color FURNITURE_METAL = { 90, 95, 100, 255 };

    inline const Color ITEM_COLOR = { 230, 200, 110, 255 };
    inline const Color ITEM_GLOW = { 255, 230, 140, 100 };
    inline const Color SHADOW_COLOR = { 8, 4, 14, 230 };
    inline const Color SHADOW_EDGE = { 90, 40, 110, 200 };
    inline const Color SHADOW_EYE_CHASE = { 255, 60, 60, 255 };
    inline const Color SHADOW_EYE_CALM = { 150, 150, 210, 200 };
    inline const Color WOLF_COLOR = { 45, 35, 30, 255 };
    inline const Color WOLF_EYE = { 255, 180, 60, 255 };

    inline const Color NPC_STRANGER = { 90, 90, 110, 255 };
    inline const Color NPC_DOCTOR = { 180, 180, 200, 255 };
    inline const Color NPC_PRIEST = { 240, 220, 170, 255 };
    inline const Color NPC_ANNA = { 220, 200, 220, 255 };

    inline const Color DIALOG_BG = { 8, 8, 12, 240 };
    inline const Color DIALOG_BORDER = { 180, 160, 100, 255 };
    inline const Color DIALOG_TITLE = { 240, 220, 150, 255 };
    inline const Color DIALOG_TEXT = { 220, 210, 190, 255 };
    inline const Color JOURNAL_BG = { 0, 0, 0, 160 };
    inline const Color JOURNAL_BORDER = { 180, 150, 100, 255 };

    inline const Color ALTAR_COLOR = { 80, 40, 120, 255 };
    inline const Color ALTAR_GLOW = { 180, 120, 220, 120 };

    inline const Vector2 VILLAGE_CENTER = { 4000.0f, 4000.0f };
    inline constexpr float VILLAGE_HALF = 800.0f;
    inline constexpr float PATH_WIDTH = 200.0f;
    inline constexpr float GATE_DISTANCE = 3500.0f;

    inline const char* INTRO_TEXT_1 =
        "The envelope had no return address.\n"
        "Only your name, written in a child's hand.";
    inline const char* INTRO_TEXT_2 =
        "\"I am still here. I wait where we were happy.\n"
        "Come, before it is too late.\n"
        "But remember: not everything you see is true.\"";
    inline const char* INTRO_TEXT_3 =
        "You are Slava. You are going home.\n\n"
        "[WASD] walk  [Shift] run  [E] interact  [Esc] pause";
}