#pragma once
#include "Scene.h"
#include "GameContext.h"
#include <string>
#include <vector>

class MenuScene : public Scene {
public:
    GameContext& ctx;
    SceneId& nextScene;
    bool         hasSave;

    int selected = 0;
    std::vector<std::string> items;

    MenuScene(GameContext& c, SceneId& next);

    void update(float dt) override;
    void draw() override;
};