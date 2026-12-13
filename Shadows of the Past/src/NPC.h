#pragma once
#include "raylib.h"
#include <string>
#include <vector>

struct NPC {
    Vector2 position{ 0.0f, 0.0f };
    Vector2 facing{ 0.0f, 1.0f };
    std::string name;
    std::vector<std::string> lines;
    int  currentLine = 0;
    bool hasSpoken = false;
    Color color = WHITE;
    std::string location;
    std::string spawnLocation;   
    float radius = 18.0f;
    bool isGhost = false;        

    Vector2 homePosition{ 0.0f, 0.0f };
    Vector2 moveTarget{ 0.0f, 0.0f };
    int     activity = 0;
    float   idleTimer = 0.0f;
    float   hideTimer = 0.0f;
    bool    initialized = false;
};