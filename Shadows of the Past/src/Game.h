#pragma once
#include "GameContext.h"
#include "Scene.h"

class Game {
public:
    GameContext ctx;

    Scene* currentScene = nullptr;
    SceneId currentId = SceneId::Menu;

    Game();
    ~Game();

    void run();

private:
    void switchScene(SceneId id);
};